#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>

#include "AutoTradingReader.h"
#include "CompatibilityManager.h"
#include "../MCST.Shared/CompatibilityPolicy.h"
#include "../MCST.Shared/ControlledLearning.h"
#include "../MCST.Shared/LearningResourceBudget.h"
#include "../MCST.Shared/LearningSessionPolicy.h"
#include "../MCST.Shared/NativeLayoutDiscovery.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstring>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <map>
#include <unordered_map>
#include <cwctype>
#include <mutex>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace
{
    struct ModuleRange
    {
        std::wstring name;
        ULONG_PTR base = 0;
        SIZE_T size = 0;
        std::wstring path;
    };

    struct StrategyObjectCount
    {
        bool chartingFound = false;
        bool profileMatched = false;
        bool autoAdapted = false;
        bool dual = false;
        bool dualFailed = false;
        bool scanComplete = false;
        bool verifiedMappedPopulation = false;
        int objects = 0;
        int active = 0;
        int readFailures = 0;
        std::wstring compatibilityProfile;
        std::wstring compatibilitySource;
        std::wstring compatibilityDiagnostic;
    };

    std::mutex g_cacheMutex;
    AutoTradingReadResult g_cachedResult;
    std::chrono::steady_clock::time_point g_lastAttempt{};
    bool g_haveCachedResult = false;
    std::set<DWORD> g_cachedProcessSet;

    std::wstring LowerCopy(std::wstring value)
    {
        std::transform(value.begin(), value.end(), value.begin(), [](wchar_t ch) {
            return static_cast<wchar_t>(std::towlower(ch));
        });
        return value;
    }

    std::wstring WindowText(HWND window)
    {
        const int length = GetWindowTextLengthW(window);
        if (length <= 0)
            return L"";
        std::vector<wchar_t> buffer(static_cast<std::size_t>(length) + 1u);
        GetWindowTextW(window, buffer.data(), static_cast<int>(buffer.size()));
        return buffer.data();
    }

    bool IsMultiChartsExecutable(const std::wstring& executable)
    {
        const std::wstring lower = LowerCopy(executable);
        return lower == L"multicharts64.exe" || lower == L"multicharts.exe";
    }

    std::set<DWORD> CollectMultiChartsProcessIds()
    {
        std::set<DWORD> processIds;

        // Process identity is deliberately based on the executable name, not a
        // window-title substring. The Watchdog research window itself contains
        // the word "MultiCharts" and must never be counted as an MC instance.
        // Process enumeration also retains minimized or temporarily hidden MC
        // instances whose main-window title is unavailable.
        const DWORD currentProcessId = GetCurrentProcessId();
        HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snapshot != INVALID_HANDLE_VALUE)
        {
            PROCESSENTRY32W entry{};
            entry.dwSize = sizeof(entry);
            if (Process32FirstW(snapshot, &entry))
            {
                do
                {
                    if (entry.th32ProcessID != currentProcessId &&
                        IsMultiChartsExecutable(entry.szExeFile))
                    {
                        processIds.insert(entry.th32ProcessID);
                    }
                } while (Process32NextW(snapshot, &entry));
            }
            CloseHandle(snapshot);
        }

        return processIds;
    }

    std::vector<ModuleRange> EnumerateModules(DWORD processId)
    {
        std::vector<ModuleRange> modules;
        HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, processId);
        if (snapshot == INVALID_HANDLE_VALUE)
            return modules;

        MODULEENTRY32W moduleEntry{};
        moduleEntry.dwSize = sizeof(moduleEntry);
        if (Module32FirstW(snapshot, &moduleEntry))
        {
            do
            {
                ModuleRange module;
                module.name = moduleEntry.szModule;
                module.base = reinterpret_cast<ULONG_PTR>(moduleEntry.modBaseAddr);
                module.size = moduleEntry.modBaseSize;
                module.path = moduleEntry.szExePath;
                modules.push_back(std::move(module));
            } while (Module32NextW(snapshot, &moduleEntry));
        }
        CloseHandle(snapshot);
        return modules;
    }

    native_discovery::ChartLayout AutomaticChartLayout(const ModuleRange& charting,DWORD timestamp)
    {
        static std::mutex guard;
        static std::map<std::tuple<std::wstring,DWORD,SIZE_T>,native_discovery::ChartLayout> cache;
        const auto key=std::make_tuple(charting.path,timestamp,charting.size);
        std::lock_guard<std::mutex> hold(guard);
        auto it=cache.find(key);if(it!=cache.end())return it->second;
        native_discovery::ChartLayout candidate;
        native_discovery::PeImage image;
        if(!charting.path.empty()&&image.Load(std::filesystem::path(charting.path))&&
            image.timestamp==timestamp&&image.imageSize==charting.size)
            candidate=native_discovery::DiscoverChart(image);
        if(cache.size()>=16)cache.clear();
        cache.emplace(key,candidate);return candidate;
    }
    bool AutomaticChartLiveWitness(HANDLE process,const ModuleRange& charting,const native_discovery::ChartLayout& l)
    {
        if(!l.found||!l.setter.rva||l.setter.code.empty()||l.setter.rva>=charting.size||
           l.setter.code.size()>charting.size-l.setter.rva)return false;
        std::uintptr_t address=0;SIZE_T read=0;
        for(const auto* aliases:{&l.aliases,&l.baseAliases}){
            const auto table=std::find_if(aliases->begin(),aliases->end(),[&](const auto& a){return a.offset==l.subobject;});
            if(table==aliases->end())return false;
            const auto offset=std::size_t(table->rva)+l.setter.slot*sizeof(std::uintptr_t);
            if(offset>charting.size||sizeof(address)>charting.size-offset||
               !ReadProcessMemory(process,reinterpret_cast<LPCVOID>(charting.base+offset),&address,sizeof(address),&read)||read!=sizeof(address)||
               address!=charting.base+l.setter.rva)return false;
        }
        native_discovery::Bytes actual(l.setter.code.size());
        return ReadProcessMemory(process,reinterpret_cast<LPCVOID>(address),actual.data(),actual.size(),&read)&&read==actual.size()&&actual==l.setter.code;
    }

    bool ReadRemotePeTimestamp(HANDLE process, ULONG_PTR moduleBase, DWORD& timestamp)
    {
        IMAGE_DOS_HEADER dosHeader{};
        SIZE_T bytesRead = 0;
        if (!ReadProcessMemory(process, reinterpret_cast<LPCVOID>(moduleBase),
            &dosHeader, sizeof(dosHeader), &bytesRead) || bytesRead != sizeof(dosHeader) ||
            dosHeader.e_magic != IMAGE_DOS_SIGNATURE)
        {
            return false;
        }

        DWORD peSignature = 0;
        if (!ReadProcessMemory(process,
            reinterpret_cast<LPCVOID>(moduleBase + static_cast<ULONG_PTR>(dosHeader.e_lfanew)),
            &peSignature, sizeof(peSignature), &bytesRead) ||
            bytesRead != sizeof(peSignature) || peSignature != IMAGE_NT_SIGNATURE)
        {
            return false;
        }

        IMAGE_FILE_HEADER fileHeader{};
        const ULONG_PTR fileHeaderAddress = moduleBase + static_cast<ULONG_PTR>(dosHeader.e_lfanew) + sizeof(DWORD);
        if (!ReadProcessMemory(process, reinterpret_cast<LPCVOID>(fileHeaderAddress),
            &fileHeader, sizeof(fileHeader), &bytesRead) || bytesRead != sizeof(fileHeader))
        {
            return false;
        }

        timestamp = fileHeader.TimeDateStamp;
        return true;
    }

    bool IsReadableProtection(DWORD protection)
    {
        if ((protection & PAGE_GUARD) != 0)
            return false;
        const DWORD base = protection & 0xFFu;
        return base == PAGE_READONLY || base == PAGE_READWRITE || base == PAGE_WRITECOPY ||
               base == PAGE_EXECUTE_READ || base == PAGE_EXECUTE_READWRITE ||
               base == PAGE_EXECUTE_WRITECOPY;
    }

    StrategyObjectCount CountVerifiedMappedStrategies(HANDLE process,const ModuleRange& charting,DWORD processId,DWORD timestamp);

    StrategyObjectCount CountStrategyObjects(DWORD processId)
    {
        StrategyObjectCount result;
        constexpr SIZE_T kReadChunk = 1024u * 1024u;

        const auto modules = EnumerateModules(processId);
        const ModuleRange* charting = nullptr;
        for (const auto& module : modules)
        {
            if (LowerCopy(module.name) == L"charting.dll")
            {
                charting = &module;
                break;
            }
        }
        if (charting == nullptr)
            return result;

        result.chartingFound = true;
        HANDLE process = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, processId);
        if (process == nullptr)
        {
            ++result.readFailures;
            return result;
        }

        DWORD peTimestamp = 0;
        if (!ReadRemotePeTimestamp(process, charting->base, peTimestamp))
        {
            ++result.readFailures;
            result.compatibilityDiagnostic = L"Charting.dll PE timestamp could not be read.";
            CloseHandle(process);
            return result;
        }

        // Exact experimentally verified current layout. The external INI
        // remains unable to bypass this dedicated checked path.
        if(peTimestamp==0x6B2D686D&&charting->size==19120128){
            result=CountVerifiedMappedStrategies(process,*charting,processId,peTimestamp);
            CloseHandle(process);return result;
        }
        const bool dual = peTimestamp == 0x6B033872 && charting->size == 19095552;
        CompatibilityProfile profile;
        if (dual)
        {
            profile.matched = true;
            profile.name = L"MC17 dual validation";
            profile.source = L"Research 0.581 / exact DLL fingerprint";
            profile.strategyVtableRva = 0xAD2200;
            profile.autoTradingOffset = 0x13A;
        }
        else
            profile = ResolveCompatibilityProfile(peTimestamp, static_cast<unsigned long long>(charting->size));
        result.dual = dual;
        int objectsB = 0, activeB = 0, failuresB = 0;
        bool scanIncomplete = false;
        result.profileMatched = profile.matched;
        result.autoAdapted = profile.autoAdapted;
        result.compatibilityProfile = profile.name;
        result.compatibilitySource = profile.source;
        result.compatibilityDiagnostic = profile.diagnostic;
        if (!profile.matched)
        {
            std::wostringstream evidence;
            evidence << L"; Charting PE timestamp=0x" << std::hex << std::uppercase << peTimestamp
                << L"; SizeOfImage=" << std::dec << charting->size;
            if (peTimestamp == 0x6B2D686D && charting->size == 19120128)
                evidence << L"; MC 17.0.30625.400 supplied image fingerprint recognized, not authorized";
            const auto candidate=AutomaticChartLayout(*charting,peTimestamp);
            evidence << L"; " << native_discovery::Describe(candidate)
                << (AutomaticChartLiveWitness(process,*charting,candidate)?L"; loaded-code witness exact":L"; loaded-code witness missing or mismatched");
            evidence << L"; use Learn updated MultiCharts for controlled AutoTrading field validation.";
            result.compatibilityDiagnostic += evidence.str();
            CloseHandle(process);
            return result;
        }

        const ULONG_PTR wantedVtable = charting->base + profile.strategyVtableRva;
        SYSTEM_INFO systemInfo{};
        GetSystemInfo(&systemInfo);
        ULONG_PTR address = reinterpret_cast<ULONG_PTR>(systemInfo.lpMinimumApplicationAddress);
        const ULONG_PTR maximum = reinterpret_cast<ULONG_PTR>(systemInfo.lpMaximumApplicationAddress);
        std::vector<unsigned char> bytes;

        while (address < maximum)
        {
            MEMORY_BASIC_INFORMATION memory{};
            if (VirtualQueryEx(process, reinterpret_cast<LPCVOID>(address), &memory, sizeof(memory)) == 0)
            { scanIncomplete = GetLastError() != ERROR_INVALID_PARAMETER; break; }

            const ULONG_PTR base = reinterpret_cast<ULONG_PTR>(memory.BaseAddress);
            const SIZE_T regionSize = memory.RegionSize;
            const bool candidate = memory.State == MEM_COMMIT &&
                IsReadableProtection(memory.Protect) &&
                (memory.Type == MEM_PRIVATE || memory.Type == MEM_MAPPED);

            if (candidate)
            {
                for (SIZE_T offset = 0; offset < regionSize; offset += kReadChunk)
                {
                    const SIZE_T requested = (std::min)(kReadChunk, regionSize - offset);
                    bytes.resize(requested);
                    SIZE_T received = 0;
                    if (!ReadProcessMemory(process, reinterpret_cast<LPCVOID>(base + offset), bytes.data(), requested, &received) ||
                        received != requested)
                    {
                        scanIncomplete = true;
                        continue;
                    }

                    for (SIZE_T index = 0; index + sizeof(ULONG_PTR) <= received; index += sizeof(ULONG_PTR))
                    {
                        ULONG_PTR value = 0;
                        std::memcpy(&value, bytes.data() + index, sizeof(value));
                        const bool methodB = dual && value == charting->base + 0xBE01B8;
                        if (value != wantedVtable && !methodB)
                            continue;

                        const ULONG_PTR objectBase = base + offset + index;
                        unsigned char state = 0xFF;
                        SIZE_T stateBytes = 0;
                        if (ReadProcessMemory(process,
                            reinterpret_cast<LPCVOID>(objectBase + (methodB ? 0x18 : profile.autoTradingOffset)),
                            &state, sizeof(state), &stateBytes) &&
                            stateBytes == sizeof(state) && state <= 1)
                        {
                            if (methodB) { ++objectsB; if (state == 1) ++activeB; }
                            else { ++result.objects; if (state == 1) ++result.active; }
                        }
                        else
                        {
                            if (methodB) ++failuresB; else ++result.readFailures;
                        }
                    }
                }
            }

            const ULONG_PTR next = base + regionSize;
            if (next <= address)
            {
                scanIncomplete = true;
                break;
            }
            address = next;
        }

        CloseHandle(process);
        result.scanComplete = !scanIncomplete;
        if (scanIncomplete && !dual)
            result.compatibilityDiagnostic = L"Incomplete process memory scan; AutoTrading UNKNOWN.";
        if (dual)
        {
            result.dualFailed = scanIncomplete || result.readFailures != 0 || failuresB != 0 ||
                result.objects != objectsB || result.active != activeB;
            std::wostringstream detail;
            detail << L"PID " << processId << L" A=" << result.active << L"/" << result.objects
                   << L" B=" << activeB << L"/" << objectsB
                   << L" errors=" << result.readFailures << L"/" << failuresB;
            if (scanIncomplete) detail << L" incomplete scan";
            if (result.dualFailed) detail << L" MISMATCH/UNKNOWN";
            result.compatibilityDiagnostic = detail.str();
            result.readFailures += failuresB;
            if (result.dualFailed) { result.objects = 0; result.active = 0; }
        }
        if (profile.autoAdapted && !scanIncomplete)
        {
            if (!mcst::IsAutomaticAutoTradingProfileStructurallyValid(
                    result.objects, result.active, result.readFailures))
            {
                result.profileMatched = false;
                result.objects = 0;
                result.active = 0;
                result.compatibilityDiagnostic =
                    L"Automatic compatibility candidate failed structural validation; update required.";
            }
            else
            {
                result.compatibilityDiagnostic =
                    L"Previously approved exact-build profile passed live structural checks.";
            }
        }
        return result;
    }

    AutoTradingReadResult ReadNow()
    {
        AutoTradingReadResult result;
        result.lastAttempt = std::chrono::system_clock::now();
        const auto processIds = CollectMultiChartsProcessIds();
        result.processesScanned = static_cast<int>(processIds.size());

        bool chartingFound = false;
        bool anyProfileMatched = false;
        bool dualSeen = false;
        bool unmatchedCharting = false;
        bool allVerifiedMapped=true;
        int completeProcesses = 0;
        std::wstring dualDetails;
        std::wstring compatibilityFailure;
        for (DWORD processId : processIds)
        {
            const StrategyObjectCount count = CountStrategyObjects(processId);
            allVerifiedMapped=allVerifiedMapped&&count.verifiedMappedPopulation;
            chartingFound = chartingFound || count.chartingFound;
            dualSeen = dualSeen || count.dual;
            unmatchedCharting = unmatchedCharting || (count.chartingFound && !count.profileMatched);
            const bool complete = count.chartingFound && count.profileMatched &&
                count.scanComplete && !count.dualFailed && count.readFailures == 0;
            if (complete) ++completeProcesses;
            if (count.dual||count.verifiedMappedPopulation) dualDetails += L"; " + count.compatibilityDiagnostic;
            if (!complete && !count.dual)
            {
                dualDetails += L"; PID " + std::to_wstring(processId) + L" UNKNOWN: " +
                    (count.compatibilityDiagnostic.empty() ? L"Charting unavailable or read failed" : count.compatibilityDiagnostic);
            }
            anyProfileMatched = anyProfileMatched || count.profileMatched;
            result.autoAdapted = result.autoAdapted || (count.profileMatched && count.autoAdapted);
            result.strategyObjectsFound += count.objects;
            result.activeStrategies += count.active;
            result.readFailures += count.readFailures;
            if (count.profileMatched && result.compatibilityProfile.empty())
            {
                result.compatibilityProfile = count.compatibilityProfile;
                result.compatibilitySource = count.compatibilitySource;
            }
            if (!count.compatibilityDiagnostic.empty() && !count.profileMatched)
                compatibilityFailure = count.compatibilityDiagnostic;
        }

        const bool stableProcessSet = CollectMultiChartsProcessIds() == processIds;
        result.succeeded = stableProcessSet && mcst::IsAutoTradingAggregateReadValid(result.processesScanned,
            completeProcesses, result.strategyObjectsFound, result.activeStrategies, result.readFailures,allVerifiedMapped);
        if (!result.succeeded) { result.activeStrategies = 0; result.strategyObjectsFound = 0; }
        if (unmatchedCharting) { result.compatibilityProfile.clear(); result.compatibilitySource.clear(); }
        result.dualValidation = dualSeen;
        if (result.succeeded)
            result.lastSuccessfulRead = result.lastAttempt;
        std::wostringstream diagnostic;
        diagnostic << L"Processes " << result.processesScanned
                   << L", complete " << completeProcesses
                   << L", charts " << (result.succeeded ? std::to_wstring(result.strategyObjectsFound) : L"UNKNOWN")
                   << L", active " << (result.succeeded ? std::to_wstring(result.activeStrategies) : L"UNKNOWN")
                   << L", read failures " << result.readFailures;
        if (!stableProcessSet) diagnostic << L". Process set changed during scan; retry required.";
        if (processIds.empty())
            diagnostic << L". No MultiCharts main windows were found.";
        else if (!chartingFound)
            diagnostic << L". Charting.dll was not found in the detected processes.";
        else if (!anyProfileMatched)
            diagnostic << L". " << compatibilityFailure;
        else if (completeProcesses != result.processesScanned || result.readFailures != 0)
            diagnostic << L". Incomplete or unapproved process evidence; AutoTrading UNKNOWN.";
        else if (result.strategyObjectsFound == 0)
            diagnostic << L". The selected compatibility profile found no charts.";
        if (!result.compatibilityProfile.empty())
            diagnostic << L". Profile: " << result.compatibilityProfile;
        result.diagnostic = diagnostic.str() + dualDetails;
        return result;
    }
}

AutoTradingReadResult ReadAutoTradingStatus(int cacheMinutes, bool forceRefresh)
{
    const auto now = std::chrono::steady_clock::now();
    const auto processSet=CollectMultiChartsProcessIds();
    const auto successCache = std::chrono::minutes((std::max)(1, cacheMinutes));
    const auto failureCache = std::chrono::minutes(1);

    {
        std::lock_guard<std::mutex> lock(g_cacheMutex);
        if (!forceRefresh && g_haveCachedResult && processSet==g_cachedProcessSet)
        {
            const auto cacheDuration = g_cachedResult.succeeded ? successCache : failureCache;
            if (now - g_lastAttempt < cacheDuration)
            {
                AutoTradingReadResult cached = g_cachedResult;
                cached.fromCache = true;
                return cached;
            }
        }
    }

    AutoTradingReadResult current = ReadNow();
    const auto finalSet=CollectMultiChartsProcessIds();
    if(finalSet!=processSet){current.succeeded=false;current.activeStrategies=0;current.strategyObjectsFound=0;current.lastSuccessfulRead={};current.diagnostic=L"Process scope changed around AutoTrading refresh; UNKNOWN."; }
    {
        std::lock_guard<std::mutex> lock(g_cacheMutex);
        current.changed = !g_haveCachedResult || current.succeeded != g_cachedResult.succeeded ||
            current.activeStrategies != g_cachedResult.activeStrategies ||
            current.strategyObjectsFound != g_cachedResult.strategyObjectsFound ||
            current.diagnostic != g_cachedResult.diagnostic;
        if (!current.succeeded && g_haveCachedResult)
            current.lastSuccessfulRead = g_cachedResult.lastSuccessfulRead;
        g_cachedResult = current;
        g_lastAttempt = now;
        g_cachedProcessSet=finalSet;
        g_haveCachedResult = true;
    }
    return current;
}


namespace
{
    struct CandidateVtable
    {
        ULONG_PTR address = 0;
        SIZE_T totalHits = 0;
        std::vector<ULONG_PTR> objects;
    };

    std::wstring HexValue(ULONG_PTR value)
    {
        std::wostringstream out;
        out << L"0x" << std::hex << std::uppercase << value;
        return out.str();
    }

    std::vector<std::wstring> WindowTitlesForProcess(DWORD processId)
    {
        struct Context { DWORD pid; std::vector<std::wstring>* titles; } context{ processId, nullptr };
        std::vector<std::wstring> titles;
        context.titles = &titles;
        EnumWindows([](HWND window, LPARAM parameter) -> BOOL {
            auto* ctx = reinterpret_cast<Context*>(parameter);
            DWORD pid = 0;
            GetWindowThreadProcessId(window, &pid);
            if (pid == ctx->pid && IsWindowVisible(window))
            {
                const std::wstring title = WindowText(window);
                if (!title.empty())
                    ctx->titles->push_back(title);
            }
            return TRUE;
        }, reinterpret_cast<LPARAM>(&context));
        return titles;
    }

    std::vector<DWORD> FindAsciiOccurrences(HANDLE process, const ModuleRange& module, const std::string& needle)
    {
        std::vector<DWORD> result;
        if (module.size == 0 || needle.empty())
            return result;
        std::vector<unsigned char> image(module.size);
        SIZE_T got = 0;
        if (!ReadProcessMemory(process, reinterpret_cast<LPCVOID>(module.base), image.data(), image.size(), &got) || got < needle.size())
            return result;
        image.resize(got);
        for (SIZE_T i = 0; i + needle.size() <= image.size(); ++i)
        {
            if (std::memcmp(image.data() + i, needle.data(), needle.size()) == 0)
                result.push_back(static_cast<DWORD>(i));
        }
        return result;
    }

    std::vector<CandidateVtable> CollectChartingPointerCandidates(HANDLE process, const ModuleRange& charting, int& regionsRead, int& readFailures, SIZE_T maxObjectsPerCandidate = 64)
    {
        constexpr SIZE_T kChunk = 1024u * 1024u;
        struct CandidateAccumulator { SIZE_T totalHits = 0; std::vector<ULONG_PTR> objects; };
        std::unordered_map<ULONG_PTR, CandidateAccumulator> candidates;
        SYSTEM_INFO info{};
        GetSystemInfo(&info);
        ULONG_PTR address = reinterpret_cast<ULONG_PTR>(info.lpMinimumApplicationAddress);
        const ULONG_PTR maximum = reinterpret_cast<ULONG_PTR>(info.lpMaximumApplicationAddress);
        std::vector<unsigned char> buffer;
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(8);
        SIZE_T bytesScanned = 0;
        SIZE_T storedPointers = 0;
        constexpr SIZE_T kMaximumStoredPointers = 1024 * 1024;
        constexpr SIZE_T kMaximumScanBytes = 2ull * 1024 * 1024 * 1024;

        while (address < maximum)
        {
            MEMORY_BASIC_INFORMATION memory{};
            if (VirtualQueryEx(process, reinterpret_cast<LPCVOID>(address), &memory, sizeof(memory)) == 0)
                break;
            const ULONG_PTR base = reinterpret_cast<ULONG_PTR>(memory.BaseAddress);
            const SIZE_T regionSize = memory.RegionSize;
            const bool candidateRegion = memory.State == MEM_COMMIT && IsReadableProtection(memory.Protect) &&
                (memory.Type == MEM_PRIVATE || memory.Type == MEM_MAPPED);
            if (candidateRegion)
            {
                ++regionsRead;
                for (SIZE_T regionOffset = 0; regionOffset < regionSize; regionOffset += kChunk)
                {
                    const SIZE_T requested = (std::min)(kChunk, regionSize - regionOffset);
                    if (std::chrono::steady_clock::now() >= deadline ||
                        bytesScanned + requested > kMaximumScanBytes || candidates.size() > 65536)
                    {
                        ++readFailures;
                        return {}; // An incomplete scan must never train a profile.
                    }
                    bytesScanned += requested;
                    buffer.resize(requested);
                    SIZE_T got = 0;
                    if (!ReadProcessMemory(process, reinterpret_cast<LPCVOID>(base + regionOffset), buffer.data(), requested, &got) || got < sizeof(ULONG_PTR))
                    {
                        ++readFailures;
                        continue;
                    }
                    for (SIZE_T i = 0; i + sizeof(ULONG_PTR) <= got; i += sizeof(ULONG_PTR))
                    {
                        ULONG_PTR value = 0;
                        std::memcpy(&value, buffer.data() + i, sizeof(value));
                        if (value < charting.base || value >= charting.base + charting.size)
                            continue;
                        auto& accumulator = candidates[value];
                        ++accumulator.totalHits;
                        if (accumulator.objects.size() < maxObjectsPerCandidate)
                        {
                            if (++storedPointers > kMaximumStoredPointers)
                            {
                                ++readFailures;
                                return {};
                            }
                            accumulator.objects.push_back(base + regionOffset + i);
                        }
                    }
                }
            }
            const ULONG_PTR next = base + regionSize;
            if (next <= address)
                break;
            address = next;
        }

        std::vector<CandidateVtable> result;
        result.reserve(candidates.size());
        for (auto& pair : candidates)
        {
            if (pair.second.totalHits < 2)
                continue;
            CandidateVtable item;
            item.address = pair.first;
            item.totalHits = pair.second.totalHits;
            item.objects = std::move(pair.second.objects);
            result.push_back(std::move(item));
        }
        std::sort(result.begin(), result.end(), [](const CandidateVtable& a, const CandidateVtable& b) {
            if (a.totalHits != b.totalHits) return a.totalHits > b.totalHits;
            return a.address < b.address;
        });
        return result;
    }

    std::vector<SIZE_T> FindMixedBooleanOffsets(HANDLE process, const std::vector<ULONG_PTR>& objects)
    {
        std::vector<SIZE_T> offsets;
        if (objects.size() < 2)
            return offsets;
        constexpr SIZE_T kLimit = 0x300;
        for (SIZE_T offset = 0; offset < kLimit; ++offset)
        {
            bool sawZero = false;
            bool sawOne = false;
            bool valid = true;
            for (ULONG_PTR object : objects)
            {
                unsigned char value = 0xFF;
                SIZE_T got = 0;
                if (!ReadProcessMemory(process, reinterpret_cast<LPCVOID>(object + offset), &value, sizeof(value), &got) || got != sizeof(value) || value > 1)
                {
                    valid = false;
                    break;
                }
                sawZero = sawZero || value == 0;
                sawOne = sawOne || value == 1;
            }
            if (valid && sawZero && sawOne)
                offsets.push_back(offset);
        }
        return offsets;
    }
}

bool WriteAutoTradingCompatibilityDiagnostics(const std::wstring& path, std::wstring& diagnostic)
{
    std::wofstream out(path, std::ios::out | std::ios::trunc);
    if (!out.is_open())
    {
        diagnostic = L"Could not create AutoTrading compatibility diagnostics: " + path;
        return false;
    }

    out << L"MCST-Watchdog AutoTrading Compatibility Diagnostics 0.571\n"
        << L"==========================================================\n\n"
        << L"Passive diagnostics only: no clicks, no input and no writes to MultiCharts memory.\n"
        << L"Purpose: locate candidate Charting.dll vtables and boolean fields after an MC update.\n\n";

    const auto processIds = CollectMultiChartsProcessIds();
    out << L"Detected MultiCharts processes: " << processIds.size() << L"\n\n";
    constexpr ULONG_PTR kOldVtableRva = 0xA42048;
    constexpr SIZE_T kOldAutoTradingOffset = 0x142;

    for (DWORD processId : processIds)
    {
        out << L"------------------------------------------------------------\n";
        out << L"PID: " << processId << L"\n";
        for (const auto& title : WindowTitlesForProcess(processId))
            out << L"Window: " << title << L"\n";

        const auto modules = EnumerateModules(processId);
        const ModuleRange* charting = nullptr;
        for (const auto& module : modules)
        {
            if (LowerCopy(module.name) == L"charting.dll")
            {
                charting = &module;
                break;
            }
        }
        if (charting == nullptr)
        {
            out << L"Charting.dll: NOT FOUND\n\n";
            continue;
        }

        out << L"Charting.dll base: " << HexValue(charting->base) << L"\n";
        out << L"Charting.dll size: " << charting->size << L" bytes\n";
        out << L"Old expected vtable: " << HexValue(charting->base + kOldVtableRva)
            << L" (RVA " << HexValue(kOldVtableRva) << L")\n";
        out << L"Old expected AutoTrading offset: " << HexValue(kOldAutoTradingOffset) << L"\n";

        HANDLE process = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, processId);
        if (process == nullptr)
        {
            out << L"OpenProcess failed, error=" << GetLastError() << L"\n\n";
            continue;
        }

        DWORD peTimestamp = 0;
        if (ReadRemotePeTimestamp(process, charting->base, peTimestamp))
            out << L"Charting.dll PE timestamp: " << HexValue(peTimestamp) << L"\n";

        const auto strings = FindAsciiOccurrences(process, *charting, "CStrategyObject");
        out << L"ASCII CStrategyObject occurrences in Charting.dll: " << strings.size() << L"\n";
        for (SIZE_T i = 0; i < (std::min)(strings.size(), static_cast<SIZE_T>(20)); ++i)
            out << L"  string RVA " << HexValue(strings[i]) << L"\n";

        int regionsRead = 0;
        int scanReadFailures = 0;
        auto candidates = CollectChartingPointerCandidates(process, *charting, regionsRead, scanReadFailures);
        out << L"Readable private/mapped regions scanned: " << regionsRead << L"\n";
        out << L"Chunk read failures: " << scanReadFailures << L"\n";
        out << L"Repeated Charting.dll pointer candidates: " << candidates.size() << L"\n\n";

        const SIZE_T candidateLimit = (std::min)(candidates.size(), static_cast<SIZE_T>(80));
        for (SIZE_T i = 0; i < candidateLimit; ++i)
        {
            const auto& candidate = candidates[i];
            const ULONG_PTR rva = candidate.address - charting->base;
            const auto booleanOffsets = FindMixedBooleanOffsets(process, candidate.objects);
            out << L"Candidate #" << (i + 1)
                << L" vtable=" << HexValue(candidate.address)
                << L" rva=" << HexValue(rva)
                << L" object_hits=" << candidate.totalHits
                << L" sampled_objects=" << candidate.objects.size();
            if (rva == kOldVtableRva)
                out << L" [OLD EXPECTED VTABLE]";
            out << L"\n";
            out << L"  first object addresses:";
            for (SIZE_T j = 0; j < (std::min)(candidate.objects.size(), static_cast<SIZE_T>(8)); ++j)
                out << L" " << HexValue(candidate.objects[j]);
            out << L"\n";
            out << L"  mixed 0/1 offsets (0x000-0x2FF):";
            if (booleanOffsets.empty())
                out << L" none";
            else
            {
                for (SIZE_T j = 0; j < (std::min)(booleanOffsets.size(), static_cast<SIZE_T>(60)); ++j)
                    out << L" " << HexValue(booleanOffsets[j]);
                if (booleanOffsets.size() > 60)
                    out << L" ... (" << booleanOffsets.size() << L" total)";
            }
            out << L"\n\n";
        }

        CloseHandle(process);
    }

    out << L"Interpretation notes\n"
        << L"--------------------\n"
        << L"1. A candidate whose object_hits approximately matches the chart/strategy count is important.\n"
        << L"2. A mixed 0/1 offset shared by those objects may be an AutoTrading-related field.\n"
        << L"3. The report alone does not authorize a production offset; findings must be verified by toggling known charts.\n";
    out.close();
    diagnostic = L"AutoTrading compatibility diagnostics written to:\n" + path;
    return true;
}

namespace
{
    struct VerificationCandidate
    {
        ULONG_PTR rva = 0;
        int processesPresent = 0;
        SIZE_T objectCount = 0;
        std::vector<SIZE_T> zeroCounts;
        std::vector<SIZE_T> oneCounts;
        std::vector<SIZE_T> invalidCounts;
    };

    struct VerificationMatch
    {
        ULONG_PTR rva = 0;
        SIZE_T offset = 0;
        SIZE_T zeros = 0;
        SIZE_T ones = 0;
        SIZE_T invalid = 0;
        SIZE_T objects = 0;
        int processesPresent = 0;
        int distance = 0;
    };

    bool ReadObjectPrefix(HANDLE process, ULONG_PTR object, std::vector<unsigned char>& bytes)
    {
        constexpr SIZE_T kPrefixSize = 0x300;
        bytes.resize(kPrefixSize);
        SIZE_T got = 0;
        return ReadProcessMemory(process, reinterpret_cast<LPCVOID>(object), bytes.data(), bytes.size(), &got) && got == bytes.size();
    }
}

bool WriteAutoTradingCandidateVerification(const std::wstring& path, int expectedActiveStrategies, std::wstring& diagnostic)
{
    std::wofstream out(path, std::ios::out | std::ios::trunc);
    if (!out.is_open())
    {
        diagnostic = L"Could not create AutoTrading candidate verification report: " + path;
        return false;
    }

    out << L"MCST-Watchdog AutoTrading Candidate Verification 0.572\n"
        << L"========================================================\n\n"
        << L"Passive verification only: no clicks, no input and no writes to MultiCharts memory.\n"
        << L"Known current AutoTrading ON count: " << expectedActiveStrategies << L"\n"
        << L"Purpose: rank Charting.dll vtable RVA + boolean offset combinations against that known count.\n\n";

    const auto processIds = CollectMultiChartsProcessIds();
    out << L"Detected MultiCharts processes: " << processIds.size() << L"\n\n";
    if (processIds.empty())
    {
        diagnostic = L"No MultiCharts main windows were found.";
        return false;
    }

    constexpr SIZE_T kFieldLimit = 0x300;
    constexpr SIZE_T kMaxObjectsPerCandidate = 10000;
    std::map<ULONG_PTR, VerificationCandidate> aggregate;
    DWORD commonTimestamp = 0;
    SIZE_T compatibleProcesses = 0;

    for (DWORD processId : processIds)
    {
        out << L"------------------------------------------------------------\n";
        out << L"PID: " << processId << L"\n";
        for (const auto& title : WindowTitlesForProcess(processId))
            out << L"Window: " << title << L"\n";

        const auto modules = EnumerateModules(processId);
        const ModuleRange* charting = nullptr;
        for (const auto& module : modules)
        {
            if (LowerCopy(module.name) == L"charting.dll")
            {
                charting = &module;
                break;
            }
        }
        if (charting == nullptr)
        {
            out << L"Charting.dll: NOT FOUND\n\n";
            continue;
        }

        HANDLE process = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, processId);
        if (process == nullptr)
        {
            out << L"OpenProcess failed, error=" << GetLastError() << L"\n\n";
            continue;
        }

        DWORD timestamp = 0;
        ReadRemotePeTimestamp(process, charting->base, timestamp);
        if (commonTimestamp == 0)
            commonTimestamp = timestamp;
        out << L"Charting.dll base: " << HexValue(charting->base) << L"\n";
        out << L"Charting.dll size: " << charting->size << L" bytes\n";
        out << L"Charting.dll PE timestamp: " << HexValue(timestamp) << L"\n";

        int regionsRead = 0;
        int readFailures = 0;
        auto candidates = CollectChartingPointerCandidates(process, *charting, regionsRead, readFailures, kMaxObjectsPerCandidate);
        out << L"Readable private/mapped regions scanned: " << regionsRead << L"\n";
        out << L"Chunk read failures: " << readFailures << L"\n";
        out << L"Repeated Charting.dll pointer candidates: " << candidates.size() << L"\n";

        std::set<ULONG_PTR> seenRvasThisProcess;
        SIZE_T candidatesAnalyzed = 0;
        SIZE_T objectsRead = 0;
        SIZE_T objectReadFailures = 0;
        std::vector<unsigned char> objectBytes;

        for (const auto& candidate : candidates)
        {
            if (candidate.totalHits < 2 || candidate.objects.size() < 2)
                continue;
            const ULONG_PTR rva = candidate.address - charting->base;
            auto& item = aggregate[rva];
            item.rva = rva;
            if (item.zeroCounts.empty())
            {
                item.zeroCounts.assign(kFieldLimit, 0);
                item.oneCounts.assign(kFieldLimit, 0);
                item.invalidCounts.assign(kFieldLimit, 0);
            }
            if (seenRvasThisProcess.insert(rva).second)
                ++item.processesPresent;

            ++candidatesAnalyzed;
            for (ULONG_PTR object : candidate.objects)
            {
                ++item.objectCount;
                if (!ReadObjectPrefix(process, object, objectBytes))
                {
                    ++objectReadFailures;
                    for (SIZE_T offset = 0; offset < kFieldLimit; ++offset)
                        ++item.invalidCounts[offset];
                    continue;
                }
                ++objectsRead;
                for (SIZE_T offset = 0; offset < kFieldLimit; ++offset)
                {
                    const unsigned char value = objectBytes[offset];
                    if (value == 0)
                        ++item.zeroCounts[offset];
                    else if (value == 1)
                        ++item.oneCounts[offset];
                    else
                        ++item.invalidCounts[offset];
                }
            }
        }

        out << L"Candidates analyzed: " << candidatesAnalyzed << L"\n";
        out << L"Object prefixes read: " << objectsRead << L"\n";
        out << L"Object prefix read failures: " << objectReadFailures << L"\n\n";
        ++compatibleProcesses;
        CloseHandle(process);
    }

    std::vector<VerificationMatch> matches;
    const int requiredProcesses = static_cast<int>(compatibleProcesses);
    for (const auto& pair : aggregate)
    {
        const auto& candidate = pair.second;
        if (candidate.processesPresent != requiredProcesses || candidate.objectCount < 2)
            continue;
        for (SIZE_T offset = 0; offset < kFieldLimit; ++offset)
        {
            const SIZE_T zeros = candidate.zeroCounts[offset];
            const SIZE_T ones = candidate.oneCounts[offset];
            const SIZE_T invalid = candidate.invalidCounts[offset];
            const SIZE_T valid = zeros + ones;
            if (valid < 2 || zeros == 0 || ones == 0)
                continue;
            // Require at least 95% of the sampled objects to contain a real boolean at this offset.
            if (valid * 100 < candidate.objectCount * 95)
                continue;
            VerificationMatch match;
            match.rva = candidate.rva;
            match.offset = offset;
            match.zeros = zeros;
            match.ones = ones;
            match.invalid = invalid;
            match.objects = candidate.objectCount;
            match.processesPresent = candidate.processesPresent;
            match.distance = std::abs(static_cast<int>(ones) - expectedActiveStrategies);
            matches.push_back(match);
        }
    }

    std::sort(matches.begin(), matches.end(), [](const VerificationMatch& a, const VerificationMatch& b) {
        if (a.distance != b.distance) return a.distance < b.distance;
        if (a.invalid != b.invalid) return a.invalid < b.invalid;
        if (a.objects != b.objects) return a.objects < b.objects;
        if (a.rva != b.rva) return a.rva < b.rva;
        return a.offset < b.offset;
    });

    out << L"============================================================\n";
    out << L"RANKED MATCHES SHARED BY ALL DETECTED MC PROCESSES\n";
    out << L"============================================================\n";
    out << L"Expected ON count: " << expectedActiveStrategies << L"\n";
    out << L"Required process coverage: " << requiredProcesses << L"\n";
    out << L"Boolean validity requirement: at least 95%\n\n";

    SIZE_T exactCount = 0;
    for (const auto& match : matches)
        if (match.distance == 0)
            ++exactCount;
    out << L"Exact ON-count matches: " << exactCount << L"\n\n";

    const SIZE_T reportLimit = (std::min)(matches.size(), static_cast<SIZE_T>(150));
    for (SIZE_T index = 0; index < reportLimit; ++index)
    {
        const auto& match = matches[index];
        out << L"Rank #" << (index + 1)
            << L"  RVA=" << HexValue(match.rva)
            << L"  offset=" << HexValue(match.offset)
            << L"  ON=" << match.ones
            << L"  OFF=" << match.zeros
            << L"  invalid=" << match.invalid
            << L"  objects=" << match.objects
            << L"  processes=" << match.processesPresent
            << L"  distance=" << match.distance;
        if (match.distance == 0)
            out << L"  [EXACT ACTIVE COUNT]";
        if (match.offset == 0x142)
            out << L"  [OLD FIELD OFFSET]";
        out << L"\n";
    }

    if (matches.empty())
        out << L"No shared high-validity mixed boolean candidates were found.\n";

    out << L"\nInterpretation\n"
        << L"--------------\n"
        << L"1. Exact count matches are candidates, not automatic proof.\n"
        << L"2. Strong candidates should remain stable across refreshes and react predictably when one known chart is toggled.\n"
        << L"3. The next verification step is a controlled ON/OFF toggle comparison for the best few RVA/offset pairs.\n"
        << L"4. No candidate is activated in the production reader by this diagnostic version.\n";
    out.close();

    std::wostringstream message;
    message << L"AutoTrading candidate verification written to:\n" << path
            << L"\n\nExpected active strategies: " << expectedActiveStrategies
            << L"\nExact candidate matches: " << exactCount;
    diagnostic = message.str();
    return true;
}

namespace
{
    struct ToggleCandidateSpec
    {
        ULONG_PTR rva;
        SIZE_T offset;
    };

    struct ToggleCandidateState
    {
        ULONG_PTR rva = 0;
        SIZE_T offset = 0;
        SIZE_T on = 0;
        SIZE_T off = 0;
        SIZE_T invalid = 0;
        SIZE_T objects = 0;
        int processes = 0;
    };

    constexpr ToggleCandidateSpec kToggleCandidates[] =
    {
        { 0x3CFCF, 0x78 },
        { 0x3CFCF, 0x1A0 },
        { 0x9A2B4, 0x0C },
        { 0x9A2B4, 0x13C },
        { 0x1912D5, 0x38 },
        { 0x1912D5, 0x160 },
        { 0xBA0000, 0x292 },
        { 0xBA0000, 0x2D2 },
    };

    bool CollectToggleStates(std::vector<ToggleCandidateState>& states, std::wstring& diagnostic)
    {
        states.clear();
        for (const auto& spec : kToggleCandidates)
        {
            ToggleCandidateState state;
            state.rva = spec.rva;
            state.offset = spec.offset;
            states.push_back(state);
        }

        const auto processIds = CollectMultiChartsProcessIds();
        if (processIds.empty())
        {
            diagnostic = L"No MultiCharts main windows were found.";
            return false;
        }

        for (DWORD processId : processIds)
        {
            const auto modules = EnumerateModules(processId);
            const ModuleRange* charting = nullptr;
            for (const auto& module : modules)
            {
                if (LowerCopy(module.name) == L"charting.dll")
                {
                    charting = &module;
                    break;
                }
            }
            if (charting == nullptr)
                continue;

            HANDLE process = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, processId);
            if (process == nullptr)
                continue;

            int regionsRead = 0;
            int failures = 0;
            auto candidates = CollectChartingPointerCandidates(process, *charting, regionsRead, failures, 10000);
            std::map<ULONG_PTR, const CandidateVtable*> byRva;
            for (const auto& candidate : candidates)
                byRva[candidate.address - charting->base] = &candidate;

            for (auto& state : states)
            {
                const auto found = byRva.find(state.rva);
                if (found == byRva.end())
                    continue;
                ++state.processes;
                for (ULONG_PTR object : found->second->objects)
                {
                    unsigned char value = 0xFF;
                    SIZE_T got = 0;
                    ++state.objects;
                    if (!ReadProcessMemory(process, reinterpret_cast<LPCVOID>(object + state.offset), &value, 1, &got) || got != 1)
                    {
                        ++state.invalid;
                    }
                    else if (value == 1)
                    {
                        ++state.on;
                    }
                    else if (value == 0)
                    {
                        ++state.off;
                    }
                    else
                    {
                        ++state.invalid;
                    }
                }
            }
            CloseHandle(process);
        }

        diagnostic = L"Toggle candidate states collected.";
        return true;
    }

    bool SaveToggleBaseline(const std::wstring& path, const std::vector<ToggleCandidateState>& states)
    {
        std::wofstream out(path, std::ios::out | std::ios::trunc);
        if (!out.is_open()) return false;
        for (const auto& s : states)
            out << std::hex << s.rva << L' ' << s.offset << std::dec << L' ' << s.on << L' ' << s.off << L' ' << s.invalid << L' ' << s.objects << L' ' << s.processes << L'\n';
        return true;
    }

    bool LoadToggleBaseline(const std::wstring& path, std::vector<ToggleCandidateState>& states)
    {
        std::wifstream in(path);
        if (!in.is_open()) return false;
        states.clear();
        while (in)
        {
            ToggleCandidateState s;
            in >> std::hex >> s.rva >> s.offset >> std::dec >> s.on >> s.off >> s.invalid >> s.objects >> s.processes;
            if (in) states.push_back(s);
        }
        return !states.empty();
    }
}

bool RunAutoTradingToggleVerification(const std::wstring& reportPath, const std::wstring& baselinePath, std::wstring& diagnostic)
{
    std::vector<ToggleCandidateState> current;
    if (!CollectToggleStates(current, diagnostic))
        return false;

    std::vector<ToggleCandidateState> baseline;
    if (!LoadToggleBaseline(baselinePath, baseline))
    {
        if (!SaveToggleBaseline(baselinePath, current))
        {
            diagnostic = L"Could not save toggle verification baseline: " + baselinePath;
            return false;
        }

        std::wofstream out(reportPath, std::ios::out | std::ios::trunc);
        out << L"MCST-Watchdog AutoTrading Toggle Verification 0.573\n"
            << L"=====================================================\n\n"
            << L"BASELINE CAPTURED\n\n"
            << L"Expected current state: 19 charts, 18 ON, 1 OFF.\n"
            << L"Now turn exactly ONE currently active strategy AutoTrading OFF.\n"
            << L"Do not close charts or MultiCharts. Then press 'AT Compare' once.\n\n";
        for (SIZE_T i = 0; i < current.size(); ++i)
        {
            const auto& s = current[i];
            out << L"Candidate #" << (i + 1) << L"  RVA=" << HexValue(s.rva) << L"  offset=" << HexValue(s.offset)
                << L"  objects=" << s.objects << L"  ON=" << s.on << L"  OFF=" << s.off << L"  invalid=" << s.invalid
                << L"  processes=" << s.processes << L"\n";
        }
        diagnostic = L"Baseline captured. Turn exactly one active strategy AutoTrading OFF, then press AT Compare.";
        return true;
    }

    std::wofstream out(reportPath, std::ios::out | std::ios::trunc);
    if (!out.is_open())
    {
        diagnostic = L"Could not create toggle verification report: " + reportPath;
        return false;
    }
    out << L"MCST-Watchdog AutoTrading Toggle Verification 0.573\n"
        << L"=====================================================\n\n"
        << L"CONTROLLED COMPARISON\n"
        << L"Expected change after turning one active strategy OFF:\n"
        << L"  objects unchanged, ON -1, OFF +1, invalid unchanged.\n\n";

    int perfect = 0;
    for (SIZE_T i = 0; i < current.size() && i < baseline.size(); ++i)
    {
        const auto& a = baseline[i];
        const auto& b = current[i];
        const long long dOn = static_cast<long long>(b.on) - static_cast<long long>(a.on);
        const long long dOff = static_cast<long long>(b.off) - static_cast<long long>(a.off);
        const long long dObj = static_cast<long long>(b.objects) - static_cast<long long>(a.objects);
        const long long dInvalid = static_cast<long long>(b.invalid) - static_cast<long long>(a.invalid);
        const bool pass = dOn == -1 && dOff == 1 && dObj == 0 && dInvalid == 0;
        if (pass) ++perfect;
        out << L"Candidate #" << (i + 1) << L"  RVA=" << HexValue(b.rva) << L"  offset=" << HexValue(b.offset) << L"\n"
            << L"  baseline: objects=" << a.objects << L" ON=" << a.on << L" OFF=" << a.off << L" invalid=" << a.invalid << L"\n"
            << L"  current : objects=" << b.objects << L" ON=" << b.on << L" OFF=" << b.off << L" invalid=" << b.invalid << L"\n"
            << L"  delta   : objects=" << dObj << L" ON=" << dOn << L" OFF=" << dOff << L" invalid=" << dInvalid << L"\n"
            << L"  result  : " << (pass ? L"PERFECT MATCH" : L"NO MATCH") << L"\n\n";
    }
    out << L"SUMMARY\n-------\nPerfect matches: " << perfect << L"\n";
    if (perfect == 1)
        out << L"One candidate reacted exactly as expected. This is a strong production-reader candidate.\n";
    else if (perfect == 0)
        out << L"No candidate reacted exactly as expected. Verify that exactly one active strategy was turned OFF.\n";
    else
        out << L"Multiple candidates reacted correctly. A reverse OFF->ON comparison may still be required.\n";

    DeleteFileW(baselinePath.c_str());
    diagnostic = L"Toggle comparison completed. Report written to:\n" + reportPath;
    return true;
}


namespace
{
    constexpr DWORD kDynamicBaselineMagic = 0x4454534D; // "MSTD"
    constexpr DWORD kDynamicBaselineVersion = 2;
    constexpr SIZE_T kDynamicPrefixSize = mcst::kLearningObjectPrefixBytes;
    constexpr SIZE_T kDynamicMaxObjectsPerVtable = 512;
    constexpr SIZE_T kMaximumResearchSnapshots = 9;

#pragma pack(push, 1)
    struct DynamicBaselineHeader
    {
        DWORD magic = kDynamicBaselineMagic;
        DWORD version = kDynamicBaselineVersion;
        DWORD processCount = 0;
        DWORD reserved = 0;
    };

    struct DynamicProcessHeader
    {
        DWORD processId = 0;
        DWORD candidateCount = 0;
        ULONGLONG chartingBase = 0;
        ULONGLONG chartingSize = 0;
        DWORD peTimestamp = 0;
        DWORD reserved = 0;
    };

    struct DynamicCandidateHeader
    {
        ULONGLONG rva = 0;
        DWORD objectCount = 0;
        DWORD prefixSize = static_cast<DWORD>(kDynamicPrefixSize);
    };

    struct DynamicObjectHeader
    {
        ULONGLONG address = 0;
    };
#pragma pack(pop)

    struct DynamicObjectSnapshot
    {
        ULONG_PTR address = 0;
        std::vector<unsigned char> bytes;
        unsigned exactKind=0; // 1 ATL wrapper, 2 exact base, research only
    };

    struct DynamicCandidateSnapshot
    {
        ULONG_PTR rva = 0;
        std::vector<DynamicObjectSnapshot> objects;
        bool targeted=false;
        native_discovery::ChartLayout layout;
    };

    // Current exact image only. Both RTTI table sets have the same proven
    // setter and object offsets. An accepted observation must match one
    // entire table set, never a mixture or a mere Boolean-looking byte.
    struct TargetedScanEvidence {
        SIZE_T wrapperPrimary=0,basePrimary=0,wrapperObjects=0,baseObjects=0;
        SIZE_T aliasHits=0,partial=0,invalid=0,scanned=0;
        unsigned bestAliases=0;
    };

    bool ReadTargetedResearchObject(HANDLE process,const ModuleRange& charting,
        const native_discovery::ChartLayout& l,ULONG_PTR address,DynamicObjectSnapshot& object,bool& readable,
        unsigned* bestAliases=nullptr)
    {
        readable=false;
        if(!l.found||l.aliases.size()!=13||l.baseAliases.size()!=13||!l.basePrimary||
           l.primary==l.basePrimary||l.field>=0x1A8||address>UINTPTR_MAX-0x1A8||l.field>=kDynamicPrefixSize)return false;
        std::array<unsigned char,0x1A8> actual{};SIZE_T got=0;
        if(!ReadProcessMemory(process,reinterpret_cast<LPCVOID>(address),actual.data(),actual.size(),&got)||got!=actual.size())return false;
        readable=true;
        const auto matches=[&](const auto& aliases){
            unsigned count=0;
            for(const auto& v:aliases){
                if(v.offset>actual.size()-sizeof(ULONG_PTR)||v.rva>=charting.size)return 0u;
                ULONG_PTR value=0;std::memcpy(&value,actual.data()+v.offset,sizeof(value));
                if(value==charting.base+v.rva)++count;
            }
            return count;
        };
        const unsigned wrapper=matches(l.aliases),base=matches(l.baseAliases);
        if(bestAliases)*bestAliases=(std::max)(wrapper,base);
        if((wrapper==13)==(base==13))return false;
        object.address=address;object.exactKind=wrapper==13?1u:2u;
        object.bytes.assign(kDynamicPrefixSize,0xff);
        object.bytes[l.field]=actual[l.field];
        return true;
    }

    bool CollectTargetedResearchCandidate(HANDLE process,const ModuleRange& charting,
        const native_discovery::ChartLayout& layout,DynamicCandidateSnapshot& result,std::wstring& diagnostic,bool strictVerifiedPopulation=false)
    {
        result={};result.rva=layout.primary;result.targeted=true;result.layout=layout;
        if(!layout.found||!layout.primary||!layout.basePrimary||layout.primary==layout.basePrimary||
           layout.aliases.size()!=13||layout.baseAliases.size()!=13){
            diagnostic=L"Static wrapper/base layout incomplete; UNKNOWN.";return false;
        }
        constexpr SIZE_T chunk=1024u*1024u,limit=4ull*1024*1024*1024;
        const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(12);
        SYSTEM_INFO info{};GetSystemInfo(&info);
        ULONG_PTR address=reinterpret_cast<ULONG_PTR>(info.lpMinimumApplicationAddress);
        const auto maximum=reinterpret_cast<ULONG_PTR>(info.lpMaximumApplicationAddress);
        bool complete=true;std::set<ULONG_PTR> seen;TargetedScanEvidence ev;
        std::set<ULONG_PTR> aliasValues;
        for(const auto* aliases:{&layout.aliases,&layout.baseAliases})
            for(const auto& v:*aliases)if(v.offset&&v.rva<charting.size)aliasValues.insert(charting.base+v.rva);
        std::vector<unsigned char> bytes;
        while(address<maximum){
            if(std::chrono::steady_clock::now()>=deadline){complete=false;break;}
            MEMORY_BASIC_INFORMATION memory{};
            if(!VirtualQueryEx(process,reinterpret_cast<LPCVOID>(address),&memory,sizeof(memory))){
                complete=GetLastError()==ERROR_INVALID_PARAMETER;break;
            }
            const auto base=reinterpret_cast<ULONG_PTR>(memory.BaseAddress);
            const auto size=memory.RegionSize;
            if(memory.State==MEM_COMMIT&&IsReadableProtection(memory.Protect)&&(memory.Type==MEM_PRIVATE||memory.Type==MEM_MAPPED)){
                for(SIZE_T off=0;off<size;off+=chunk){
                    const auto n=(std::min)(chunk,size-off);
                    if(n>limit-ev.scanned||std::chrono::steady_clock::now()>=deadline){complete=false;break;}
                    ev.scanned+=n;bytes.resize(n);SIZE_T got=0;
                    if(!ReadProcessMemory(process,reinterpret_cast<LPCVOID>(base+off),bytes.data(),n,&got)||got!=n){complete=false;break;}
                    for(SIZE_T i=0;i+sizeof(ULONG_PTR)<=got;i+=sizeof(ULONG_PTR)){
                        ULONG_PTR value=0;std::memcpy(&value,bytes.data()+i,sizeof(value));
                        if(value==charting.base+layout.primary)++ev.wrapperPrimary;
                        else if(value==charting.base+layout.basePrimary)++ev.basePrimary;
                        else {if(value>=charting.base&&value-charting.base<charting.size&&aliasValues.count(value))++ev.aliasHits;continue;}
                        const auto loc=base+off+i;if(seen.count(loc))continue;
                        DynamicObjectSnapshot object;bool readable=false;unsigned aliases=0;
                        if(ReadTargetedResearchObject(process,charting,layout,loc,object,readable,&aliases)){
                            if(result.objects.size()>=kDynamicMaxObjectsPerVtable){complete=false;break;}
                            seen.insert(loc);
                            if(object.exactKind==1)++ev.wrapperObjects;else ++ev.baseObjects;
                            if(object.bytes[layout.field]>1)++ev.invalid;
                            result.objects.push_back(std::move(object));
                        }else if(!readable){complete=false;break;}
                        else {++ev.partial;ev.bestAliases=(std::max)(ev.bestAliases,aliases);}
                    }
                    if(!complete)break;
                }
            }
            if(!complete||size==0||base>UINTPTR_MAX-size||base+size<=address){complete=false;break;}
            address=base+size;
        }
        std::wostringstream detail;
        detail<<L"wrapper primary hits="<<ev.wrapperPrimary<<L", base primary hits="<<ev.basePrimary
              <<L", other alias hits="<<ev.aliasHits<<L", exact wrapper="<<ev.wrapperObjects
              <<L", exact base="<<ev.baseObjects<<L", rejected anchor reads="<<ev.partial
              <<L", best rejected alias count="<<ev.bestAliases<<L"/13, invalid state bytes="<<ev.invalid
              <<L", scanned bytes="<<ev.scanned<<L", complete="<<(complete?1:0)<<L". ";
        if(!complete){diagnostic=detail.str()+L"Scan incomplete; UNKNOWN.";result.objects.clear();return false;}
        // A proven empty exact-image population is not a failed read. A
        // partial alias population is never a zero or an authoritative count.
        if(strictVerifiedPopulation&&(ev.partial||ev.wrapperPrimary!=ev.wrapperObjects||
           ev.basePrimary!=ev.baseObjects||ev.aliasHits!=12*(ev.wrapperObjects+ev.baseObjects))){
            diagnostic=detail.str()+L"Unaccounted strategy anchors; whole population UNKNOWN.";result.objects.clear();return false;
        }
        if(result.objects.empty()&&!strictVerifiedPopulation){diagnostic=detail.str()+L"No complete exact strategy objects; UNKNOWN.";return false;}
        if(ev.invalid){diagnostic=detail.str()+L"Invalid state bytes; UNKNOWN.";result.objects.clear();return false;}
        diagnostic=detail.str()+(strictVerifiedPopulation?L"Complete checked exact-image population.":L"Research candidates only; not approved.");
        return true;
    }

    StrategyObjectCount CountVerifiedMappedStrategies(HANDLE process,const ModuleRange& charting,DWORD processId,DWORD timestamp)
    {
        StrategyObjectCount out;out.chartingFound=true;
        const auto l=AutomaticChartLayout(charting,timestamp);
        if(timestamp!=0x6B2D686D||charting.size!=19120128||!l.found||
           l.primary!=0xAC9020||l.basePrimary!=0xC1D7E0||l.field!=0x18A||
           l.setter.rva!=0x6BE280||l.subobject!=0x30||l.relativeField!=0x15A||
           l.aliases.size()!=13||l.baseAliases.size()!=13||!AutomaticChartLiveWitness(process,charting,l)){
            out.compatibilityDiagnostic=L"Exact current Charting layout/code witness mismatch; UNKNOWN.";
            return out;
        }
        DynamicCandidateSnapshot candidate;std::wstring why;
        out.profileMatched=true;out.compatibilityProfile=L"MC17 30625 exact controlled native";out.compatibilitySource=L"Verified 1.22.88 eight-capture evidence";
        if(!CollectTargetedResearchCandidate(process,charting,l,candidate,why,true)){
            out.compatibilityDiagnostic=L"PID "+std::to_wstring(processId)+L": "+why;
            ++out.readFailures;return out;
        }
        // Validate every exact object again before publishing the count; a
        // toggled, destroyed, relocated or retyped object invalidates the frame.
        for(const auto& observed:candidate.objects){
            DynamicObjectSnapshot current;bool readable=false;
            if(!ReadTargetedResearchObject(process,charting,l,observed.address,current,readable)||
               current.exactKind!=observed.exactKind||current.bytes[l.field]!=observed.bytes[l.field]){
                out.compatibilityDiagnostic=L"PID "+std::to_wstring(processId)+L": strategy population/state changed within scan; UNKNOWN.";
                ++out.readFailures;out.active=0;out.objects=0;return out;
            }
            ++out.objects;if(current.bytes[l.field]==1)++out.active;
        }
        out.scanComplete=true;out.verifiedMappedPopulation=true;
        out.compatibilityDiagnostic=L"PID "+std::to_wstring(processId)+L": "+why;
        return out;
    }

    struct DynamicProcessSnapshot
    {
        DWORD processId = 0;
        ULONG_PTR chartingBase = 0;
        SIZE_T chartingSize = 0;
        DWORD peTimestamp = 0;
        std::vector<DynamicCandidateSnapshot> candidates;
    };

    bool CollectDynamicSnapshots(std::vector<DynamicProcessSnapshot>& snapshots, std::wstring& diagnostic, DWORD selectedPid=0)
    {
        snapshots.clear();
        auto processIds = CollectMultiChartsProcessIds();
        if(selectedPid){if(!processIds.count(selectedPid)){diagnostic=L"Selected test PID is not a detected MultiCharts process.";return false;}processIds={selectedPid};}
        bool allComplete=true;std::wostringstream evidence;
        if (processIds.empty())
        {
            diagnostic = L"No MultiCharts main windows were found.";
            return false;
        }

        SIZE_T totalCandidates = 0;
        SIZE_T totalObjects = 0;
        SIZE_T prefixFailures = 0;

        for (DWORD processId : processIds)
        {
            const auto modules = EnumerateModules(processId);
            const ModuleRange* charting = nullptr;
            for (const auto& module : modules)
            {
                if (LowerCopy(module.name) == L"charting.dll")
                {
                    charting = &module;
                    break;
                }
            }
            if (charting == nullptr){allComplete=false;evidence<<L"PID "<<processId<<L": Charting.dll unavailable.\n";continue;}

            HANDLE process = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, processId);
            if (process == nullptr){allComplete=false;evidence<<L"PID "<<processId<<L": process not readable.\n";continue;}

            DynamicProcessSnapshot processSnapshot;
            processSnapshot.processId = processId;
            processSnapshot.chartingBase = charting->base;
            processSnapshot.chartingSize = charting->size;
            ReadRemotePeTimestamp(process, charting->base, processSnapshot.peTimestamp);
            if(processSnapshot.peTimestamp==0x6B2D686D&&charting->size==19120128){
                const auto l=AutomaticChartLayout(*charting,processSnapshot.peTimestamp);
                DynamicCandidateSnapshot targeted;std::wstring why;
                if(!AutomaticChartLiveWitness(process,*charting,l)||
                   !CollectTargetedResearchCandidate(process,*charting,l,targeted,why)){
                    CloseHandle(process);allComplete=false;evidence<<L"PID "<<processId<<L": exact current automatic chart candidate unavailable. "<<(why.empty()?L"Loaded-code witness missing.":why)<<L"\n";continue;
                }
                evidence<<L"PID "<<processId<<L": "<<why<<L"\n";
                totalObjects+=targeted.objects.size();++totalCandidates;
                processSnapshot.candidates.push_back(std::move(targeted));
                CloseHandle(process);snapshots.push_back(std::move(processSnapshot));continue;
            }

            int regionsRead = 0;
            int scanFailures = 0;
            auto candidates = CollectChartingPointerCandidates(process, *charting, regionsRead, scanFailures, kDynamicMaxObjectsPerVtable);
            if (candidates.empty()||scanFailures){CloseHandle(process);allComplete=false;evidence<<L"PID "<<processId<<L": legacy candidate scan incomplete or empty; failures="<<scanFailures<<L".\n";continue;}
            for (const auto& candidate : candidates)
            {
                // Very large vtable populations generate enormous noise and cannot represent
                // the user's small chart/strategy population. Keep a generous upper bound.
                if (candidate.totalHits < 2 || candidate.totalHits > kDynamicMaxObjectsPerVtable)
                    continue;

                DynamicCandidateSnapshot candidateSnapshot;
                candidateSnapshot.rva = candidate.address - charting->base;
                candidateSnapshot.objects.reserve(candidate.objects.size());

                for (ULONG_PTR objectAddress : candidate.objects)
                {
                    DynamicObjectSnapshot object;
                    object.address = objectAddress;
                    const auto resourceLimit = mcst::CheckLearningObjectBudget(totalObjects, totalCandidates);
                    if (resourceLimit != mcst::LearningResourceLimit::None)
                    {
                        CloseHandle(process);
                        snapshots.clear();
                        std::wostringstream message;
                        message << (resourceLimit == mcst::LearningResourceLimit::ObjectBytes
                            ? L"Dynamic discovery reached its object-data limit (256 MiB per snapshot)."
                            : L"Dynamic discovery reached its candidate limit (65,536 per snapshot).")
                            << L" Retained objects: " << totalObjects
                            << L"; object bytes: " << totalObjects * kDynamicPrefixSize
                            << L"; retained candidates: " << totalCandidates
                            << L"; detected MultiCharts processes: " << processIds.size()
                            << L"; current PID: " << processId
                            << L". Discovery was discarded; no profile was accepted.";
                        diagnostic = message.str();
                        return false;
                    }
                    object.bytes.resize(kDynamicPrefixSize);
                    SIZE_T got = 0;
                    if (!ReadProcessMemory(process, reinterpret_cast<LPCVOID>(objectAddress), object.bytes.data(), object.bytes.size(), &got) || got != object.bytes.size())
                    {
                        ++prefixFailures;
                        continue;
                    }
                    candidateSnapshot.objects.push_back(std::move(object));
                    ++totalObjects;
                }

                if (!candidateSnapshot.objects.empty())
                {
                    processSnapshot.candidates.push_back(std::move(candidateSnapshot));
                    ++totalCandidates;
                }
            }

            CloseHandle(process);
            if (!processSnapshot.candidates.empty()) {evidence<<L"PID "<<processId<<L": legacy candidates="<<processSnapshot.candidates.size()<<L".\n";snapshots.push_back(std::move(processSnapshot));}
            else {allComplete=false;evidence<<L"PID "<<processId<<L": no usable candidates.\n";}
        }

        std::wostringstream message;
        message << L"Processes " << snapshots.size()
                << L", candidate vtables " << totalCandidates
                << L", object prefixes " << totalObjects
                << L", prefix failures " << prefixFailures;
        const auto finalIds=CollectMultiChartsProcessIds();
        const bool stable=selectedPid?finalIds.count(selectedPid)!=0:finalIds==processIds;
        if(!stable)evidence<<L"Process scope changed during scan.\n";
        diagnostic = message.str()+L"\n"+evidence.str();
        if(!allComplete||!stable||snapshots.size()!=processIds.size()||prefixFailures){snapshots.clear();return false;}
        return !snapshots.empty();
    }

    bool SaveDynamicBaseline(const std::wstring& path, const std::vector<DynamicProcessSnapshot>& snapshots)
    {
        std::ofstream out(path, std::ios::binary | std::ios::trunc);
        if (!out.is_open())
            return false;

        DynamicBaselineHeader header;
        header.processCount = static_cast<DWORD>(snapshots.size());
        out.write(reinterpret_cast<const char*>(&header), sizeof(header));

        for (const auto& process : snapshots)
        {
            DynamicProcessHeader processHeader;
            processHeader.processId = process.processId;
            processHeader.candidateCount = static_cast<DWORD>(process.candidates.size());
            processHeader.chartingBase = static_cast<ULONGLONG>(process.chartingBase);
            processHeader.chartingSize = static_cast<ULONGLONG>(process.chartingSize);
            processHeader.peTimestamp = process.peTimestamp;
            out.write(reinterpret_cast<const char*>(&processHeader), sizeof(processHeader));

            for (const auto& candidate : process.candidates)
            {
                DynamicCandidateHeader candidateHeader;
                candidateHeader.rva = static_cast<ULONGLONG>(candidate.rva);
                candidateHeader.objectCount = static_cast<DWORD>(candidate.objects.size());
                out.write(reinterpret_cast<const char*>(&candidateHeader), sizeof(candidateHeader));

                for (const auto& object : candidate.objects)
                {
                    DynamicObjectHeader objectHeader;
                    objectHeader.address = static_cast<ULONGLONG>(object.address);
                    out.write(reinterpret_cast<const char*>(&objectHeader), sizeof(objectHeader));
                    out.write(reinterpret_cast<const char*>(object.bytes.data()), static_cast<std::streamsize>(object.bytes.size()));
                }
            }
        }
        return out.good();
    }

    bool LoadDynamicBaseline(const std::wstring& path, std::vector<DynamicProcessSnapshot>& snapshots)
    {
        std::ifstream in(path, std::ios::binary);
        if (!in.is_open())
            return false;

        DynamicBaselineHeader header{};
        in.read(reinterpret_cast<char*>(&header), sizeof(header));
        if (!in || header.magic != kDynamicBaselineMagic || header.version != kDynamicBaselineVersion)
            return false;

        snapshots.clear();
        snapshots.reserve(header.processCount);
        for (DWORD p = 0; p < header.processCount; ++p)
        {
            DynamicProcessHeader processHeader{};
            in.read(reinterpret_cast<char*>(&processHeader), sizeof(processHeader));
            if (!in) return false;

            DynamicProcessSnapshot process;
            process.processId = processHeader.processId;
            process.chartingBase = static_cast<ULONG_PTR>(processHeader.chartingBase);
            process.chartingSize = static_cast<SIZE_T>(processHeader.chartingSize);
            process.peTimestamp = processHeader.peTimestamp;
            process.candidates.reserve(processHeader.candidateCount);

            for (DWORD c = 0; c < processHeader.candidateCount; ++c)
            {
                DynamicCandidateHeader candidateHeader{};
                in.read(reinterpret_cast<char*>(&candidateHeader), sizeof(candidateHeader));
                if (!in || candidateHeader.prefixSize != kDynamicPrefixSize) return false;

                DynamicCandidateSnapshot candidate;
                candidate.rva = static_cast<ULONG_PTR>(candidateHeader.rva);
                candidate.objects.reserve(candidateHeader.objectCount);
                for (DWORD o = 0; o < candidateHeader.objectCount; ++o)
                {
                    DynamicObjectHeader objectHeader{};
                    in.read(reinterpret_cast<char*>(&objectHeader), sizeof(objectHeader));
                    if (!in) return false;
                    DynamicObjectSnapshot object;
                    object.address = static_cast<ULONG_PTR>(objectHeader.address);
                    object.bytes.resize(kDynamicPrefixSize);
                    in.read(reinterpret_cast<char*>(object.bytes.data()), static_cast<std::streamsize>(object.bytes.size()));
                    if (!in) return false;
                    candidate.objects.push_back(std::move(object));
                }
                process.candidates.push_back(std::move(candidate));
            }
            snapshots.push_back(std::move(process));
        }
        return true;
    }

    const DynamicProcessSnapshot* FindDynamicProcess(const std::vector<DynamicProcessSnapshot>& snapshots, DWORD processId)
    {
        for (const auto& process : snapshots)
            if (process.processId == processId)
                return &process;
        return nullptr;
    }

    const DynamicCandidateSnapshot* FindDynamicCandidate(const DynamicProcessSnapshot& process, ULONG_PTR rva)
    {
        for (const auto& candidate : process.candidates)
            if (candidate.rva == rva)
                return &candidate;
        return nullptr;
    }

    const DynamicObjectSnapshot* FindDynamicObject(const DynamicCandidateSnapshot& candidate, ULONG_PTR address)
    {
        for (const auto& object : candidate.objects)
            if (object.address == address)
                return &object;
        return nullptr;
    }

    struct DynamicChange
    {
        DWORD processId = 0;
        ULONG_PTR rva = 0;
        ULONG_PTR objectAddress = 0;
        SIZE_T offset = 0;
        unsigned char before = 0;
        unsigned char after = 0;
        SIZE_T baselineObjects = 0;
        SIZE_T currentObjects = 0;
    };
}

bool RunAutoTradingDynamicChangeDetection(const std::wstring& reportPath, const std::wstring& baselinePath, std::wstring& diagnostic)
{
    std::vector<DynamicProcessSnapshot> current;
    if (!CollectDynamicSnapshots(current, diagnostic))
        return false;

    std::vector<DynamicProcessSnapshot> baseline;
    if (!LoadDynamicBaseline(baselinePath, baseline))
    {
        if (!SaveDynamicBaseline(baselinePath, current))
        {
            diagnostic = L"Could not save dynamic AutoTrading baseline: " + baselinePath;
            return false;
        }

        std::wofstream out(reportPath, std::ios::out | std::ios::trunc);
        if (out.is_open())
        {
            out << L"MCST-Watchdog AutoTrading Two-Instance Candidate Confirmation 0.575\n"
                << L"=========================================================\n\n"
                << L"BASELINE CAPTURED\n\n"
                << L"Passive diagnostics only: no clicks, no input and no writes to MultiCharts memory.\n"
                << L"Now change exactly ONE active strategy AutoTrading from ON to OFF.\n"
                << L"Do not close charts or restart MultiCharts. Then press 'AT Detect Change'.\n\n"
                << L"Captured processes: " << current.size() << L"\n";
            for (const auto& process : current)
            {
                SIZE_T objects = 0;
                for (const auto& candidate : process.candidates) objects += candidate.objects.size();
                out << L"PID " << process.processId;
                const auto titles = WindowTitlesForProcess(process.processId);
                if (!titles.empty()) out << L"  Window: " << titles.front();
                out << L": candidate vtables=" << process.candidates.size()
                    << L", object prefixes=" << objects
                    << L", Charting.dll timestamp=" << HexValue(process.peTimestamp) << L"\n";
            }
        }
        diagnostic = L"Dynamic baseline captured. Turn exactly one active strategy AutoTrading OFF, then press AT Detect Change.";
        return true;
    }

    std::vector<DynamicChange> oneToZero;
    std::vector<DynamicChange> zeroToOne;
    SIZE_T comparedObjects = 0;
    SIZE_T disappearedObjects = 0;
    SIZE_T newObjects = 0;

    for (const auto& baseProcess : baseline)
    {
        const DynamicProcessSnapshot* currentProcess = FindDynamicProcess(current, baseProcess.processId);
        if (currentProcess == nullptr || currentProcess->peTimestamp != baseProcess.peTimestamp)
            continue;

        for (const auto& baseCandidate : baseProcess.candidates)
        {
            const DynamicCandidateSnapshot* currentCandidate = FindDynamicCandidate(*currentProcess, baseCandidate.rva);
            if (currentCandidate == nullptr)
                continue;

            for (const auto& baseObject : baseCandidate.objects)
            {
                const DynamicObjectSnapshot* currentObject = FindDynamicObject(*currentCandidate, baseObject.address);
                if (currentObject == nullptr)
                {
                    ++disappearedObjects;
                    continue;
                }
                ++comparedObjects;
                for (SIZE_T offset = 0; offset < kDynamicPrefixSize; ++offset)
                {
                    const unsigned char before = baseObject.bytes[offset];
                    const unsigned char after = currentObject->bytes[offset];
                    if (before == after || before > 1 || after > 1)
                        continue;
                    DynamicChange change;
                    change.processId = baseProcess.processId;
                    change.rva = baseCandidate.rva;
                    change.objectAddress = baseObject.address;
                    change.offset = offset;
                    change.before = before;
                    change.after = after;
                    change.baselineObjects = baseCandidate.objects.size();
                    change.currentObjects = currentCandidate->objects.size();
                    if (before == 1 && after == 0)
                        oneToZero.push_back(change);
                    else if (before == 0 && after == 1)
                        zeroToOne.push_back(change);
                }
            }

            for (const auto& currentObject : currentCandidate->objects)
                if (FindDynamicObject(baseCandidate, currentObject.address) == nullptr)
                    ++newObjects;
        }
    }

    auto stableFirst = [](const DynamicChange& a, const DynamicChange& b) {
        const bool aStable = a.baselineObjects == a.currentObjects;
        const bool bStable = b.baselineObjects == b.currentObjects;
        if (aStable != bStable) return aStable > bStable;
        if (a.baselineObjects != b.baselineObjects) return a.baselineObjects < b.baselineObjects;
        if (a.processId != b.processId) return a.processId < b.processId;
        if (a.rva != b.rva) return a.rva < b.rva;
        if (a.objectAddress != b.objectAddress) return a.objectAddress < b.objectAddress;
        return a.offset < b.offset;
    };
    std::sort(oneToZero.begin(), oneToZero.end(), stableFirst);
    std::sort(zeroToOne.begin(), zeroToOne.end(), stableFirst);

    std::wofstream out(reportPath, std::ios::out | std::ios::trunc);
    if (!out.is_open())
    {
        diagnostic = L"Could not create dynamic AutoTrading change report: " + reportPath;
        return false;
    }

    out << L"MCST-Watchdog AutoTrading Two-Instance Candidate Confirmation 0.575\n"
        << L"=========================================================\n\n"
        << L"CONTROLLED MEMORY COMPARISON\n"
        << L"Expected user action: exactly one active strategy changed ON -> OFF.\n"
        << L"Only boolean byte changes (1->0 and 0->1) at stable object addresses are listed.\n\n"
        << L"Processes in baseline: " << baseline.size() << L"\n"
        << L"Processes in current scan: " << current.size() << L"\n";

    out << L"\nBASELINE PROCESSES\n";
    for (const auto& process : baseline)
    {
        out << L"PID " << process.processId;
        const auto titles = WindowTitlesForProcess(process.processId);
        if (!titles.empty()) out << L"  Window: " << titles.front();
        out << L"\n";
    }
    out << L"\nCURRENT PROCESSES\n";
    for (const auto& process : current)
    {
        out << L"PID " << process.processId;
        const auto titles = WindowTitlesForProcess(process.processId);
        if (!titles.empty()) out << L"  Window: " << titles.front();
        out << L"\n";
    }

    if (baseline.size() != current.size())
    {
        out << L"\nPROCESS COUNT MISMATCH - comparison aborted.\n";
        out.close();
        diagnostic = L"MultiCharts process count changed between baseline and comparison. Capture a new baseline.";
        return false;
    }

    out << L"\nObjects compared at identical addresses: " << comparedObjects << L"\n"
        << L"Objects missing after change: " << disappearedObjects << L"\n"
        << L"New object addresses after change: " << newObjects << L"\n"
        << L"Boolean 1->0 changes: " << oneToZero.size() << L"\n"
        << L"Boolean 0->1 changes: " << zeroToOne.size() << L"\n\n";

    out << L"RANKED 1 -> 0 CHANGES\n"
        << L"---------------------\n";
    const SIZE_T reportLimit = (std::min)(oneToZero.size(), static_cast<SIZE_T>(500));
    for (SIZE_T i = 0; i < reportLimit; ++i)
    {
        const auto& change = oneToZero[i];
        out << L"Rank #" << (i + 1)
            << L"  PID=" << change.processId
            << L"  RVA=" << HexValue(change.rva)
            << L"  object=" << HexValue(change.objectAddress)
            << L"  offset=" << HexValue(change.offset)
            << L"  value=1->0"
            << L"  objects=" << change.baselineObjects << L"->" << change.currentObjects;
        if (change.baselineObjects == change.currentObjects)
            out << L"  [STABLE VTABLE POPULATION]";
        if (change.baselineObjects >= 15 && change.baselineObjects <= 25)
            out << L"  [STRATEGY-SIZED POPULATION]";
        out << L"\n";
    }
    if (oneToZero.empty())
        out << L"No stable boolean 1->0 field changes were detected.\n";

    out << L"\n0 -> 1 CHANGES (unexpected for the requested OFF toggle)\n"
        << L"-----------------------------------------------------\n";
    const SIZE_T reverseLimit = (std::min)(zeroToOne.size(), static_cast<SIZE_T>(100));
    for (SIZE_T i = 0; i < reverseLimit; ++i)
    {
        const auto& change = zeroToOne[i];
        out << L"PID=" << change.processId
            << L"  RVA=" << HexValue(change.rva)
            << L"  object=" << HexValue(change.objectAddress)
            << L"  offset=" << HexValue(change.offset)
            << L"  value=0->1"
            << L"  objects=" << change.baselineObjects << L"->" << change.currentObjects << L"\n";
    }

    out << L"\nINTERPRETATION\n"
        << L"--------------\n"
        << L"1. The strongest candidate is a 1->0 change at one stable object address.\n"
        << L"2. A vtable population near the known 19 strategies is especially interesting, but not mandatory.\n"
        << L"3. The same RVA/offset should reverse 0->1 when the same strategy is turned back ON.\n"
        << L"4. No candidate is activated in the production reader by this diagnostic version.\n";

    out.close();
    DeleteFileW(baselinePath.c_str());

    std::wostringstream message;
    message << L"Dynamic change comparison completed.\n\n1->0 changes: " << oneToZero.size()
            << L"\n0->1 changes: " << zeroToOne.size()
            << L"\n\nReport: " << reportPath;
    diagnostic = message.str();
    return true;
}


bool WriteAutoTradingCandidateMonitor(const std::wstring& reportPath, std::wstring& diagnostic)
{
    struct MonitorSpec
    {
        const wchar_t* name;
        ULONG_PTR rva;
        SIZE_T offset;
    };

    // The primary candidate preserves the old AutoTrading offset 0x142 and
    // reacted exactly 1->0 in the controlled two-instance test.
    constexpr MonitorSpec specs[] =
    {
        { L"PRIMARY", 0xA457B8, 0x142 },
        { L"A",       0xA455D0, 0x162 },
        { L"B",       0xA45618, 0x16A },
        { L"C",       0xA456D8, 0x152 },
        { L"D",       0xA45740, 0x15A },
        { L"E",       0xA45848, 0x14A },
        { L"F",       0xA458C8, 0x132 },
        { L"G",       0xA45940, 0x13A },
        { L"H",       0xA45A00, 0x12A },
        { L"I",       0xAC1CC0, 0x140 },
        { L"J",       0xAC1CE8, 0x148 },
        { L"K",       0xAC1E58, 0x138 },
    };

    struct Totals
    {
        SIZE_T objects = 0;
        SIZE_T on = 0;
        SIZE_T off = 0;
        SIZE_T invalid = 0;
        int processes = 0;
    };

    std::vector<Totals> totals(std::size(specs));
    const auto processIds = CollectMultiChartsProcessIds();
    if (processIds.empty())
    {
        diagnostic = L"No MultiCharts processes were detected.";
        return false;
    }

    std::wofstream out(reportPath, std::ios::out | std::ios::trunc);
    if (!out.is_open())
    {
        diagnostic = L"Could not create candidate monitor report: " + reportPath;
        return false;
    }

    out << L"MCST-Watchdog AutoTrading Live Candidate Monitor 0.5761\n"
        << L"=====================================================\n\n"
        << L"Passive live read only: no clicks, no input and no writes to MultiCharts memory.\n"
        << L"Run this report repeatedly while toggling AutoTrading ON/OFF.\n\n"
        << L"Detected MultiCharts processes: " << processIds.size() << L"\n\n";

    for (DWORD processId : processIds)
    {
        const auto modules = EnumerateModules(processId);
        const ModuleRange* charting = nullptr;
        for (const auto& module : modules)
        {
            if (LowerCopy(module.name) == L"charting.dll")
            {
                charting = &module;
                break;
            }
        }

        out << L"------------------------------------------------------------\n"
            << L"PID: " << processId << L"\n";
        const auto titles = WindowTitlesForProcess(processId);
        if (!titles.empty()) out << L"Window: " << titles.front() << L"\n";
        if (charting == nullptr)
        {
            out << L"Charting.dll: NOT FOUND\n\n";
            continue;
        }

        HANDLE process = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, processId);
        if (process == nullptr)
        {
            out << L"OpenProcess failed.\n\n";
            continue;
        }

        int regionsRead = 0;
        int failures = 0;
        auto candidates = CollectChartingPointerCandidates(process, *charting, regionsRead, failures, 10000);
        std::map<ULONG_PTR, const CandidateVtable*> byRva;
        for (const auto& candidate : candidates)
            byRva[candidate.address - charting->base] = &candidate;

        for (SIZE_T i = 0; i < std::size(specs); ++i)
        {
            const auto& spec = specs[i];
            out << spec.name << L"  RVA=" << HexValue(spec.rva)
                << L"  offset=" << HexValue(spec.offset);

            const auto found = byRva.find(spec.rva);
            if (found == byRva.end())
            {
                out << L"  NOT FOUND\n";
                continue;
            }

            Totals local;
            local.processes = 1;
            for (ULONG_PTR object : found->second->objects)
            {
                unsigned char value = 0xFF;
                SIZE_T got = 0;
                ++local.objects;
                if (!ReadProcessMemory(process, reinterpret_cast<LPCVOID>(object + spec.offset), &value, 1, &got) || got != 1)
                    ++local.invalid;
                else if (value == 1)
                    ++local.on;
                else if (value == 0)
                    ++local.off;
                else
                    ++local.invalid;
            }

            totals[i].objects += local.objects;
            totals[i].on += local.on;
            totals[i].off += local.off;
            totals[i].invalid += local.invalid;
            totals[i].processes += 1;

            out << L"  objects=" << local.objects
                << L"  ON=" << local.on
                << L"  OFF=" << local.off
                << L"  invalid=" << local.invalid;
            if (spec.rva == 0xA457B8 && spec.offset == 0x142)
                out << L"  [PRIMARY CANDIDATE]";
            out << L"\n";
        }
        out << L"\n";
        CloseHandle(process);
    }

    out << L"============================================================\n"
        << L"AGGREGATE ACROSS ALL DETECTED MC PROCESSES\n"
        << L"============================================================\n";
    for (SIZE_T i = 0; i < std::size(specs); ++i)
    {
        const auto& spec = specs[i];
        const auto& t = totals[i];
        out << spec.name << L"  RVA=" << HexValue(spec.rva)
            << L"  offset=" << HexValue(spec.offset)
            << L"  processes=" << t.processes
            << L"  objects=" << t.objects
            << L"  ON=" << t.on
            << L"  OFF=" << t.off
            << L"  invalid=" << t.invalid;
        if (i == 0) out << L"  [PRIMARY CANDIDATE]";
        out << L"\n";
    }

    out << L"\nINTERPRETATION\n"
        << L"--------------\n"
        << L"1. Toggle one known strategy and run this monitor again.\n"
        << L"2. The correct candidate must follow every ON/OFF change exactly.\n"
        << L"3. The PRIMARY candidate is RVA 0xA457B8 / offset 0x142.\n"
        << L"4. No candidate is activated in the production reader by this version.\n";
    out.close();

    std::wostringstream message;
    message << L"Candidate monitor completed for " << processIds.size()
            << L" MultiCharts process(es).\n\nReport: " << reportPath;
    diagnostic = message.str();
    return true;
}

#if 0 // Retired in 1.20.12: fixed MC16 candidate research could not discover MC17 layouts.
namespace
{
    struct ResearchSpec
    {
        const wchar_t* name;
        ULONG_PTR rva;
        SIZE_T offset;
    };

    constexpr ResearchSpec kResearchSpecs[] =
    {
        { L"PRIMARY", 0xA457B8, 0x142 },
        { L"A",       0xA455D0, 0x162 },
        { L"B",       0xA45618, 0x16A },
        { L"C",       0xA456D8, 0x152 },
        { L"D",       0xA45740, 0x15A },
        { L"E",       0xA45848, 0x14A },
        { L"F",       0xA458C8, 0x132 },
        { L"G",       0xA45940, 0x13A },
        { L"H",       0xA45A00, 0x12A },
        { L"I",       0xAC1CC0, 0x140 },
        { L"J",       0xAC1CE8, 0x148 },
        { L"K",       0xAC1E58, 0x138 },
    };

    struct ResearchCount
    {
        SIZE_T objects = 0;
        SIZE_T on = 0;
        SIZE_T off = 0;
        SIZE_T invalid = 0;
        int processes = 0;
    };

    struct ResearchSnapshot
    {
        std::chrono::system_clock::time_point time{};
        std::set<DWORD> processIds;
        std::vector<ResearchCount> counts;
    };

    std::mutex g_researchMutex;
    bool g_researchActive = false;
    std::vector<ResearchSnapshot> g_researchSnapshots;

    std::wstring ResearchTime(std::chrono::system_clock::time_point value)
    {
        const std::time_t tt = std::chrono::system_clock::to_time_t(value);
        tm local{};
        localtime_s(&local, &tt);
        std::wostringstream out;
        out << std::put_time(&local, L"%Y-%m-%d %H:%M:%S");
        return out.str();
    }

    bool ReadResearchSnapshot(ResearchSnapshot& snapshot, std::wstring& diagnostic)
    {
        snapshot.time = std::chrono::system_clock::now();
        snapshot.processIds = CollectMultiChartsProcessIds();
        snapshot.counts.assign(std::size(kResearchSpecs), ResearchCount{});
        if (snapshot.processIds.empty())
        {
            diagnostic = L"No MultiCharts processes were detected.";
            return false;
        }

        for (DWORD processId : snapshot.processIds)
        {
            const auto modules = EnumerateModules(processId);
            const ModuleRange* charting = nullptr;
            for (const auto& module : modules)
            {
                if (LowerCopy(module.name) == L"charting.dll")
                {
                    charting = &module;
                    break;
                }
            }
            if (charting == nullptr)
                continue;

            HANDLE process = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, processId);
            if (process == nullptr)
                continue;

            int regionsRead = 0;
            int failures = 0;
            auto candidates = CollectChartingPointerCandidates(process, *charting, regionsRead, failures, 10000);
            std::map<ULONG_PTR, const CandidateVtable*> byRva;
            for (const auto& candidate : candidates)
                byRva[candidate.address - charting->base] = &candidate;

            for (SIZE_T i = 0; i < std::size(kResearchSpecs); ++i)
            {
                const auto found = byRva.find(kResearchSpecs[i].rva);
                if (found == byRva.end())
                    continue;

                auto& count = snapshot.counts[i];
                ++count.processes;
                for (ULONG_PTR object : found->second->objects)
                {
                    unsigned char value = 0xFF;
                    SIZE_T got = 0;
                    ++count.objects;
                    if (!ReadProcessMemory(process, reinterpret_cast<LPCVOID>(object + kResearchSpecs[i].offset), &value, 1, &got) || got != 1)
                        ++count.invalid;
                    else if (value == 1)
                        ++count.on;
                    else if (value == 0)
                        ++count.off;
                    else
                        ++count.invalid;
                }
            }
            CloseHandle(process);
        }

        diagnostic = L"Snapshot captured from " + std::to_wstring(snapshot.processIds.size()) + L" MultiCharts process(es).";
        return true;
    }

    void AppendResearchSnapshot(std::wofstream& out, const ResearchSnapshot& snapshot, SIZE_T number)
    {
        out << L"\n============================================================\n"
            << L"SNAPSHOT " << number << L"\n"
            << L"Time: " << ResearchTime(snapshot.time) << L"\n"
            << L"Processes: " << snapshot.processIds.size() << L"\n";
        for (DWORD pid : snapshot.processIds)
        {
            out << L"  PID " << pid;
            const auto titles = WindowTitlesForProcess(pid);
            if (!titles.empty()) out << L"  Window: " << titles.front();
            out << L"\n";
        }
        out << L"\n";
        for (SIZE_T i = 0; i < std::size(kResearchSpecs); ++i)
        {
            const auto& spec = kResearchSpecs[i];
            const auto& c = snapshot.counts[i];
            out << spec.name << L"  RVA=" << HexValue(spec.rva)
                << L"  offset=" << HexValue(spec.offset)
                << L"  processes=" << c.processes
                << L"  objects=" << c.objects
                << L"  ON=" << c.on
                << L"  OFF=" << c.off
                << L"  invalid=" << c.invalid << L"\n";
        }
    }
}

bool StartAutoTradingResearchSession(const std::wstring& historyPath, std::wstring& diagnostic)
{
    std::lock_guard<std::mutex> lock(g_researchMutex);
    ResearchSnapshot first;
    if (!ReadResearchSnapshot(first, diagnostic))
        return false;

    g_researchSnapshots.clear();
    g_researchSnapshots.push_back(first);
    g_researchActive = true;

    std::wofstream out;
    if (!historyPath.empty()) out.open(historyPath, std::ios::out | std::ios::trunc);
    if (!out.is_open())
    {
        g_researchActive = false;
        diagnostic = L"Could not create research history file: " + historyPath;
        return false;
    }
    out << L"MCST-Watchdog AutoTrading Research Session 0.577\n"
        << L"=================================================\n\n"
        << L"Passive research only: no clicks, no input and no writes to MultiCharts memory.\n"
        << L"After each single AutoTrading ON/OFF change, press Capture Snapshot.\n"
        << L"Finish Research writes an automatic ranking to this same file.\n";
    AppendResearchSnapshot(out, first, 1);
    out.close();

    diagnostic = L"AutoTrading research session started.\n\nBaseline snapshot 1 captured from "
        + std::to_wstring(first.processIds.size()) + L" MultiCharts process(es).\n\n"
        + L"Toggle exactly one strategy, then press Capture AT Snapshot.";
    return true;
}

bool CaptureAutoTradingResearchSnapshot(const std::wstring& historyPath, std::wstring& diagnostic, bool guided)
{
    std::lock_guard<std::mutex> lock(g_researchMutex);
    if (!g_researchActive || g_researchSnapshots.empty())
    {
        diagnostic = L"No active AutoTrading research session. Press Start AT Research first.";
        return false;
    }

    ResearchSnapshot snapshot;
    if (!ReadResearchSnapshot(snapshot, diagnostic))
        return false;
    if (snapshot.processIds != g_researchSnapshots.front().processIds)
    {
        diagnostic = L"The MultiCharts process set changed. Finish or restart the research session with all intended instances running.";
        return false;
    }

    std::wofstream out;
    if (!historyPath.empty()) out.open(historyPath, std::ios::out | std::ios::app);
    if (!out.is_open())
    {
        diagnostic = L"Could not append to research history file: " + historyPath;
        return false;
    }
    const SIZE_T number = g_researchSnapshots.size() + 1;
    AppendResearchSnapshot(out, snapshot, number);

    const auto& previous = g_researchSnapshots.back();
    out << L"\nCHANGES FROM SNAPSHOT " << (number - 1) << L" -> " << number << L"\n";
    for (SIZE_T i = 0; i < std::size(kResearchSpecs); ++i)
    {
        const auto& a = previous.counts[i];
        const auto& b = snapshot.counts[i];
        const long long dOn = static_cast<long long>(b.on) - static_cast<long long>(a.on);
        const long long dOff = static_cast<long long>(b.off) - static_cast<long long>(a.off);
        const long long dObjects = static_cast<long long>(b.objects) - static_cast<long long>(a.objects);
        const bool exactToggle = dObjects == 0 && ((dOn == -1 && dOff == 1) || (dOn == 1 && dOff == -1));
        out << kResearchSpecs[i].name << L"  dObjects=" << dObjects
            << L"  dON=" << dOn << L"  dOFF=" << dOff;
        if (exactToggle) out << L"  [EXACT TOGGLE RESPONSE]";
        out << L"\n";
    }
    out.close();
    g_researchSnapshots.push_back(snapshot);

    diagnostic = L"Snapshot " + std::to_wstring(number) + L" captured and appended to:\n" + historyPath
        + L"\n\nMake another single ON/OFF change and capture again, or press Finish AT Research.";
    return true;
}

bool FinishAutoTradingResearchSession(const std::wstring& historyPath, std::wstring& diagnostic, bool guided, unsigned baselineOn, unsigned baselineOff)
{
    std::lock_guard<std::mutex> lock(g_researchMutex);
    if (!g_researchActive || g_researchSnapshots.empty())
    {
        diagnostic = L"No active AutoTrading research session.";
        return false;
    }

    std::wofstream out;
    if (!historyPath.empty()) out.open(historyPath, std::ios::out | std::ios::app);
    if (!out.is_open())
    {
        diagnostic = L"Could not append the research summary: " + historyPath;
        return false;
    }

    struct Score { SIZE_T index = 0; int exact = 0; int stable = 0; int wrong = 0; };
    std::vector<Score> scores(std::size(kResearchSpecs));
    const int transitions = static_cast<int>(g_researchSnapshots.size() > 0 ? g_researchSnapshots.size() - 1 : 0);
    for (SIZE_T i = 0; i < scores.size(); ++i)
    {
        scores[i].index = i;
        for (SIZE_T s = 1; s < g_researchSnapshots.size(); ++s)
        {
            const auto& a = g_researchSnapshots[s - 1].counts[i];
            const auto& b = g_researchSnapshots[s].counts[i];
            const long long dOn = static_cast<long long>(b.on) - static_cast<long long>(a.on);
            const long long dOff = static_cast<long long>(b.off) - static_cast<long long>(a.off);
            const long long dObjects = static_cast<long long>(b.objects) - static_cast<long long>(a.objects);
            if (dObjects == 0 && ((dOn == -1 && dOff == 1) || (dOn == 1 && dOff == -1)))
                ++scores[i].exact;
            else if (dObjects == 0 && dOn == 0 && dOff == 0)
                ++scores[i].stable;
            else
                ++scores[i].wrong;
        }
    }
    std::sort(scores.begin(), scores.end(), [](const Score& left, const Score& right) {
        if (left.exact != right.exact) return left.exact > right.exact;
        if (left.wrong != right.wrong) return left.wrong < right.wrong;
        return left.index < right.index;
    });

    out << L"\n============================================================\n"
        << L"AUTOMATIC SESSION SUMMARY\n"
        << L"============================================================\n"
        << L"Snapshots: " << g_researchSnapshots.size() << L"\n"
        << L"Transitions analyzed: " << transitions << L"\n\n";
    for (SIZE_T rank = 0; rank < scores.size(); ++rank)
    {
        const auto& score = scores[rank];
        const auto& spec = kResearchSpecs[score.index];
        out << L"Rank #" << (rank + 1) << L"  " << spec.name
            << L"  RVA=" << HexValue(spec.rva)
            << L"  offset=" << HexValue(spec.offset)
            << L"  exact=" << score.exact << L"/" << transitions
            << L"  unchanged=" << score.stable
            << L"  other=" << score.wrong;
        if (transitions >= 2 && score.exact == transitions && score.wrong == 0)
            out << L"  [PERFECT SESSION MATCH]";
        out << L"\n";
    }
    if (!scores.empty())
    {
        const auto& best = scores.front();
        const auto& spec = kResearchSpecs[best.index];
        out << L"\nRECOMMENDED CURRENT CANDIDATE\n"
            << L"Name: " << spec.name << L"\n"
            << L"RVA: " << HexValue(spec.rva) << L"\n"
            << L"Offset: " << HexValue(spec.offset) << L"\n"
            << L"Exact responses: " << best.exact << L" / " << transitions << L"\n";
        if (transitions < 2)
            out << L"Confidence: LOW - perform at least two transitions (OFF and back ON).\n";
        else if (best.exact == transitions && best.wrong == 0)
            out << L"Confidence: HIGH for this session; final developer review is still required.\n";
        else
            out << L"Confidence: INCONCLUSIVE - additional controlled transitions are needed.\n";
    }
    out.close();

    g_researchActive = false;
    const SIZE_T snapshots = g_researchSnapshots.size();
    g_researchSnapshots.clear();
    diagnostic = L"AutoTrading research session finished.\n\nSnapshots analyzed: " + std::to_wstring(snapshots)
        + L"\nFull history and automatic ranking:\n" + historyPath;
    return true;
}
#endif

namespace
{
    struct DynamicResearchSnapshot
    {
        std::chrono::system_clock::time_point time{};
        std::set<DWORD> processIds;
        std::vector<DynamicProcessSnapshot> processes;
    };

    struct DynamicResearchKey
    {
        ULONG_PTR rva = 0;
        SIZE_T offset = 0;

        bool operator<(const DynamicResearchKey& other) const
        {
            if (rva != other.rva) return rva < other.rva;
            return offset < other.offset;
        }
    };

    struct DynamicResearchTransition
    {
        int oneToZero = 0;
        int zeroToOne = 0;
        std::set<DWORD> processIds;
    };

    struct DynamicResearchScore
    {
        DynamicResearchKey key;
        int exact = 0;
        int unchanged = 0;
        int ambiguous = 0;
        int exactOneToZero = 0;
        int exactZeroToOne = 0;
        SIZE_T objects = 0;
        int processes = 0;
    };

    std::mutex g_dynamicResearchMutex;
    bool g_dynamicResearchActive = false;
    DWORD g_dynamicResearchPid=0;
    std::vector<DynamicResearchSnapshot> g_dynamicResearchSnapshots;

    std::wstring DynamicResearchTime(std::chrono::system_clock::time_point value)
    {
        const std::time_t tt = std::chrono::system_clock::to_time_t(value);
        tm local{};
        localtime_s(&local, &tt);
        std::wostringstream out;
        out << std::put_time(&local, L"%Y-%m-%d %H:%M:%S");
        return out.str();
    }

    bool RefreshDynamicResearchObjects(std::vector<DynamicProcessSnapshot>& processes, std::wstring& diagnostic)
    {
        if (g_dynamicResearchSnapshots.empty()) return false;
        processes = g_dynamicResearchSnapshots.front().processes;
        for (auto& processSnapshot : processes)
        {
            HANDLE process = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, processSnapshot.processId);
            if (!process) { diagnostic = L"A MultiCharts process is no longer readable."; return false; }
            const auto modules = EnumerateModules(processSnapshot.processId);
            const auto module = std::find_if(modules.begin(), modules.end(), [](const ModuleRange& item) {
                return LowerCopy(item.name) == L"charting.dll";
            });
            DWORD timestamp = 0;
            if (module == modules.end() || module->base != processSnapshot.chartingBase ||
                module->size != processSnapshot.chartingSize ||
                !ReadRemotePeTimestamp(process, module->base, timestamp) || timestamp != processSnapshot.peTimestamp)
            {
                CloseHandle(process); diagnostic = L"Charting.dll changed during learning."; return false;
            }
            for (auto& candidate : processSnapshot.candidates)
            {
                bool stable = true;
                if(candidate.targeted){
                    if(!AutomaticChartLiveWitness(process,*module,candidate.layout)){
                        CloseHandle(process);diagnostic=L"Targeted chart code witness changed.";return false;
                    }
                    if(g_dynamicResearchSnapshots.size()==7){
                        DynamicCandidateSnapshot fresh;std::wstring why;
                        if(!CollectTargetedResearchCandidate(process,*module,candidate.layout,fresh,why)){
                            CloseHandle(process);diagnostic=why;return false;
                        }
                        std::set<ULONG_PTR> before,after;
                        for(const auto& o:candidate.objects)before.insert(o.address);
                        for(const auto& o:fresh.objects)after.insert(o.address);
                        if(before!=after){CloseHandle(process);diagnostic=L"Targeted chart object population changed; repeat learning.";return false;}
                        for(const auto& old:candidate.objects){const auto f=std::find_if(fresh.objects.begin(),fresh.objects.end(),[&](const auto& o){return o.address==old.address;});if(f==fresh.objects.end()||f->exactKind!=old.exactKind){CloseHandle(process);diagnostic=L"Targeted chart runtime type changed.";return false;}}
                        candidate=std::move(fresh);continue;
                    }
                    for(auto& object:candidate.objects){
                        bool readable=false;DynamicObjectSnapshot now;
                        if(!ReadTargetedResearchObject(process,*module,candidate.layout,object.address,now,readable)||now.exactKind!=object.exactKind||now.bytes[candidate.layout.field]>1){
                            CloseHandle(process);diagnostic=L"Targeted object identity changed.";return false;
                        }
                        object=std::move(now);
                    }
                    continue;
                }
                for (auto& object : candidate.objects)
                {
                    SIZE_T received = 0;
                    if (!ReadProcessMemory(process, reinterpret_cast<LPCVOID>(object.address),
                        object.bytes.data(), object.bytes.size(), &received) || received != object.bytes.size())
                    {
                        stable = false; break;
                    }
                    ULONG_PTR vtable = 0;
                    std::memcpy(&vtable, object.bytes.data(), sizeof(vtable));
                    if (vtable != processSnapshot.chartingBase + candidate.rva)
                    {
                        stable = false; break;
                    }
                }
                if (!stable) candidate.objects.clear();
            }
            CloseHandle(process);
        }
        diagnostic = L"Baseline object identities revalidated; unstable candidates were discarded.";
        return true;
    }

    bool ReadDynamicResearchSnapshot(DynamicResearchSnapshot& snapshot, std::wstring& diagnostic)
    {
        snapshot = DynamicResearchSnapshot{};
        snapshot.time = std::chrono::system_clock::now();
        const auto detected = CollectMultiChartsProcessIds();
        if(g_dynamicResearchPid){if(!detected.count(g_dynamicResearchPid)){diagnostic=L"Selected isolated test PID disappeared.";return false;}snapshot.processIds.insert(g_dynamicResearchPid);}
        else snapshot.processIds.insert(detected.begin(), detected.end());
        if (snapshot.processIds.empty())
        {
            diagnostic = L"No MultiCharts processes were detected.";
            return false;
        }

        std::wstring scanDiagnostic;
        if (!g_dynamicResearchActive ? !CollectDynamicSnapshots(snapshot.processes, scanDiagnostic,g_dynamicResearchPid)
                                    : !RefreshDynamicResearchObjects(snapshot.processes, scanDiagnostic))
        {
            diagnostic = L"The dynamic Charting.dll learning scan could not complete. " + scanDiagnostic;
            return false;
        }

        std::set<DWORD> capturedIds;
        for(const auto& process:snapshot.processes)capturedIds.insert(process.processId);
        if(capturedIds!=snapshot.processIds){diagnostic=L"Research process scope changed or incomplete: "+scanDiagnostic;return false;}
        std::wostringstream message;
        message << L"Snapshot captured from " << snapshot.processIds.size()
                << L" MultiCharts process(es). " << scanDiagnostic;
        diagnostic = message.str();
        return true;
    }

    SIZE_T DynamicCandidateCount(const DynamicResearchSnapshot& snapshot)
    {
        SIZE_T total = 0;
        for (const auto& process : snapshot.processes)
            total += process.candidates.size();
        return total;
    }

    SIZE_T DynamicObjectCount(const DynamicResearchSnapshot& snapshot)
    {
        SIZE_T total = 0;
        for (const auto& process : snapshot.processes)
            for (const auto& candidate : process.candidates)
                total += candidate.objects.size();
        return total;
    }

    void AppendDynamicResearchSnapshot(std::wofstream& out, const DynamicResearchSnapshot& snapshot, SIZE_T number)
    {
        out << L"\n============================================================\n"
            << L"SNAPSHOT " << number << L"\n"
            << L"Time: " << DynamicResearchTime(snapshot.time) << L"\n"
            << L"Detected MultiCharts processes: " << snapshot.processIds.size() << L"\n"
            << L"Charting.dll candidate vtables: " << DynamicCandidateCount(snapshot) << L"\n"
            << L"Readable candidate objects: " << DynamicObjectCount(snapshot) << L"\n";

        for (DWORD pid : snapshot.processIds)
        {
            out << L"  PID " << pid;
            const auto titles = WindowTitlesForProcess(pid);
            if (!titles.empty()) out << L"  Window: " << titles.front();
            const DynamicProcessSnapshot* process = FindDynamicProcess(snapshot.processes, pid);
            if (process == nullptr)
            {
                out << L"\n    Charting.dll candidate scan: unavailable\n";
                continue;
            }
            SIZE_T objects = 0;
            for (const auto& candidate : process->candidates)
                objects += candidate.objects.size();
            out << L"\n    Charting.dll PE timestamp: " << HexValue(process->peTimestamp)
                << L"  image size: " << process->chartingSize
                << L"  candidates: " << process->candidates.size()
                << L"  objects: " << objects << L"\n";
            for(const auto& candidate:process->candidates)if(candidate.targeted){
                unsigned on=0,off=0,unknown=0,wrapper=0,base=0;
                for(const auto& o:candidate.objects){
                    if(o.exactKind==1)++wrapper;else if(o.exactKind==2)++base;
                    const auto v=o.bytes[candidate.layout.field];if(v==1)++on;else if(v==0)++off;else ++unknown;
                }
                out<<L"    "<<native_discovery::Describe(candidate.layout)<<L"; exact wrapper="<<wrapper<<L" exact base="<<base<<L"; raw 1="<<on<<L" raw 0="<<off<<L" invalid="<<unknown<<L"\n";
            }
        }
    }

    std::map<DynamicResearchKey, DynamicResearchTransition> CompareDynamicResearchSnapshots(
        const DynamicResearchSnapshot& before,
        const DynamicResearchSnapshot& after)
    {
        std::map<DynamicResearchKey, DynamicResearchTransition> changes;
        for (const auto& beforeProcess : before.processes)
        {
            const DynamicProcessSnapshot* afterProcess = FindDynamicProcess(after.processes, beforeProcess.processId);
            if (afterProcess == nullptr ||
                beforeProcess.peTimestamp != afterProcess->peTimestamp ||
                beforeProcess.chartingSize != afterProcess->chartingSize)
            {
                continue;
            }

            for (const auto& beforeCandidate : beforeProcess.candidates)
            {
                const DynamicCandidateSnapshot* afterCandidate = FindDynamicCandidate(*afterProcess, beforeCandidate.rva);
                if (afterCandidate == nullptr)
                    continue;

                for (const auto& beforeObject : beforeCandidate.objects)
                {
                    const DynamicObjectSnapshot* afterObject = FindDynamicObject(*afterCandidate, beforeObject.address);
                    if (afterObject == nullptr)
                        continue;
                    const SIZE_T bytes = (std::min)(beforeObject.bytes.size(), afterObject->bytes.size());
                    for (SIZE_T offset = 0; offset < bytes; ++offset)
                    {
                        const unsigned char oldValue = beforeObject.bytes[offset];
                        const unsigned char newValue = afterObject->bytes[offset];
                        if (oldValue > 1 || newValue > 1 || oldValue == newValue)
                            continue;

                        DynamicResearchKey key{ beforeCandidate.rva, offset };
                        auto& change = changes[key];
                        if (oldValue == 1 && newValue == 0)
                            ++change.oneToZero;
                        else if (oldValue == 0 && newValue == 1)
                            ++change.zeroToOne;
                        change.processIds.insert(beforeProcess.processId);
                    }
                }
            }
        }
        return changes;
    }

    void AppendDynamicResearchChanges(std::wofstream& out,
        const DynamicResearchSnapshot& before,
        const DynamicResearchSnapshot& after,
        SIZE_T beforeNumber,
        SIZE_T afterNumber)
    {
        const auto changes = CompareDynamicResearchSnapshots(before, after);
        SIZE_T exact = 0;
        for (const auto& item : changes)
            if (item.second.oneToZero + item.second.zeroToOne == 1)
                ++exact;

        out << L"\nCHANGES FROM SNAPSHOT " << beforeNumber << L" -> " << afterNumber << L"\n"
            << L"Boolean fields changed: " << changes.size() << L"\n"
            << L"Exact single-object toggle responses: " << exact << L"\n";

        SIZE_T written = 0;
        for (const auto& item : changes)
        {
            if (item.second.oneToZero + item.second.zeroToOne != 1)
                continue;
            out << L"  RVA=" << HexValue(item.first.rva)
                << L"  offset=" << HexValue(item.first.offset)
                << L"  1->0=" << item.second.oneToZero
                << L"  0->1=" << item.second.zeroToOne
                << L"  processes=" << item.second.processIds.size()
                << L"  [EXACT SINGLE TOGGLE]\n";
            if (++written >= 100)
            {
                out << L"  ... additional exact responses omitted from this transition view\n";
                break;
            }
        }
        if (exact == 0)
            out << L"  No exact single-object boolean response was detected.\n";
    }

    void FillDynamicResearchPopulation(DynamicResearchScore& score, const DynamicResearchSnapshot& snapshot)
    {
        score.objects = 0;
        score.processes = 0;
        for (const auto& process : snapshot.processes)
        {
            const DynamicCandidateSnapshot* candidate = FindDynamicCandidate(process, score.key.rva);
            if (candidate == nullptr)
                continue;
            ++score.processes;
            score.objects += candidate->objects.size();
        }
    }

    struct DynamicResearchObjectIdentity
    {
        DWORD processId = 0;
        ULONG_PTR address = 0;
        bool valid = false;
    };

    // The existing learning gate proves that exactly one stable object changes
    // on every controlled transition. Expose that identity in the report so
    // multiple byte offsets on the same object are not mistaken for distinct
    // AutoTrading controls.
    DynamicResearchObjectIdentity FindDynamicResearchObjectIdentity(
        const std::vector<DynamicResearchSnapshot>& snapshots,
        const DynamicResearchScore& score)
    {
        DynamicResearchObjectIdentity result;
        for (SIZE_T i = 1; i < snapshots.size(); ++i)
        {
            for (const auto& beforeProcess : snapshots[i - 1].processes)
            {
                const auto* afterProcess = FindDynamicProcess(snapshots[i].processes, beforeProcess.processId);
                if (!afterProcess) continue;
                const auto* beforeCandidate = FindDynamicCandidate(beforeProcess, score.key.rva);
                const auto* afterCandidate = FindDynamicCandidate(*afterProcess, score.key.rva);
                if (!beforeCandidate || !afterCandidate) continue;
                for (const auto& beforeObject : beforeCandidate->objects)
                {
                    const auto* afterObject = FindDynamicObject(*afterCandidate, beforeObject.address);
                    if (!afterObject || score.key.offset >= beforeObject.bytes.size() ||
                        score.key.offset >= afterObject->bytes.size()) continue;
                    const auto oldValue = beforeObject.bytes[score.key.offset];
                    const auto newValue = afterObject->bytes[score.key.offset];
                    if (oldValue == newValue || oldValue > 1 || newValue > 1) continue;
                    if (result.valid && (result.processId != beforeProcess.processId ||
                        result.address != beforeObject.address)) return {};
                    result.processId = beforeProcess.processId;
                    result.address = beforeObject.address;
                    result.valid = true;
                }
            }
        }
        return result;
    }

    int ReadDynamicResearchCandidateValue(const DynamicResearchSnapshot& snapshot,
        DWORD processId, ULONG_PTR rva, ULONG_PTR address, SIZE_T offset)
    {
        const auto* process = FindDynamicProcess(snapshot.processes, processId);
        if (!process) return -1;
        const auto* candidate = FindDynamicCandidate(*process, rva);
        if (!candidate) return -1;
        const auto* object = FindDynamicObject(*candidate, address);
        if (!object || offset >= object->bytes.size()) return -1;
        const auto value = object->bytes[offset];
        return value <= 1 ? static_cast<int>(value) : -1;
    }
}

bool StartAutoTradingResearchSession(const std::wstring& historyPath, std::wstring& diagnostic, unsigned selectedPid, unsigned baselineOn, unsigned baselineOff)
{
    std::lock_guard<std::mutex> lock(g_dynamicResearchMutex);
    g_dynamicResearchActive = false;
    g_dynamicResearchPid=selectedPid;
    g_dynamicResearchSnapshots.clear();
    DynamicResearchSnapshot first;
    const auto saveFailure=[&](){
        if(!historyPath.empty()){std::wofstream failed(historyPath,std::ios::out|std::ios::trunc);
            if(failed.is_open())failed<<L"MCST 1.22.89 AutoTrading baseline rejected\nScope PID: "<<selectedPid<<L" (0=all)\nExpected ON/OFF: "<<baselineOn<<L"/"<<baselineOff<<L"\n"<<diagnostic<<L"\nNo profile authorized. Do not toggle.\n";
        }return false;
    };
    if (!ReadDynamicResearchSnapshot(first, diagnostic))return saveFailure();
    if(baselineOn){
        SIZE_T ones=0,zeros=0,unknown=0;bool allTargeted=true;
        for(const auto& process:first.processes)for(const auto& c:process.candidates){
            if(!c.targeted){allTargeted=false;continue;}
            for(const auto& o:c.objects){auto v=o.bytes[c.layout.field];if(v==1)++ones;else if(v==0)++zeros;else ++unknown;}
        }
        if(allTargeted&&(unknown||!((ones==baselineOn&&zeros==baselineOff)||(zeros==baselineOn&&ones==baselineOff)))){
            diagnostic+=L"\nBaseline candidate counts differ from independently entered totals: raw 1="+std::to_wstring(ones)+L", raw 0="+std::to_wstring(zeros)+L", invalid="+std::to_wstring(unknown)+L". Do not toggle.";
            return saveFailure();
        }
    }

    if (first.processes.size() != first.processIds.size())
    {
        diagnostic = L"Not every MultiCharts process in the selected scope could be read. Select an isolated paper PID or retry.";
        return saveFailure();
    }
    for (const auto& process : first.processes)
    {
        if (process.peTimestamp == 0 || process.peTimestamp != first.processes.front().peTimestamp ||
            process.chartingSize != first.processes.front().chartingSize)
        {
            diagnostic = L"Learning requires one exact Charting.dll build throughout the selected scope.";
            return saveFailure();
        }
    }
    g_dynamicResearchSnapshots.clear();
    g_dynamicResearchSnapshots.push_back(first);
    g_dynamicResearchActive = true;

    std::wofstream out;
    if (!historyPath.empty()) out.open(historyPath, std::ios::out | std::ios::trunc);
    if (!historyPath.empty() && !out.is_open())
    {
        g_dynamicResearchActive = false;
        diagnostic = L"Could not create research history file: " + historyPath;
        return false;
    }
    out << L"MCST-Watchdog AutoTrading Dynamic Research Session 0.582\n"
        << L"=========================================================\n\n"
        << L"Scope PID: "<<selectedPid<<L" (0=all; selected scope is not whole-system proof).\n"
        << L"Passive research only: no clicks, no input and no writes to MultiCharts memory.\n"
        << L"This scanner discovers the current Charting.dll layout instead of relying on MC16 addresses.\n"
        << L"Existing verified MC16 production compatibility remains unchanged.\n"
        << L"After each single chart AutoTrading ON/OFF change, press AT Capture.\n"
        << L"Guided mode: baseline, A OFF/ON, B OFF/ON, C OFF/ON, then unchanged control.\n"
        << L"If multiple fields pass, this report identifies the exact process and object address for each field.\n"
        << L"Guided mode uses three distinct charts in one instance; manual captures only.\n"
        << L"Research evidence only; no profile is authorized or saved.\n"
        << L"For current-image candidates the displayed wrapper RVA is a group key for both exact runtime types, not a production profile.\n"
        << L"Analysis runs after eight manual captures.\n"
        << L"Baseline scan evidence:\n"<<diagnostic<<L"\n";
    out << L"\nCapture reason: Baseline\n";
    AppendDynamicResearchSnapshot(out, first, 1);
    out.close();

    diagnostic = L"Dynamic AutoTrading research started.\n\nBaseline snapshot 1 captured from "
        + std::to_wstring(first.processIds.size()) + L" MultiCharts process(es).\n\n"
        + L"Toggle exactly one chart AutoTrading state, then press AT Capture.";
    return true;
}

bool CaptureAutoTradingResearchSnapshot(const std::wstring& historyPath, std::wstring& diagnostic, bool guided)
{
    std::lock_guard<std::mutex> lock(g_dynamicResearchMutex);
    if (!g_dynamicResearchActive || g_dynamicResearchSnapshots.empty())
    {
        diagnostic = L"No active AutoTrading research session. Press AT Start first.";
        return false;
    }

    if (g_dynamicResearchSnapshots.size() >= (guided ? 8u : kMaximumResearchSnapshots))
    {
        diagnostic = L"The nine-snapshot limit has been reached. Finish or restart learning.";
        return false;
    }
    DynamicResearchSnapshot snapshot;
    if (!ReadDynamicResearchSnapshot(snapshot, diagnostic)){
        if(!historyPath.empty()){std::wofstream failed(historyPath,std::ios::out|std::ios::app);
            if(failed.is_open())failed<<L"\nCAPTURE REJECTED: "<<diagnostic<<L"\nNo profile authorized.\n";
        }return false;
    }
    if (snapshot.processIds != g_dynamicResearchSnapshots.front().processIds)
    {
        diagnostic = L"The MultiCharts process set changed. Restart the research session with all intended instances running.";
        return false;
    }

    for (const auto& baselineProcess : g_dynamicResearchSnapshots.front().processes)
    {
        const DynamicProcessSnapshot* currentProcess = FindDynamicProcess(snapshot.processes, baselineProcess.processId);
        if (currentProcess == nullptr ||
            currentProcess->peTimestamp != baselineProcess.peTimestamp ||
            currentProcess->chartingSize != baselineProcess.chartingSize)
        {
            diagnostic = L"Charting.dll changed or became unavailable during the session. Restart AT Research.";
            return false;
        }
    }

    const auto changes = CompareDynamicResearchSnapshots(g_dynamicResearchSnapshots.back(), snapshot);
    if (changes.empty() && !guided)
    {
        diagnostic = L"No candidate boolean state change detected. Automatic discovery remains active and is waiting for a real AutoTrading transition.";
        return true;
    }

    std::wofstream out;
    if (!historyPath.empty()) out.open(historyPath, std::ios::out | std::ios::app);
    if (!historyPath.empty() && !out.is_open())
    {
        diagnostic = L"Could not append to research history file: " + historyPath;
        return false;
    }
    const SIZE_T number = g_dynamicResearchSnapshots.size() + 1;
    static const wchar_t* reasons[] = {L"Baseline",L"A OFF",L"A ON",L"B OFF",L"B ON",L"C OFF",L"C ON",L"Unchanged control"};
    if (guided && number <= 8) out << L"\nCapture reason: " << reasons[number-1] << L"\n";
    AppendDynamicResearchSnapshot(out, snapshot, number);
    AppendDynamicResearchChanges(out, g_dynamicResearchSnapshots.back(), snapshot, number - 1, number);
    out.close();
    g_dynamicResearchSnapshots.push_back(std::move(snapshot));

    if (guided) { diagnostic = L"Manual snapshot " + std::to_wstring(number) + L"/8 captured."; return true; }
    diagnostic = L"Meaningful AutoTrading state transition captured automatically. Snapshot " + std::to_wstring(number)
        + L" of " + std::to_wstring(kMaximumResearchSnapshots) + L". The observer continues without manual capture.";
    return true;
}

bool FinishAutoTradingResearchSession(const std::wstring& historyPath, std::wstring& diagnostic, bool guided, unsigned baselineOn, unsigned baselineOff)
{
    std::lock_guard<std::mutex> lock(g_dynamicResearchMutex);
    if (!g_dynamicResearchActive || g_dynamicResearchSnapshots.empty())
    {
        diagnostic = L"No active AutoTrading research session.";
        return false;
    }

    std::wofstream out;
    if (!historyPath.empty()) out.open(historyPath, std::ios::out | std::ios::app);
    if (!historyPath.empty() && !out.is_open())
    {
        diagnostic = L"Could not append the research summary: " + historyPath;
        return false;
    }

    if (guided)
    {
        if (g_dynamicResearchSnapshots.size() != 8)
        {
            diagnostic = L"Guided research requires exactly eight snapshots.";
            return false;
        }
        using Address = std::pair<DWORD, ULONG_PTR>;
        using Values = std::map<Address, int>;
        std::map<std::vector<Address>, DynamicResearchKey> physicalFields;
        SIZE_T matches = 0;
        out << L"\nGUIDED THREE-CHART ANALYSIS (baseline " << baselineOn << L" ON / " << baselineOff << L" OFF)\n";
        const unsigned total = baselineOn + baselineOff;
        const auto& baseline = g_dynamicResearchSnapshots.front();
        std::map<DynamicResearchKey, DynamicResearchTransition> firstChanges = CompareDynamicResearchSnapshots(baseline, g_dynamicResearchSnapshots[1]);
        for (const auto& entry : firstChanges)
        {
            const auto key = entry.first;
            std::vector<Values> history;
            for (const auto& snap : g_dynamicResearchSnapshots)
            {
                Values values;
                for (const auto& process : snap.processes)
                {
                    const auto* candidate = FindDynamicCandidate(process, key.rva);
                    if (!candidate) continue;
                    for (const auto& object : candidate->objects)
                    {
                        const int value = ReadDynamicResearchCandidateValue(snap, process.processId, key.rva, object.address, key.offset);
                        values[{process.processId, object.address + key.offset}] = value;
                    }
                }
                history.push_back(std::move(values));
            }
            if (history.front().size() != total) {
                if (history.front().size() == 59) out << L"59-object candidate (outside configured total): RVA=" << HexValue(key.rva) << L" offset=" << HexValue(key.offset) << L"\n";
                continue;
            }
            int ones = 0;
            for (const auto& v : history.front()) if (v.second == 1) ++ones;
            const int on = baselineOn == baselineOff ? -1 : ones == static_cast<int>(baselineOn) ? 1 : ones == static_cast<int>(baselineOff) ? 0 : -1;
            bool valid = on >= 0;
            std::vector<Address> toggles, addresses;
            out << L"RVA=" << HexValue(key.rva) << L" offset=" << HexValue(key.offset) << L" ON-value=" << on << L"\n";
            for (SIZE_T i = 0; i < history.size(); ++i)
            {
                int zero = 0, one = 0, unknown = 0;
                std::map<DWORD, std::vector<int>> counts;
                for (const auto& v : history[i])
                {
                    auto& c = counts[v.first.first]; c.resize(3);
                    if (v.second == 0) { ++zero; ++c[0]; }
                    else if (v.second == 1) { ++one; ++c[1]; }
                    else { ++unknown; ++c[2]; }
                }
                out << L"  S" << i+1 << L" zero=" << zero << L" one=" << one << L" unknown=" << unknown;
                for (const auto& c : counts) out << L" PID=" << c.first << L":" << c.second[0] << L"/" << c.second[1] << L"/" << c.second[2];
                out << L"\n";
                const int expected = (i == 1 || i == 3 || i == 5) ? static_cast<int>(baselineOn)-1 : static_cast<int>(baselineOn);
                if (unknown || zero+one != static_cast<int>(total) || (on == 1 ? one : zero) != expected) valid = false;
                if (!i) continue;
                std::vector<Address> changed;
                for (const auto& v : history[i-1])
                {
                    auto found = history[i].find(v.first);
                    if (found == history[i].end()) { valid = false; continue; }
                    if (found->second != v.second) changed.push_back(v.first);
                }
                if (changed.size() != (i == 7 ? 0u : 1u)) valid = false;
                if (changed.size() == 1 && i < 7) toggles.push_back(changed.front());
            }
            if (toggles.size() != 6) valid = false;
            else if (toggles[0] != toggles[1] || toggles[2] != toggles[3] || toggles[4] != toggles[5] ||
                toggles[0] == toggles[2] || toggles[0] == toggles[4] || toggles[2] == toggles[4] ||
                toggles[0].first != toggles[2].first || toggles[0].first != toggles[4].first) valid = false;
            for (const auto& v : history.front()) addresses.push_back(v.first);
            for (const auto& a : toggles)
            {
                out << L"  Changed PID=" << a.first << L" field=" << HexValue(a.second) << L" object=" << HexValue(a.second-key.offset) << L" values=";
                for (const auto& h : history) { auto f=h.find(a); out << (f==h.end() ? -1 : f->second) << L" "; }
                out << L"\n";
            }
            if (valid)
            {
                ++matches;
                const auto result = physicalFields.emplace(addresses, key);
                out << (result.second ? L"  PASS - distinct physical field\n" : L"  PASS - physical alias\n");
            }
            else out << L"  FAIL\n";
        }
        out << L"Matching RVA/offset pairs: " << matches << L"\nDistinct physical fields: " << physicalFields.size() << L"\nNo production profile changed.\n";
        diagnostic = L"Guided research complete. Matching pairs: " + std::to_wstring(matches) + L"; distinct physical fields: " + std::to_wstring(physicalFields.size()) + L". No production profile changed.";
        out.flush();
        if (!out) { diagnostic = L"Could not write guided report."; return false; }
        g_dynamicResearchActive = false;
        g_dynamicResearchSnapshots.clear();
        return true;
    }

    const int transitions = static_cast<int>(g_dynamicResearchSnapshots.size() - 1);
    std::vector<std::map<DynamicResearchKey, DynamicResearchTransition>> transitionChanges;
    std::map<DynamicResearchKey, DynamicResearchScore> aggregate;
    for (SIZE_T i = 1; i < g_dynamicResearchSnapshots.size(); ++i)
    {
        auto changes = CompareDynamicResearchSnapshots(g_dynamicResearchSnapshots[i - 1], g_dynamicResearchSnapshots[i]);
        for (const auto& item : changes)
        {
            auto& score = aggregate[item.first];
            score.key = item.first;
        }
        transitionChanges.push_back(std::move(changes));
    }

    std::vector<DynamicResearchScore> scores;
    scores.reserve(aggregate.size());
    for (auto& aggregateItem : aggregate)
    {
        auto score = aggregateItem.second;
        for (const auto& transition : transitionChanges)
        {
            const auto found = transition.find(score.key);
            if (found == transition.end())
            {
                ++score.unchanged;
                continue;
            }
            const int total = found->second.oneToZero + found->second.zeroToOne;
            if (total == 1)
            {
                ++score.exact;
                if (found->second.oneToZero == 1) ++score.exactOneToZero;
                if (found->second.zeroToOne == 1) ++score.exactZeroToOne;
            }
            else
            {
                ++score.ambiguous;
            }
        }
        FillDynamicResearchPopulation(score, g_dynamicResearchSnapshots.back());
        scores.push_back(score);
    }

    std::sort(scores.begin(), scores.end(), [](const DynamicResearchScore& left, const DynamicResearchScore& right) {
        if (left.exact != right.exact) return left.exact > right.exact;
        const bool leftReverse = left.exactOneToZero > 0 && left.exactZeroToOne > 0;
        const bool rightReverse = right.exactOneToZero > 0 && right.exactZeroToOne > 0;
        if (leftReverse != rightReverse) return leftReverse > rightReverse;
        if (left.ambiguous != right.ambiguous) return left.ambiguous < right.ambiguous;
        if (left.unchanged != right.unchanged) return left.unchanged < right.unchanged;
        if (left.key.rva != right.key.rva) return left.key.rva < right.key.rva;
        return left.key.offset < right.key.offset;
    });

    out << L"\n============================================================\n"
        << L"AUTOMATIC DYNAMIC SESSION SUMMARY\n"
        << L"============================================================\n"
        << L"Snapshots: " << g_dynamicResearchSnapshots.size() << L"\n"
        << L"Transitions analyzed: " << transitions << L"\n"
        << L"Distinct boolean fields that changed: " << scores.size() << L"\n\n";

    const SIZE_T reportLimit = (std::min)(scores.size(), static_cast<SIZE_T>(200));
    for (SIZE_T rank = 0; rank < reportLimit; ++rank)
    {
        const auto& score = scores[rank];
        const bool reverse = score.exactOneToZero > 0 && score.exactZeroToOne > 0;
        out << L"Rank #" << (rank + 1)
            << L"  RVA=" << HexValue(score.key.rva)
            << L"  offset=" << HexValue(score.key.offset)
            << L"  exact=" << score.exact << L"/" << transitions
            << L"  unchanged=" << score.unchanged
            << L"  ambiguous=" << score.ambiguous
            << L"  1->0=" << score.exactOneToZero
            << L"  0->1=" << score.exactZeroToOne
            << L"  objects=" << score.objects
            << L"  processes=" << score.processes;
        if (transitions >= 2 && score.exact == transitions && score.ambiguous == 0 && reverse)
            out << L"  [FULL MATCH WITH REVERSE VERIFICATION]";
        else if (transitions > 0 && score.exact == transitions && score.ambiguous == 0)
            out << L"  [FULL ONE-DIRECTION MATCH]";
        out << L"\n";
    }

    out << L"\nRECOMMENDED CURRENT CANDIDATE\n";
    if (scores.empty() || transitions <= 0 || scores.front().exact == 0)
    {
        out << L"NO CANDIDATE FOUND.\n"
            << L"No production profile should be created from this session.\n";
    }
    else
    {
        const auto& best = scores.front();
        const bool full = best.exact == transitions && best.ambiguous == 0;
        const bool reverse = best.exactOneToZero > 0 && best.exactZeroToOne > 0;
        out << L"RVA: " << HexValue(best.key.rva) << L"\n"
            << L"Offset: " << HexValue(best.key.offset) << L"\n"
            << L"Exact responses: " << best.exact << L" / " << transitions << L"\n"
            << L"Objects in final snapshot: " << best.objects << L"\n"
            << L"Processes represented: " << best.processes << L"\n";
        if (transitions >= 3 && full && reverse)
            out << L"Confidence: HIGH FOR RESEARCH - both toggle directions verified; developer review is still required before adding a production profile.\n";
        else if (full)
            out << L"Confidence: MEDIUM - full response observed, but capture more OFF/ON transitions in both directions.\n";
        else
            out << L"Confidence: INCONCLUSIVE - the candidate did not follow every controlled transition.\n";
    }
    out.close();

    std::vector<const DynamicResearchScore*> verified;
    for (const auto& score : scores)
        if (mcst::IsLearnableControlledField(g_dynamicResearchSnapshots, score, transitions)) verified.push_back(&score);
    if (!historyPath.empty())
    {
        std::wofstream candidateReport(historyPath, std::ios::out | std::ios::app);
        if (candidateReport.is_open())
        {
            candidateReport << L"\nSTRICTLY VERIFIED CANDIDATE FIELDS\n"
                << L"Count: " << verified.size() << L"\n";
            const SIZE_T candidateLimit = (std::min)(verified.size(), static_cast<SIZE_T>(50));
            for (SIZE_T i = 0; i < candidateLimit; ++i)
            {
                const auto& candidate = *verified[i];
                candidateReport << L"Candidate #" << (i + 1)
                    << L" RVA=" << HexValue(candidate.key.rva)
                    << L" offset=" << HexValue(candidate.key.offset)
                    << L" exact=" << candidate.exact << L"/" << transitions
                    << L" 1->0=" << candidate.exactOneToZero
                    << L" 0->1=" << candidate.exactZeroToOne
                    << L" objects=" << candidate.objects
                    << L" processes=" << candidate.processes << L"\n";
            }
            if (verified.size() > candidateLimit)
                candidateReport << L"Additional candidates omitted: " << (verified.size() - candidateLimit) << L"\n";

            candidateReport << L"\nVERIFIED CANDIDATE OBJECT IDENTITY AND STATE HISTORY\n"
                << L"This section distinguishes byte offsets from the object/process that owns them.\n";
            for (SIZE_T i = 0; i < candidateLimit; ++i)
            {
                const auto& candidate = *verified[i];
                const auto identity = FindDynamicResearchObjectIdentity(g_dynamicResearchSnapshots, candidate);
                candidateReport << L"Candidate #" << (i + 1)
                    << L" RVA=" << HexValue(candidate.key.rva)
                    << L" offset=" << HexValue(candidate.key.offset);
                if (!identity.valid)
                {
                    candidateReport << L" identity=NOT_UNIQUE_OR_NOT_FOUND\n";
                    continue;
                }
                candidateReport << L" PID=" << identity.processId
                    << L" object=" << HexValue(identity.address);
                const auto titles = WindowTitlesForProcess(identity.processId);
                if (!titles.empty()) candidateReport << L" window=\"" << titles.front() << L"\"";
                candidateReport << L" values=";
                for (SIZE_T snapshotIndex = 0; snapshotIndex < g_dynamicResearchSnapshots.size(); ++snapshotIndex)
                {
                    if (snapshotIndex) candidateReport << L",";
                    const int value = ReadDynamicResearchCandidateValue(g_dynamicResearchSnapshots[snapshotIndex],
                        identity.processId, candidate.key.rva, identity.address, candidate.key.offset);
                    if (value < 0) candidateReport << L"?";
                    else candidateReport << value;
                }
                candidateReport << L"\n";
            }
            candidateReport << L"\nInterpretation: candidates sharing the same PID and object address are multiple flags on one object, not independent chart objects. Compare separate reports from separate single-chart sessions to identify chart-specific behavior.\n";
        }
    }
    const bool saved = false;
    std::wstring saveDiagnostic;
    const SIZE_T snapshots = g_dynamicResearchSnapshots.size();
    if (verified.size() == 1)
    {
        saveDiagnostic = L"Unique research candidate found. No profile changed; external review and explicit user approval are required.";
    }
    else if (verified.empty())
    {
        saveDiagnostic = L"No fully verified field. No profile was changed. Check the research report for failed candidates and repeat the controlled ON/OFF sequence if needed.";
    }
    else if (mcst::ShouldContinueAmbiguousLearning(verified.size(), snapshots, kMaximumResearchSnapshots))
    {
        // Keep the session alive when multiple candidates satisfy the strict
        // evidence policy. Additional controlled transitions can disambiguate
        // candidates without losing the original baseline and prior captures.
        saveDiagnostic = L"Multiple fields passed verification. No profile was changed. MORE_TRANSITIONS_REQUIRED: the research session is still active; capture another controlled toggle and finish again.";
    }
    else
    {
        saveDiagnostic = L"Multiple fields still passed verification after the maximum of nine snapshots. No profile was changed; the result remains ambiguous.";
    }

    if (!saved && !(mcst::ShouldContinueAmbiguousLearning(verified.size(), snapshots, kMaximumResearchSnapshots)))
    {
        g_dynamicResearchActive = false;
        g_dynamicResearchSnapshots.clear();
    }
    diagnostic = L"Dynamic AutoTrading research finished.\n\nSnapshots analyzed: " + std::to_wstring(snapshots)
        + L"\nTransitions analyzed: " + std::to_wstring(transitions)
        + L"\nVerified candidate fields: " + std::to_wstring(verified.size())
        + L"\n" + saveDiagnostic
        + (historyPath.empty() ? L"" : L"\nResearch report: " + historyPath);
    return saved;
}

std::size_t GetAutoTradingResearchSnapshotCount()
{
    std::lock_guard<std::mutex> lock(g_dynamicResearchMutex);
    return g_dynamicResearchSnapshots.size();
}

bool IsAutoTradingResearchSessionActive()
{
    std::lock_guard<std::mutex> lock(g_dynamicResearchMutex);
    return g_dynamicResearchActive;
}

void CancelAutoTradingResearchSession()
{
    std::lock_guard<std::mutex> lock(g_dynamicResearchMutex);
    g_dynamicResearchActive = false;
    g_dynamicResearchSnapshots.clear();
}

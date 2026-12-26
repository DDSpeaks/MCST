#pragma once
#include "OrdersAccessibility.h"
#include "../MCST.TrackerBridge/MCBridgeClient.h"
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <sstream>
#include <atomic>
#include <thread>
#include <shellapi.h>

namespace instrument_scan {
using namespace tracker_uia;
namespace fs = std::filesystem;
inline std::atomic<bool> running{false};
inline std::wstring clean(std::wstring v) {
    if(v.size()>4096) v=v.substr(0,4096)+L"[truncated]";
    for(auto& c:v) if(c<32) c=L' ';
    return v;
}
inline bool save(const fs::path& path,const std::wstring& text) {
    TrackerStatusSnapshot data;
    if (text.empty() || text.size() > 8u * 1024u * 1024u) return false;
    const int length = static_cast<int>(text.size());
    const int n=WideCharToMultiByte(CP_UTF8,0,text.data(),length,nullptr,0,nullptr,nullptr);
    if(n<=0) return false;
    data.rawPayload.resize(static_cast<size_t>(n));
    if(!WideCharToMultiByte(CP_UTF8,0,text.data(),length,data.rawPayload.data(),n,nullptr,nullptr)) return false;
    std::wstring error;
    return WriteTrackerStatusRawPayload(data,path.wstring(),error);
}
inline std::wstring cls(HWND h) {
    wchar_t b[256]{};
    GetClassNameW(h,b,256);
    return Normalize(b);
}
struct Found { DWORD pid; HWND frame=nullptr; int count=0; HWND grids[128]{}; int used=0; };
inline BOOL CALLBACK child(HWND h, LPARAM l) noexcept {
    auto& f=*reinterpret_cast<Found*>(l);
    DWORD pid=0; GetWindowThreadProcessId(h,&pid);
    if(pid!=f.pid) return TRUE;
    try {
        if(cls(h).find(L"atl_mcmdichildframe")!=std::wstring::npos) {
            wchar_t name[512]{};
            GetWindowTextW(h,name,512);
            if(Normalize(name).find(L"orderandpositiontracker")!=std::wstring::npos) { f.frame=h; ++f.count; }
        }
    } catch(...) { f.count=1000; return FALSE; }
    return TRUE;
}
inline BOOL CALLBACK gridChild(HWND h,LPARAM l) noexcept {
    auto& f=*reinterpret_cast<Found*>(l);
    DWORD pid=0; GetWindowThreadProcessId(h,&pid);
    try {
        if(pid==f.pid && cls(h).find(L"cls_flexgridwnd")!=std::wstring::npos && f.used<128)
            f.grids[f.used++]=h;
    } catch(...) { return FALSE; }
    return TRUE;
}
inline void inspectElement(IUIAutomationElement* el,std::wostringstream& out,ULONGLONG end) {
    ComPtr<IUIAutomationGridPattern> grid;
    if(!el ||
       FAILED(el->GetCurrentPatternAs(UIA_GridPatternId,__uuidof(IUIAutomationGridPattern),reinterpret_cast<void**>(&grid))) || !grid) {
        out<<L"GridPattern unavailable\n"; return;
    }
    int rows=0,cols=0;
    if(FAILED(grid->get_CurrentRowCount(&rows)) || FAILED(grid->get_CurrentColumnCount(&cols)) || rows<0 || cols<1) {
        out<<L"Dimensions unavailable\n"; return;
    }
    out<<L"Rows "<<rows<<L" columns "<<cols<<L"\n";
    ComPtr<IUIAutomationTablePattern> table;
    ComPtr<IUIAutomationElementArray> headers;
    int n=0;
    if(SUCCEEDED(el->GetCurrentPatternAs(UIA_TablePatternId,__uuidof(IUIAutomationTablePattern),reinterpret_cast<void**>(&table))) && table &&
       SUCCEEDED(table->GetCurrentColumnHeaders(&headers)) && headers && SUCCEEDED(headers->get_Length(&n))) {
        for(int c=0;c<n && c<128 && GetTickCount64()<end;++c) {
            ComPtr<IUIAutomationElement> item;
            out<<L"Header "<<c<<L"\t";
            if(SUCCEEDED(headers->GetElement(c,&item)) && item) out<<clean(Name(item));
            else out<<L"[unreadable]";
            out<<L"\n";
        }
    }
    if(n!=cols) out<<L"Incomplete headers; column alignment unverified\n";
    if(rows>100 || cols>128) out<<L"Sample limited to 100 rows and 128 columns\n";
    for(int r=0;r<rows && r<100;++r) {
        out<<L"Row "<<r;
        for(int c=0;c<cols && c<128;++c) {
            if(GetTickCount64()>=end || static_cast<std::streamoff>(out.tellp())>4000000) { out<<L"\nPartial: time or size limit\n"; return; }
            ComPtr<IUIAutomationElement> item;
            std::wstring value;
            BOOL password=TRUE;
            if(SUCCEEDED(grid->GetItem(r,c,&item)) && item && SUCCEEDED(item->get_CurrentIsPassword(&password)) && !password && Cell(item,value))
                out<<L"\t"<<clean(value);
            else out<<L"\t[unavailable]";
        }
        out<<L"\n";
    }
}
inline void inspect(IUIAutomation2* a,HWND h,std::wostringstream& out,ULONGLONG end)
{
    ComPtr<IUIAutomationElement> element;
    if (FAILED(a->ElementFromHandle(h, &element)) || !element)
    { out << L"ElementFromHandle unavailable\n"; return; }
    inspectElement(static_cast<IUIAutomationElement*>(element), out, end);
}

struct QuoteWindows
{
    std::vector<HWND> handles;
};
inline BOOL CALLBACK quoteWindow(HWND h, LPARAM parameter) noexcept
{
    try
    {
    auto& found = *reinterpret_cast<QuoteWindows*>(parameter);
    if (!IsWindowVisible(h) || found.handles.size() >= 8) return TRUE;
    wchar_t title[512]{};
    GetWindowTextW(h, title, 512);
    const auto name = Normalize(title);
    if (name.find(L"quotemanager") == std::wstring::npos) return TRUE;
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!process) return TRUE;
    wchar_t image[32768]{};
    DWORD size = 32768;
    const bool read = QueryFullProcessImageNameW(process, 0, image, &size) != FALSE;
    CloseHandle(process);
    if (read)
    {
        const auto executable = fs::path(image).filename().wstring();
        if (_wcsicmp(executable.c_str(), L"QuoteManager.exe") == 0 || _wcsicmp(executable.c_str(), L"QuoteManager64.exe") == 0)
            found.handles.push_back(h);
    }
    return TRUE;
    }
    catch (...) { return FALSE; }
}
inline void inspectQuoteManager(const fs::path& folder, std::wostringstream& summary, bool& disk)
{
    QuoteWindows found;
    EnumWindows(quoteWindow, reinterpret_cast<LPARAM>(&found));
    summary << L"QuoteManager open windows=" << found.handles.size() << L"\n";
    if (found.handles.empty())
    {
        summary << L"QuoteManager not found/open; no properties were inferred. Open its symbol list or instrument properties before another scan.\n";
        return;
    }
    Apartment apartment;
    ComPtr<IUIAutomation2> automation;
    const bool ready = SUCCEEDED(apartment.hr) && SUCCEEDED(CoCreateInstance(CLSID_CUIAutomation8, nullptr,
        CLSCTX_INPROC_SERVER, __uuidof(IUIAutomation2), reinterpret_cast<void**>(&automation))) && automation &&
        SUCCEEDED(automation->put_ConnectionTimeout(400)) && SUCCEEDED(automation->put_TransactionTimeout(400));
    const auto deadline = GetTickCount64() + 15000;
    for (std::size_t index = 0; index < found.handles.size(); ++index)
    {
        std::wostringstream output;
        output << L"QuoteManager exposed UI inventory; no clicks, tab changes or edits. Private properties not inferred.\n";
        DWORD pid = 0;
        GetWindowThreadProcessId(found.handles[index], &pid);
        output << L"PID=" << pid << L" class=" << cls(found.handles[index]) << L"\n";
        ComPtr<IUIAutomationElement> root;
        ComPtr<IUIAutomationCondition> condition;
        ComPtr<IUIAutomationElementArray> nodes;
        if (!ready || FAILED(automation->ElementFromHandle(found.handles[index], &root)) || !root ||
            FAILED(automation->CreateTrueCondition(&condition)) || !condition ||
            FAILED(root->FindAll(TreeScope_Descendants, condition, &nodes)) || !nodes)
            output << L"UI enumeration unavailable; field coverage unknown.\n";
        else
        {
            int count = 0;
            if (FAILED(nodes->get_Length(&count))) output << L"Node count unavailable\n";
            output << L"Nodes=" << count << L" limit=2000\n";
            for (int i = 0; i < count && i < 2000; ++i)
            {
                if (GetTickCount64() >= deadline || static_cast<std::streamoff>(output.tellp()) > 2 * 1024 * 1024)
                { output << L"PARTIAL: time/output budget reached\n"; break; }
                ComPtr<IUIAutomationElement> node;
                BOOL password = TRUE;
                CONTROLTYPEID type = 0;
                if (FAILED(nodes->GetElement(i, &node)) || !node || FAILED(node->get_CurrentIsPassword(&password)) || password ||
                    FAILED(node->get_CurrentControlType(&type))) continue;
                output << L"NODE\t" << i << L"\t" << type;
                // Editable controls may include account credentials; no field values are read from them.
                if (type == UIA_EditControlTypeId) output << L"\t[editable control omitted]\n";
                else
                {
                    std::wstring value;
                    output << L"\t" << clean(Name(node));
                    if (Cell(node, value)) output << L"\t" << clean(value);
                    output << L"\n";
                    if (type == UIA_DataGridControlTypeId || type == UIA_TableControlTypeId)
                        inspectElement(static_cast<IUIAutomationElement*>(node), output, deadline);
                }
            }
        }
        if (!save(folder / (L"QuoteManager_" + std::to_wstring(index) + L".txt"), output.str())) disk = false;
    }
    summary << L"QuoteManager files are unverified exposed UI evidence, not an instrument database export. Editable values omitted.\n";
}

inline void run(unsigned long timeout) {
    SYSTEMTIME t{}; GetLocalTime(&t);
    wchar_t stamp[96]{};
    swprintf_s(stamp,96,L"%04u-%02u-%02u_%02u-%02u-%02u_%03u_%lu",unsigned(t.wYear),unsigned(t.wMonth),unsigned(t.wDay),unsigned(t.wHour),unsigned(t.wMinute),unsigned(t.wSecond),unsigned(t.wMilliseconds),GetCurrentProcessId());
    const fs::path folder=fs::path(L"C:\\MCExtras\\InstrumentResearch")/stamp;
    if(!fs::create_directories(folder)) throw std::runtime_error("Folder exists");
    TrackerStatusSnapshot s;
    std::wstring diag,err;
    const bool ok=ReadTrackerStatusSnapshot(s,diag,timeout);
    bool disk=true;
    std::wostringstream out;
    out<<L"MCST 1.22.80 Instrument Scan\nBridge read "<<ok<<L" PID "<<s.processId<<L" UTC "<<s.capturedUtc<<L"\n"<<diag<<L"\n"<<s.tabViewDiagnostic<<L"\n";
    {
        std::ifstream cache(fs::path(L"C:\\MCExtras\\QMCache\\IONQ_xnys.tsv"), std::ios::binary);
        out << L"QuoteManager cache (historical, broker unverified, research only): ";
        if (!cache) out << L"unavailable\n";
        else {
            char buffer[1025]{};
            cache.read(buffer, sizeof buffer);
            const auto count = cache.gcount();
            bool valid = cache.eof() && !cache.bad() && count > 0 && count <= 1024;
            std::wstring row;
            unsigned tabs = 0;
            for (std::streamsize k=0; valid && k<count; ++k) {
                const unsigned char ch = static_cast<unsigned char>(buffer[k]);
                if (ch == '\t') ++tabs;
                else if (ch < 32 || ch > 126) valid=false;
                row.push_back(static_cast<wchar_t>(ch));
            }
            if (valid && tabs == 9 && row.find(L"\tIONQ:xnys\t") == row.find(L'\t'))
                out << L"\nTime\tSymbol\tDataSource\tType\tExchange\tCurrency\tPriceScale\tMinMovement\tBigPointValue\tComparison\n" << row << L"\n";
            else out << L"invalid\n";
        }
    }
    if(!s.rawPayload.empty()) disk=WriteTrackerStatusRawPayload(s,(folder/L"Bridge.txt").wstring(),err);
    out<<L"Bridge payload bytes "<<s.rawPayload.size()<<L" "<<err<<L"\n";
    auto section=[&](const wchar_t* name,const TrackerBridgeSection& x) {
        out<<name<<L" present="<<x.present<<L" ok="<<x.ok<<L" rows="<<x.rows.size()<<L" expected columns="<<x.expectedColumns<<L" "<<x.diagnostic<<L"\n";
    };
    section(L"Accounts",s.accounts); section(L"Open Positions",s.openPositions);
    section(L"Positions History",s.positionHistory); section(L"Recent logs",s.recentLogs); section(L"Monitoring logs",s.monitoringLogs);
    out<<L"Instrument records "<<s.automaticInstruments.size()<<L" Legacy Bridge FX records (ignored by reporting) "<<s.automaticRates.size()<<L"\nNo tab switching. UI samples are unverified. Missing data does not establish absence of orders.\n";
    if(!save(folder/L"SUMMARY.txt",out.str()+L"UI inspection pending\n")) disk=false;
    if (ok && s.processId && s.bridgeVersion >= 197)
    {
        MCBridgeClient bridge;
        std::wstring connection;
        mcbridge::Status status{};
        std::string payload;
        if (bridge.ConnectToProcess(timeout, s.processId, connection) &&
            bridge.Request(mcbridge::Command::CaptureInstrumentResearch, {}, status, payload, connection))
        {
            out << L"Native Bridge research status=" << static_cast<unsigned>(status) << L"\n";
            TrackerStatusSnapshot research;
            research.rawPayload = payload;
            if (!WriteTrackerStatusRawPayload(research, (folder/L"NativeTrackerResearch.txt").wstring(), connection)) disk = false;
        }
        else out << L"Native Bridge research request failed: " << connection << L"\n";
    }
    else out << L"Native Bridge research requires Bridge V197 in the selected MultiCharts process.\n";
    inspectQuoteManager(folder, out, disk);

    if(ok && s.trackerFound && s.trackerSameProcess && s.processId) {
        Found f{}; f.pid=s.processId;
        Windows w{static_cast<DWORD>(s.processId),{}};
        EnumWindows(Collect,reinterpret_cast<LPARAM>(&w));
        for(HWND h:w.handles) EnumChildWindows(h,child,reinterpret_cast<LPARAM>(&f));
        out<<L"Tracker MDI frames "<<f.count<<L"\n";
        if(f.count==1) {
            EnumChildWindows(f.frame,gridChild,reinterpret_cast<LPARAM>(&f));
            out<<L"Native FlexGrid controls "<<f.used<<L" (limit 128)\n";
            Apartment apt;
            ComPtr<IUIAutomation2> a;
            const bool ready=SUCCEEDED(apt.hr) && SUCCEEDED(CoCreateInstance(CLSID_CUIAutomation8,nullptr,CLSCTX_INPROC_SERVER,__uuidof(IUIAutomation2),reinterpret_cast<void**>(&a))) && a && SUCCEEDED(a->put_ConnectionTimeout(400)) && SUCCEEDED(a->put_TransactionTimeout(400));
            if(!ready) out<<L"UI Automation unavailable\n";
            const auto end=GetTickCount64()+30000;
            for(int pass=1;pass>=0;--pass) for(int i=0;i<f.used;++i) {
                HWND h=f.grids[i];
                if((IsWindowVisible(h)?1:0)!=pass) continue;
                DWORD id=0; GetWindowThreadProcessId(h,&id);
                out<<L"Grid "<<i<<L" visible="<<pass<<L" control="<<GetDlgCtrlID(h)<<L"\n";
                if(id!=f.pid || !IsChild(f.frame,h) || !ready || GetTickCount64()>=end) { out<<L"Skipped: changed, unavailable or timed out\n"; continue; }
                std::wostringstream sample;
                inspect(a,h,sample,end);
                out<<sample.str().substr(0,sample.str().find(L'\n'))<<L"\n";
                if(!save(folder/(L"Grid_"+std::to_wstring(i)+L".txt"),sample.str())) disk=false;
            }
        }
        const auto orders=ReadPerformanceOrders(s);
        section(L"Orders (visible UI)",orders);
        if(orders.ok) {
            std::wostringstream values;
            for(const auto& col:mcst::PerformanceOrderColumns()) values<<col<<L"\t";
            for(const auto& row:orders.rows) { values<<L"\n"; for(const auto& cell:row) values<<clean(cell)<<L"\t"; }
            if(!save(folder/L"Orders.txt",values.str())) disk=false;
        }
    } else out<<L"UI scan skipped: Bridge did not verify Tracker and process.\n";
    if(!save(folder/L"SUMMARY.txt",out.str())) disk=false;
    if(reinterpret_cast<INT_PTR>(ShellExecuteW(nullptr,L"open",folder.c_str(),nullptr,nullptr,SW_SHOWNORMAL))<=32 || !disk)
        MessageBoxW(nullptr,folder.wstring().c_str(),L"Instrument Scan - check folder or write failure",MB_ICONWARNING);
}
inline void start(unsigned long timeout) {
    if(running.exchange(true)) { MessageBoxW(nullptr,L"Scan in progress.",L"Instrument Scan",MB_OK); return; }
    try {
        std::thread([timeout] {
            try { run(timeout); }
            catch(...) { MessageBoxW(nullptr,L"Scan incomplete. Check C:\\MCExtras\\InstrumentResearch and write permissions.",L"Instrument Scan",MB_ICONERROR); }
            running=false;
        }).detach();
    } catch(...) { running=false; MessageBoxW(nullptr,L"Cannot start worker.",L"Instrument Scan",MB_ICONERROR); }
}
}

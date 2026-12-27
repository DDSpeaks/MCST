#include <windows.h>
#include <map>
#include <vector>
#include <string>
#include <cassert>
#include <iostream>
constexpr DWORD CP_ACP=0,PROCESS_QUERY_LIMITED_INFORMATION=0x1000,STILL_ACTIVE=259,INVALID_FILE_ATTRIBUTES=0xffffffffu,FILE_ATTRIBUTE_DIRECTORY=16,FILE_ATTRIBUTE_REPARSE_POINT=1024,GENERIC_READ=1,FILE_SHARE_READ=1,FILE_SHARE_WRITE=2,FILE_SHARE_DELETE=4,OPEN_EXISTING=3,ERROR_FILE_NOT_FOUND=2,ERROR_NO_MORE_FILES=18;
constexpr DWORD WS_EX_CLIENTEDGE=1,WS_EX_TOOLWINDOW=2;
struct FILETIME{DWORD dwLowDateTime=0,dwHighDateTime=0;};
struct LARGE_INTEGER{long long QuadPart=0;};
struct WIN32_FIND_DATAW{DWORD dwFileAttributes=0;wchar_t cFileName[260]{};};
static std::map<std::wstring,std::string> files;
static std::map<DWORD,DWORD> live;
static std::vector<std::wstring> found;
static std::size_t nextFound=0;
static std::string readBytes;
static bool folderExists=true;
inline HANDLE OpenProcess(DWORD,BOOL,DWORD pid){return live.count(pid)?reinterpret_cast<HANDLE>(static_cast<std::uintptr_t>(pid)):nullptr;}
inline BOOL GetProcessTimes(HANDLE p,FILETIME* a,FILETIME*,FILETIME*,FILETIME*){auto it=live.find(static_cast<DWORD>(reinterpret_cast<std::uintptr_t>(p)));if(it==live.end())return FALSE;a->dwLowDateTime=it->second;return TRUE;}
inline BOOL GetExitCodeProcess(HANDLE,DWORD* code){*code=STILL_ACTIVE;return TRUE;}
inline DWORD GetFileAttributesW(const wchar_t* path){std::wstring p(path);if(p==L"C:\\MCExtras\\PLTelemetryTest")return folderExists?FILE_ATTRIBUTE_DIRECTORY:INVALID_FILE_ATTRIBUTES;return files.count(p)?FILE_ATTRIBUTE_NORMAL:INVALID_FILE_ATTRIBUTES;}
inline HANDLE PLMockCreateFileW(const wchar_t* path,DWORD access,DWORD,void*,DWORD,DWORD,HANDLE){
    if(access==GENERIC_READ){auto it=files.find(path);if(it==files.end())return INVALID_HANDLE_VALUE;readBytes=it->second;}else mockFile.clear();return reinterpret_cast<HANDLE>(1);
}
#define CreateFileW PLMockCreateFileW
inline BOOL GetFileSizeEx(HANDLE,LARGE_INTEGER* out){out->QuadPart=static_cast<long long>(readBytes.size());return TRUE;}
inline BOOL ReadFile(HANDLE,void* out,DWORD n,DWORD* got,void*){*got=(std::min)(n,static_cast<DWORD>(readBytes.size()));std::copy_n(readBytes.data(),*got,static_cast<char*>(out));return TRUE;}
inline void CopyFound(WIN32_FIND_DATAW* d){d->dwFileAttributes=FILE_ATTRIBUTE_NORMAL;const auto& f=found[nextFound];std::copy(f.begin(),f.end(),d->cFileName);d->cFileName[f.size()]=0;}
inline HANDLE FindFirstFileW(const wchar_t*,WIN32_FIND_DATAW* d){found.clear();nextFound=0;for(auto& x:files)if(x.first.size()>4&&x.first.substr(x.first.size()-4)==L".pl2")found.push_back(x.first.substr(x.first.find_last_of(L'\\')+1));if(found.empty()){mockError=ERROR_FILE_NOT_FOUND;return INVALID_HANDLE_VALUE;}CopyFound(d);return reinterpret_cast<HANDLE>(1);}
inline BOOL FindNextFileW(HANDLE,WIN32_FIND_DATAW* d){if(++nextFound>=found.size()){mockError=ERROR_NO_MORE_FILES;return FALSE;}CopyFound(d);return TRUE;}
inline BOOL FindClose(HANDLE){return TRUE;}
inline BOOL SetWindowTextW(HWND w,const wchar_t* text){w->text=text;return TRUE;}
#include "../MCST.Watchdog/PLTelemetryView.h"
int main(){
    using namespace pltelemetry;
    auto put=[](const std::string& raw){Frame f;assert(Parse(raw,f));auto name=plview::Wide(FileName(f));files[std::wstring(plview::Folder)+L"\\"+name]=raw;};
    mockTickCount=2000;live[100]=1234;
    files[std::wstring(plview::Folder)+L"\\ExpectedCharts.txt"]="TestA\r\nTestB\r\n";
    put(Encode(100,1234,1000,11,"CHART","TestA",{"CHART|1|SPY|NYSE|USD|1|1"}));
    put(Encode(100,1234,1000,12,"CHART","TestB",{"CHART|0|MSFT|NASDAQ|USD|1|1"}));
    put(Encode(100,1234,1000,11,"ACCOUNT","TestA",{"ACCOUNT|4|1|1|12345|0","POSITION|1|SPY|SPY|1|100|2|1","END|4|1|1"}));
    auto report=plview::Report();
    assert(report.find(L"ON 1, OFF 1")!=std::wstring::npos&&report.find(L"COMPLETE (only the specified test roster)")!=std::wstring::npos&&report.find(L"broker symbol SPY")!=std::wstring::npos);
    mockTickCount=2500;put(Encode(100,1234,2500,11,"CHART","TestA",{"CHART|0|SPY|NYSE|USD|1|1"}));
    report=plview::Report();assert(report.find(L"TestA | PID 100 | AppID 11 | ON")!=std::wstring::npos&&report.find(L"TestA | PID 100 | AppID 11 | OFF")!=std::wstring::npos);
    mockTickCount=38000;report=plview::Report();assert(report.find(L"UNKNOWN / INCOMPLETE (not the whole MC population)")!=std::wstring::npos&&report.find(L"stale/exited 3")!=std::wstring::npos);
    mockTickCount=2000;live[100]=1235;report=plview::Report();assert(report.find(L"stale/exited 3")!=std::wstring::npos);
    assert(plview::Export(report));folderExists=false;assert(plview::Report().find(L"No valid telemetry folder")!=std::wstring::npos&&!plview::Export(report));
    std::cout<<"Actual PL telemetry view/read path mocked Win32: complete roster, raw account data, stale and process restart, local export and missing directory: PASS\n";
}

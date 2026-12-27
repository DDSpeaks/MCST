#pragma once
#include "../MCST.Shared/PLTelemetry.h"
#include <windows.h>
#include <string>
#include <sstream>
#include <vector>
#include <set>
#include <algorithm>
#include <tuple>
#include <deque>
#include <map>
namespace plview {
constexpr wchar_t Folder[]=L"C:\\MCExtras\\PLTelemetryTest";
inline std::wstring Wide(const std::string& s){
    if(s.empty())return {};const int n=MultiByteToWideChar(CP_ACP,0,s.data(),static_cast<int>(s.size()),nullptr,0);
    if(n<=0)return L"?";std::wstring w(n,L'\0');if(MultiByteToWideChar(CP_ACP,0,s.data(),static_cast<int>(s.size()),w.data(),n)!=n)return L"?";return w;
}
inline std::uint64_t ProcessBirth(std::uint64_t pid) {
    HANDLE p=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,static_cast<DWORD>(pid));if(!p)return 0;
    FILETIME a{},b{},c{},d{};DWORD exitCode=0;bool ok=GetProcessTimes(p,&a,&b,&c,&d)&&GetExitCodeProcess(p,&exitCode)&&exitCode==STILL_ACTIVE;
    CloseHandle(p);return ok?(static_cast<std::uint64_t>(a.dwHighDateTime)<<32)|a.dwLowDateTime:0;
}
inline bool Read(const std::wstring& path,std::string& out,std::size_t limit=pltelemetry::MaxBytes){
    out.clear();const auto attr=GetFileAttributesW(path.c_str());
    if(attr==INVALID_FILE_ATTRIBUTES||(attr&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)))return false;
    HANDLE h=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(h==INVALID_HANDLE_VALUE)return false;
    LARGE_INTEGER size{};DWORD got=0;bool ok=GetFileSizeEx(h,&size)&&size.QuadPart>0&&static_cast<std::uint64_t>(size.QuadPart)<=limit;
    if(ok){out.resize(static_cast<std::size_t>(size.QuadPart));ok=ReadFile(h,out.data(),static_cast<DWORD>(out.size()),&got,nullptr)&&got==out.size();}
    CloseHandle(h);if(!ok)out.clear();return ok;
}
// Local viewer session history, never a production event log. Reset on a new viewer window.
using ChartIdentity=std::tuple<std::uint64_t,std::uint64_t,std::uint64_t,std::string>;
inline std::map<ChartIdentity,int> observed;
inline std::deque<std::wstring> transitions;
inline const wchar_t* State(int value){return value==1?L"ON":value==0?L"OFF":L"UNKNOWN";}
inline std::wstring ObserveTransitions(const std::vector<pltelemetry::Frame>& frames,std::uint64_t now){
    std::map<ChartIdentity,int> next;
    std::map<std::string,unsigned> labels;
    std::map<std::pair<std::uint64_t,std::uint64_t>,unsigned> ids;
    for(const auto& f:frames){++labels[f.label];++ids[{f.pid,f.app}];}
    for(const auto& f:frames){
        ChartIdentity k{f.pid,f.birth,f.app,f.label};
        next[k]=(labels[f.label]==1&&ids[{f.pid,f.app}]==1)?f.autoState:-1;
    }
    auto append=[&](const ChartIdentity& k,int v){
        std::wostringstream row;row<<L"  uptime "<<now/1000<<L"s | "<<Wide(std::get<3>(k))<<L" | PID "<<std::get<0>(k)<<L" | AppID "<<std::get<2>(k)<<L" | "<<State(v);
        transitions.push_back(row.str());if(transitions.size()>256)transitions.pop_front();
    };
    for(const auto& old:observed)if(!next.count(old.first))append(old.first,-1);
    for(const auto& current:next){const auto previous=observed.find(current.first);if(previous==observed.end()||previous->second!=current.second)append(current.first,current.second);}
    observed=std::move(next);
    std::wstring result=L"\r\nVIEWER SESSION OBSERVATIONS (last 256, captured at refresh; not an exchange/order log)\r\n";
    for(const auto& row:transitions)result+=row+L"\r\n";
    return result;
}
inline std::wstring ReportImpl(){
    std::wostringstream o; o<<L"POWERLANGUAGE TELEMETRY - RESEARCH ONLY\r\n"
      <<L"Refresh every 10 seconds. No order placement, no production monitoring or P/L integration.\r\n"
      <<L"Account balances/positions are raw MC values, not verified broker facts.\r\n"
      <<L"Orders, stop coverage, closed positions and event log: UNKNOWN (not provided by this transport).\r\n\r\n";
    std::wstring folder=Folder;const DWORD attr=GetFileAttributesW(folder.c_str());
    if(attr==INVALID_FILE_ATTRIBUTES||!(attr&FILE_ATTRIBUTE_DIRECTORY)||(attr&FILE_ATTRIBUTE_REPARSE_POINT))return o.str()+L"No valid telemetry folder; start the isolated reporter.\r\n"+ObserveTransitions({},GetTickCount64());
    std::set<std::string> expected; std::string roster;
    bool rosterValid=false;
    if(Read(folder+L"\\ExpectedCharts.txt",roster,8192)){
        rosterValid=true;std::istringstream in(roster);std::string line;
        while(std::getline(in,line)){if(!line.empty()&&line.back()=='\r')line.pop_back();if(line.empty())continue;
            if(!pltelemetry::Label(line)||!expected.insert(line).second||expected.size()>256){rosterValid=false;break;}}
        if(!rosterValid)expected.clear();
    }
    auto now=GetTickCount64();WIN32_FIND_DATAW data{};HANDLE search=FindFirstFileW((folder+L"\\*.pl2").c_str(),&data);
    std::vector<pltelemetry::Frame> charts,accounts;
    unsigned files=0,stale=0,invalid=0;bool scanComplete=true;
    if(search!=INVALID_HANDLE_VALUE){
        do {
            if(++files>pltelemetry::MaxFiles){scanComplete=false;break;}
            if(data.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)){++invalid;continue;}
            std::string bytes;pltelemetry::Frame f;
            if(!Read(folder+L"\\"+data.cFileName,bytes)||!pltelemetry::Parse(bytes,f)||Wide(pltelemetry::FileName(f))!=data.cFileName){++invalid;continue;}
            now=GetTickCount64();if(!pltelemetry::Fresh(f,now,ProcessBirth(f.pid))){++stale;continue;}
            if(f.kind=="CHART")charts.push_back(std::move(f));else accounts.push_back(std::move(f));
        }while(FindNextFileW(search,&data));
        if(scanComplete&&GetLastError()!=ERROR_NO_MORE_FILES)scanComplete=false;FindClose(search);
    }else if(GetLastError()!=ERROR_FILE_NOT_FOUND)scanComplete=false;
    now=GetTickCount64();auto sort=[](const auto& a,const auto& b){return std::tie(a.label,a.pid,a.app)<std::tie(b.label,b.pid,b.app);};
    auto expired=[&](const auto& f){if(now<f.tick||now-f.tick>pltelemetry::MaxAgeMs){++stale;return true;}return false;};
    charts.erase(std::remove_if(charts.begin(),charts.end(),expired),charts.end());accounts.erase(std::remove_if(accounts.begin(),accounts.end(),expired),accounts.end());
    std::sort(charts.begin(),charts.end(),sort);std::sort(accounts.begin(),accounts.end(),sort);
    const auto c=pltelemetry::Evaluate(charts,expected,scanComplete&&invalid==0&&rosterValid);
    o<<L"Observed fresh distinct charts: ON "<<c.on<<L", OFF "<<c.off<<L", conflicting/unknown "<<c.unknown<<L"\r\n";
    o<<L"Configured coverage: "<<(c.complete?L"COMPLETE (only the specified test roster)":L"UNKNOWN / INCOMPLETE (not the whole MC population)")<<L"\r\n";
    o<<L"Files checked "<<files<<L"; stale/exited "<<stale<<L"; invalid "<<invalid<<L"; scan "<<(scanComplete?L"complete":L"incomplete")<<L"\r\n";
    if(!expected.empty()){o<<L"Expected labels: ";for(const auto& l:expected)o<<Wide(l)<<L" ";o<<L"\r\n";}
    for(const auto& f:charts){
        const auto& r=f.rows[0];o<<L"\r\nChart "<<Wide(f.label)<<L" | PID "<<f.pid<<L" | AppID "<<f.app<<L" | age "<<(now-f.tick)/1000<<L"s\r\n"
          <<L"  AutoTrading raw: "<<(f.autoState==1?L"ON":f.autoState==0?L"OFF":L"UNKNOWN")<<L" | "<<Wide(r[2])<<L" | "<<Wide(r[3])<<L" | currency "<<Wide(r[4])<<L" | category "<<Wide(r[5])<<L" | point "<<Wide(r[6])<<L"\r\n";
    }
    o<<ObserveTransitions(charts,now);
    o<<L"\r\nACCOUNT / OPEN POSITIONS: "<<accounts.size()<<L" fresh reporter(s); never summed across reporters.\r\n";
    for(const auto& f:accounts){
        const auto& a=f.rows.front();o<<L"\r\nAccount reporter "<<Wide(f.label)<<L" | PID "<<f.pid<<L" | AppID "<<f.app<<L" | age "<<(now-f.tick)/1000<<L"s\r\n"
          <<L"  Account enumeration "<<Wide(a[1])<<L"; selected matches "<<Wide(a[2])<<L"; position count raw "<<Wide(a[3])<<L"; equity raw "<<Wide(a[4])<<L"; net worth raw "<<Wide(a[5])<<L"\r\n"
          <<L"  Structural snapshot: "<<(f.accountComplete?L"complete; broker verification still required":L"UNKNOWN / INCOMPLETE")<<L"\r\n";
        for(std::size_t i=1;i+1<f.rows.size();++i){const auto& r=f.rows[i];o<<L"  "<<Wide(r[1])<<L": "<<Wide(r[2])<<L" | broker symbol "<<Wide(r[3])<<L" | qty "<<Wide(r[4])<<L" | avg "<<Wide(r[5])<<L" | P/L "<<Wide(r[6])<<L" | stable "<<Wide(r[7])<<L"\r\n";}
    }
    o<<L"\r\nAccount identifiers intentionally omitted. Raw rows can be stale during broker initialization even if frame is fresh.\r\n";
    auto report=o.str();if(report.size()>500000){report.resize(500000);report+=L"\r\nReport detail truncated; coverage is for research only.\r\n";}return report;
}
inline std::wstring Report(){try{return ReportImpl();}catch(...){return L"POWERLANGUAGE TELEMETRY - UNKNOWN; local research read failed.";}}
inline bool Export(const std::wstring& report){
    const std::wstring path=std::wstring(Folder)+L"\\PLTelemetryReport.txt";
    const auto attr=GetFileAttributesW(Folder);if(attr==INVALID_FILE_ATTRIBUTES||!(attr&FILE_ATTRIBUTE_DIRECTORY)||(attr&FILE_ATTRIBUTE_REPARSE_POINT))return false;
    const auto previous=GetFileAttributesW(path.c_str());
    if(previous!=INVALID_FILE_ATTRIBUTES&&(previous&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)))return false;
    HANDLE f=CreateFileW(path.c_str(),GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);if(f==INVALID_HANDLE_VALUE)return false;
    DWORD got=0;const wchar_t bom=0xfeff;const DWORD n=static_cast<DWORD>(report.size()*sizeof(wchar_t));
    bool ok=WriteFile(f,&bom,sizeof(bom),&got,nullptr)&&got==sizeof(bom)&&WriteFile(f,report.data(),n,&got,nullptr)&&got==n;CloseHandle(f);return ok;
}
inline HWND window=nullptr;
inline LRESULT CALLBACK Proc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
    switch(msg){
    case WM_CREATE:{
        auto edit=CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",L"",WS_CHILD|WS_VISIBLE|ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL|WS_VSCROLL|WS_HSCROLL|ES_AUTOHSCROLL,0,0,1,1,hwnd,reinterpret_cast<HMENU>(1),nullptr,nullptr);
        SendMessageW(edit,WM_SETFONT,reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)),TRUE);
        SendMessageW(edit,EM_SETLIMITTEXT,1000000,0);
        CreateWindowW(L"BUTTON",L"Refresh",WS_CHILD|WS_VISIBLE,8,8,100,26,hwnd,reinterpret_cast<HMENU>(2),nullptr,nullptr);
        CreateWindowW(L"BUTTON",L"Save local report",WS_CHILD|WS_VISIBLE,116,8,160,26,hwnd,reinterpret_cast<HMENU>(3),nullptr,nullptr);
        SetTimer(hwnd,1,10000,nullptr);SetWindowTextW(edit,Report().c_str());return 0;
    }
    case WM_SIZE:{RECT r{};GetClientRect(hwnd,&r);MoveWindow(GetDlgItem(hwnd,1),8,42,std::max(1L,r.right-16),std::max(1L,r.bottom-50),TRUE);return 0;}
    case WM_TIMER: if(wp==1){SetWindowTextW(GetDlgItem(hwnd,1),Report().c_str());return 0;}break;
    case WM_COMMAND:
        if(LOWORD(wp)==2){SetWindowTextW(GetDlgItem(hwnd,1),Report().c_str());return 0;}
        if(LOWORD(wp)==3){const auto report=Report();SetWindowTextW(GetDlgItem(hwnd,1),report.c_str());
            MessageBoxW(hwnd,Export(report)?L"Saved C:\\MCExtras\\PLTelemetryTest\\PLTelemetryReport.txt":L"Could not save report.",L"PL Telemetry",MB_OK);return 0;}
        break;
    case WM_DESTROY:KillTimer(hwnd,1);window=nullptr;return 0;
    }
    return DefWindowProcW(hwnd,msg,wp,lp);
}
inline void Show(HWND owner){
    if(window&&IsWindow(window)){ShowWindow(window,SW_SHOWNORMAL);SetForegroundWindow(window);return;}
    observed.clear();transitions.clear();
    WNDCLASSW cls{};cls.lpfnWndProc=Proc;cls.hInstance=GetModuleHandleW(nullptr);cls.lpszClassName=L"MCSTPLTelemetryResearchWindow";cls.hCursor=LoadCursorW(nullptr,IDC_ARROW);cls.hbrBackground=reinterpret_cast<HBRUSH>(COLOR_WINDOW+1);
    RegisterClassW(&cls);window=CreateWindowExW(WS_EX_TOOLWINDOW,cls.lpszClassName,L"MCST Watchdog - PowerLanguage telemetry (test)",WS_OVERLAPPEDWINDOW|WS_VISIBLE,CW_USEDEFAULT,CW_USEDEFAULT,1000,700,owner,nullptr,cls.hInstance,nullptr);
    if(!window)MessageBoxW(owner,L"Could not open the PL telemetry window.",L"PL Telemetry",MB_OK|MB_ICONERROR);
}
}

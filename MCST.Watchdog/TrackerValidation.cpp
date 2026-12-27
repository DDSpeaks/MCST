#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include "TrackerValidation.h"
#include "../MCST.TrackerBridge/MCBridgeClient.h"
#include "../MCST.Shared/TrackerValidationPolicy.h"
#include <algorithm>
#include <memory>
#include <string>
#include <thread>
#include <sstream>
#include <array>
#include <cstring>
#include <limits>
#include <iterator>
#include <commdlg.h>
#include "../MCST.Shared/TrackerValidationUiPolicy.h"

namespace {
constexpr UINT kCompleted = WM_APP + 226;
constexpr UINT_PTR kWatch = 1;
constexpr int kPid=6101, kStart=6102, kPage=6103, kRead=6104, kRows=6105,
    kSample=6106, kCompared=6107, kConfirm=6108, kSave=6109, kCopy=6110,
    kClose=6111, kProgress=6112, kOutput=6113, kExport=6114, kReason=6115, kFeedback=6116, kTrial=6117, kOrdersSample=6118, kBatch=6119;
struct Completion {
    bool transport=false;
    mcbridge::Status status=mcbridge::Status::InternalError;
    std::string payload;
    std::wstring diagnostic;
    mcbridge::Command command=mcbridge::Command::Ping;
};
struct State {
    MCBridgeClient client;
    std::thread worker;
    std::array<unsigned,4> phase{};
    std::array<std::wstring,4> displays;
    std::wstring audit;
    bool auditTruncated=false;
    std::array<mcst::TrackerPageComparison,4> comparisons;
    unsigned selectedPage=0, bridgeBuild=0;
    unsigned batchMode=0, batchPage=0, batchStep=0; // 1=samples, 2=full tables; zero=idle
    unsigned ordersPhase=0;
    mcst::TrackerPageComparison ordersComparison;
    std::wstring ordersDisplay, candidateReceipt;
    bool rendering=false;
    std::wstring pendingCopy;
    unsigned copyAttempts=0;
    HFONT font=nullptr;
    HFONT mono=nullptr;
    unsigned long pid=0;
    bool busy=false, connected=false, saved=false, closing=false, cancelling=false, researchOnly=false, nativeTrial=false;
    ULONGLONG started=0, timeout=25000;
};
std::wstring Wide(const std::string& value) {
    if(value.empty()) return {};
    const int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,value.data(),static_cast<int>(value.size()),nullptr,0);
    if(n<=0) return L"[invalid UTF-8 response]";
    std::wstring out(static_cast<std::size_t>(n),L'\0');
    MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,value.data(),static_cast<int>(value.size()),out.data(),n);
    return out;
}
std::string Utf8(const std::wstring& value) {
    if(value.empty())return {};
    const int n=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,value.data(),static_cast<int>(value.size()),nullptr,0,nullptr,nullptr);
    if(n<=0)return {};
    std::string out(static_cast<std::size_t>(n),'\0');
    WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,value.data(),static_cast<int>(value.size()),out.data(),n,nullptr,nullptr);
    return out;
}
std::wstring Text(HWND w,int id) {
    HWND control=GetDlgItem(w,id);const int n=GetWindowTextLengthW(control);
    std::wstring text(static_cast<std::size_t>(n)+1,L'\0');GetWindowTextW(control,text.data(),n+1);text.resize(n);return text;
}
unsigned Page(HWND w) { const auto n=SendDlgItemMessageW(w,kPage,CB_GETCURSEL,0,0);return n>=0&&n<5?static_cast<unsigned>(n):0; }
unsigned Phase(const State& s,unsigned page){return page==4?s.ordersPhase:s.phase[page];}
mcst::TrackerPageComparison& Comparison(State& s,unsigned page){return page==4?s.ordersComparison:s.comparisons[page];}
const mcst::TrackerPageComparison& Comparison(const State& s,unsigned page){return page==4?s.ordersComparison:s.comparisons[page];}
std::wstring& PageDisplay(State& s,unsigned page){return page==4?s.ordersDisplay:s.displays[page];}
const std::wstring& PageDisplay(const State& s,unsigned page){return page==4?s.ordersDisplay:s.displays[page];}
bool CandidateReady(const State& s){
    return s.nativeTrial&&s.bridgeBuild==210&&s.ordersPhase==4&&s.ordersComparison.fullRead&&
        mcst::TrackerSaveProblem(s.phase,s.comparisons,s.connected,s.busy,s.saved,s.cancelling).empty();
}
void RememberForm(HWND w,State& s) {
    if(s.rendering)return;
    auto& page=Comparison(s,s.selectedPage);
    page.observedRows=Utf8(Text(w,kRows));
    page.compared=SendDlgItemMessageW(w,kCompared,BM_GETCHECK,0,0)==BST_CHECKED;
}
void ShowForm(HWND w,State& s,unsigned page) {
    s.rendering=true;s.selectedPage=page;
    SetDlgItemTextW(w,kRows,Wide(Comparison(s,page).observedRows).c_str());
    const auto& reference=Comparison(s,page).reference;
    SetDlgItemTextW(w,kSample,Wide(mcst::ValidationEscape(reference)).c_str());
    SendDlgItemMessageW(w,kCompared,BM_SETCHECK,Comparison(s,page).compared?BST_CHECKED:BST_UNCHECKED,0);
    s.rendering=false;
}
void Feedback(HWND w,State& s,const std::wstring& text) {
    SetDlgItemTextW(w,kFeedback,text.c_str());
    s.audit+=L"\r\n[UI] "+text+L"\r\n";
    if(s.audit.size()>16*1024*1024){s.audit.erase(0,s.audit.size()-16*1024*1024);s.auditTruncated=true;}
}
void Update(HWND w,State& s) {
    const unsigned phase=Phase(s,Page(w));
    const bool available=s.connected&&!s.busy&&!s.saved&&!s.cancelling;
    EnableWindow(GetDlgItem(w,kStart),!s.busy&&!s.saved);
    EnableWindow(GetDlgItem(w,kTrial),!s.busy&&!s.saved);
    EnableWindow(GetDlgItem(w,kOrdersSample),s.nativeTrial&&s.bridgeBuild==210&&available&&s.ordersPhase<3&&std::any_of(s.phase.begin(),s.phase.end(),[](unsigned p){return p>=2;}));
    const bool samplesReady=std::all_of(s.phase.begin(),s.phase.end(),[](unsigned p){return p>=2;});
    const bool fullPending=s.ordersPhase==2||std::any_of(s.phase.begin(),s.phase.end(),[](unsigned p){return p==2;});
    EnableWindow(GetDlgItem(w,kBatch),s.nativeTrial&&s.bridgeBuild==210&&available&&(!samplesReady||fullPending||s.ordersPhase<2));
    SetDlgItemTextW(w,kBatch,samplesReady&&s.ordersPhase>=2?L"Read all remaining tables...":L"Run all paper samples...");
    SetDlgItemTextW(w,kOrdersSample,s.ordersPhase>=3?L"Orders read complete":s.ordersPhase==2?L"Read full Orders...":L"Orders research sample");
    EnableWindow(GetDlgItem(w,kPid),!s.busy&&!s.saved);
    EnableWindow(GetDlgItem(w,kPage),!s.busy&&!s.saved&&!s.researchOnly);
    EnableWindow(GetDlgItem(w,kRead),available&&Page(w)<4&&phase<3);
    const wchar_t* labels[]={L"1. Read one cell",L"2. Read one row",L"3. Read full table",L"Compare with MC",L"Page compared"};
    SetDlgItemTextW(w,kRead,Page(w)==4?L"Use Orders button":labels[(std::min)(phase,4u)]);
    EnableWindow(GetDlgItem(w,kRows),available&&phase==3&&(Page(w)<4||s.nativeTrial));
    EnableWindow(GetDlgItem(w,kSample),TRUE);
    EnableWindow(GetDlgItem(w,kCompared),available&&phase==3&&(Page(w)<4||s.nativeTrial));
    EnableWindow(GetDlgItem(w,kConfirm),available&&phase==3&&(Page(w)<4||s.nativeTrial));
    const auto blocker=mcst::TrackerSaveProblem(s.phase,s.comparisons,s.connected,s.busy,s.saved,s.cancelling);
    EnableWindow(GetDlgItem(w,kSave),s.nativeTrial?CandidateReady(s):blocker.empty());
    SetDlgItemTextW(w,kSave,s.nativeTrial?L"Recheck candidate (report)":L"Recheck and save profile");
    std::string reason=s.researchOnly?"RESEARCH ONLY: Save results. Automated layout candidates do not authorize native calls.":s.nativeTrial?"GUARDED PAPER TRIAL: compare all five pages; then recheck candidate. Production profile saving prohibited.":blocker.empty()?"READY: all four pages confirmed. Click Recheck and save profile.":blocker;
    if(available&&phase==3) {
        reason += " | This page: returned " + std::to_string(Comparison(s,Page(w)).expectedRows) + " non-empty rows. ";
        const auto problem=mcst::TrackerConfirmProblem(phase,Comparison(s,Page(w)));
        reason += problem.empty()?"Ready to Confirm this page.":problem;
    }
    SetDlgItemTextW(w,kReason,Wide(reason).c_str());
    SetDlgItemTextW(w,kClose,s.busy?L"Cancel request":L"Close");
    if(!s.busy) {
        std::wstring progress=L"PID "+std::to_wstring(s.pid)+L"  |  Accounts "+Wide(mcst::TrackerPhaseName(s.phase[0]))+L"  |  Positions "+Wide(mcst::TrackerPhaseName(s.phase[1]))+L"  |  Logs "+Wide(mcst::TrackerPhaseName(s.phase[2]))+L"  |  History "+Wide(mcst::TrackerPhaseName(s.phase[3]));
        if(s.saved)progress+=L"  |  PROFILE SAVED";
        else if(s.researchOnly)progress+=L"  |  RESEARCH ONLY";
        else if(s.nativeTrial)progress+=L"  |  Orders "+Wide(mcst::TrackerPhaseName(s.ordersPhase))+L"  |  PAPER TRIAL";
        else if(!s.connected)progress+=L"  |  Start preflight";
        SetDlgItemTextW(w,kProgress,progress.c_str());
    }
}
void Layout(HWND w) {
    RECT r{};GetClientRect(w,&r);const int width=static_cast<int>(r.right),height=static_cast<int>(r.bottom);
    MoveWindow(GetDlgItem(w,kProgress),16,118,width-32,36,TRUE);
    const int bottom=(std::max)(330,height-326);
    MoveWindow(GetDlgItem(w,kOutput),16,160,width-32,(std::max)(170,bottom-172),TRUE);
    MoveWindow(GetDlgItem(w,6201),16,bottom,230,22,TRUE);
    MoveWindow(GetDlgItem(w,kRows),250,bottom-3,90,26,TRUE);
    MoveWindow(GetDlgItem(w,6202),16,bottom+34,230,22,TRUE);
    MoveWindow(GetDlgItem(w,kSample),250,bottom+31,width-266,26,TRUE);
    MoveWindow(GetDlgItem(w,kCompared),16,bottom+66,width-32,34,TRUE);
    MoveWindow(GetDlgItem(w,kReason),16,bottom+104,width-32,60,TRUE);
    MoveWindow(GetDlgItem(w,kConfirm),16,bottom+170,180,32,TRUE);
    MoveWindow(GetDlgItem(w,kSave),208,bottom+170,240,32,TRUE);
    MoveWindow(GetDlgItem(w,kBatch),460,bottom+170,300,32,TRUE);
    MoveWindow(GetDlgItem(w,kCopy),16,bottom+210,130,32,TRUE);
    MoveWindow(GetDlgItem(w,kExport),158,bottom+210,150,32,TRUE);
    MoveWindow(GetDlgItem(w,kClose),width-166,bottom+210,150,32,TRUE);
    MoveWindow(GetDlgItem(w,kFeedback),16,bottom+250,width-32,64,TRUE);
}
std::wstring Report(HWND w,const State& s) {
    std::wostringstream out;
    out<<L"MCST-Watchdog 1.22.89 Tracker validation results\r\nPID: "<<s.pid<<L"\r\n";
    out<<Wide(mcst::TrackerSaveProblem(s.phase,s.comparisons,s.connected,s.busy,s.saved,s.cancelling))<<L"\r\n";
    if(s.nativeTrial)out<<L"RESEARCH ONLY: returned rows are non-empty slot observations; no production profile authorized.\r\n";
    for(unsigned p=0;p<(s.nativeTrial||!s.ordersDisplay.empty()?5u:4u);++p) {
        const auto& comparison=Comparison(s,p);
        out<<Wide(mcst::TrackerPageName(p))<<L": "
           <<(s.researchOnly?L"research only":Wide(mcst::TrackerPhaseName(Phase(s,p))))
           <<L"; full_read="<<(!s.researchOnly&&comparison.fullRead)
           <<L"; returned_rows="<<(!s.researchOnly&&comparison.fullRead?std::to_wstring(comparison.expectedRows):L"UNKNOWN")
           <<L"; observed_rows="<<(comparison.observedRows.empty()?L"UNKNOWN":Wide(comparison.observedRows))<<L"\r\n";
    }
    for(unsigned p=0;p<(s.nativeTrial||!s.ordersDisplay.empty()?5u:4u);++p)
        out<<L"\r\nLAST PAGE RESULT: "<<Wide(mcst::TrackerPageName(p))<<L"\r\n"<<PageDisplay(s,p)<<L"\r\n";
    if(!s.candidateReceipt.empty())out<<L"\r\nCANDIDATE RECHECK RESULT\r\n"<<s.candidateReceipt<<L"\r\n";
    if(s.auditTruncated)out<<L"\r\nOldest history was trimmed to the memory limit; cached page results are included above.\r\n";
    out<<L"\r\nCURRENT DISPLAY\r\n"<<Text(w,kOutput)<<L"\r\nSESSION HISTORY\r\n"<<s.audit;
    return out.str();
}
// Retry a busy clipboard on the existing timer; never block the UI with Sleep.
bool TryCopy(HWND w,State& s) {
    if(s.pendingCopy.empty())return true;
    ++s.copyAttempts;
    if(!OpenClipboard(w)) {
        if(s.copyAttempts<8)return false;
        const auto error=GetLastError();s.pendingCopy.clear();
        Feedback(w,s,L"Copy failed: clipboard remained busy (Windows error "+std::to_wstring(error)+L"). Use Save results... instead.");return true;
    }
    const auto bytes=(s.pendingCopy.size()+1)*sizeof(wchar_t);
    HGLOBAL memory=GlobalAlloc(GMEM_MOVEABLE,bytes);bool ok=false;DWORD error=0;
    if(memory) {
        void* target=GlobalLock(memory);
        if(target) {
            std::memcpy(target,s.pendingCopy.c_str(),bytes);GlobalUnlock(memory);
            if(EmptyClipboard()&&SetClipboardData(CF_UNICODETEXT,memory)) {ok=true;memory=nullptr;}
            else error=GetLastError();
        } else error=GetLastError();
        if(memory)GlobalFree(memory);
    } else error=GetLastError();
    CloseClipboard();s.pendingCopy.clear();
    Feedback(w,s,ok?L"Results copied to the clipboard. Paste them into the conversation.":
        L"Copy failed (Windows error "+std::to_wstring(error)+L"). Use Save results... instead.");
    return true;
}
void SaveResults(HWND w,State& s) {
    const auto report=Utf8(Report(w,s));
    std::array<wchar_t,32768> path{};
    const wchar_t initial[]=L"MCST-Tracker-Validation-1.22.89.txt";
    std::copy(std::begin(initial),std::end(initial),path.begin());
    OPENFILENAMEW dialog{};dialog.lStructSize=sizeof(dialog);dialog.hwndOwner=w;
    dialog.lpstrFilter=L"Text files (*.txt)\0*.txt\0All files\0*.*\0\0";
    dialog.lpstrInitialDir=L"C:\\MCExtras";
    dialog.lpstrFile=path.data();dialog.nMaxFile=static_cast<DWORD>(path.size());dialog.lpstrDefExt=L"txt";
    dialog.Flags=OFN_OVERWRITEPROMPT|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
    if(!GetSaveFileNameW(&dialog)) {
        const auto error=CommDlgExtendedError();
        Feedback(w,s,error?L"Save dialog failed (error "+std::to_wstring(error)+L").":L"Save cancelled; no results file written.");return;
    }
    HANDLE file=CreateFileW(path.data(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE) {Feedback(w,s,L"Cannot create results file (Windows error "+std::to_wstring(GetLastError())+L").");return;}
    const std::string bytes="\xEF\xBB\xBF"+report;DWORD written=0;
    bool ok=WriteFile(file,bytes.data(),static_cast<DWORD>(bytes.size()),&written,nullptr)&&written==bytes.size();
    DWORD error=ok?0:(written<bytes.size()?DWORD{29}:GetLastError());
    if(ok&&!FlushFileBuffers(file)){ok=false;error=GetLastError();}
    if(!CloseHandle(file)&&ok){ok=false;error=GetLastError();}
    Feedback(w,s,ok?L"Results saved: "+std::wstring(path.data()):L"Results file write failed or incomplete (Windows error "+std::to_wstring(error)+L"). Try another location.");
}
void Cancel(HWND w,State& s) {
    if(!s.busy){DestroyWindow(w);return;}
    s.cancelling=true;
    s.batchMode=0;
    if(s.worker.joinable())CancelSynchronousIo(s.worker.native_handle());
    SetDlgItemTextW(w,kProgress,L"Cancelling the pipe wait. A call already running in MC cannot be forcibly undone.");
    Update(w,s);
}
void Send(HWND w,State& s,mcbridge::Command command,std::string payload) {
    if(s.busy||s.saved)return;
    if(s.worker.joinable())s.worker.join();
    s.busy=true;s.cancelling=false;s.started=GetTickCount64();
    s.timeout=payload=="RECHECK_MAPPED_CANDIDATE"?720000:payload=="ORDERS_FULL"?210000:command==mcbridge::Command::CommitTrackerValidation?560000:150000;
    Update(w,s);
    const std::wstring waiting=L"Waiting for the selected MC process... (timeout "+std::to_wstring(s.timeout/1000)+L" seconds)";
    SetDlgItemTextW(w,kProgress,waiting.c_str());
    const auto pid=s.pid;
    s.worker=std::thread([w,&s,command,payload,pid]{
        auto result=std::make_unique<Completion>();result->command=command;
        try {
            if(command==mcbridge::Command::BeginTrackerValidation) {
                s.client.Disconnect();
                if(!s.client.ConnectToProcess(4000,pid,result->diagnostic)) {
                    if(PostMessageW(w,kCompleted,0,reinterpret_cast<LPARAM>(result.get())))result.release();
                    return;
                }
            }
            result->transport=s.client.Request(command,payload,result->status,result->payload,result->diagnostic);
        } catch(...) { result->diagnostic=L"Tracker test request raised a C++ exception"; }
        if(!PostMessageW(w,kCompleted,0,reinterpret_cast<LPARAM>(result.get())))return;
        result.release();
    });
}
// Only explicit user action can start these queues. Each request remains bounded
// and uses the existing per-page native authorization and transport.
void BatchNext(HWND w,State& s) {
    if(!s.batchMode||!s.nativeTrial||s.bridgeBuild!=210||!s.connected||s.cancelling||s.closing){s.batchMode=0;return;}
    const unsigned target=s.batchMode==1?2:3;
    for(unsigned page=0;page<4;++page){
        if(s.phase[page]>=target)continue;
        if(s.batchMode==2&&s.phase[page]!=2){s.batchMode=0;Feedback(w,s,L"Full run stopped: missing reviewed sample.");return;}
        s.batchPage=page;s.batchStep=s.phase[page]+1;
        Send(w,s,mcbridge::Command::ReadTrackerValidationStep,std::to_string(page)+"\t"+std::to_string(s.batchStep));
        return;
    }
    if(s.batchMode==1&&s.ordersPhase<2){
        s.batchPage=4;s.batchStep=2;
        Send(w,s,mcbridge::Command::ReadTrackerValidationStep,"ORDERS_SAMPLE");return;
    }
    if(s.batchMode==2&&s.ordersPhase==2){
        s.batchPage=4;s.batchStep=3;
        Send(w,s,mcbridge::Command::ReadTrackerValidationStep,"ORDERS_FULL");return;
    }
    const auto finished=s.batchMode;s.batchMode=0;
    Feedback(w,s,finished==1?L"All paper samples collected. Review each page and Orders in the report before starting full tables."
        :L"Full table requests finished. Counts are non-empty slot observations, not independently confirmed actual rows. Compare with MC and save results.");
    Update(w,s);
}
void Apply(HWND w,State& s,const Completion& completion) {
    const bool ok=completion.transport&&completion.status==mcbridge::Status::Ok;
    const auto lines=mcst::ValidationSplit(completion.payload,'\n');
    bool marker=false,end=false,phases=false,active=false,activeSeen=false,bridgeSeen=false,trialSeen=false,ordersSeen=false;
    std::wstring message=completion.diagnostic;
    std::wostringstream display;
    int responsePage=-1;
    std::size_t renderedRows=0,returnedRows=0;
    bool completeTable=false;std::string reference;
    for(const auto& line:lines) {
        const auto fields=mcst::ValidationSplit(line);
        if(fields.empty())continue;
        if(line=="MCST_TRACKER_VALIDATION_V1"){marker=true;continue;}
        if(line=="END"){end=true;continue;}
        if(fields[0]=="PHASES"&&fields.size()==5) {
            phases=true;
            for(unsigned i=0;i<4;++i) {std::size_t n=0;if(!mcst::ValidationUnsigned(fields[i+1],n)||n>4){phases=false;break;}s.phase[i]=static_cast<unsigned>(n);}
        }
        if(fields[0]=="ACTIVE"&&fields.size()==2) { activeSeen=true; active=fields[1]=="1"; }
        if(fields[0]=="BRIDGE"&&fields.size()==2){std::size_t n=0;if(mcst::ValidationUnsigned(fields[1],n,100000)){s.bridgeBuild=static_cast<unsigned>(n);bridgeSeen=true;}}
        if(fields[0]=="NATIVE_TRIAL"&&fields.size()==2){trialSeen=true;s.nativeTrial=fields[1]=="1";}
        if(fields[0]=="ORDERS_PHASE"&&fields.size()==2){std::size_t n=0;if(mcst::ValidationUnsigned(fields[1],n)&&n<=4){s.ordersPhase=static_cast<unsigned>(n);ordersSeen=true;}}
        if(fields[0]=="PID"&&fields.size()==2) {std::size_t n=0;if(mcst::ValidationUnsigned(fields[1],n,(std::numeric_limits<DWORD>::max)()))s.pid=static_cast<unsigned long>(n);}
        if(fields[0]=="PAGE"&&fields.size()==2) {std::size_t n=0;if(mcst::ValidationUnsigned(fields[1],n)&&n<5)responsePage=static_cast<int>(n);}
        if(fields[0]=="MESSAGE"&&fields.size()==2) {std::string decoded;if(mcst::ValidationUnescape(fields[1],decoded))message=Wide(decoded);}
        if(fields[0]=="ROWS"&&fields.size()==2)mcst::ValidationUnsigned(fields[1],returnedRows);
        if(fields[0]=="COMPLETE"&&fields.size()==2)completeTable=fields[1]=="1";
        if(fields[0]=="SAMPLE"&&fields.size()==2)mcst::ValidationUnescape(fields[1],reference);
        if(fields[0]=="ROW") {
            display<<L"Non-empty row "<<++renderedRows<<L": ";
            for(std::size_t i=1;i<fields.size();++i) {std::string decoded;mcst::ValidationUnescape(fields[i],decoded);if(i>1)display<<L" | ";display<<Wide(decoded);}
            display<<L"\r\n";
        } else if(fields.size()==2&&fields[0]!="MESSAGE"&&fields[0]!="PID"&&fields[0]!="PAGE") {
            std::string decoded;mcst::ValidationUnescape(fields[1],decoded);
            display<<Wide(fields[0])<<L": "<<Wide(decoded)<<L"\r\n";
        }
    }
    const bool valid=marker&&end&&phases&&activeSeen;
    // Do not advance a queue on an unrelated/stale response or missing phase.
    bool batchAccepted=false;
    if(s.batchMode&&valid&&ok&&active&&bridgeSeen&&trialSeen&&s.nativeTrial&&s.bridgeBuild==210&&!s.cancelling&&completion.command==mcbridge::Command::ReadTrackerValidationStep){
        batchAccepted=responsePage==static_cast<int>(s.batchPage)&&(s.batchPage!=4||ordersSeen)&&
            Phase(s,s.batchPage)==s.batchStep&&(s.batchStep!=3||completeTable);
    }
    if(s.cancelling||!completion.transport||!valid) {
        s.connected=false;s.researchOnly=false;s.nativeTrial=false;s.client.Disconnect();s.phase={};s.ordersPhase=0;
        if(s.cancelling)message=L"Request wait cancelled or timed out. Start preflight again. If Save was in progress, its result may be uncertain: inspect/reload the profile before retrying.";
        else if(!valid&&completion.transport)message=L"Unexpected response. This wizard needs Bridge V210 for unknown-build research in the selected MC process. "+Wide(completion.payload);
    } else {
        if(completion.command==mcbridge::Command::BeginTrackerValidation) {
            s.connected=ok&&active;
            s.researchOnly=ok&&!active;
            if(s.researchOnly)s.client.Disconnect();
        }
        if(completion.command==mcbridge::Command::CommitTrackerValidation&&ok) {
            s.saved=true;s.connected=false;s.client.Disconnect();
        }
        if(!s.saved)s.connected=active; // Input mismatches may be corrected; failed native reads invalidate the session.
    }
    std::wstring shown=message+L"\r\n\r\n"+display.str();
    if(ok&&valid&&(message.rfind(L"CANDIDATE_REPEAT_STABLE",0)==0||message.rfind(L"CANDIDATE_CHANGED_OR_UNSTABLE",0)==0))s.candidateReceipt=shown;
    if(responsePage>=0) {
        PageDisplay(s,static_cast<unsigned>(responsePage))=shown;
        if(ok&&completeTable&&Phase(s,static_cast<unsigned>(responsePage))==3) {
            auto& comparison=Comparison(s,static_cast<unsigned>(responsePage));
            comparison=mcst::TrackerPageComparison{};
            comparison.expectedRows=returnedRows;comparison.reference=reference;comparison.fullRead=true;
        }
        SendDlgItemMessageW(w,kPage,CB_SETCURSEL,static_cast<WPARAM>(responsePage),0);
    } else if(completion.command==mcbridge::Command::ConfirmTrackerValidationPage&&ok) {
        shown=message+L"\r\n\r\n"+PageDisplay(s,Page(w));
    }
    SendDlgItemMessageW(w,kOutput,EM_SETLIMITTEXT,16*1024*1024,0);
    SetDlgItemTextW(w,kOutput,shown.c_str());
    s.audit+=L"\r\n--- "+std::to_wstring(static_cast<unsigned>(completion.command))+L" ---\r\n"+shown;
    if(s.audit.size()>16*1024*1024){s.audit.erase(0,s.audit.size()-16*1024*1024);s.auditTruncated=true;}
    ShowForm(w,s,Page(w));
    Update(w,s);
    Feedback(w,s,s.researchOnly?L"Research results available. Save results; native data reads and profile activation remain blocked.":(ok?(message.rfind(L"CANDIDATE_CHANGED_OR_UNSTABLE",0)==0?L"NOT STABLE: ":L"OK: "):L"NOT ACCEPTED: ")+message);
    if(s.batchMode){
        if(!batchAccepted||!s.connected||!s.nativeTrial||s.closing){s.batchMode=0;Feedback(w,s,L"Automatic paper run stopped on rejected or unexpected evidence. Save the report; no further native reads.");Update(w,s);}
        else BatchNext(w,s);
    }
}
LRESULT CALLBACK Proc(HWND w,UINT m,WPARAM wp,LPARAM lp) {
    auto* s=reinterpret_cast<State*>(GetWindowLongPtrW(w,GWLP_USERDATA));
    if(m==WM_NCCREATE) {s=static_cast<State*>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams);SetWindowLongPtrW(w,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(s));}
    if(!s)return DefWindowProcW(w,m,wp,lp);
    switch(m) {
    case WM_CREATE: {
        const auto add=[&](const wchar_t* type,const wchar_t* text,int id,int x,int y,int width,int height,DWORD style=0) {
            HWND c=CreateWindowW(type,text,WS_CHILD|WS_VISIBLE|style,x,y,width,height,w,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),nullptr,nullptr);
            SendMessageW(c,WM_SETFONT,reinterpret_cast<WPARAM>(s->font),TRUE);return c;
        };
        add(L"STATIC",L"Tracker validation in your test environment - no live trading. Reads run in MC; no trading state is toggled.",6200,16,12,910,26);
        add(L"STATIC",L"MC PID (0 = first Bridge):",6203,16,47,200,24);
        add(L"EDIT",std::to_wstring(s->pid).c_str(),kPid,220,43,110,26,WS_BORDER|ES_NUMBER|WS_TABSTOP);
        add(L"BUTTON",L"Start / restart preflight",kStart,346,42,230,30,BS_PUSHBUTTON|WS_TABSTOP);
        add(L"BUTTON",L"Guarded paper trial...",kTrial,590,42,280,30,BS_PUSHBUTTON|WS_TABSTOP);
        add(L"STATIC",L"Page:",6204,16,85,60,24);
        add(L"COMBOBOX",L"",kPage,80,81,240,200,CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP);
        for(const auto* text:{L"Accounts",L"Open Positions",L"Recent Logs",L"Position History",L"Orders (paper research)"})SendDlgItemMessageW(w,kPage,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(text));
        SendDlgItemMessageW(w,kPage,CB_SETCURSEL,0,0);
        add(L"BUTTON",L"1. Read one cell",kRead,346,80,230,30,BS_PUSHBUTTON|WS_TABSTOP);
        add(L"BUTTON",L"Orders research sample",kOrdersSample,590,80,280,30,BS_PUSHBUTTON|WS_TABSTOP);
        add(L"STATIC",L"",kProgress,16,118,900,26);
        HWND output=add(L"EDIT",L"Start preflight. Unknown builds return read-only research evidence. Supported builds: read one cell, one row and the full table on each page.\r\n\r\nCompare every returned row/column with the same MC instance.\r\nEnter the observed non-empty row count. The reference cell is supplied automatically; compare it with MC.\r\nAn empty page needs explicit empty confirmation; at least one page must contain data.\r\n\r\nIn a guarded paper trial use Run all paper samples..., review them, then Read all remaining tables... . Use Save results... to export. Research never saves a production profile.",kOutput,16,148,900,340,WS_BORDER|WS_VSCROLL|WS_HSCROLL|ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL|ES_AUTOHSCROLL);
        SendMessageW(output,EM_SETLIMITTEXT,1024*1024,0);SendMessageW(output,WM_SETFONT,reinterpret_cast<WPARAM>(s->mono),TRUE);
        add(L"STATIC",L"Non-empty rows observed in MC:",6201,16,500,230,22);
        add(L"EDIT",L"",kRows,250,497,90,26,WS_BORDER|ES_NUMBER|WS_TABSTOP);
        add(L"STATIC",L"Reference cell (compare with MC):",6202,16,534,230,22);
        add(L"EDIT",L"",kSample,250,531,650,26,WS_BORDER|ES_AUTOHSCROLL|ES_READONLY|WS_TABSTOP);
        add(L"BUTTON",L"I compared ALL returned rows and columns with MC (including headers/footers if returned); empty means actually empty.",kCompared,16,566,900,24,BS_AUTOCHECKBOX|WS_TABSTOP);
        add(L"BUTTON",L"Confirm this page",kConfirm,16,602,180,32,BS_PUSHBUTTON|WS_TABSTOP);
        add(L"BUTTON",L"Recheck and save profile",kSave,208,602,205,32,BS_PUSHBUTTON|WS_TABSTOP);
        add(L"BUTTON",L"Run all paper samples...",kBatch,460,602,300,32,BS_PUSHBUTTON|WS_TABSTOP);
        add(L"BUTTON",L"Copy results",kCopy,425,602,130,32,BS_PUSHBUTTON|WS_TABSTOP);
        add(L"BUTTON",L"Save results...",kExport,565,602,150,32,BS_PUSHBUTTON|WS_TABSTOP);
        add(L"STATIC",L"",kReason,16,640,900,60);
        add(L"STATIC",L"",kFeedback,16,700,900,64);
        add(L"BUTTON",L"Close",kClose,750,602,150,32,BS_PUSHBUTTON|WS_TABSTOP);
        SetTimer(w,kWatch,250,nullptr);Layout(w);Update(w,*s);return 0;
    }
    case WM_SIZE: Layout(w);return 0;
    case WM_GETMINMAXINFO: {
        auto* info=reinterpret_cast<MINMAXINFO*>(lp);info->ptMinTrackSize.x=960;info->ptMinTrackSize.y=800;return 0;
    }
    case WM_TIMER:
        TryCopy(w,*s);
        if(s->busy&&(s->cancelling||GetTickCount64()-s->started>s->timeout))Cancel(w,*s);
        else if(s->busy) {
            const std::wstring status=L"Reading on the MC UI thread in small chunks. Elapsed "+std::to_wstring((GetTickCount64()-s->started)/1000)+L" s / request limit "+std::to_wstring(s->timeout/1000)+L" s. You may cancel.";
            SetDlgItemTextW(w,kProgress,status.c_str());
        }
        return 0;
    case kCompleted: {
        std::unique_ptr<Completion> result(reinterpret_cast<Completion*>(lp));
        if(s->worker.joinable())s->worker.join();
        s->busy=false;
        Apply(w,*s,*result);
        if(s->closing)DestroyWindow(w);
        return 0;
    }
    case WM_COMMAND: {
        const auto id=LOWORD(wp);
        if(id==kPage&&HIWORD(wp)==CBN_SELCHANGE) {
            if(s->researchOnly)return 0;
            RememberForm(w,*s);ShowForm(w,*s,Page(w));
            SetDlgItemTextW(w,kOutput,PageDisplay(*s,Page(w)).c_str());Update(w,*s);return 0;
        }
        if(id==kClose){if(s->busy)Cancel(w,*s);else DestroyWindow(w);return 0;}
        if(id==kCopy&&HIWORD(wp)==BN_CLICKED){RememberForm(w,*s);s->pendingCopy=Report(w,*s);s->copyAttempts=0;Feedback(w,*s,L"Copying results...");TryCopy(w,*s);return 0;}
        if(id==kExport&&HIWORD(wp)==BN_CLICKED){RememberForm(w,*s);SaveResults(w,*s);return 0;}
        if((id==kRows&&HIWORD(wp)==EN_CHANGE)||(id==kCompared&&HIWORD(wp)==BN_CLICKED)) {
            if(!s->rendering){RememberForm(w,*s);Update(w,*s);}return 0;
        }
        if(s->busy)return 0;
        if(id==kStart||id==kTrial) {
            if(id==kTrial&&MessageBoxW(w,L"Only the exact current MC image is eligible. This invokes an undocumented getter exclusively in your isolated paper MC; it could crash/hang MC. Do not use any MC with live orders. No profile will be saved. Proceed?",L"Confirm isolated paper trial",MB_YESNO|MB_ICONQUESTION)!=IDYES)return 0;
            if(s->connected&&MessageBoxW(w,L"Restart discards the current page confirmations. Continue?",L"Restart Tracker test",MB_YESNO|MB_ICONQUESTION)!=IDYES)return 0;
            BOOL valid=FALSE;const UINT pid=GetDlgItemInt(w,kPid,&valid,FALSE);
            if(!valid||(id==kTrial&&!pid)){MessageBoxW(w,L"Enter the explicit PID of your isolated paper MC for a guarded trial. Zero is permitted only for passive preflight.",L"Tracker validation",MB_OK);return 0;}
            s->pid=pid;s->phase={};s->displays={};s->comparisons={};s->connected=false;s->researchOnly=false;s->nativeTrial=false;s->batchMode=0;s->ordersPhase=0;s->ordersComparison={};s->ordersDisplay.clear();s->candidateReceipt.clear();s->bridgeBuild=0;
            SetDlgItemTextW(w,kRows,L"");SetDlgItemTextW(w,kSample,L"");
            SendDlgItemMessageW(w,kCompared,BM_SETCHECK,BST_UNCHECKED,0);
            Send(w,*s,mcbridge::Command::BeginTrackerValidation,id==kTrial?"TEST_HOST_NO_LIVE_MAPPED_TRIAL":"TEST_HOST_NO_LIVE");return 0;
        }
        if(id==kBatch){
            if(!s->nativeTrial||s->bridgeBuild!=210||!s->connected||s->saved||s->cancelling)return 0;
            const bool ready=std::all_of(s->phase.begin(),s->phase.end(),[](unsigned p){return p>=2;});
            if(ready&&s->ordersPhase>=2){
                if(MessageBoxW(w,L"Have you checked every paper sample against MC, including Orders? Continue only in the isolated no-live-orders test. Full scans may take several minutes; stop if data disagrees. No profile will be saved.",L"Confirm sample comparison",MB_YESNO|MB_ICONQUESTION)!=IDYES)return 0;
                s->batchMode=2;
            }else{
                if(MessageBoxW(w,L"Run one-cell and one-row samples on all four pages, then the bounded Orders sample. Undocumented getter risk remains: isolated paper MC only. Stop on any error. Proceed?",L"Confirm all paper samples",MB_YESNO|MB_ICONQUESTION)!=IDYES)return 0;
                s->batchMode=1;
            }
            BatchNext(w,*s);return 0;
        }
        if(id==kOrdersSample){
            if(!s->nativeTrial||s->bridgeBuild!=210||!s->connected||s->ordersPhase>=3)return 0;
            if(s->ordersPhase==2&&MessageBoxW(w,L"Compare the Orders sample with the isolated paper MC first. Read all allocated Orders slots now?",L"Confirm Orders sample",MB_YESNO|MB_ICONQUESTION)!=IDYES)return 0;
            Send(w,*s,mcbridge::Command::ReadTrackerValidationStep,s->ordersPhase==2?"ORDERS_FULL":"ORDERS_SAMPLE");return 0;
        }
        if(id==kRead) {
            if(!s->connected||s->researchOnly)return 0;
            const auto page=Page(w);if(page>=4)return 0;
            Send(w,*s,mcbridge::Command::ReadTrackerValidationStep,std::to_string(page)+"\t"+std::to_string(s->phase[page]+1));return 0;
        }
        if(id==kConfirm) {
            if(!s->connected||s->researchOnly)return 0;
            RememberForm(w,*s);const auto page=Page(w);if(page==4&&!s->nativeTrial)return 0;
            const auto problem=mcst::TrackerConfirmProblem(Phase(*s,page),Comparison(*s,page));
            if(!problem.empty()){Feedback(w,*s,L"Confirm not sent: "+Wide(problem));Update(w,*s);return 0;}
            const auto& comparison=Comparison(*s,page);
            const auto payload=std::to_string(page)+"\t"+comparison.observedRows+"\tALL_CELLS_COMPARED\t"+mcst::ValidationEscape(comparison.reference);
            Send(w,*s,mcbridge::Command::ConfirmTrackerValidationPage,payload);return 0;
        }
        if(id==kSave){
            if(s->nativeTrial){
                if(!CandidateReady(*s))return 0;
                if(MessageBoxW(w,L"Repeat all five complete reads in the isolated paper MC. This may take several minutes. Only an evidence report is produced; no profile is written.",L"Recheck candidate",MB_YESNO|MB_ICONQUESTION)!=IDYES)return 0;
                s->candidateReceipt.clear();Send(w,*s,mcbridge::Command::ReadTrackerValidationStep,"RECHECK_MAPPED_CANDIDATE");return 0;
            }
            const auto problem=mcst::TrackerSaveProblem(s->phase,s->comparisons,s->connected,s->busy,s->saved,s->cancelling);
            if(!problem.empty()){Feedback(w,*s,Wide(problem));return 0;}
            Send(w,*s,mcbridge::Command::CommitTrackerValidation,"SAVE_CONFIRMED_PROFILE");return 0;
        }
        break;
    }
    case WM_CLOSE:
        if(s->busy){s->closing=true;Cancel(w,*s);}else DestroyWindow(w);return 0;
    case WM_DESTROY: KillTimer(w,kWatch);return 0;
    }
    return DefWindowProcW(w,m,wp,lp);
}
}

bool OpenTrackerValidation(HWND owner,unsigned long preferredProcessId) {
    constexpr wchar_t name[]=L"MCSTGuidedTrackerValidation";
    WNDCLASSW wc{};wc.lpfnWndProc=Proc;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=name;
    wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.hbrBackground=reinterpret_cast<HBRUSH>(COLOR_WINDOW+1);
    if(!RegisterClassW(&wc)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return false;
    State state;state.pid=preferredProcessId;
    state.font=CreateFontW(-14,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
    state.mono=CreateFontW(-14,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,FIXED_PITCH,L"Consolas");
    HWND w=CreateWindowExW(WS_EX_DLGMODALFRAME,name,L"Test Tracker - guided functional validation 1.22.89",WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,CW_USEDEFAULT,1060,860,owner,nullptr,GetModuleHandleW(nullptr),&state);
    if(!w){DeleteObject(state.font);DeleteObject(state.mono);return false;}
    EnableWindow(owner,FALSE);ShowWindow(w,SW_SHOW);UpdateWindow(w);
    MSG msg{};int messageResult=1;
    while(IsWindow(w)&&(messageResult=static_cast<int>(GetMessageW(&msg,nullptr,0,0)))>0)
        if(!IsDialogMessageW(w,&msg)){TranslateMessage(&msg);DispatchMessageW(&msg);}
    if(state.worker.joinable()){CancelSynchronousIo(state.worker.native_handle());state.worker.join();}
    state.client.Disconnect();if(IsWindow(w))DestroyWindow(w);
    DeleteObject(state.font);DeleteObject(state.mono);EnableWindow(owner,TRUE);SetForegroundWindow(owner);
    if(messageResult==0)PostQuitMessage(static_cast<int>(msg.wParam));
    return state.saved;
}

// Linux-only component harness of the actual UI implementation. Win32 and transport are mocked.
#include "../MCST.Watchdog/TrackerValidation.cpp"
#include <iostream>
#include <stdexcept>
std::string lastRequest;
mcbridge::Command lastCommand=mcbridge::Command::Ping;
MCBridgeClient::~MCBridgeClient()=default;
void MCBridgeClient::Disconnect(){}
bool MCBridgeClient::ConnectToProcess(DWORD,DWORD,std::wstring&){return false;}
bool MCBridgeClient::Request(mcbridge::Command command,const std::string& request,mcbridge::Status&,std::string&,std::wstring&){lastCommand=command;lastRequest=request;return false;}
int main(){
 const auto check=[](bool ok,const char* why){if(!ok)throw std::runtime_error(why);};
 MockWindow window;State s;window.user=reinterpret_cast<LONG_PTR>(&s);
 Proc(&window,WM_CREATE,0,0);s.connected=true;
 check(!GetDlgItem(&window,kSave)->enabled,"Save initially enabled");
 for(unsigned page=0;page<4;++page){
  const std::string rows=page==1?"0":"2";
  s.phase[page]=3;
  Completion c;c.transport=true;c.status=mcbridge::Status::Ok;c.command=mcbridge::Command::ReadTrackerValidationStep;
  c.payload="MCST_TRACKER_VALIDATION_V1\nPID\t123\nBRIDGE\t195\nACTIVE\t1\nMESSAGE\tfull read\nPHASES";
  for(auto phase:s.phase)c.payload+="\t"+std::to_string(phase);
  c.payload+="\nPAGE\t"+std::to_string(page)+"\nROWS\t"+rows+"\nCOMPLETE\t1\nSAMPLE\t"+(page==1?"":"sample\\twith\\ncontrols")+"\nEND\n";
  Apply(&window,s,c);
  check(s.comparisons[page].fullRead,"Apply lost full read evidence");
  check(GetDlgItem(&window,kReason)->text.find(L"returned "+std::wstring(rows.begin(),rows.end()))!=std::wstring::npos,"Expected row count not visible");
  SetDlgItemTextW(&window,kRows,std::wstring(rows.begin(),rows.end()).c_str());
  SendDlgItemMessageW(&window,kCompared,BM_SETCHECK,BST_CHECKED,0);RememberForm(&window,s);
  // Switch away and back using the actual event handler; retain count and checkbox.
  SendDlgItemMessageW(&window,kPage,CB_SETCURSEL,(page+1)%4,0);
  Proc(&window,WM_COMMAND,static_cast<WPARAM>(kPage)|(static_cast<WPARAM>(CBN_SELCHANGE)<<16),0);
  SendDlgItemMessageW(&window,kPage,CB_SETCURSEL,page,0);
  Proc(&window,WM_COMMAND,static_cast<WPARAM>(kPage)|(static_cast<WPARAM>(CBN_SELCHANGE)<<16),0);
  check(Utf8(Text(&window,kRows))==rows&&s.comparisons[page].compared,"Switching page erased form");
  check(mcst::TrackerConfirmProblem(s.phase[page],s.comparisons[page]).empty(),"Correct form rejected");
  if(page==0) {
   Proc(&window,WM_COMMAND,kConfirm,0);if(s.worker.joinable())s.worker.join();s.busy=false;
   check(lastCommand==mcbridge::Command::ConfirmTrackerValidationPage&&lastRequest=="0\t2\tALL_CELLS_COMPARED\tsample\\twith\\ncontrols","Confirm event did not send exact stored reference");
  }
  // A backend rejection must not erase the user's count or comparison.
  c.command=mcbridge::Command::ConfirmTrackerValidationPage;c.status=mcbridge::Status::ExtractorCallFailed;
  c.payload="MCST_TRACKER_VALIDATION_V1\nPID\t123\nACTIVE\t1\nMESSAGE\trow count mismatch\nPHASES";
  for(auto phase:s.phase)c.payload+="\t"+std::to_string(phase);
  c.payload+="\nEND\n";Apply(&window,s,c);
  check(s.comparisons[page].observedRows==rows&&s.comparisons[page].compared,"Rejected Confirm erased form");
  c.status=mcbridge::Status::Ok;s.phase[page]=4;
  c.payload="MCST_TRACKER_VALIDATION_V1\nACTIVE\t1\nMESSAGE\tPage CONFIRMED\nPHASES";
  for(auto phase:s.phase)c.payload+="\t"+std::to_string(phase);
  c.payload+="\nEND\n";Apply(&window,s,c);
 }
 check(GetDlgItem(&window,kSave)->enabled,"Three confirmed pages including empty Positions did not enable Save");
 Layout(&window);
 check(GetDlgItem(&window,kExport)->y>GetDlgItem(&window,kConfirm)->y,"Export overlaps Confirm row");
 s.pendingCopy=Report(&window,s);s.copyAttempts=0;mockClipboardBusy=2;
 check(!TryCopy(&window,s)&&!TryCopy(&window,s)&&TryCopy(&window,s),"Clipboard retry failed");
 check(mockClipboard.find(L"SESSION HISTORY")!=std::wstring::npos,"Clipboard omitted report");
 check(GetDlgItem(&window,kFeedback)->text.find(L"Results copied")!=std::wstring::npos,"Missing copy success feedback");
 s.pendingCopy=Report(&window,s);s.copyAttempts=0;mockClipboardBusy=100;
 for(unsigned i=0;i<8;++i)TryCopy(&window,s);
 check(s.pendingCopy.empty()&&GetDlgItem(&window,kFeedback)->text.find(L"Copy failed")!=std::wstring::npos,"Busy clipboard failed silently");
 mockClipboardBusy=0;mockClipboardSetFail=true;s.pendingCopy=Report(&window,s);s.copyAttempts=0;TryCopy(&window,s);
 check(GetDlgItem(&window,kFeedback)->text.find(L"Copy failed")!=std::wstring::npos,"SetClipboardData failure hidden");
 mockGlobalAllocFail=true;mockClipboardSetFail=false;s.pendingCopy=Report(&window,s);s.copyAttempts=0;TryCopy(&window,s);
 check(GetDlgItem(&window,kFeedback)->text.find(L"Copy failed")!=std::wstring::npos,"Allocation failure hidden");mockGlobalAllocFail=false;
 mockFileCreateFail=true;SaveResults(&window,s);
 check(GetDlgItem(&window,kFeedback)->text.find(L"Cannot create results file")!=std::wstring::npos,"Create file failure hidden");mockFileCreateFail=false;
 SaveResults(&window,s);
 check(mockFile.substr(0,3)=="\xEF\xBB\xBF"&&mockFile.find("CONFIRMED")!=std::string::npos,"Results file omitted confirmation state");
 check(GetDlgItem(&window,kFeedback)->text.find(L"Results saved:")!=std::wstring::npos,"Missing file success feedback");
 mockFilePartial=true;SaveResults(&window,s);
 check(GetDlgItem(&window,kFeedback)->text.find(L"failed or incomplete")!=std::wstring::npos,"Partial file reported as saved");
 mockDialog=false;SaveResults(&window,s);
 check(GetDlgItem(&window,kFeedback)->text.find(L"Save cancelled")!=std::wstring::npos,"Cancelled file dialog reported success");
 Proc(&window,WM_COMMAND,kSave,0);if(s.worker.joinable())s.worker.join();s.busy=false;
 check(lastCommand==mcbridge::Command::CommitTrackerValidation&&lastRequest=="SAVE_CONFIRMED_PROFILE","Save event did not send Commit");
 Completion saved;saved.transport=true;saved.status=mcbridge::Status::Ok;saved.command=mcbridge::Command::CommitTrackerValidation;
 saved.payload="MCST_TRACKER_VALIDATION_V1\nACTIVE\t0\nMESSAGE\tPROFILE_SAVED: mock-path\nPHASES\t4\t4\t4\t4\nEND\n";
 Apply(&window,s,saved);
 check(s.saved&&!GetDlgItem(&window,kSave)->enabled&&GetDlgItem(&window,kReason)->text.find(L"PROFILE SAVED")!=std::wstring::npos,"Commit success not retained or repeat enabled");
 mockClipboardSetFail=false;s.pendingCopy=Report(&window,s);s.copyAttempts=0;TryCopy(&window,s);
 check(mockClipboard.find(L"PROFILE_SAVED")!=std::wstring::npos,"Copy after profile save lost result");
 // Unknown-build result is successful research, never successful validation.
 s.saved=false;s.connected=false;s.phase={};s.comparisons={};
 Completion research;research.transport=true;research.status=mcbridge::Status::Ok;
 research.command=mcbridge::Command::BeginTrackerValidation;
 research.payload="MCST_TRACKER_VALIDATION_V1\nACTIVE\t0\nMESSAGE\tRESEARCH ONLY: new build\nPHASES\t0\t0\t0\t0\nEND\n";
 Apply(&window,s,research);
 check(s.researchOnly&&!s.connected&&!GetDlgItem(&window,kRead)->enabled&&!GetDlgItem(&window,kConfirm)->enabled&&!GetDlgItem(&window,kSave)->enabled,"Research incorrectly authorized a native read or profile save");
 check(GetDlgItem(&window,kReason)->text.find(L"RESEARCH ONLY")!=std::wstring::npos&&Report(&window,s).find(L"RESEARCH ONLY: new build")!=std::wstring::npos,"Research report/status missing");
 check(Report(&window,s).find(L"returned_rows=UNKNOWN")!=std::wstring::npos&&Report(&window,s).find(L"returned_rows=0")==std::wstring::npos,"Unknown research rows must not display zero");
 const auto before=Text(&window,kOutput);
 Proc(&window,WM_COMMAND,static_cast<WPARAM>(kPage)|(static_cast<WPARAM>(CBN_SELCHANGE)<<16),0);
 check(Text(&window,kOutput)==before,"Research report vanished on page switch");
 // Explicit queue: four pages x two steps, then Orders. No auto-Commit.
 s.phase={};s.comparisons={};s.researchOnly=false;s.connected=true;s.nativeTrial=true;s.bridgeBuild=210;s.ordersPhase=0;s.saved=false;
 Update(&window,s);check(GetDlgItem(&window,kBatch)->enabled,"V210 batch disabled");
 Proc(&window,WM_COMMAND,kBatch,0);
 auto waitRequest=[&]{if(s.worker.joinable())s.worker.join();s.busy=false;};
 auto completeBatch=[&](unsigned page,unsigned step,bool ok=true){
  Completion c;c.transport=true;c.status=ok?mcbridge::Status::Ok:mcbridge::Status::ExtractorCallFailed;c.command=mcbridge::Command::ReadTrackerValidationStep;
  c.payload="MCST_TRACKER_VALIDATION_V1\nBRIDGE\t210\nACTIVE\t1\nNATIVE_TRIAL\t1\nMESSAGE\tsample\nPHASES";
  auto phases=s.phase;if(page<4&&ok)phases[page]=step;
  for(auto phase:phases)c.payload+="\t"+std::to_string(phase);
  c.payload+="\nORDERS_PHASE\t"+std::to_string(page==4&&ok?step:s.ordersPhase)+"\nPAGE\t"+std::to_string(page)+"\nROWS\t1\nCOMPLETE\t"+std::string(step==3?"1":"0")+"\nSAMPLE\tsample\nEND\n";
  Apply(&window,s,c);
 };
 for(unsigned page=0;page<4;++page)for(unsigned step=1;step<=2;++step){
  waitRequest();check(lastRequest==std::to_string(page)+"\t"+std::to_string(step),"Batch sent wrong page or step");
  completeBatch(page,step);
 }
 waitRequest();check(lastRequest=="ORDERS_SAMPLE","Batch omitted Orders");completeBatch(4,2);
 check(!s.batchMode&&s.ordersPhase>=2&&!s.busy&&!GetDlgItem(&window,kSave)->enabled,"Sample queue did not halt for review");
 Proc(&window,WM_COMMAND,kBatch,0);
 for(unsigned page=0;page<4;++page){
  waitRequest();check(lastRequest==std::to_string(page)+"\t3","Full batch sent wrong page");
  completeBatch(page,3);
 }
 waitRequest();check(lastRequest=="ORDERS_FULL","Full batch omitted Orders");completeBatch(4,3);
 check(!s.batchMode&&!s.busy&&!GetDlgItem(&window,kSave)->enabled,"Full batch did not halt or enabled commit");
 check(s.ordersComparison.fullRead&&s.ordersPhase==3&&Page(&window)==4,"Orders data not retained");
 SetDlgItemTextW(&window,kRows,L"1");SendDlgItemMessageW(&window,kCompared,BM_SETCHECK,BST_CHECKED,0);RememberForm(&window,s);
 Proc(&window,WM_COMMAND,kConfirm,0);waitRequest();check(lastRequest=="4\t1\tALL_CELLS_COMPARED\tsample","Orders confirmation request wrong");
 s.ordersPhase=4;for(unsigned i=0;i<4;++i)s.phase[i]=4;
 Update(&window,s);check(GetDlgItem(&window,kSave)->enabled,"All five confirmed did not enable candidate recheck");
 Proc(&window,WM_COMMAND,kSave,0);waitRequest();check(lastCommand==mcbridge::Command::ReadTrackerValidationStep&&lastRequest=="RECHECK_MAPPED_CANDIDATE","Candidate recheck used wrong command");
 s.phase={};s.ordersPhase=0;Update(&window,s);Proc(&window,WM_COMMAND,kBatch,0);
 waitRequest();completeBatch(0,1,false);
 check(!s.batchMode&&!s.busy,"Rejected batch response advanced queue");
 s.phase={};s.ordersPhase=0;Update(&window,s);Proc(&window,WM_COMMAND,kBatch,0);
 waitRequest();completeBatch(1,1);
 check(!s.batchMode&&!s.busy,"Unrelated page response advanced queue");
 s.phase={};s.bridgeBuild=206;Update(&window,s);
 check(!GetDlgItem(&window,kBatch)->enabled,"Old bridge allowed new batch");
 if(mockClipboardMemory)GlobalFree(mockClipboardMemory);
 std::cout<<"Actual Tracker UI component tests passed (Win32/clipboard/file dialogs mocked).\n";
}

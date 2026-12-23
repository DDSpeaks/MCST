#define main RunClosedComponentTests
#include "TradingPerformanceHarness.cpp"
#undef main
int main(){
 const auto check=[](bool ok,const char* why){if(!ok)throw std::runtime_error(why);};
 mockLoadLibrary=true;preferenceIni.clear();historyRows.clear();performanceSampleRows.clear();scopeCatalog.clear();firstRows.clear();lastRows.clear();
 mockProcAddresses={{"sqlite3_open16",reinterpret_cast<void*>(mockOpen)},{"sqlite3_close",reinterpret_cast<void*>(mockClose)},{"sqlite3_exec",reinterpret_cast<void*>(mockExec)},{"sqlite3_prepare_v2",reinterpret_cast<void*>(mockPrepare)},{"sqlite3_bind_text16",reinterpret_cast<void*>(mockBind)},{"sqlite3_step",reinterpret_cast<void*>(mockStep)},{"sqlite3_finalize",reinterpret_cast<void*>(mockFinalize)},{"sqlite3_column_text16",reinterpret_cast<void*>(mockColumn)}};
 mockLocalTime.wYear=2026;mockLocalTime.wMonth=12;mockLocalTime.wDay=23;mockLocalTime.wHour=18;mockLocalTime.wMinute=0;
 TrackerStatusSnapshot snapshot;snapshot.processId=10;snapshot.openPositions.ok=snapshot.accounts.ok=true;
 snapshot.openPositions.present=true;snapshot.openPositions.expectedColumns=8;
 snapshot.accounts.rows={{L"Broker",L"T1",L"USD 1000",L"USD 1000"}};
 const std::vector<std::wstring> a={L"Broker",L"T1",L"A",L"Long",L"10",L"4.037",L"USD -3.26",now()};
 auto b=a;b[2]=L"B";b[6]=L"USD 1.00";
 snapshot.openPositions.rows={a,b};
 historyRows={{L"Broker",L"T1",L"2026-12-23",L"2026-12-23 17:00",L"CLOSED",L"Flat",L"0",L"0",L"USD -71.24",L"1"}};
 MockWindow panel;panel.visible=true;openWindow=&panel;OpenPerformanceProc(&panel,WM_CREATE,0,0);
 TrackerBridgeSection orders;
 const auto poll=[&](const wchar_t* source){snapshot.capturedUtc=source;snapshot.openPositions.declaredRows=snapshot.openPositions.rows.size();mockTickCount+=2000;CollectOpenPerformance(snapshot,orders);openSelection={L"Broker",L"T1",L"USD"};RefreshOpenView(&panel,true);};
 poll(L"1");check(openTableRows.size()==2&&openView.current.Complete()&&openView.current.cents==-226,"Initial live positions missing");
 const auto stored=performanceSampleRows;
 snapshot.openPositions.ok=false;snapshot.openPositions.rows.clear();++mockLocalTime.wMinute;poll(L"2");
 check(openTableRows.size()==2&&openView.current.cents==-226&&openView.displayStale&&!openView.stop.Available(),"Failed read erased positions or kept live totals");
 check(openView.positions[0].stale&&openView.positions[0].currentKnown&&openStatus.find(L"last confirmed")!=std::wstring::npos,"Retained position not visibly stale");
 check(performanceSampleRows==stored,"Failed read wrote a history sample");
 check(BuildOpenPrintDocument().find(L"(stale)")!=std::wstring::npos&&BuildOpenPrintDocument().find(L"STALE VALUES")!=std::wstring::npos,"Print omitted last-known/stale state");
 check(BuildAccountSummary(historyRows,openSelection,L"2026-12-01",L"2026-12-23")[1][L"USD"].cents==-7350&&DisplayOpenView(openSelection).displayStale,"History display lost last-known value or staleness");
 snapshot.openPositions.ok=true;poll(L"3");
 check(openTableRows.size()==2&&openView.displayStale&&openView.current.Available()&&performanceSampleRows==stored,"Single empty read erased positions or stored zero");
 snapshot.openPositions.rows={a,b};poll(L"4");
 check(openTableRows.size()==2&&openView.current.Complete()&&!openView.positions[0].stale,"Recovery did not return live state");
 snapshot.openPositions.rows={b};++mockLocalTime.wMinute;const auto beforePartial=performanceSampleRows;poll(L"5");
 check(openTableRows.size()==2&&openView.displayStale&&openView.current.Available()&&performanceSampleRows==beforePartial,"Partial disappearance not protected");
 for(int i=0;i<5;++i)RefreshOpenView(&panel,true);
 check(openTableRows.size()==2,"UI repaint counted as another broker read");
 poll(L"5");check(openTableRows.size()==2,"Repeated source stamp confirmed deletion");
 poll(L"6");check(openTableRows.size()==1&&openView.current.Complete()&&openView.current.cents==100,"Confirmed partial close did not settle");
 snapshot.openPositions.rows.clear();++mockLocalTime.wMinute;const auto beforeEmpty=performanceSampleRows;poll(L"7");
 check(openTableRows.size()==1&&openView.displayStale&&openView.current.Available()&&performanceSampleRows==beforeEmpty,"First close candidate stored zero");
 poll(L"8");check(openTableRows.empty()&&openView.current.Complete()&&openView.current.cents==0,"Confirmed flat account was not cleared");
 check(performanceSampleRows.size()==beforeEmpty.size()+1,"Confirmed flat did not store a valid zero sample");
 snapshot.openPositions.rows={a};poll(L"9");
 const auto beforeExpiry=performanceSampleRows;mockTickCount+=60001;RefreshOpenView(&panel,true);
 check(openTableRows.size()==1&&openView.positions[0].stale&&openView.displayStale&&openView.current.cents==-326&&performanceSampleRows==beforeExpiry,"Expired source shown as live or erased");
 poll(L"10");check(openView.current.Complete()&&!openView.positions[0].stale,"Expired-source recovery failed");
 snapshot.processId=11;snapshot.openPositions.rows.clear();poll(L"11");poll(L"12");
 check(openTableRows.size()==1&&openView.displayStale&&openView.current.Available(),"Other MC process erased the position");
 snapshot.processId=10;snapshot.accounts.rows={{L"Broker",L"T2",L"USD 1000",L"USD 1000"}};poll(L"13");poll(L"14");
 check(openTableRows.size()==1&&openView.displayStale&&openView.current.Available(),"Other account erased the position");
 snapshot.accounts.rows={{L"Broker",L"T1",L"USD 1000",L"USD 1000"}};snapshot.openPositions.rows={a};poll(L"15");
 snapshot.openPositions.rows={a,a};const auto beforeDuplicate=performanceSampleRows;poll(L"16");
 check(openTableRows.size()==1&&openView.positions[0].stale&&openView.displayStale&&openView.current.Available()&&performanceSampleRows==beforeDuplicate,"Duplicate read overwrote retained display or history");
 // Stop-scenario numbers also stay visible, explicitly stale, during a position read outage.
 snapshot.openPositions.rows={a};snapshot.openPositions.rows[0][5]=L"4.00";
 check(SavePerformanceInstrumentTerms(L"Broker",L"T1",L"A",L"USD",L"1"),"Terms save failed");
 orders.ok=true;orders.rows={{L"Broker",L"T1",L"A",L"Sell",L"Stop",L"Working",L"10",L"3.50",L"stop1",L""}};
 poll(L"17");check(openView.stop.Complete()&&openView.stop.cents==-500,"Live stop fixture failed");
 const auto beforeStopFailure=performanceSampleRows;
 const auto logPath=std::filesystem::path(GetApplicationDirectory())/L"TradingData"/L"OpenPositionReads.log";
 check(std::filesystem::exists(logPath),"Read transition log missing");
 {std::ofstream large(logPath,std::ios::binary|std::ios::trunc);large<<std::string(260*1024,'x');}
 snapshot.openPositions.ok=false;snapshot.openPositions.rows.clear();++mockLocalTime.wMinute;poll(L"18");
 check(openView.current.cents==-326&&openView.stop.cents==-500&&openView.displayStale&&openView.positions[0].stopKnown,"Last-known stop/P&L values were hidden");
 check(performanceSampleRows==beforeStopFailure,"Stale stop values saved as new observations");
 check(std::filesystem::exists(logPath.parent_path()/L"OpenPositionReads.previous.log")&&std::filesystem::file_size(logPath)<256*1024,"Diagnostic rotation failed");
 {std::ifstream input(logPath,std::ios::binary);const std::string log((std::istreambuf_iterator<char>(input)),std::istreambuf_iterator<char>());check(log.find("read_ok|accepted|rows|held")!=std::string::npos,"Diagnostic details missing");}
 OpenPerformanceProc(&panel,WM_DESTROY,0,0);std::filesystem::remove_all(GetApplicationDirectory());
 std::cout<<"Actual Open panel continuity: failures, empty/partial drops, UI/source independence, last-known numeric P/L retained and marked stale in current/history/print, confirmed closure, expiry, process/account isolation, duplicates and recovery passed.\n";
}

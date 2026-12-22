// Exercise actual Closed/Open/History panels against the same collected records.
#define main RunClosedPerformanceHarness
#include "TradingPerformanceHarness.cpp"
#undef main
int main() {
 const auto check=[](bool ok,const char* why){if(!ok)throw std::runtime_error(why);};
 mockLoadLibrary=true;preferenceIni.clear();historyRows.clear();performanceSampleRows.clear();scopeCatalog.clear();firstRows.clear();lastRows.clear();
 mockProcAddresses={{"sqlite3_open16",reinterpret_cast<void*>(mockOpen)},{"sqlite3_close",reinterpret_cast<void*>(mockClose)},{"sqlite3_exec",reinterpret_cast<void*>(mockExec)},{"sqlite3_prepare_v2",reinterpret_cast<void*>(mockPrepare)},{"sqlite3_bind_text16",reinterpret_cast<void*>(mockBind)},{"sqlite3_step",reinterpret_cast<void*>(mockStep)},{"sqlite3_finalize",reinterpret_cast<void*>(mockFinalize)},{"sqlite3_column_text16",reinterpret_cast<void*>(mockColumn)}};
 mockLocalTime.wYear=2026;mockLocalTime.wMonth=12;mockLocalTime.wDay=22;mockLocalTime.wHour=22;mockLocalTime.wMinute=14;
 TrackerStatusSnapshot snapshot;snapshot.accounts.ok=snapshot.positionHistory.ok=snapshot.openPositions.ok=true;
 snapshot.accounts.rows={{L"TradeStation",L"T1",L"EUR 1000",L"EUR 1000"}};
 snapshot.positionHistory.rows={
  {L"18/12/2026 18:05",L"TradeStation",L"T1",L"MDAL",L"Flat",L"0",L"0",L"EUR -253.05"},
  {L"22/12/2026 18:00",L"TradeStation",L"T1",L"LOSS",L"Flat",L"0",L"0",L"-$71.24"},
  {L"22/12/2026 18:00",L"Other",L"T1",L"OTHER",L"Flat",L"0",L"0",L"-$999"}};
 snapshot.openPositions.rows={{L"TradeStation",L"T1",L"DBI",L"Long",L"119",L"4.037",L"-$3.26",now()}};
 CollectTradingPerformance(snapshot,L"DMY");CollectOpenPerformance(snapshot,{});
 MockWindow closed;closed.visible=true;window=&closed;InitializeMonthlyPanel(&closed);
 SetDlgItemTextW(&closed,1,L"2026-01-01");SetDlgItemTextW(&closed,2,L"2026-12-22");
 SetDlgItemTextW(&closed,3,L"T1");SetDlgItemTextW(&closed,6,L"TradeStation");report(&closed);
 const auto choose=[&](const std::wstring& currency){
  auto it=std::find_if(chartView.data.series.begin(),chartView.data.series.end(),[&](const auto& s){return s.profile==L"TradeStation"&&s.account==L"T1"&&s.currency==currency;});
  check(it!=chartView.data.series.end(),"Selected chart currency missing");
  SendDlgItemMessageW(&closed,kMonthlySeries,CB_SETCURSEL,it-chartView.data.series.begin(),0);
  proc(&closed,WM_COMMAND,kMonthlySeries|(static_cast<WPARAM>(CBN_SELCHANGE)<<16),0);
 };
 choose(L"EUR");
 auto totals=ClosedSummaryGroups();
 check(totals[0].size()==1&&totals[0].at(L"USD").cents==-7124,"Today's USD loss hidden behind EUR chart");
 check(totals[1].size()==2&&totals[1].at(L"EUR").cents==-25305&&totals[1].at(L"USD").cents==-7124,"Closed MTD hides other currency");
 check(totals[2].size()==2&&totals[2].at(L"USD").cents==-7124,"Selected account range hides other currency");
 check(chartView.tableRows.size()==1&&chartView.buckets.back().cents==-25305,"Currency-scoped EUR chart/table changed");
 mockDrawTexts.clear();mockColoredText.clear();PaintMonthlyPanel(&closed,reinterpret_cast<HDC>(1));
 check(std::count(mockDrawTexts.begin(),mockDrawTexts.end(),L"-71.24 USD")==3,"Closed painted cards omit USD loss");
 check(std::find(mockColoredText.begin(),mockColoredText.end(),std::make_pair(std::wstring(L"-71.24 USD"),RGB(176,59,53)))!=mockColoredText.end(),"Closed USD loss is not red");
 const auto print=BuildClosedPrintDocument();
 check(print.find(L"-253.05 EUR")!=std::wstring::npos&&print.find(L"-71.24 USD")!=std::wstring::npos&&print.find(L"Selected date range (account)")!=std::wstring::npos,"Closed print does not match cards");
 MockWindow open;open.visible=true;openWindow=&open;OpenPerformanceProc(&open,WM_CREATE,0,0);
 openSelection={L"TradeStation",L"T1",L"USD"};RefreshOpenView(&open,true);
 PerformanceHistoryPreferences prefs;prefs.profile=L"TradeStation";prefs.account=L"T1";prefs.currency=L"EUR";prefs.year=2026;prefs.month=12;
 check(SavePerformanceHistoryPreferences(prefs),"History preferences failed");sharedHistorySelection=prefs;
 MockWindow history;history.visible=true;historyPanel=&history;HistoryPanelProc(&history,WM_CREATE,0,0);
 const auto compare=[&](){
  const auto groups=ClosedSummaryGroups();
  for(const auto& currency:{L"EUR",L"USD"}){
   check(groups[1].at(currency).cents==openMonthGroups.at(currency).cents,"Closed/Open monthly totals differ");
   check(groups[1].at(currency).cents==historyMonthlySummary[0].at(currency).cents,"Closed/History monthly totals differ");
  }
  check(groups[0].at(L"USD").cents==openDayGroups.at(L"USD").cents,"Closed/Open today's loss differs");
 };
 compare();choose(L"USD");compare();
 // The selected chart month/sort survive a refresh after a new realized loss.
 chartView.sortColumn=5;chartView.sortAscending=false;
 snapshot.positionHistory.rows.push_back({L"22/12/2026 19:00",L"TradeStation",L"T1",L"NEWLOSS",L"Flat",L"0",L"0",L"-$10.00"});
 CollectTradingPerformance(snapshot,L"DMY");
 closed.visible=false;SetTradingPerformanceVisible(nullptr,true,RECT{0,0,920,750});
 check(ClosedSummaryGroups()[0].at(L"USD").cents==-8124&&chartView.selectedMonth==L"2026-12"&&chartView.data.series[chartView.series].currency==L"USD","Tab entry retained old history or lost selection");
 check(chartView.tableRows.size()==2&&chartView.sortColumn==5&&!chartView.sortAscending&&chartView.tableCents[chartView.tableOrder.front()]==-1000,"Refresh lost table data or ordering");
 RefreshOpenView(&open,true);ReloadHistoryData(&history);compare();
 monthlyScroll=80;chartView.fullReportVisible=true;
 snapshot.positionHistory.rows.push_back({L"22/12/2026 20:00",L"TradeStation",L"T1",L"MORELOSS",L"Flat",L"0",L"0",L"-$5.00"});
 CollectTradingPerformance(snapshot,L"DMY");mockTickCount+=30001;RefreshVisiblePositions();ReloadHistoryData(&history);compare();
 check(ClosedSummaryGroups()[0].at(L"USD").cents==-8624&&monthlyScroll==80&&chartView.fullReportVisible,"Periodic refresh retained stale totals or lost scroll/report mode");

 // Cards use current date independently of the selected historical chart range.
 choose(L"EUR");SetDlgItemTextW(&closed,1,L"2026-12-18");SetDlgItemTextW(&closed,2,L"2026-12-18");report(&closed);
 totals=ClosedSummaryGroups();
 check(totals[0].at(L"USD").cents==-8624&&totals[2].size()==1&&totals[2].at(L"EUR").cents==-25305,"Current day and historical selected range were mixed");
 OpenPerformanceProc(&open,WM_DESTROY,0,0);HistoryPanelProc(&history,WM_DESTROY,0,0);
 DestroyMonthlyPanel();window=nullptr;std::filesystem::remove_all(GetApplicationDirectory());
 std::cout<<"Screenshot regression: actual Closed/Open/History cards agree on EUR -253.05 and USD -71.24; today, selected range, paint, red loss, print, tab refresh and sort preservation passed.\n";
}

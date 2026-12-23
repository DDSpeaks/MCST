// Exercise the actual embedded panel and its catalogue using the same read-only
// Win32 and SQLite substitutes as the existing Open/Closed performance tests.
#define main RunClosedPerformanceHarness
#include "TradingPerformanceHarness.cpp"
#undef main
int main(){
 const auto check=[](bool ok,const char* why){if(!ok)throw std::runtime_error(why);};
 mockLoadLibrary=true;preferenceIni.clear();scopeCatalog.clear();performanceSampleRows.clear();historyRows.clear();firstRows.clear();lastRows.clear();
 mockProcAddresses={{"sqlite3_open16",reinterpret_cast<void*>(mockOpen)},{"sqlite3_close",reinterpret_cast<void*>(mockClose)},{"sqlite3_exec",reinterpret_cast<void*>(mockExec)},{"sqlite3_prepare_v2",reinterpret_cast<void*>(mockPrepare)},{"sqlite3_bind_text16",reinterpret_cast<void*>(mockBind)},{"sqlite3_step",reinterpret_cast<void*>(mockStep)},{"sqlite3_finalize",reinterpret_cast<void*>(mockFinalize)},{"sqlite3_column_text16",reinterpret_cast<void*>(mockColumn)}};
 TrackerStatusSnapshot snapshot;snapshot.accounts.ok=true;
 snapshot.accounts.rows={{L"TradeStation",L"T1",L"USD 1000",L"USD 1000"},{L"Saxo",L"S1",L"EUR 1000",L"EUR 1000"}};
 TrackerBridgeSection orders;orders.ok=true;orders.rows={{L"MC Paper Trader",L"P1",L"ABC"}};
 // A failed/unavailable open-position view must not prevent discovery of genuine accounts.
 CollectOpenPerformance(snapshot,orders);
 check(scopeCatalog.count({L"TradeStation",L"T1",L"USD"})&&scopeCatalog.count({L"Saxo",L"S1",L"EUR"})&&scopeCatalog.count({L"MC Paper Trader",L"P1",L""}),"Catalogue dropped an observed account");
 check(performanceSampleRows.empty(),"Catalogue created artificial P/L samples");
 openLatest={};openLatestOrders={};
 auto choices=PerformanceScopeChoices(openLatest);check(choices.size()==3,"Observed brokers disappeared after disconnection");
 historyRows.push_back({L"TradeStation",L"T1",L"2026-12-20",L"20/12/2026 18:00:00",L"ABC",L"Flat",L"0",L"0",L"USD 0.00",L"1"});
 const std::vector<std::wstring> sample{L"TradeStation",L"T1",L"USD",L"2026-12-20 18:00",L"182.99",L"",L"",L"2026-12-20 16:00"};
 performanceSampleRows[{sample[0],sample[1],sample[2],sample[3]}]=sample;
 PerformanceHistoryPreferences pref;pref.profile=L"TradeStation";pref.account=L"T1";pref.currency=L"USD";pref.year=2026;pref.month=12;pref.peak=true;pref.drawdown=true;
 check(SavePerformanceHistoryPreferences(pref),"History settings not saved");
 MockWindow panel;panel.width=1440;panel.height=750;panel.visible=true;
 historyPanel=&panel;HistoryPanelProc(&panel,WM_CREATE,0,0);
 check(HistorySelection(&panel)==OpenSeries{L"TradeStation",L"T1",L"USD"},"Saved broker/account did not restore");
 check(GetDlgItem(&panel,historyBrokerId)->items.size()==3,"Broker selector omitted stored identities");
 check(GetDlgItem(&panel,historyPeakId)->x==GetDlgItem(&panel,historyDrawdownId)->x&&GetDlgItem(&panel,historyDrawdownId)->y>GetDlgItem(&panel,historyPeakId)->y,"Native checkboxes not stacked");
 check(historyAnnual.points.size()==1&&historyMonthly.points.size()==1&&HistoryLast(historyAnnual,1)==18299&&!HistoryLast(historyAnnual,2),"Single-sample/unknown-stop display data failed");
 mockFilledRects.clear();PaintHistoryPanel(&panel,reinterpret_cast<HDC>(1));
 bool marker=false;for(const auto& item:mockFilledRects)if(item.first.right-item.first.left==5&&item.first.bottom-item.first.top==5)marker=true;
 check(marker,"Single observation has no visible marker");
 const auto trace=HistoryTrace(historyAnnual,1,HistoryRange(&panel,historyAnnual),100,100);check(trace.size()==1&&!trace.front().connect,"Isolated observation was not retained");
 const auto html=HistorySvg(&panel,historyAnnual,L"Year");check(html.find(L"<circle")!=std::wstring::npos,"Print omits isolated sample");
 panel.width=850;panel.height=420;HistoryPanelProc(&panel,WM_SIZE,0,0);check(!historyLayout.sideBySide&&historyLayout.summary.y>historyLayout.monthly.Bottom(),"Narrow viewport loses summary");
 ScrollHistoryPanel(&panel,HistoryPx(historyLayout.height));check(historyScroll>0,"Narrow history does not scroll");
 // Select the order-only broker: unknown currency must remain unavailable.
 auto it=std::find(historyBrokers.begin(),historyBrokers.end(),L"MC Paper Trader");check(it!=historyBrokers.end(),"Paper broker missing");
 SendDlgItemMessageW(&panel,historyBrokerId,CB_SETCURSEL,it-historyBrokers.begin(),0);HistoryAccounts(&panel,{});ReloadHistoryData(&panel);
 check(historyAnnual.points.empty()&&historyNote.find(L"currency unresolved")!=std::wstring::npos,"Unknown currency became a zero result");
 HistoryPanelProc(&panel,WM_DESTROY,0,0);
 // Customer regression: same account but different reporting currencies,
 // stale custom range in Open Positions, full December selected in History.
 preferenceIni.clear();historyRows.clear();performanceSampleRows.clear();scopeCatalog.clear();
 mockLocalTime.wMonth=12;mockLocalTime.wDay=21;
 historyRows={{L"TradeStation",L"T1",L"2026-12-07",L"07/12/2026 10:00:00",L"ABC",L"Flat",L"0",L"0",L"EUR -228.73",L"1"},
              {L"TradeStation",L"T1",L"2026-12-20",L"20/12/2026 10:00:00",L"DEF",L"Flat",L"0",L"0",L"EUR -24.32",L"1"}};
 const std::vector<std::wstring> eur1{L"TradeStation",L"T1",L"EUR",L"2026-12-19 19:34",L"171.56",L"",L"",L"source"};
 auto eur2=eur1;eur2[3]=L"2026-12-19 19:35";eur2[4]=L"170.56";
 const std::vector<std::wstring> usd{L"TradeStation",L"T1",L"USD",L"2026-12-21 11:49",L"199.94",L"51.34",L"0.00",L"source"};
 for(const auto& row:{eur1,eur2,usd})performanceSampleRows[{row[0],row[1],row[2],row[3]}]=row;
 openLatest={};openLatest.openPositions.ok=openLatest.accounts.ok=true;
 openLatest.openPositions.rows={{L"TradeStation",L"T1",L"ABC",L"Long",L"10",L"100.00",L"199.94 USD",now()}};
 openLatest.accounts.rows={{L"TradeStation",L"T1",L"1000.00 EUR",L"1000.00 EUR"}};openLatestOrders={};SeedOpenContinuityForTest();
 // The previous version saved period=2, with an end date before the
 // last EUR event and the latest USD sample. Upgrade must default to link.
 preferenceIni[L"profile"]=L"TradeStation";preferenceIni[L"account"]=L"T1";preferenceIni[L"currency"]=L"USD";
 preferenceIni[L"period"]=L"2";preferenceIni[L"from"]=L"2026-12-01";preferenceIni[L"to"]=L"2026-12-19";
 check(LoadOpenPerformancePreferences().period==3,"Old custom range was not migrated to linked default");
 pref.currency=L"EUR";check(SavePerformanceHistoryPreferences(pref),"EUR history prefs save");
 MockWindow history2;history2.visible=true;historyPanel=&history2;HistoryPanelProc(&history2,WM_CREATE,0,0);
 MockWindow open2;open2.visible=true;openWindow=&open2;OpenPerformanceProc(&open2,WM_CREATE,0,0);
 check(openSelection.currency==L"USD"&&openView.current.cents==19994,"Link changed the live position selection");
 const auto compare=[&](){
   check((openPreferences.period==3||openPreferences.period==1)&&openHistoryScope==historySelected,"Shared monthly scope differs");
   check(openHistory.from==historyMonthly.from&&openHistory.to==historyMonthly.to&&openHistory.points.size()==historyMonthly.points.size(),"Linked date range/point count differs");
   for(std::size_t i=0;i<openHistory.points.size();++i)check(openHistory.points[i].minute==historyMonthly.points[i].minute&&openHistory.points[i].value==historyMonthly.points[i].value&&openHistory.points[i].open==historyMonthly.points[i].open,"Linked all five curve values differ");
   const auto a=ReportHistoryAxis(openHistory,3,openHistoryPeak,openHistoryDrawdown),b=HistoryRange(&history2,historyMonthly);
   check(a.lo==b.lo&&a.hi==b.hi&&a.step==b.step,"Linked axes differ");
   for(int j=0;j<5;++j){const auto x=HistoryTrace(openHistory,j,a,500,200,true),y=HistoryTrace(historyMonthly,j,b,500,200);check(x.size()==y.size(),"Linked traces differ");for(std::size_t k=0;k<x.size();++k)check(x[k].x==y[k].x&&x[k].y==y[k].y&&x[k].connect==y[k].connect,"Linked coordinates differ");}
 };
 compare();check(openHistoryScope.currency==L"EUR"&&openHistory.to==L"2027-01-01"&&openHistory.sampleCount==2&&openHistory.points.back().value[0]==-25305,"Linked EUR data incorrect");
 check(openHistoryPeak&&openHistoryDrawdown,"Optional curves not linked");
 const auto setOpenPeriod=[&](int period){SendDlgItemMessageW(&open2,kOpenPeriod,CB_SETCURSEL,period,0);OpenPerformanceProc(&open2,WM_COMMAND,kOpenPeriod|(static_cast<WPARAM>(CBN_SELCHANGE)<<16),0);};
 // The screenshot showed this exact defect: switching from linked mode to
 // Month to date must not switch EUR -> USD or use a different observation set.
 setOpenPeriod(1);compare();check(openHistoryScope.currency==L"EUR"&&openHistory.sampleCount==2&&openSelection.currency==L"USD","MTD switched to the live position currency");
 check(!GetDlgItem(&open2,kOpenFrom)->visible&&!GetDlgItem(&open2,kOpenTo)->visible,"MTD shows stale custom date fields");
 setOpenPeriod(3);compare();
 check(BuildOpenPrintDocument().find(L"TradeStation / T1 / EUR | 2026-12-01 to 2027-01-01")!=std::wstring::npos,"Printed graph scope incorrect");
 // Selecting USD in History updates both monthly chart modes, not the live view.
 for(std::size_t i=0;i<GetDlgItem(&history2,historyScopeId)->items.size();++i){SendDlgItemMessageW(&history2,historyScopeId,CB_SETCURSEL,i,0);if(HistorySelection(&history2).currency==L"USD")break;}
 preferenceWriteFails=true;
 HistoryPanelProc(&history2,WM_COMMAND,historyScopeId|(static_cast<WPARAM>(CBN_SELCHANGE)<<16),0);
 check(historyPreferenceSaveFailed&&LoadPerformanceHistoryPreferences().currency==L"EUR"&&ActiveHistoryPreferences().currency==L"USD","Failed INI write split active history selections");
 RefreshOpenView(&open2,true);compare();
 preferenceWriteFails=false;SaveHistoryView(&history2);check(!historyPreferenceSaveFailed&&LoadPerformanceHistoryPreferences().currency==L"USD","History preference retry did not persist selection");
 check(openHistoryScope.currency==L"USD"&&openHistory.sampleCount==1&&openHistory.points.back().open==19994&&openHistory.foreignClosed==2&&openHistory.foreignCurrencies.count(L"EUR")&&!openHistory.points.back().value[0]&&!openHistory.points.back().value[1]&&!openHistory.points.back().value[2],"EUR-only realized data became a USD zero/combined total");
 check(historyNote.find(L"Other-currency P/L excluded (EUR)")!=std::wstring::npos,"Missing-FX diagnostic absent");
 // If there is actual native-currency evidence, the USD subtotal can be
 // shown, but it is explicitly partial because the EUR losses are excluded.
 historyRows.push_back({L"TradeStation",L"T1",L"2026-12-21",L"21/12/2026 10:00:00",L"GHI",L"Flat",L"0",L"0",L"USD 0.00",L"1"});
 HistoryPanelProc(&history2,WM_COMMAND,historyRefreshId|(static_cast<WPARAM>(BN_CLICKED)<<16),0);
 setOpenPeriod(1);compare();check(openHistoryScope.currency==L"USD"&&openHistory.points.back().value[2]==5134&&HistorySummaryText(historyMonthly,0,L"USD").find(L"~ ")==0,"Native partial subtotal not displayed consistently");
 check(sharedHistoryMonth.period.points.size()==historyMonthly.points.size(),"Canonical month snapshot does not match History");
 // A new collection invalidates the canonical monthly snapshot; both
 // presentations must subsequently have the new last observation.
 auto newUsd=usd;newUsd[3]=L"2026-12-21 11:50";newUsd[4]=L"205.94";performanceSampleRows[{newUsd[0],newUsd[1],newUsd[2],newUsd[3]}]=newUsd;++historyStorageRevision;
 HistoryPanelProc(&history2,WM_COMMAND,historyRefreshId|(static_cast<WPARAM>(BN_CLICKED)<<16),0);RefreshOpenView(&open2,true);compare();
 check(openHistory.sampleCount==2&&openHistory.lastSample==L"2026-12-21 11:50"&&openHistory.points.back().value[1]==20594,"Updated common snapshot not visible");
 // Check optional-curve settings also propagate to MTD.
 SendDlgItemMessageW(&history2,historyPeakId,BM_SETCHECK,BST_UNCHECKED,0);HistoryPanelProc(&history2,WM_COMMAND,historyPeakId|(static_cast<WPARAM>(BN_CLICKED)<<16),0);
 RefreshOpenView(&open2,true);compare();check(!openHistoryPeak&&openHistoryDrawdown,"MTD did not follow shared curve visibility");
 setOpenPeriod(3);compare();
 SendDlgItemMessageW(&history2,historyMonthId,CB_SETCURSEL,10,0);HistoryPanelProc(&history2,WM_COMMAND,historyMonthId|(static_cast<WPARAM>(CBN_SELCHANGE)<<16),0);
 RefreshOpenView(&open2,true);compare();check(openHistory.from==L"2026-11-01"&&openHistory.to==L"2026-12-01","Linked month did not update");
 setOpenPeriod(1);check(openHistory.from==L"2026-12-01"&&openHistory.to==L"2027-01-01"&&openHistoryScope==historySelected,"MTD must use the current month even when History is viewing an older one");
 // Keep user-requested independent ranges available and retain original dates.
 SendDlgItemMessageW(&open2,kOpenPeriod,CB_SETCURSEL,2,0);OpenPerformanceProc(&open2,WM_COMMAND,kOpenPeriod|(static_cast<WPARAM>(CBN_SELCHANGE)<<16),0);
 check(openHistoryScope.currency==L"USD"&&openHistory.from==L"2026-12-01"&&openHistory.to==L"2026-12-20","Explicit custom range did not remain independent");
 // Screenshot regression: every realized currency + ONLY fresh current open P/L.
 mockLocalTime.wYear=2026;mockLocalTime.wMonth=12;mockLocalTime.wDay=22;
 mockLocalTime.wHour=20;mockLocalTime.wMinute=43;
 historyRows={{L"TradeStation",L"T1",L"2026-12-20",L"20/12/2026 10:00:00",L"OLD",L"Flat",L"0",L"0",L"EUR -253.05",L"1"},
              {L"TradeStation",L"T1",L"2026-12-22",L"22/12/2026 10:00:00",L"NEW",L"Flat",L"0",L"0",L"USD -71.24",L"1"}};
 openLatest={};openLatest.openPositions.ok=openLatest.accounts.ok=true;
 openLatest.openPositions.rows={{L"TradeStation",L"T1",L"DBI",L"Long",L"119",L"4.037",L"-4.45 USD",now()}};
 openLatest.accounts.rows={{L"TradeStation",L"T1",L"1000 EUR",L"1000 EUR"}};
 openCaptured=now();SeedOpenContinuityForTest();
 const OpenSeries customer{L"TradeStation",L"T1",L"EUR"};
 auto summary=BuildAccountSummary(historyRows,customer,L"2026-12-01",L"2026-12-22");
 check(summary[0][L"EUR"].cents==-25305&&summary[0][L"USD"].cents==-7124,"Realized currency omitted");
 check(summary[1][L"EUR"].Complete()&&summary[1][L"EUR"].cents==-25305&&summary[1][L"USD"].Complete()&&summary[1][L"USD"].cents==-7569,"Current account combined must retain EUR loss and add USD open loss");
 check(summary[3][L"EUR"].cents==0&&summary[3][L"USD"].cents==-445,"Old EUR open profit reused");
 SendDlgItemMessageW(&history2,historyMonthId,CB_SETCURSEL,11,0);
 ReloadHistoryData(&history2);RefreshOpenView(&open2,true);
 check(openCombinedGroups[L"EUR"].cents==-25305&&openCombinedGroups[L"USD"].cents==-7569,"Open panel combined differs from shared account summary");
 check(historyMonthlySummary[1][L"EUR"].cents==-25305&&historyMonthlySummary[1][L"USD"].cents==-7569,"History reload still uses old open sample");
 check(BuildOpenPrintDocument().find(L"-75.69 USD")!=std::wstring::npos,"Printed Open account summary differs");

 check(HistoryAccountText(historyMonthly,1).find(L"-253.05 EUR")!=std::wstring::npos&&HistoryAccountText(historyMonthly,1).find(L"-75.69 USD")!=std::wstring::npos,"Account cards hide one currency");
 openCaptured=L"2026-12-22 20:40:00";
 auto stale=BuildAccountSummary(historyRows,customer,L"2026-12-01",L"2026-12-22");
 check(stale[1][L"EUR"].cents==-25305&&stale[1][L"USD"].cents==-7569&&DisplayOpenView(customer).displayStale,"Last-known stale values lost or not marked");
 openCaptured=now();openLatest.openPositions.rows.clear();
 mockTickCount+=2000;ObserveOpenPositionRead(openLatest);mockTickCount+=2000;ObserveOpenPositionRead(openLatest);openReadTick=GetTickCount64();
 for(auto& item:openKnownViews)item.second={BuildOpenViewWithLogs(openLatest,openLatestOrders,OpenTerms(openLatest),item.first),openCaptured};
 auto flat=BuildAccountSummary(historyRows,customer,L"2026-12-01",L"2026-12-22");
 check(flat[1][L"EUR"].cents==-25305&&flat[1][L"USD"].cents==-7124,"Confirmed flat account retained old open profit");
 openLatest.openPositions.ok=false;ObserveOpenPositionRead(openLatest);
 auto failed=BuildAccountSummary(historyRows,customer,L"2026-12-01",L"2026-12-22");
 check(failed[1][L"EUR"].cents==-25305&&failed[1][L"USD"].cents==-7124,"Last confirmed flat state was not preserved");
 auto past=BuildAccountSummary(historyRows,customer,L"2026-11-01",L"2026-11-30");
 check(past[1].empty()&&past[3].empty(),"Current open leaked into a closed month");
 std::cout<<"Account summary regression: EUR -253.05 / USD -71.24, current USD -4.45, stale EUR +171.56 ignored, flat/failed reads and closed month passed.\n";
 OpenPerformanceProc(&open2,WM_DESTROY,0,0);HistoryPanelProc(&history2,WM_DESTROY,0,0);
 std::cout<<"Shared monthly chart regression: both modes, mismatched USD/EUR, missing-FX suppression and native subtotals, refreshed snapshot, all five curves/axes/traces, optional curves, selection changes, print and custom opt-out passed.\n";
 std::filesystem::remove_all(GetApplicationDirectory());
 std::cout<<"Actual history panel: broker catalogue, disconnected identities, preference restore, stacked controls, isolated chart marker, print, narrow layout and unknown currency passed.\n";
}

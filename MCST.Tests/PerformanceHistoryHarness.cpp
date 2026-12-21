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
 std::filesystem::remove_all(GetApplicationDirectory());
 std::cout<<"Actual history panel: broker catalogue, disconnected identities, preference restore, stacked controls, isolated chart marker, print, narrow layout and unknown currency passed.\n";
}

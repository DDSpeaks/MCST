// Reuse existing Win32/SQLite substitutes and execute the real new panel/collector paths.
#define main RunClosedPerformanceHarness
#include "TradingPerformanceHarness.cpp"
#undef main
int main()
{
    const auto check = [](bool ok, const char* message) { if (!ok) throw std::runtime_error(message); };
    SetFocus(nullptr); // Clear focus before the next mock window lifetime.
 mockProcAddresses={{"sqlite3_open16",reinterpret_cast<void*>(mockOpen)},{"sqlite3_close",reinterpret_cast<void*>(mockClose)},{"sqlite3_exec",reinterpret_cast<void*>(mockExec)},{"sqlite3_prepare_v2",reinterpret_cast<void*>(mockPrepare)},{"sqlite3_bind_text16",reinterpret_cast<void*>(mockBind)},{"sqlite3_step",reinterpret_cast<void*>(mockStep)},{"sqlite3_finalize",reinterpret_cast<void*>(mockFinalize)},{"sqlite3_column_text16",reinterpret_cast<void*>(mockColumn)}};
    mockLoadLibrary = true; preferenceIni.clear(); performanceSampleRows.clear(); historyRows.clear();
    check(SavePerformanceInstrumentTerms(L"Broker", L"A1", L"ABC", L"USD", L"1"), "Instrument metadata save failed");
    TrackerStatusSnapshot snapshot;
    snapshot.openPositions.ok = snapshot.accounts.ok = true;
    snapshot.accounts.rows = {{L"Broker", L"A1", L"10000.00 USD", L"10150.00 USD"}};
    snapshot.openPositions.rows = {{L"Broker", L"A1", L"ABC", L"Long", L"10", L"100.00", L"150.00 USD", now()}};
    TrackerBridgeSection orders; orders.ok = true;
    orders.rows = {{L"Broker", L"A1", L"ABC", L"Sell", L"Stop", L"Working", L"10", L"110.00", L"ID", L""}};
    historyRows = {{L"Broker", L"A1", now().substr(0,10), now(), L"XYZ", L"Flat", L"0", L"0", L"50.00 USD", L"1"}};
    MockWindow panel; panel.visible=true;openWindow=&panel;
    OpenPerformanceProc(&panel,WM_CREATE,0,0);
    check(openTableRows.empty(),"Unexpected initial data");
    CollectOpenPerformance(snapshot, orders);
    RefreshVisiblePositions();
    check(openTableRows.size()==1 && openView.current.cents==15000,"Direct first-open update failed");
    CollectOpenPerformance(snapshot, orders);
    check(performanceSampleRows.size() == 1, "A second poll duplicated the same minute sample");
    const auto& sample = performanceSampleRows.begin()->second;
    check(sample[4] == L"150.00" && sample[5] == L"100.00" && sample[6] == L"50.00", "Collector stored incorrect scope values");

    check(openView.current.Complete() && openView.stop.Complete(), "New panel did not use captured state");
    check(GetDlgItem(&panel, kOpenTable)->virtualCount == 1, "Position detail rows missing");
    check(openDayGroups.at(L"USD").cents == 5000 && openMonthGroups.at(L"USD").cents == 5000 && openHistory.sampleCount == 1, "Panel totals/history missing");
    mockDrawTexts.clear(); PaintOpenPanel(&panel, reinterpret_cast<HDC>(1));
    const auto has = [&](const std::wstring& value) { return std::find(mockDrawTexts.begin(), mockDrawTexts.end(), value) != mockDrawTexts.end(); };
    check(has(L"Open Positions") && has(L"+200.00 USD") && has(L"+100.00 USD"), "Header/combined/stop amounts not painted");
    check(openTableRows[0][1] == L"Long" && openTableRows[0][5] == L"+100.00", "Position side or stop table incorrect");
    // Regression: legacy snapshots omit realized P/L; both panels must merge
    // reported history and yield the same first three curves at each minute.
    const auto originalSamples=performanceSampleRows;
    for(auto& row:performanceSampleRows)row.second[6].clear();
    RefreshOpenView(&panel,false);
    check(openHistory.sampleCount==1&&openHistory.points.back().value[0]==5000&&openHistory.points.back().value[1]==20000&&openHistory.points.back().value[2]==15000,"Open chart still depended on stored realized_pl");
    const auto sameOpenHistory=openHistory;
    mockDrawTexts.clear();mockFilledRects.clear();PaintOpenPanel(&panel,reinterpret_cast<HDC>(1));
    const auto marker=[&](COLORREF color){for(const auto& item:mockFilledRects)if(item.second==CreateSolidBrush(color)&&item.first.right-item.first.left==5&&item.first.bottom-item.first.top==5)return true;return false;};
    check(marker(reportHistoryColors[0])&&marker(reportHistoryColors[1])&&marker(reportHistoryColors[2]),"Open native chart omitted a single valid observation");
    const auto html=BuildOpenPrintDocument();
    check(html.find(L"<circle")!=std::wstring::npos&&html.find(L"#247544")!=std::wstring::npos&&html.find(L"#dc7d1e")!=std::wstring::npos,"Open print failed to reuse calculated chart");
    PerformanceHistoryPreferences histPref;histPref.profile=L"Broker";histPref.account=L"A1";histPref.currency=L"USD";histPref.year=2026;histPref.month=11;
    check(SavePerformanceHistoryPreferences(histPref),"History comparison preferences not saved");
    MockWindow historyTest;historyTest.width=1440;historyTest.height=750;historyTest.visible=true;historyPanel=&historyTest;
    HistoryPanelProc(&historyTest,WM_CREATE,0,0);
    check(historyMonthly.from==sameOpenHistory.from&&historyMonthly.to==sameOpenHistory.to&&historyMonthly.points.size()==sameOpenHistory.points.size(),"Open and History monthly observations differ");
    for(std::size_t i=0;i<sameOpenHistory.points.size();++i)for(int j=0;j<3;++j)check(sameOpenHistory.points[i].minute==historyMonthly.points[i].minute&&sameOpenHistory.points[i].value[j]==historyMonthly.points[i].value[j],"Open and History P/L differ");
    HistoryPanelProc(&historyTest,WM_DESTROY,0,0);
    performanceSampleRows.clear();RefreshOpenView(&panel,false);
    check(openHistory.closedCount==1&&openHistory.sampleCount==0&&openHistory.points.back().value[0]==5000&&!openHistory.points.back().value[1],"Closed-only broker cannot show Open realized history");
    performanceSampleRows=originalSamples;RefreshOpenView(&panel,false);
    // Daily view keeps month-to-date baseline and clips the visible range;
    // test December/year boundaries, missing observations and gap handling.
    check(HistoryNextDay(L"2024-02-29")==L"2024-03-01"&&HistoryNextDay(L"2026-12-31")==L"2027-01-01"&&HistoryNextDay(L"2026-02-29").empty(),"History date bounds");
    {DB db;const auto daily=ReadOpenHistory(db,openSelection,L"2026-11-30",L"2026-12-01");
    check(daily.points.size()==1&&daily.points.back().value[1]==20000&&daily.from==L"2026-11-30","Daily range does not preserve monthly calculation");}
    // Today is a view into the monthly series, not a new realized baseline.
    const auto savedClosed=historyRows;const auto savedSamples=performanceSampleRows;
    historyRows={{L"Broker",L"A1",L"2026-11-29",L"29/11/2026 10:00:00",L"ABC",L"Flat",L"0",L"0",L"USD 50.00",L"1"},
                 {L"Broker",L"A1",L"2026-12-01",L"01/12/2026 00:01:00",L"ABC",L"Flat",L"0",L"0",L"USD 20.00",L"1"}};
    performanceSampleRows.clear();
    const std::vector<std::wstring> novSample{L"Broker",L"A1",L"USD",L"2026-11-30 23:59",L"150.00",L"100.00",L"",L"source"};
    const std::vector<std::wstring> decSample{L"Broker",L"A1",L"USD",L"2026-12-01 00:01",L"30.00",L"",L"",L"source"};
    for(const auto& row:{novSample,decSample})performanceSampleRows[{row[0],row[1],row[2],row[3]}]=row;
    {DB db;const auto daily=ReadOpenHistory(db,openSelection,L"2026-11-30",L"2026-12-01");
    check(daily.points.size()==1&&daily.points.back().value[0]==5000&&daily.points.back().value[1]==20000,"Earlier MTD realized P/L lost in daily viewport");
    const auto custom=ReadOpenHistory(db,openSelection,L"2026-11-30",L"2026-12-02");
    check(custom.points.size()==2&&custom.points[0].value[1]==20000&&custom.points[1].value[0]==2000&&custom.points[1].value[1]==5000&&!custom.points[1].value[2],"Cross-month range wrongly accumulated prior-month amounts or invented stop data");
    const auto range=ReportHistoryAxis(custom,3);
    for(int curve:{0,1}){const auto trace=HistoryTrace(custom,curve,range,600,180,true);check(trace.size()==2&&!trace[0].connect&&!trace[1].connect,"A month reset was joined as a gain/loss");}
    const auto unresolvedHistory=ReadOpenHistory(db,OpenSeries{L"Broker",L"A1",L""},L"2026-11-30",L"2026-12-02");
    check(unresolvedHistory.points.empty(),"Unknown currency created history");}
    historyRows=savedClosed;performanceSampleRows=savedSamples;RefreshOpenView(&panel,false);
    std::cout << "Open/History shared monthly curves, native markers, print, closed-only broker, daily range and month resets passed.\n";
    const auto originalHistory=historyRows;
    historyRows[0][8]=L"EUR -253,05";
    RefreshVisiblePositions();
    mockDrawTexts.clear(); PaintOpenPanel(&panel,reinterpret_cast<HDC>(1));
    check(has(L"-253.05 EUR") && has(L"+150.00 USD"),"Mixed currencies not painted");
    check(BuildOpenPrintDocument().find(L"-253.05 EUR")!=std::wstring::npos&&BuildOpenPrintDocument().find(L"Unavailable USD")!=std::wstring::npos,"Print retains EUR loss and withholds combined USD without closed evidence");
    historyRows=originalHistory;RefreshVisiblePositions();
    OpenPerformanceProc(&panel, WM_MOUSEWHEEL, static_cast<WPARAM>(static_cast<std::uint16_t>(-120)) << 16, 0);
    check(openScroll > 0, "Open report wheel did not scroll");
    MockWindow owner;
    const RECT reportBounds{0, 0, 920, 640};
    SetOpenPerformanceVisible(&owner, false, reportBounds);
    openWheel = 60;
    SetOpenPerformanceVisible(&owner, true, reportBounds);
    check(openScroll == 0 && openWheel == 0, "Reopened Open Positions did not start at the top");
    ScrollOpenPanel(&panel, 120);
    const int activeOffset = openScroll;
    SetOpenPerformanceVisible(&owner, true, reportBounds);
    check(openScroll == activeOffset, "Normal active-panel relayout reset the user's scroll position");
    check((mockReportRedrawFlags & RDW_ALLCHILDREN) != 0, "Open relayout did not repaint its children");

    SetDlgItemTextW(&panel, kOpenFrom, L"2026-11-01"); SetDlgItemTextW(&panel, kOpenTo, L"2026-11-30");
    openPreferences.period = 2; openHistoryDirty = false; SaveOpenView();
    const auto restored = LoadOpenPerformancePreferences();
    check(restored.profile == L"Broker" && restored.account == L"A1" && restored.currency == L"USD" && restored.period == 2 && restored.from == L"2026-11-01", "Restart lost open-panel scope/range");
    orders.ok = false; CollectOpenPerformance(snapshot, orders);
    RefreshOpenView(&panel, false);
    check(!openView.stop.Available() && openView.current.Available(), "Missing Orders hid current P/L or invented stop P/L");
    snapshot.openPositions.ok = false; CollectOpenPerformance(snapshot, orders); RefreshOpenView(&panel, false);
    check(openView.current.Available()&&openView.displayStale, "Failed read lost last-known P/L or did not mark it stale");
    preferenceWriteFails = true; SaveOpenView(); check(openSaveFailed, "Preference failure hidden"); preferenceWriteFails = false;
    // Execute file I/O and V5 fallback through the real collector and UI refresh.
    const auto folder = std::filesystem::path(GetApplicationDirectory()) / L"live-logs";
    std::filesystem::create_directories(folder);
    const auto logFile = folder / L"_LIVE_TradesAndStops_ABC_1hr.csv";
    const auto stamp = now();
    const std::string narrowStamp(stamp.begin(), stamp.end());
    std::ofstream(logFile) << "SchemaVersion;RunID;TradeID;TradeOrigin;Action;LogWriteDateTime;Symbol;EntryDateTime;ObservedQty;EntryPrice;SL;BrokerName;AccountNumber;PriceAndProfitCurrency;Direction\n"
        << "5;RUN;TRADE;LIVE;POSITION_OPEN;" << narrowStamp << ";1hr-ABC;" << narrowStamp << ";10;100,00000000;;Broker;A1;USD;Long\n"
        << "5;RUN;TRADE;LIVE;STOP_CHANGED;" << narrowStamp << ";1hr-ABC;;10;100,00000000;110,00;Broker;A1;USD;Long\n";
    StrategyStopLogSettings logSettings; logSettings.enabled = true; logSettings.folder = folder.wstring(); logSettings.profile = L"Broker";
    check(SaveStrategyStopLogSettings(logSettings), "Log settings failed to save");
    snapshot.openPositions.ok = true; orders.ok = false;
    CollectOpenPerformance(snapshot, orders); RefreshOpenView(&panel, true);
    check(openView.positions.size() == 1 && openView.positions[0].logStop && openView.positions[0].stopPriceText == L"110,00 USD", "Real V5 file did not reach Stop price column");
    check(openView.stop.Complete() && openView.stop.cents == 10000, "Log-derived stop estimate did not enter same-currency aggregate");
    check(openTableRows[0][6]==L"110.00 USD", "Displayed stop price was not normalized");
    const auto printedOpen=BuildOpenPrintDocument();
    check(printedOpen.find(L"<h1>Open Positions</h1>")!=std::wstring::npos&&printedOpen.find(L"110.00 USD")!=std::wstring::npos&&printedOpen.find(L"MLRS log")!=std::wstring::npos,"Open print lost source/price data");
    const auto originalPositions=openView.positions.size();
    for(int i=0;i<14;++i){auto row=openView.positions.front();row.instrument=L"PRINT-"+std::to_wstring(i);openView.positions.push_back(row);openTableRows.push_back(openTableRows.front());}
    const auto manyPositions=BuildOpenPrintDocument();
    check(manyPositions.find(L"PRINT-13")!=std::wstring::npos,"Off-page position was omitted from printing");
    openView.positions.resize(originalPositions);openTableRows.resize(originalPositions);
    const int beforePrint=mockShellOpenCount;
    OpenPerformanceProc(&panel,WM_COMMAND,kOpenPrint|(static_cast<WPARAM>(BN_CLICKED)<<16),0);
    check(mockShellOpenCount==beforePrint+1,"Open print did not open its independent preview");
    const auto savedLogSettings = LoadStrategyStopLogSettings();
    check(savedLogSettings.enabled && savedLogSettings.folder == folder.wstring(), "Log settings did not survive reload");
    std::ofstream(logFile, std::ios::app) << "partial";
    CollectOpenPerformance(snapshot, orders); RefreshOpenView(&panel, false);
    check(!openView.stop.Available() && !openView.positions[0].logStop, "Incomplete newest write reused an old stop");
    // Reproduce the reported USD-symbol regression through the real collector/view paths.
    TrackerStatusSnapshot dollarSnapshot;
    dollarSnapshot.accounts.ok = dollarSnapshot.openPositions.ok = true;
    dollarSnapshot.accounts.rows = {{L"DollarBroker", L"D1", L"$ 3 254,55", L"$ 4 807,91", L"$ 182,99"}};
    dollarSnapshot.openPositions.rows = {{L"DollarBroker", L"D1", L"IONQ", L"Long", L"14", L"32,470", L"$ 54,40", now()}};
    const auto unresolved = OpenSeriesList(dollarSnapshot);
    check(unresolved.size() == 1 && unresolved[0].currency == L"USD", "Automatic USD default missing");
    check(SavePerformanceReportCurrency(L"DollarBroker", L"D1", L"USD"), "Reporting currency save failed");
    check(LoadPerformanceReportCurrency(L"DollarBroker", L"D1") == L"USD", "Reporting currency did not persist");
    check(LoadPerformanceReportCurrency(L"DollarBroker", L"OTHER").empty(), "Reporting currency leaked to another account");
    const auto choices = OpenSeriesList(dollarSnapshot);
    check(choices.size() == 1 && choices[0].currency == L"USD", "Verified dollar scope unavailable");
    const auto reported = ReportCurrencySnapshot(dollarSnapshot);
    std::wstring parsedCurrency; std::int64_t parsedAmount = 0;
    check(mcst::ParseReportedMoney(reported.accounts.rows[0][4], parsedCurrency, parsedAmount) && parsedAmount == 18299, "Localized account dollars failed");
    check(dollarSnapshot.accounts.rows[0][4] == L"$ 182,99", "Raw input was rewritten");
    check(mcst::ParseReportedMoney(mcst::ResolveReportedDollar(L"($ 12,50)", L"USD"), parsedCurrency, parsedAmount) && parsedAmount == -1250, "Negative dollar amount failed");
    check(mcst::ResolveReportedDollar(L"$1$2", L"USD") == L"$1$2", "Malformed dollar amount accepted");
    check(mcst::ResolveReportedDollar(L"EUR 12,50", L"USD") == L"EUR 12,50", "Explicit EUR relabeled");
    check(mcst::ParseReportedMoney(mcst::ResolveReportedDollar(L"CAD $ 12,50", L"USD"), parsedCurrency, parsedAmount) && parsedCurrency == L"CAD" && parsedAmount == 1250, "Explicit CAD overwritten by USD default");
    openLogSettings.enabled = false;
    const auto dollarView = BuildOpenViewWithLogs(dollarSnapshot, {}, {}, choices[0]);
    check(dollarView.current.Complete() && dollarView.current.cents == 5440, "Dollar position result unavailable");
    openLatest = dollarSnapshot;SeedOpenContinuityForTest(); openChoices.clear(); openSelection = {L"DollarBroker",L"D1",L""};
    RefreshOpenView(&panel, true);
    check(openView.current.Complete() && openTableRows[0][4] == L"+54.40", "Dollar result missing from real panel");
    check(!openView.stop.Available(), "Unverified stop was fabricated");
    std::cout << "Verified USD symbol regression: localized amounts, account isolation, persistence, no relabeling and actual panel passed.\n";
    OpenPerformanceProc(&panel, WM_DESTROY, 0, 0);
    std::filesystem::remove_all(GetApplicationDirectory());
    std::cout << "Actual open collector/panel: minute samples, totals, chart paint, table, scroll, restart and unavailable-data paths passed (Win32/SQLite dispatch substituted).\n";
    // Real collector/view paths: no saved terms, then automatic chart metadata + FX.
    TrackerStatusSnapshot autoSnapshot;
    autoSnapshot.openPositions.ok = true;
    autoSnapshot.openPositions.rows = {{L"AutoBroker",L"AUTO1",L"AUTO",L"Long",L"10",L"100.00 USD",L"90.00 EUR",now()}};
    autoSnapshot.automaticInstruments = {{L"AUTO",L"NASDAQ",L"USD",2,1,GetTickCount64()}};
    autoSnapshot.automaticRates = {{L"USD",L"EUR",.1,45000,GetTickCount64()}}; // deliberately different: ignored
    ecbRates={{now().substr(0,10),1.0/.9}};
    TrackerBridgeSection autoOrders; autoOrders.ok = true;
    autoOrders.rows = {{L"AutoBroker",L"AUTO1",L"AUTO",L"Sell",L"Stop",L"Working",L"10",L"110.00 USD",L"auto-id",L""}};
    const OpenSeries autoScope{L"AutoBroker",L"AUTO1",L"EUR"};
    const auto automaticView = BuildOpenViewWithLogs(autoSnapshot,autoOrders,OpenTerms(autoSnapshot),autoScope);
    check(automaticView.stop.Complete() && automaticView.stop.cents == 9000, "Automatic chart terms and ECB FX not consumed by real view");
    autoSnapshot.automaticInstruments.push_back({L"AUTO",L"LSE",L"GBP",2,1,GetTickCount64()});
    check(OpenTerms(autoSnapshot).empty(), "Conflicting exchanges silently matched");
    check(mcst::ParseReportedMoney(mcst::ResolveReportedDollar(L"AUD $ 12.50", L""), parsedCurrency, parsedAmount) && parsedCurrency == L"AUD", "Explicit AUD lost");
    check(mcst::ResolveReportedDollar(L"C$ 12.50", L"") == L"C$ 12.50", "Qualified dollar symbol guessed");
    // Previously a Bridge-derived stop was estimated only for the screen,
    // so the orange historical curve could never receive that observation.
    TrackerStatusSnapshot bridgeSnapshot;bridgeSnapshot.openPositions.ok=true;
    bridgeSnapshot.openPositions.rows={{L"TradeStation",L"B1",L"ABC",L"Long",L"10",L"100.00",L"199.94 USD",now()}};
    TrackerBridgeSection bridgeOrders;bridgeOrders.stopSampleTick=GetTickCount64();
    std::vector<std::wstring> stopRow(32);stopRow[3]=L"ABC";stopRow[7]=L"Stop";stopRow[8]=L"Sell";
    stopRow[9]=L"10";stopRow[10]=L"0";stopRow[11]=L"10";stopRow[12]=L"Submitted";stopRow[13]=L"105.00";
    stopRow[17]=L"TradeStation";stopRow[18]=L"B1";stopRow[19]=L"ID";stopRow[20]=L"0";
    bridgeOrders.stopSample={stopRow};CollectOpenPerformance(bridgeSnapshot,bridgeOrders);
    const auto key=std::vector<std::wstring>{L"TradeStation",L"B1",L"USD",now().substr(0,16)};
    const auto bridgeView=BuildOpenViewWithLogs(bridgeSnapshot,bridgeOrders,OpenTerms(bridgeSnapshot),{L"TradeStation",L"B1",L"USD"});
    check(bridgeView.stop.Complete()&&bridgeView.stop.cents==5000&&performanceSampleRows.at(key)[5]==L"50.00","Bridge-derived stop estimate not stored consistently with screen");
    check(bridgeView.positions[0].stopStatus.find(L"unverified")!=std::wstring::npos,"Estimated stop lost warning");
    bridgeOrders.stopSample[0][12]=L"Cancelled";CollectOpenPerformance(bridgeSnapshot,bridgeOrders);
    check(performanceSampleRows.at(key)[5].empty(),"Cancelled stop generated a stored estimate");
    std::cout<<"Bridge stop estimate collection and missing/cancelled stop safeguards passed.\n";


}

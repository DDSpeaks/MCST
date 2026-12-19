// Reuse existing Win32/SQLite substitutes and execute the real new panel/collector paths.
#define main RunClosedPerformanceHarness
#include "TradingPerformanceHarness.cpp"
#undef main
int main()
{
    const auto check = [](bool ok, const char* message) { if (!ok) throw std::runtime_error(message); };
    RunClosedPerformanceHarness();
    mockLoadLibrary = true; preferenceIni.clear(); performanceSampleRows.clear(); historyRows.clear();
    check(SavePerformanceInstrumentTerms(L"Broker", L"A1", L"ABC", L"USD", L"1"), "Instrument metadata save failed");
    TrackerStatusSnapshot snapshot;
    snapshot.openPositions.ok = snapshot.accounts.ok = true;
    snapshot.accounts.rows = {{L"Broker", L"A1", L"10000.00 USD", L"10150.00 USD"}};
    snapshot.openPositions.rows = {{L"Broker", L"A1", L"ABC", L"Long", L"10", L"100.00", L"150.00 USD", now()}};
    TrackerBridgeSection orders; orders.ok = true;
    orders.rows = {{L"Broker", L"A1", L"ABC", L"Sell", L"Stop", L"Working", L"10", L"110.00", L"ID", L""}};
    historyRows = {{L"Broker", L"A1", now().substr(0,10), now(), L"XYZ", L"Flat", L"0", L"0", L"50.00 USD", L"1"}};
    CollectOpenPerformance(snapshot, orders);
    CollectOpenPerformance(snapshot, orders);
    check(performanceSampleRows.size() == 1, "A second poll duplicated the same minute sample");
    const auto& sample = performanceSampleRows.begin()->second;
    check(sample[4] == L"150.00" && sample[5] == L"100.00" && sample[6] == L"50.00", "Collector stored incorrect scope values");
    MockWindow panel; panel.visible = true; openWindow = &panel;
    OpenPerformanceProc(&panel, WM_CREATE, 0, 0);
    check(openView.current.Complete() && openView.stop.Complete(), "New panel did not use captured state");
    check(GetDlgItem(&panel, kOpenTable)->virtualCount == 1, "Position detail rows missing");
    check(openToday.cents == 5000 && openMonth.cents == 5000 && openSamples.size() == 1, "Panel totals/history missing");
    mockDrawTexts.clear(); PaintOpenPanel(&panel, reinterpret_cast<HDC>(1));
    const auto has = [&](const std::wstring& value) { return std::find(mockDrawTexts.begin(), mockDrawTexts.end(), value) != mockDrawTexts.end(); };
    check(has(L"Open Positions") && has(L"+200.00 USD") && has(L"+100.00 USD"), "Header/combined/stop amounts not painted");
    check(openTableRows[0][1] == L"Long" && openTableRows[0][5] == L"+100.00", "Position side or stop table incorrect");
    OpenPerformanceProc(&panel, WM_MOUSEWHEEL, static_cast<WPARAM>(static_cast<std::uint16_t>(-120)) << 16, 0);
    check(openScroll > 0, "Open report wheel did not scroll");
    SetDlgItemTextW(&panel, kOpenFrom, L"2026-11-01"); SetDlgItemTextW(&panel, kOpenTo, L"2026-11-30");
    openPreferences.period = 2; openHistoryDirty = false; SaveOpenView();
    const auto restored = LoadOpenPerformancePreferences();
    check(restored.profile == L"Broker" && restored.account == L"A1" && restored.currency == L"USD" && restored.period == 2 && restored.from == L"2026-11-01", "Restart lost open-panel scope/range");
    orders.ok = false; CollectOpenPerformance(snapshot, orders);
    RefreshOpenView(&panel, false);
    check(!openView.stop.Available() && openView.current.Available(), "Missing Orders hid current P/L or invented stop P/L");
    snapshot.openPositions.ok = false; CollectOpenPerformance(snapshot, orders); RefreshOpenView(&panel, false);
    check(!openView.current.Available(), "Failed fresh position read retained a live result");
    preferenceWriteFails = true; SaveOpenView(); check(openSaveFailed, "Preference failure hidden"); preferenceWriteFails = false;
    OpenPerformanceProc(&panel, WM_DESTROY, 0, 0);
    std::filesystem::remove_all(GetApplicationDirectory());
    std::cout << "Actual open collector/panel: minute samples, totals, chart paint, table, scroll, restart and unavailable-data paths passed (Win32/SQLite dispatch substituted).\n";
}

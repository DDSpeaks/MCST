#define main RunOldHarness
#include "TradingPerformanceHarness.cpp"
#undef main
#include <cassert>
int main() {
    RunOldHarness();
    mockLoadLibrary=true;preferenceWriteFails=false;window=nullptr;openWindow=nullptr;historyPanel=nullptr;
    mockProcAddresses={{"sqlite3_open16",reinterpret_cast<void*>(mockOpen)},{"sqlite3_close",reinterpret_cast<void*>(mockClose)},{"sqlite3_exec",reinterpret_cast<void*>(mockExec)},{"sqlite3_prepare_v2",reinterpret_cast<void*>(mockPrepare)},{"sqlite3_bind_text16",reinterpret_cast<void*>(mockBind)},{"sqlite3_step",reinterpret_cast<void*>(mockStep)},{"sqlite3_finalize",reinterpret_cast<void*>(mockFinalize)},{"sqlite3_column_text16",reinterpret_cast<void*>(mockColumn)}};
    preferenceIni.clear();reportingRates.clear();reportingPending.clear();
    SaveReportingCurrency(L"USD");EnsureReportingSettings();
    mockLocalTime.wYear=2026;mockLocalTime.wMonth=12;mockLocalTime.wDay=23;
    mockLocalTime.wHour=23;mockLocalTime.wMinute=17;
    openLatest={};openLatestOrders={};openKnownViews.clear();openContinuity={};
    openLatest.processId=10;openLatest.accounts.ok=openLatest.openPositions.ok=true;
    openLatest.accounts.rows={{L"TradeStation",L"12053098",L"USD 1000",L"USD 1000"}};
    openLatest.openPositions.rows={{L"TradeStation",L"12053098",L"BAND",L"Long",L"10",L"47.740",L"USD -44.90",now()}};
    SeedOpenContinuityForTest();
    const OpenSeries scope{L"TradeStation",L"12053098",L"USD"};
    mcst::PerformanceRows rows={
        {scope.profile,scope.account,L"2026-12-23",L"23/12/2026 15:00",L"A",L"Flat",L"0",L"0",L"EUR -253.05"},
        {scope.profile,scope.account,L"2026-12-23",L"23/12/2026 16:00",L"B",L"Flat",L"0",L"0",L"USD -85.73"}};
    auto partial=rows;NormalizeHistoryMoney(partial);
    const auto pending=BuildAccountSummary(partial,scope,L"2026-12-01",L"2026-12-23");
    assert(pending[1].size()==2);
    assert(pending[1].at(L"EUR").cents==-25305);
    assert(pending[1].at(L"USD").cents==-13063);
    assert(pending[1].at(L"USD").missing>0); // target component is never advertised as full total
    auto partialCurve=mcst::BuildPerformanceHistory({{L"2026-12-23 23:17",L"-44.90",L"",L"-85.73"}},partial,scope,L"2026-12-01",L"2027-01-01",false);
    assert(partialCurve.foreignClosed==1);
    // Test rate only: 1 EUR = 1.10 USD. The expected full combined amount is -408.99 USD.
    reportingRates[{L"EUR",L"USD",L"2026-12-23"}]={1.10,GetTickCount64()};
    auto converted=rows;NormalizeHistoryMoney(converted);
    const auto complete=BuildAccountSummary(converted,scope,L"2026-12-01",L"2026-12-23");
    assert(complete[1].size()==1&&complete[1].at(L"USD").Complete());
    assert(complete[1].at(L"USD").cents==-40899);
    assert(rows[0][8]==L"EUR -253.05");
    historyRows=rows;performanceSampleRows.clear();historicalFxLoaded=true;
    performanceSampleRows[{scope.profile,scope.account,L"USD",L"2026-12-23 23:17"}]=
        {scope.profile,scope.account,L"USD",L"2026-12-23 23:17",L"-44.90",L"",L"-85.73",L"utc"};
    DB db;
    const auto inputs=ReadHistoryInputs(db,scope,L"2026-12-01",L"2027-01-01");
    auto openMonth=ReadSharedMonthlyHistory(db,scope,L"2026-12-01",nullptr,true);
    auto performanceMonth=ReadSharedMonthlyHistory(db,scope,L"2026-12-01",&inputs,true);
    assert(openMonth.foreignClosed==0&&performanceMonth.foreignClosed==0);
    assert(openMonth.points.back().value[1]==complete[1].at(L"USD").cents);
    assert(performanceMonth.points.back().value[1]==openMonth.points.back().value[1]);
    assert(performanceMonth.points.back().value[0]==-36409);
    assert(performanceMonth.points.back().open==-4490);
    // Incomplete historical sample is a gap and counted; no fictitious zero curve.
    auto missing=mcst::BuildPerformanceHistory({{L"2026-12-23 23:17",L"",L"",L"",L"FX_MISSING"}},converted,scope,L"2026-12-01",L"2027-01-01",false);
    assert(missing.fxMissingSamples==1&&!missing.points.back().value[1]);
    // A cached historical job must leave the queue, as must a previous target.
    reportingPending.clear();reportingRates.clear();
    reportingPending[{L"EUR",L"USD",L"2026-12-20"}]=0;
    reportingRates[{L"EUR",L"USD",L"2026-12-20"}]={1.1,100};
    reportingPending[{L"USD",L"EUR",L"2026-12-23"}]=0;
    reportingPending[{L"EUR",L"USD",L"2026-01-01"}]=0;
    reportingPending[{L"EUR",L"USD",L"2026-12-23"}]=0;
    reportingPending[{L"EUR",L"USD",L""}]=0;
    const auto jobs=TakeReportingWork(L"2026-12-23",GetTickCount64());
    assert(jobs.size()==3&&jobs[0].day.empty()&&jobs[1].day==L"2026-12-23"&&jobs[2].day==L"2026-01-01");
    assert(reportingPending.size()==3);
    assert(TakeReportingWork(L"2026-12-23",GetTickCount64()).empty());
    std::cout<<"Screenshot regression: pending EUR -253.05 plus USD -130.63 preserved; full converted total, both chart endpoints, source preservation, FX gaps, cache pruning and live/month priority passed.\n";
}

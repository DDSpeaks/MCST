#define main RunOldTradingHarness
#include "TradingPerformanceHarness.cpp"
#undef main
#include "../MCST.Shared/ReportingCurrencyPolicy.h"
int main() {
    const auto check=[](bool ok,const char* why){if(!ok)throw std::runtime_error(why);};
    std::int64_t amount=0;
    check(mcst::ConvertReportingCents(10000,.92L,amount)&&amount==9200,"positive conversion");
    check(mcst::ConvertReportingCents(-10000,.92L,amount)&&amount==-9200,"negative conversion");
    check(!mcst::ConvertReportingCents(100,-1,amount),"negative rate");
    check(!mcst::ConvertReportingCents(INT64_MAX,2,amount),"overflow");
    check(!mcst::ConvertReportingCents(100,std::numeric_limits<long double>::quiet_NaN(),amount),"nan");
    preferenceIni.clear();reportingRates.clear();reportingPending.clear();
    mockLocalTime.wYear=2026;mockLocalTime.wMonth=12;mockLocalTime.wDay=23;
    check(SaveReportingCurrency(L"EUR"),"save EUR including zero flush result");
    check(!SaveReportingCurrency(L"JPY"),"unsupported target");
    EnsureReportingSettings();check(reportingTarget==L"EUR","load persistent EUR");
    reportingRates[{L"USD",L"EUR",L"2026-12-22"}]={.92,GetTickCount64()};
    const mcst::PerformanceRows original={{L"Broker",L"Account",L"2026-12-22",L"22/12/2026 12:00",L"A",L"Flat",L"0",L"0",L"USD 100.00"},
        {L"Broker",L"Account",L"2026-12-22",L"22/12/2026 12:00",L"B",L"Flat",L"0",L"0",L"EUR -10.00"}};
    auto converted=original;NormalizeHistoryMoney(converted);
    check(converted[0][8]==L"92.00 EUR"&&converted[1][8]==L"-10.00 EUR","closed conversion exactly once");
    check(original[0][8]==L"USD 100.00","source preserved");
    auto history=mcst::BuildPerformanceHistory({},converted,{L"Broker",L"Account",L"EUR"},L"2026-12-01",L"2027-01-01",false);
    check(history.foreignClosed==0&&history.points.back().value[0]==8200,"history sum");
    ecbRates={{L"2026-12-22",2.0}};
    auto again=original;NormalizeHistoryMoney(again);check(again[0][8]==converted[0][8],"current FX cannot rewrite history");
    ecbRates.clear();check(SaveReportingCurrency(L"USD"),"change target while running");EnsureReportingSettings();
    converted=original;NormalizeHistoryMoney(converted);
    check(converted[0][8]==L"100.00 USD"&&converted[1][8]==L"EUR -10.00","missing historical FX retains original unit");
    check(!reportingPending.empty(),"historical work queued");
    reportingRates[{L"EUR",L"USD",L"2026-12-22"}]={2,0};
    converted=original;NormalizeHistoryMoney(converted);
    check(converted[1][8]==L"-20.00 USD","new target independently converted from source");
    preferenceWriteFails=true;check(!SaveReportingCurrency(L"EUR"),"failed write surfaced");preferenceWriteFails=false;
    check(LoadReportingCurrency()==L"USD","failed write leaves target unchanged");
    check(SaveReportingCurrency(L"EUR"),"toggle back");EnsureReportingSettings();
    check(ConvertReportMoney(L"ABC 4.00",L"")==L"ABC 4.00","unknown source unchanged");
    // Native last-known open P/L is converted only for presentation.
    openLatest={};openKnownViews.clear();openContinuity={};
    openLatest.accounts.ok=openLatest.openPositions.ok=true;openLatest.processId=10;
    openLatest.openPositions.rows={{L"Broker",L"Account",L"A",L"Long",L"1",L"5",L"USD 100",L"now"}};
    openLatest.accounts.rows={{L"Broker",L"Account",L"USD 1000",L"USD 1000"}};
    openCaptured=now();openReadTick=GetTickCount64();ObserveOpenPositionRead(openLatest);
    ecbRates={{L"2026-12-22",1.0/.92}};
    auto view=DisplayOpenView({L"Broker",L"Account",L"EUR"});
    check(view.current.cents==9200&&view.positions[0].currency==L"EUR","open P/L conversion");
    check(openLatest.openPositions.rows[0][6]==L"USD 100","raw open P/L preserved");
    reportingRates.clear();ecbRates.clear();view=DisplayOpenView({L"Broker",L"Account",L"EUR"});
    check(view.current.missing>0&&!view.current.Available()&&view.positions[0].currency==L"USD","missing open FX never relabelled or summed");
    mockLoadLibrary=true;
    mockProcAddresses={{"sqlite3_open16",reinterpret_cast<void*>(mockOpen)},{"sqlite3_close",reinterpret_cast<void*>(mockClose)},{"sqlite3_exec",reinterpret_cast<void*>(mockExec)},{"sqlite3_prepare_v2",reinterpret_cast<void*>(mockPrepare)},{"sqlite3_bind_text16",reinterpret_cast<void*>(mockBind)},{"sqlite3_step",reinterpret_cast<void*>(mockStep)},{"sqlite3_finalize",reinterpret_cast<void*>(mockFinalize)},{"sqlite3_column_text16",reinterpret_cast<void*>(mockColumn)}};
    reportingRates.clear();reportingFxRows.clear();historicalFxLoaded=false;
    TrackerStatusSnapshot rates;rates.bridgeVersion=199;rates.hostActiveInterval=rates.hostRequestedInterval=5;rates.hostAgeMs=0;
    rates.historicalRates.push_back({L"USD",L"EUR",L"2026-12-22",.92000000000000004,46000});
    reportingFxRows[{L"USD",L"EUR",L"2026-12-22"}]={L"USD",L"EUR",L"2026-12-22",L"0.92000000000000004",L"",L"",L"Legacy MC"};
    rates.automaticRates.push_back({L"USD",L"EUR",.1,46000,GetTickCount64()});
    ServiceReportingFx(rates);check(reportingFxRows.size()==1,"legacy historical rate retained, Bridge rates ignored");
    reportingRates.clear();historicalFxLoaded=false;{DB db;LoadHistoricalFx(db);}
    auto warmed=original;NormalizeHistoryMoney(warmed);check(warmed[0][8]==L"92.00 EUR","17-digit rate survives restart");
    historyRows=original;performanceSampleRows.clear();
    performanceSampleRows[{L"Broker",L"Account",L"USD",L"2026-12-22 12:00"}]={L"Broker",L"Account",L"USD",L"2026-12-22 12:00",L"100.00",L"50.00",L"100.00",L"source"};
    performanceSampleRows[{L"Broker",L"Account",L"EUR",L"2026-12-22 12:00"}]={L"Broker",L"Account",L"EUR",L"2026-12-22 12:00",L"10.00",L"5.00",L"-10.00",L"source"};
    {DB db;const auto input=ReadHistoryInputs(db,{L"Broker",L"Account",L"EUR"},L"2026-12-01",L"2027-01-01");
     check(input.samples.size()==1&&input.samples[0][1]==L"102.00"&&input.samples[0][2]==L"51.00","historical samples aggregate currencies once");}
    check(performanceSampleRows.begin()->second[2]==L"EUR","stored samples retain source currency");
    ecbRates={{L"2026-12-22",1.0/.92}};
    auto statusSource=openLatest;statusSource.positionHistory.rows={{L"22/12/2026 12:00",L"Broker",L"Account",L"A",L"Flat",L"0",L"0",L"USD 100.00"}};
    auto statusCopy=MakeReportingStatusSnapshot(statusSource,L"DMY");
    check(statusCopy.openPositions.rows[0][6]==L"92.00 EUR"&&statusCopy.positionHistory.rows[0][7]==L"92.00 EUR","status reports share conversion policy");
    check(statusSource.openPositions.rows[0][6]==L"USD 100","status source snapshot untouched");
    MockWindow closed;closed.visible=true;window=&closed;InitializeMonthlyPanel(&closed);
    SetDlgItemTextW(&closed,1,L"2026-12-01");SetDlgItemTextW(&closed,2,L"2026-12-22");
    SetDlgItemTextW(&closed,3,L"Account");SetDlgItemTextW(&closed,6,L"Broker");report(&closed);
    check(chartView.data.series.size()==1&&chartView.data.series[0].currency==L"EUR","closed selector follows target");
    check(ClosedSummaryGroups()[2][L"EUR"].cents==8200,"closed card shares converted history sum");
    ecbFetchFailed=true;mockTickCount+=200000;
    auto staleView=DisplayOpenView({L"Broker",L"Account",L"EUR"});
    check(staleView.current.cents==9200&&staleView.displayStale,"stale FX and positions retain known P/L");
    std::cout<<"Reporting currency: persistent/live selection, signs, invalid rates, overflow, history isolation, missing FX, original preservation and open totals passed.\n";
}

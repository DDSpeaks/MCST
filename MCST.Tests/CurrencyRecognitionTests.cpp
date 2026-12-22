#include "../MCST.Shared/PerformanceHistoryPolicy.h"
#include "../MCST.Shared/EntryValuePolicy.h"
#include "../MCST.Shared/MonthlyChartPolicy.h"
#include <iostream>
#include <stdexcept>
int main() {
    const auto check=[](bool ok,const char* why){if(!ok)throw std::runtime_error(why);};
    const mcst::PerformanceRows rows={
        {L"TradeStation",L"T1",L"2026-12-01",L"2026-12-01 10:00",L"A",L"Flat",L"0",L"",L"$500"},
        {L"TradeStation",L"T1",L"2026-12-02",L"2026-12-02 10:00",L"B",L"Flat",L"0",L"",L"($25)"},
        {L"TradeStation",L"T1",L"2026-12-03",L"2026-12-03 10:00",L"C",L"Flat",L"0",L"",L"\u20ac100"},
        {L"TradeStation",L"T1",L"2026-12-04",L"2026-12-04 10:00",L"D",L"Flat",L"0",L"",L"(30\u20ac)"}};
    for(const auto& item:std::vector<std::pair<std::wstring,std::int64_t>>{{L"USD",47500},{L"EUR",7000}}) {
        const mcst::PerformanceSeries scope{L"TradeStation",L"T1",item.first};
        const auto amount=mcst::ReportedPerformanceRange(rows,scope,L"2026-12-01",L"2026-12-31");
        check(amount.Complete()&&amount.cents==item.second,"Realized range currency policy differs");
        const auto groups=mcst::RealizedGroups(rows,scope,L"2026-12-01",L"2026-12-31");
        check(groups.at(item.first).cents==item.second,"Realized groups currency policy differs");
        const auto history=mcst::BuildPerformanceHistory({},rows,scope,L"2026-12-01",L"2027-01-01",false);
        check(mcst::HistorySummaryValue(history,0,L"2027-01-01")==item.second,"Performance History currency policy differs");
        const auto chart=mcst::BuildMonthlyChart(rows,L"2026-12-01",L"2026-12-31",L"T1",L"TradeStation");
        const auto buckets=mcst::MonthlyChartBuckets(chart,{scope.profile,scope.account,scope.currency});
        check(buckets.size()==1&&buckets[0].HasValue()&&buckets[0].cents==item.second,"Closed Positions chart currency policy differs");
    }
    const mcst::PerformanceRows positions={{L"TradeStation",L"T1",L"DBI",L"Long",L"1",L"4.037",L"-$4.45",L"now"}};
    const auto open=mcst::BuildOpenPerformance(positions,true,{},false,{}, {L"TradeStation",L"T1",L"USD"});
    check(open.current.Complete()&&open.current.cents==-445,"Open Positions currency policy differs");
    check(mcst::EntryValueText(L"2",L"$1,234.56")==L"2469.12 USD"&&mcst::EntryValueText(L"2",L"CAD $ 1.25")==L"2.50 CAD","Entry value recognition differs");
    check(mcst::NormalizeReportedCurrencySymbols(L"$ 4.50")==mcst::ResolveReportedDollar(L"$ 4.50",L"EUR"),"Configured display currency changes reported money identity");
    std::wstring unit;std::int64_t cents=0;
    check(!mcst::ParseReportedMoney(L"USD \u20ac 5",unit,cents)&&!mcst::ParseReportedMoney(L"$\u20ac5",unit,cents),"Conflicting currencies accepted");
    std::cout<<"Shared currency policy: raw $/EUR across open, realized, closed charts, Performance History and entry values; conflicts and currency-choice independence passed.\n";
}

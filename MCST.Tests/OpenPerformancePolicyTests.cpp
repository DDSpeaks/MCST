#include "../MCST.Shared/OpenPerformancePolicy.h"
#include <iostream>
#include <stdexcept>
namespace {
void Check(bool ok, const char* message) { if (!ok) throw std::runtime_error(message); }
using Rows = mcst::PerformanceRows;
std::vector<std::wstring> Position(const std::wstring& side = L"Long", const std::wstring& pl = L"150.00 USD")
{
    return {L"Broker", L"Account", L"ABC", side, L"10", L"100.00", pl, L"2026-12-19 14:32:00"};
}
std::vector<std::wstring> Order(const std::wstring& quantity = L"10", const std::wstring& price = L"110.00", const std::wstring& id = L"123")
{
    return {L"Broker", L"Account", L"ABC", L"Sell", L"Stop", L"Working", quantity, price, id, L""};
}
}
int main()
{
    std::vector<mcst::PositionPerformance> sorted(3);
    sorted[0].instrument=L"SATL"; sorted[1].instrument=L"axti"; sorted[2].instrument=L"BLZE";
    sorted[0].current=123;
    mcst::SortPositionReports(sorted);
    Check(sorted[0].instrument==L"axti" && sorted[1].instrument==L"BLZE" && sorted[2].current==123, "Ticker order or row identity failed");
    Check(mcst::kPositionChartPageSize==10, "Page size wrong");
    for (int width : {400, 600, 800}) for (std::size_t n=1;n<=10;++n) {
        int last=110;
        for(std::size_t i=0;i<n;++i) {
            const auto slot=mcst::PositionSlot(110,width,i,n);
            Check(slot.left==last && slot.firstBar>=slot.left && slot.firstBar+slot.barWidth<=slot.secondBar && slot.secondBar+slot.barWidth<=slot.right, "Bars overlap or escape slot");
            last=slot.right;
        }
        Check(last==width,"Unused or clipped plot width");
    }
    for(int count : {9,10}) {
        std::vector<mcst::PositionLabelRect> used;
        for(int i=0;i<count;++i) {
            auto slot=mcst::PositionSlot(110,800,i,count);
            for(int j=0;j<2;++j) {
                int center=(j?slot.secondBar:slot.firstBar)+slot.barWidth/2;
                auto r=mcst::PositionTipLabel(center,550,j!=0,55,16,110,800,459,684,used);
                Check(r.left>=110&&r.right<=800&&r.top>=459&&r.bottom<=684,"Tip label outside plot");
                for(const auto& other:used) Check(!mcst::PositionLabelOverlap(r,other),"Tip labels overlap");
                used.push_back(r);
            }
        }
    }
    auto above=mcst::PositionTipLabel(200,510,false,50,16,110,800,459,684,{});
    auto below=mcst::PositionTipLabel(200,610,true,50,16,110,800,459,684,{});
    Check(above.bottom==507&&below.top==613,"Labels not anchored to bar tip");
    const mcst::PerformanceSeries series{L"Broker", L"Account", L"USD"};
    const mcst::InstrumentTermsMap terms{{{L"Broker", L"Account", L"ABC"}, {L"USD", 1}}};
    auto build = [&](const Rows& positions, const Rows& orders, bool ok = true) {
        return mcst::BuildOpenPerformance(positions, ok, orders, true, terms, series);
    };
    auto data = build({Position()}, {Order()});
    Check(data.current.Complete() && data.current.cents == 15000, "Current P/L failed");
    Check(data.stop.Complete() && data.stop.cents == 10000, "Long stop P/L failed");
    Check(build({Position()}, {Order(L"10", L"90")}).stop.cents == -10000, "Losing stop must stay negative");
    auto shortOrder = Order(L"10", L"95"); shortOrder[3] = L"Buy to Cover";
    Check(build({Position(L"Short")}, {shortOrder}).stop.cents == 5000, "Short direction wrong");
    auto split = Order(L"4", L"110"); auto split2 = Order(L"6", L"105", L"124");
    Check(build({Position()}, {split, split2}).stop.cents == 7000, "Multi-stop quantity-weighted result wrong");
    Check(!build({Position()}, {split}).stop.Complete(), "Partial stop incorrectly treated as full coverage");
    Check(!build({Position()}, {Order(), split2}).stop.Available(), "Excess closing quantity accepted");
    Check(build({Position()}, {Order(), Order()}).stop.cents == 10000, "Duplicate order counted twice");
    auto conflict = Order(); conflict[7] = L"109";
    Check(!build({Position()}, {Order(), conflict}).stop.Available(), "Conflicting versions of order accepted");
    split[9] = split2[9] = L"OCO";
    Check(!build({Position()}, {split, split2}).stop.Available(), "OCO alternatives summed");
    auto bad = Order(); bad[5] = L"Cancelled";
    Check(!build({Position()}, {bad}).stop.Available(), "Cancelled stop accepted");
    for (auto state : {L"Rejected", L"Filled", L"Expired", L"Sent", L"Pre-cancelled"}) {
        bad = Order(); bad[5] = state;
        Check(!build({Position()}, {bad}).stop.Available(), "Nonworking order accepted");
    }
    bad = Order(); bad[4] = L"Stop Limit";
    Check(!build({Position()}, {bad}).stop.Available(), "Stop-limit counted as assured stop exit");
    bad = Order(); bad[3] = L"Sell Short";
    Check(!build({Position()}, {bad}).stop.Available(), "Entry stop mistaken for closing stop");
    bad = Order(); bad[8].clear();
    Check(!build({Position()}, {bad}).stop.Available(), "Missing order identity accepted");
    auto other = Order(); other[1] = L"Other account";
    Check(!build({Position()}, {other}).stop.Available(), "Cross-account stop used");
    other = Order(); other[0] = L"Other broker";
    Check(!build({Position()}, {other}).stop.Available(), "Cross-broker stop used");
    auto noTerms = mcst::BuildOpenPerformance({Position()}, true, {Order()}, true, {}, series);
    Check(noTerms.current.Available() && !noTerms.stop.Available(), "Missing point value was guessed");
    auto futureTerms = terms; futureTerms.begin()->second.pointValue = 50;
    Check(mcst::BuildOpenPerformance({Position()}, true, {Order()}, true, futureTerms, series).stop.cents == 500000, "Contract multiplier not applied");
    futureTerms.begin()->second.currency = L"EUR";
    Check(!mcst::BuildOpenPerformance({Position()}, true, {Order()}, true, futureTerms, series).stop.Available(), "Currency silently converted");
    auto entryFx = Position(); entryFx[5] = L"100.00 EUR";
    Check(!build({entryFx}, {Order()}).stop.Available(), "Entry currency mismatch ignored");
    auto duplicate = build({Position(), Position()}, {Order()});
    Check(!duplicate.current.Available() && !duplicate.stop.Available(), "Duplicate position double counted");
    auto unknown = Position(); unknown[6] = L"150.00"; unknown[2] = L"UNVERIFIED";
    data = build({Position(), unknown}, {Order()});
    Check(data.current.missing > 0 && !data.current.Complete(), "Unknown-currency row disappeared");
    Check(!build({{L"Broker", L"Account"}}, {}).current.Available(), "Malformed row became zero");
    Check(build({}, {}).current.Complete() && build({}, {}).current.cents == 0, "Confirmed empty scope not zero");
    Check(!build({}, {}, false).current.Available(), "Failed position read became zero");
    Check(!mcst::BuildOpenPerformance({Position()}, true, {}, false, terms, series).stop.Available(), "Failed Orders read assumed protection");
    auto decimal = Order(L"10", L"110,25");
    Check(build({Position()}, {decimal}).stop.cents == 10250, "Comma decimals failed");
    decimal[7] = L"110.250";
    Check(!build({Position()}, {decimal}).stop.Available(), "Ambiguous decimal format guessed");
    Rows history{{L"Broker", L"Account", L"2026-12-19", L"x", L"ABC", L"Flat", L"0", L"0", L"50.00 USD"},
        {L"Broker", L"Account", L"2026-12-18", L"x", L"ABC", L"Flat", L"0", L"0", L"20.00 EUR"}};
    Check(mcst::ReportedPerformanceRange(history, series, L"2026-12-01", L"2026-12-19").cents == 5000, "Realized currencies mixed");
    Check(!mcst::ReportedPerformanceRange(history, series, L"2026-12-01", L"2026-12-02").Available(), "Missing history became zero");
    std::int64_t a = 0, b = 0;
    Check(mcst::PerformanceMinute(L"2024-02-29 23:59", a) && mcst::PerformanceMinute(L"2024-03-01 00:01", b) && b - a == 2, "History time coordinates wrong");
    Check(!mcst::PerformanceMinute(L"2026-02-29 00:00", a), "Invalid history timestamp accepted");
    std::cout << "Open performance policy: long/short, split stops, OCO, state, scope, currency, multipliers, unknown data and time coordinates passed.\n";
}

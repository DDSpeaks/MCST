#include "../MCST.Shared/StrategyStopLogPolicy.h"
#include <iostream>
#include <stdexcept>
namespace {
void Check(bool ok, const char* text) { if (!ok) throw std::runtime_error(text); }
std::wstring Header()
{
    return L"RunID;Action;EntryDateTime;ExitDateTime;Name;SL;SLDateTime;SLReason;Entry value (EUR);Daily P/L (EUR);Total P/L (EUR);Profit-%;Days;Time(hh:mm:ss);BrokerName;AccountNumber;LogTradeReason;SchemaVersion;TradeID;TradeOrigin;TradeResultIncluded;EventBarDateTime;LogWriteDateTime;Symbol;RequestedQty;ObservedQty;EntryPrice;ExitPrice;OldStop;PositionProfitOriginal;PriceAndProfitCurrency;AccountCurrency;ConversionAsOf;OrderReferencePrice;OrderRequestedValue\n";
}
std::wstring Row(std::wstring action, std::wstring price, std::wstring stamp = L"2026-12-18 23:00:05", std::wstring origin = L"BACKTEST", std::wstring id = L"CONFIRMED")
{
    std::vector<std::wstring> values(35);
    values[0]=L"RUN"; values[1]=action; values[2]=action==L"POSITION_OPEN"?L"2026-12-18 10:00:00":L"";
    values[5]=price; values[14]=L"TradeStation";values[15]=L"DEMO";values[17]=L"5";values[18]=id;values[19]=origin;
    values[21]=L"2026-12-18 16:00:00";values[22]=stamp;values[23]=L"1hr-IONQ";values[25]=L"14";values[26]=L"32,47000000";
    values[30]=L"USD";values[31]=L"EUR";
    std::wstring result;
    for (std::size_t i=0;i<values.size();++i) { if (i) result+=L';';result+=values[i]; }
    return result+L"\n";
}
}
int main()
{
    const auto content=Header()+Row(L"POSITION_OPEN",L"",L"2026-12-18 17:00:04")+Row(L"STOP_CHANGED",L"35,98");
    const auto parsed=mcst::ParseStrategyStopLog(content,L"_LIVE_TradesAndStops_IONQ_1hr.csv",{L"CONFIRMED"});
    Check(parsed.complete&&parsed.events.size()==2,"V5 actual header aliases not parsed");
    auto position=mcst::ReadPositionPerformance({L"TradeStation",L"DEMO",L"IONQ",L"Long",L"14",L"32,470",L"54.40 EUR",L"now"});
    std::int64_t now=0;mcst::PerformanceMinute(L"2026-12-19 18:00",now);
    auto match=mcst::MatchStrategyStop(position,parsed,L"TradeStation",now,168);
    Check(match.known&&std::fabs(match.price-35.98L)<1e-8L&&match.currency==L"USD","Confirmed V5 live trade stop missing");
    auto strict=mcst::ParseStrategyStopLog(content,L"_LIVE_TradesAndStops_IONQ_1hr.csv");
    Check(strict.events.empty(),"BACKTEST origin accepted without exact confirmation");
    auto closed=mcst::ParseStrategyStopLog(content+Row(L"SELL",L"35,98",L"2026-12-19 12:00:00"),L"_LIVE_TradesAndStops_IONQ_1hr.csv",{L"CONFIRMED"});
    Check(!mcst::MatchStrategyStop(position,closed,L"TradeStation",now,168).known,"Closed trade stop reused");
    auto other=position;other.key={L"TradeStation",L"OTHER",L"IONQ"};
    Check(!mcst::MatchStrategyStop(other,parsed,L"TradeStation",now,168).known,"Cross-account stop used");
    other=position;other.quantity=15;
    Check(!mcst::MatchStrategyStop(other,parsed,L"TradeStation",now,168).known,"Wrong quantity accepted");
    Check(!mcst::MatchStrategyStop(position,parsed,L"Other",now,168).known,"Wrong broker accepted");
    Check(!mcst::MatchStrategyStop(position,parsed,L"TradeStation",now+20000,168).known,"Stale stop accepted");
    Check(mcst::ParseStrategyStopLog(content,L"Backtesting_TradesAndStops_IONQ.csv",{L"CONFIRMED"}).events.empty(),"Backtest file accepted");
    Check(!mcst::ParseStrategyStopLog(content.substr(0,content.size()-1),L"_LIVE_TradesAndStops_IONQ.csv",{L"CONFIRMED"}).complete,"Partial write accepted");
    auto conflicting=mcst::ParseStrategyStopLog(content+Row(L"STOP_CHANGED",L"36,00"),L"_LIVE_TradesAndStops_IONQ.csv",{L"CONFIRMED"});
    Check(!mcst::MatchStrategyStop(position,conflicting,L"TradeStation",now,168).known,"Conflicting same-time stops accepted");
    mcst::OpenPerformanceData view;view.positions={position};view.current.Add(position.current);
    mcst::InstrumentTermsMap terms{{position.key,{L"USD",1}}};
    mcst::ApplyStrategyStopFallback(view,parsed,false,L"TradeStation",now,168,terms);
    Check(view.positions[0].logStop&&view.positions[0].stopPriceText==L"35,98 USD"&&!view.stop.Available(),"USD stop was added to EUR totals or hidden");
    view.positions[0].currency=L"USD";view.positions[0].stopStatus=L"Orders unavailable";
    mcst::ApplyStrategyStopFallback(view,parsed,false,L"TradeStation",now,168,terms);
    Check(view.stop.Complete()&&view.stop.cents==4914,"Stock stop P/L calculation failed");
    mcst::PerformanceRows history{{L"TradeStation",L"DEMO",L"2026-12-02",L"x",L"A",L"Flat",L"0",L"0",L"-228.73 EUR"},
        {L"TradeStation",L"DEMO",L"2026-12-18",L"x",L"B",L"Flat",L"0",L"0",L"-24.32 EUR"}};
    const mcst::PerformanceSeries scope{L"TradeStation",L"DEMO",L"EUR"};
    Check(mcst::ReportedPerformanceRange(history,scope,L"2026-01-01",L"2026-12-17").cents==-22873 &&
        mcst::ReportedPerformanceRange(history,scope,L"2026-12-01",L"2026-12-19").cents==-25305,"Distinct period totals were forced to agree");
    std::vector<std::wstring> fields;
    Check(mcst::StopCsvRow(L"\"a;b\";\"c\"\"d\"",L';',fields)&&fields[0]==L"a;b"&&fields[1]==L"c\"d","Quoted CSV parser failed");
    Check(mcst::StopSymbol(L"1hr-IONQ")==L"ionq"&&mcst::StopSymbol(L"BRK-B")==L"brk-b","Interval stripping changed ticker");
    std::cout<<"V5 actual-schema stop-log tests passed: explicit origin confirmation, latest stop, entry linkage, closures, scope, stale/partial/conflicting data and currency separation.\n";
}

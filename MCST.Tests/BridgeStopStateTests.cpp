#include "../MCST.Shared/BridgeStopSample.h"
#include <cassert>
#include <iostream>
using namespace mcst;
int main(){
    const auto position=ReadPositionPerformance({L"TradeStation",L"A1",L"IONQ",L"Long",L"14",L"32,470",L"USD 1.00",L""});
    std::vector<std::wstring> order(32);order[3]=L"IONQ";order[7]=L"Stop";order[8]=L"Sell";
    order[9]=L"14";order[10]=L"0";order[11]=L"14";order[13]=L"35,67";order[17]=L"TradeStation";order[18]=L"A1";order[19]=L"123";
    auto verify=[&](const PerformanceRows& orders,bool expected){
        OpenPerformanceData view;view.series={L"TradeStation",L"A1",L"USD"};view.stop.missing=1;view.positions={position};
        ShowStopSample(view.positions[0],orders);
        EstimateBridgeStops(view,{{position.key,InstrumentTerms(L"USD",1)}});
        assert(view.positions[0].stopKnown==expected);
        if(expected){assert(view.stop.Complete()&&view.stop.cents==4480);assert(ReportPositionEntry(view.positions[0])==L"32.470");assert(ReportPositionStop(view.positions[0])==L"35.67");assert(view.positions[0].stopStatus.find(L"unverified")!=std::wstring::npos);}
        else assert(!view.stop.Available()&&view.stop.missing==1);
    };
    for(auto state:{L"Sent",L"Submitted",L"Working",L"Accepted",L"Partially filled"}){order[12]=state;verify({order},true);}
    for(auto state:{L"Rejected",L"Cancelled",L"Canceled",L"Filled",L"Expired",L"Saved",L"Unknown"}){order[12]=state;verify({order},false);}
    order[12]=L"Submitted";auto second=order;second[19]=L"456";verify({order,second},false);
    second=order;second[12]=L"Cancelled";verify({order,second},false);
    second=order;second[11]=L"10";verify({second},false);
    OpenPerformanceData noEvidence;noEvidence.series={L"TradeStation",L"A1",L"USD"};noEvidence.positions={position};noEvidence.stop.missing=1;
    noEvidence.positions[0].stopSource=L"Bridge sample";noEvidence.positions[0].stopPriceText=L"35,67";noEvidence.positions[0].stopStatus=L"WARNING: Submitted unverified | Bridge #123";
    EstimateBridgeStops(noEvidence,{{position.key,InstrumentTerms(L"USD",1)}});assert(!noEvidence.positions[0].stopKnown);
    assert(ReportQuantityText(L"1 000,5")==L"1000.5");
    assert(ReportPriceText(L"EUR 1.234,56")==L"1234.56 EUR");
    assert(ReportPriceText(L"1,234")==L"1,234"); // ambiguous input is not guessed
    auto log=position;log.stopPriceText=L"35,67 USD (candidate)";assert(ReportPositionStop(log)==L"35.67 USD (candidate)");
    log.stopPriceText=L"7 @ 35,67; 7 @ 35,80";assert(ReportPositionStop(log)==L"7 @ 35.67; 7 @ 35.80");
    std::cout<<"Bridge states, duplicate/cancelled/partial coverage and decimal rendering passed.\n";
}

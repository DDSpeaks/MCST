#include "../MCST.Shared/StrategyStopLogPolicy.h"
#include <cassert>
#include <fstream>
#include <iostream>
int main() {
    std::int64_t minute=0;assert(mcst::PerformanceMinute(L"2026-12-20 07:00",minute));
    const wchar_t* symbols[]={L"IONQ",L"MGNI",L"SATL"};
    const wchar_t* entries[]={L"32,470",L"32,880",L"2,244"};
    const wchar_t* quantities[]={L"14",L"14",L"203"};
    const long double stops[]={35.98L,32.22L,2.79L};
    for(int i=0;i<3;++i) {
        std::wstring name=L"_LIVE_TradesAndStops_"+std::wstring(symbols[i])+L"_1hr.csv";
        std::ifstream input("MCST.Tests/Fixtures/LiveStops/"+std::string(name.begin(),name.end()));
        std::string bytes((std::istreambuf_iterator<char>(input)),{});assert(!bytes.empty());
        const auto log=mcst::ParseStrategyStopLog(std::wstring(bytes.begin(),bytes.end()),name);
        assert(log.complete&&!log.events.empty());
        auto position=mcst::ReadPositionPerformance({L"Broker",L"A1",symbols[i],L"Long",quantities[i],entries[i],L"USD 1.00",L""});
        const auto match=mcst::MatchStrategyStop(position,log,L"Broker",minute,168);
        assert(std::fabs(match.price-stops[i])<1.0e-8L);
        assert(i==2?(!match.known&&match.candidate):(match.known&&!match.candidate));
        mcst::OpenPerformanceData view;view.positions.push_back(position);view.stop.missing=1;
        // Missing native calculation must not suppress a clearly-labelled log fallback.
        view.positions[0].stopStatus=L"Verify instrument currency and point value";
        mcst::ApplyStrategyStopFallback(view,log,true,L"Broker",minute,168,{});
        assert(!view.positions[0].stopPriceText.empty()&&!view.positions[0].stopKnown);
        mcst::InstrumentTermsMap terms{{position.key,{L"USD",1}}};
        view.positions[0]=position;
        mcst::ApplyStrategyStopFallback(view,log,false,L"Broker",minute,168,terms);
        if(i<2)assert(view.positions[0].stopKnown&&view.stop.Complete());
        else assert(!view.positions[0].stopKnown&&view.stop.missing==1);
        auto wrong=position;std::get<1>(wrong.key)=L"OTHER";
        assert(!mcst::MatchStrategyStop(wrong,log,L"Broker",minute,168).known);
        view.positions[0].stopKnown=true;view.positions[0].stop=123;view.positions[0].stopPriceText=L"native";
        mcst::ApplyStrategyStopFallback(view,log,true,L"Broker",minute,168,terms);
        assert(view.positions[0].stop==123&&view.positions[0].stopPriceText==L"native");
    }
    std::cout<<"Corrected live-log fixtures: direction, decimal entry, latest stops, SATL mismatch candidate, native priority and account isolation passed.\n";
}

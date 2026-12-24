#include "../MCST.Shared/EcbFxPolicy.h"
#include <stdexcept>
#include <iostream>
namespace {
void require(bool ok){if(!ok)throw std::runtime_error("ECB FX policy regression");}
}
void RunEcbFxPolicyTests(){
    using namespace mcst;
    const std::string start="<?xml version='1.0' encoding='UTF-8'?><gesmes:Envelope xmlns:gesmes='http://www.gesmes.org/xml/2002-08-01' xmlns='http://www.ecb.int/vocabulary/2002-08-01/eurofxref'><gesmes:subject>Reference rates</gesmes:subject><gesmes:Sender><gesmes:name>European Central Bank</gesmes:name></gesmes:Sender><Cube>";
    const std::string end="</Cube></gesmes:Envelope>";
    EcbRates rates;
    const auto f=[&](const std::string& xml){return ParseEcbXml(start+xml+end,rates);};
    require(f("<Cube time='2026-12-24'><Cube currency='USD' rate='1.25'/><Cube currency='JPY' rate='180.0'/></Cube><Cube time='2026-12-23'><Cube currency='USD' rate='1.2'/></Cube>"));
    require(rates.size()==2&&rates.at(L"2026-12-24")==1.25);
    for(const auto* bad:{"nan","inf","0","-1","1.2x"," 1.2","1.2 "})
        require(!f(std::string("<Cube time='2026-12-24'><Cube currency='USD' rate='")+bad+"'/></Cube>"));
    require(!f("<Cube time='2026-02-29'><Cube currency='USD' rate='1.2'/></Cube>"));
    require(!f("<Cube time='2026-12-24'><Cube currency='JPY' rate='180'/></Cube>"));
    require(!f("<Cube time='2026-12-24'><Cube currency='USD' rate='1.2'/><Cube currency='USD' rate='1.3'/></Cube>"));
    require(!ParseEcbXml("<!DOCTYPE x SYSTEM 'file:///bad'>"+start+end,rates));
    require(!ParseEcbXml(start+"<Cube time='2026-12-24'><Cube currency='USD' rate='1.2'/></Cube>",rates));
    require(rates.size()==2); // failure never changes previous cache
    const auto live=EcbLookup(rates,L"EUR",L"USD",L"",L"2026-12-25",true);
    require(live.rate==1.25&&live.reference==L"2026-12-24"&&!live.stale);
    require(EcbLookup(rates,L"USD",L"EUR",L"",L"2026-12-27",true).rate==.8);
    require(EcbLookup(rates,L"EUR",L"USD",L"2026-12-26",L"2026-12-28",true).reference==L"2026-12-24");
    require(EcbLookup(rates,L"EUR",L"USD",L"2026-12-21",L"2026-12-28",true).rate==0);
    require(EcbLookup(rates,L"EUR",L"USD",L"2026-12-29",L"2026-12-29",true).stale);
    require(EcbLookup(rates,L"EUR",L"USD",L"2026-12-28",L"2026-12-29",true).rate==0); // absent weekday
    require(EcbLookup(rates,L"EUR",L"USD",L"",L"2026-12-28",false).reference==L"2026-12-24");
    require(!EcbLookup(rates,L"EUR",L"USD",L"",L"2026-12-28",false).stale);
    require(EcbLookup(rates,L"EUR",L"USD",L"",L"2026-12-28",true).stale);
    require(EcbExpectedDay(L"2026-04-06",true)==L"2026-04-02"); // Easter weekend
    require(EcbExpectedDay(L"2027-01-03",true)==L"2026-12-31");
    require(EcbLookup(rates,L"USD",L"JPY",L"",L"2026-12-28",true).rate==0);
    std::int64_t amount=0;
    require(ConvertReportingCents(-10000,live.rate,amount)&&amount==-12500);
    std::cout<<"ECB XML atomic validation, exact and prior publication dates, no historical substitution, reciprocal rates, holidays and stale fallback passed.\n";
}

#ifndef _WIN32
int main(){RunEcbFxPolicyTests();}
#endif

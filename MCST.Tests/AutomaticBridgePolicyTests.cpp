#include "../MCST.Shared/AutomaticBridgePolicy.h"
#include "../MCST.Shared/OpenPerformancePolicy.h"
#include <cassert>
#include <limits>
#include <iostream>
int main() {
    mcst::AutomaticInstrument item{L"ABC",L"NASDAQ",L"USD",2,1,100};
    mcst::AutomaticInstrument result;
    assert(mcst::ResolveAutomaticInstrument({item},L"ABC",200,result));
    assert(!mcst::ResolveAutomaticInstrument({item},L"XYZ",200,result));
    assert(!mcst::ResolveAutomaticInstrument({item},L"ABC:NASDAQ",200,result));
    assert(!mcst::ResolveAutomaticInstrument({item},L"ABC",120101,result));
    assert(!mcst::ResolveAutomaticInstrument({item},L"ABC",99,result));
    auto conflict=item; conflict.exchange=L"LSE";
    assert(!mcst::ResolveAutomaticInstrument({item,conflict},L"ABC",200,result));
    conflict=item; conflict.pointValue=50;
    assert(!mcst::ResolveAutomaticInstrument({item,conflict},L"ABC",200,result));
    conflict=item; conflict.pointValue=std::numeric_limits<double>::quiet_NaN();
    assert(!mcst::ResolveAutomaticInstrument({conflict},L"ABC",200,result));
    assert(mcst::AutomaticCurrencyId(L"$")==0);
    assert(mcst::AutomaticFxFactor(L"USD",L"EUR",.9,false)==0);
    assert(mcst::AutomaticFxFactor(L"USD",L"USD",.9,false)==1);
    mcst::PerformanceSeries series{L"Broker",L"A1",L"EUR"};
    mcst::InstrumentTerms terms{L"USD",1}; terms.conversionTarget=L"EUR"; terms.conversionRate=.9L;
    const mcst::InstrumentKey key{L"Broker",L"A1",L"ABC"};
    mcst::PerformanceRows rows{{L"Broker",L"A1",L"ABC",L"Long",L"10",L"100.00 USD",L"90.00 EUR",L""}};
    mcst::PerformanceRows orders{{L"Broker",L"A1",L"ABC",L"Sell",L"Stop",L"Working",L"10",L"110.00 USD",L"id",L""}};
    auto view=mcst::BuildOpenPerformance(rows,true,orders,true,{{key,terms}},series);
    assert(view.current.cents==9000 && view.stop.cents==9000 && view.stop.Complete());
    terms.conversionRate=0;
    assert(!mcst::BuildOpenPerformance(rows,true,orders,true,{{key,terms}},series).stop.Available());
    rows[0][6]=L"90.00";
    assert(!mcst::BuildOpenPerformance(rows,true,orders,true,{{key,terms}},series).current.Available());
    std::cout << "Automatic bridge policy: expiry, identity, conflicts, nonfinite values, FX and currency separation passed.\n";
}

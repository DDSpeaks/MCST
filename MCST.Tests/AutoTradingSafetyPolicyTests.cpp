// Standalone portable test, no Win32 or MultiCharts code execution.
#include "../MCST.Shared/CompatibilityPolicy.h"
#include <cassert>
#include <iostream>
int main() {
    using namespace mcst;
    assert(IsApprovedAutoTradingProfileMode(L"verified",false));
    assert(IsApprovedAutoTradingProfileMode(L"controlled_learned",false));
    assert(!IsApprovedAutoTradingProfileMode(L"auto_adapted",false));
    assert(IsApprovedAutoTradingProfileMode(L"auto_adapted",true));
    assert(!IsApprovedAutoTradingProfileMode(L"unknown",true));
    assert(IsAutoTradingAggregateReadValid(2,2,5,0,0));
    assert(IsAutoTradingAggregateReadValid(2,2,5,4,0));
    assert(!IsAutoTradingAggregateReadValid(2,1,5,4,0));
    assert(!IsAutoTradingAggregateReadValid(2,2,5,4,1));
    assert(!IsAutoTradingAggregateReadValid(0,0,0,0,0));
    assert(!IsAutoTradingAggregateReadValid(2,2,0,0,0));
    assert(!IsAutoTradingAggregateReadValid(2,2,5,6,0));
    assert(!IsAutoTradingAggregateReadValid(2,2,5,-1,0));
    std::cout << "AutoTrading safety policy: PASS (13 cases)\n";
}

#define _WIN32
#include "../MCST.Shared/DisplayNumber.h"
#include <stdexcept>
#include <iostream>
int main() {
    const auto check=[](bool ok){if(!ok)throw std::runtime_error("User decimal separator regression");};
    mockDecimalSeparator=L",";
    check(mcst::UserDecimalSeparator()==L",");
    check(mcst::DisplayMoneyText(-25305)==L"-253,05");
    check(mcst::DisplayMoneyText(0)==L"0,00");
    mockDecimalSeparator=L".";
    check(mcst::DisplayMoneyText(-25305)==L"-253.05");
    mockDecimalSeparator=L""; // failed Windows query: invariant fallback
    check(mcst::DisplayMoneyText(-25305)==L"-253.05");
    check(mcst::ReportedMoneyText(-25305)==L"-253.05");
    check(mcst::DisplayDecimal(L"1.25",L",")==L"1,25");
    std::wstring currency;std::int64_t amount=0;
    check(mcst::ParseReportedMoney(L"-253.05 EUR",currency,amount)&&amount==-25305);
    std::cout<<"Windows user decimal override: comma, dot, fallback, live setting change; invariant storage and MC parsing passed.\n";
}

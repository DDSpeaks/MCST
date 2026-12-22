#include "../MCST.Shared/EntryValuePolicy.h"
#include <iostream>
#include <stdexcept>
int main() {
    const auto check = [](bool ok, const char* message) { if (!ok) throw std::runtime_error(message); };
    std::wstring currency; std::int64_t cents = 0;
    check(mcst::CalculateEntryValue(L"100", L"USD 25.00", currency, cents) && currency == L"USD" && cents == 250000, "Stock entry value incorrect");
    check(mcst::EntryValueText(L"-100", L"25.00 USD") == L"2500.00 USD", "Short entry value must be positive magnitude");
    check(mcst::EntryValueText(L"40", L"120.1250") == L"4805.00 (native)", "Entry price was rounded before multiplication");
    check(mcst::EntryValueText(L"3", L"0.3350") == L"1.01 (native)", "Half-cent rounding is incorrect");
    check(mcst::EntryValueText(L"1.5", L"12.3400 EUR") == L"18.51 EUR", "Fractional quantity incorrect");
    check(mcst::EntryValueText(L"100", L"25,50") == L"2550.00 (native)", "Decimal comma parsing failed");
    check(mcst::EntryValueText(L"2", L"EUR 1.234,56") == L"2469.12 EUR", "European grouping failed");
    check(mcst::EntryValueText(L"2", L"$1,234.56") == L"2469.12 USD", "Shared dollar currency recognition failed");
    check(mcst::EntryValueText(L"1 000", L"12.50") == L"12500.00 (native)", "Grouped quantity failed");
    check(mcst::EntryValueText(L"1,234,567", L"1.00") == L"1234567.00 (native)", "Multiple grouping separators failed");
    for (const auto& price : {L"", L"unknown", L"NaN", L"Inf", L"-5.00", L"0.00", L"USD EUR 5.00", L"1,234", L"12,34,567.89"})
        check(mcst::EntryValueText(L"100", price) == L"Unavailable", "Invalid or ambiguous price accepted");
    for (const auto& quantity : {L"", L"0", L"NaN", L"1,234", L"1e3", L"5 USD"})
        check(mcst::EntryValueText(quantity, L"10.00") == L"Unavailable", "Invalid or ambiguous quantity accepted");
    check(mcst::EntryValueText(L"9223372036854775807", L"25.00") == L"Unavailable", "Overflow was displayed as a value");
    check(mcst::EntryValueText(L"100", L"25.00") == L"2500.00 (native)", "Unspecified price currency was inferred from P/L");
    std::cout << "Entry-value decimal, currency, rounding, quantity and overflow tests passed.\n";
}

#pragma once
#include <string>
#include <utility>
#include "TradingPerformancePolicy.h"
#if defined(_WIN32)
#include <windows.h>
#endif
namespace mcst {
// Presentation only. Never pass localized strings to storage, parsing or SVG geometry.
inline std::wstring UserDecimalSeparator() {
#if defined(_WIN32)
    wchar_t separator[16]{};
    if(GetLocaleInfoEx(LOCALE_NAME_USER_DEFAULT,LOCALE_SDECIMAL,separator,16)>1)return separator;
#endif
    return L".";
}
inline std::wstring DisplayDecimal(std::wstring invariant,const std::wstring& separator) {
    const auto point=invariant.find(L'.');
    if(point!=std::wstring::npos&&!separator.empty())invariant.replace(point,1,separator);
    return invariant;
}
inline std::wstring DisplayDecimal(std::wstring invariant) {
    return DisplayDecimal(std::move(invariant),UserDecimalSeparator());
}
inline std::wstring DisplayMoneyText(std::int64_t cents) {
    return DisplayDecimal(ReportedMoneyText(cents));
}
}

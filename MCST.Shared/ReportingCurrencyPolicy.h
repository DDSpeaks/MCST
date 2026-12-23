#pragma once
#include "TradingPerformancePolicy.h"
#include <cmath>
namespace mcst {
inline bool ReportingCurrencySupported(const std::wstring& c) { return c==L"EUR"||c==L"USD"; }
// Inputs/outputs are minor units, with an explicit positive rate. No relabelling.
inline bool ConvertReportingCents(std::int64_t source,long double rate,std::int64_t& result) {
    if(!std::isfinite(rate)||rate<=0||rate>=1e9L)return false;
    const long double converted=std::round(static_cast<long double>(source)*rate);
    // Strict bound also avoids undefined casts where long double == double (MSVC).
    if(!std::isfinite(converted)||std::fabs(converted)>=9223372036854775807.0L)return false;
    result=static_cast<std::int64_t>(converted);return true;
}
}

#pragma once
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace mcst {
struct AutomaticInstrument
{
    std::wstring symbol, exchange, currency;
    int category = -1;
    double pointValue = 0;
    std::uint64_t receivedTick = 0;
};
inline bool AutomaticFresh(std::uint64_t now, std::uint64_t stamp)
{
    return now >= stamp && now - stamp <= 120000;
}
// Never strip an exchange suffix, or choose one of two conflicting chart definitions.
inline bool ResolveAutomaticInstrument(const std::vector<AutomaticInstrument>& input,
    const std::wstring& exactSymbol, std::uint64_t now, AutomaticInstrument& result)
{
    bool found = false;
    for (const auto& item : input) {
        if (item.symbol != exactSymbol || !AutomaticFresh(now, item.receivedTick)) continue;
        if (item.currency.size() != 3 || !std::isfinite(item.pointValue) || item.pointValue <= 0 || item.pointValue > 1e9) return false;
        if (found && (result.exchange != item.exchange || result.currency != item.currency ||
            result.pointValue != item.pointValue || result.category != item.category)) return false;
        result = item; found = true;
    }
    return found;
}
// Only exact, supported ISO identities; '$' is deliberately not accepted.
inline int AutomaticCurrencyId(const std::wstring& value)
{
    return value == L"USD" ? 1 : value == L"EUR" ? 2 : 0;
}
inline double AutomaticFxFactor(const std::wstring& source, const std::wstring& target,
    double rate, bool fresh)
{
    if (source.empty() || target.empty()) return 0;
    if (source == target) return 1;
    return fresh && std::isfinite(rate) && rate > 0 && rate < 1e9 ? rate : 0;
}
}

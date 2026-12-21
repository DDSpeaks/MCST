#pragma once
#include "TradingPerformancePolicy.h"
#include <algorithm>

namespace mcst {
// Conservative display parser: do not infer currency from the separate P/L field.
// A single separator followed by three digits is ambiguous and remains unavailable.
struct EntryDecimal {
    std::uint64_t magnitude = 0, scale = 1;
    bool negative = false;
};
inline bool ParseEntryDecimal(std::wstring text, EntryDecimal& out, wchar_t decimalHint = 0) {
    out = {};
    for (auto& ch : text) if (ch == 0xA0 || ch == 0x202F || ch == L'\t') ch = L' ';
    const auto trim = [](std::wstring& value) {
        const auto start = value.find_first_not_of(L' ');
        value = start == std::wstring::npos ? L"" : value.substr(start, value.find_last_not_of(L' ') - start + 1);
    };
    trim(text);
    if (!text.empty() && (text.front() == L'-' || text.front() == L'+')) {
        out.negative = text.front() == L'-'; text.erase(0, 1); trim(text);
    }
    if (text.empty()) return false;
    const auto dot = text.find_last_of(L'.'), comma = text.find_last_of(L',');
    std::size_t decimal = std::wstring::npos;
    if (dot != std::wstring::npos && comma != std::wstring::npos) decimal = (std::max)(dot, comma);
    else {
        const auto separator = dot != std::wstring::npos ? dot : comma;
        if (separator != std::wstring::npos && text.find(text[separator]) == separator) {
            if (text.size() - separator - 1 == 3 && text[separator] != decimalHint) return false;
            decimal = separator;
        }
    }
    const auto whole = decimal == std::wstring::npos ? text : text.substr(0, decimal);
    const auto fraction = decimal == std::wstring::npos ? L"" : text.substr(decimal + 1);
    if (whole.empty() || (decimal != std::wstring::npos && (fraction.empty() || fraction.size() > 8))) return false;
    wchar_t grouping = 0;
    for (const auto ch : whole) if (ch < L'0' || ch > L'9') {
        if ((ch != L'.' && ch != L',' && ch != L' ') || (grouping && grouping != ch)) return false;
        grouping = ch;
    }
    if (decimal != std::wstring::npos && grouping == text[decimal]) return false;
    const auto append = [&](wchar_t ch) {
        if (ch < L'0' || ch > L'9') return false;
        const auto digit = static_cast<std::uint64_t>(ch - L'0');
        if (out.magnitude > ((std::numeric_limits<std::uint64_t>::max)() - digit) / 10) return false;
        out.magnitude = out.magnitude * 10 + digit;
        return true;
    };
    std::size_t length = 0, groups = 0;
    for (std::size_t i = 0; i <= whole.size(); ++i) {
        if (i == whole.size() || (grouping && whole[i] == grouping)) {
            if (!length || (grouping && (groups == 0 ? length > 3 : length != 3))) return false;
            length = 0; ++groups;
        } else { if (!append(whole[i])) return false; ++length; }
    }
    for (const auto ch : fraction) { if (!append(ch)) return false; out.scale *= 10; }
    return true;
}
inline bool EntryPriceNumber(std::wstring text, std::wstring& currency, EntryDecimal& price, wchar_t decimalHint = 0) {
    currency.clear();
    for (std::size_t i = 0; i < text.size();) {
        std::wstring token;
        if (text[i] == L'$' || text[i] == 0x20AC || text[i] == 0x00A3 || text[i] == 0x00A5) {
            token = text[i] == 0x20AC ? L"EUR" : std::wstring(1, text[i]); text.erase(i, 1);
        } else if (text[i] >= L'A' && text[i] <= L'Z') {
            auto end = i;
            while (end < text.size() && text[end] >= L'A' && text[end] <= L'Z') ++end;
            if (end - i != 3) return false;
            token = text.substr(i, 3); text.erase(i, 3);
        } else { ++i; continue; }
        if (!currency.empty() && currency != token) return false;
        currency = token;
    }
    return ParseEntryDecimal(text, price, decimalHint) && !price.negative && price.magnitude != 0;
}
inline std::wstring ReportDecimalText(const EntryDecimal& value) {
    auto out=(value.negative?std::wstring(L"-"):std::wstring())+std::to_wstring(value.magnitude/value.scale);
    if(value.scale>1){
        auto fraction=std::to_wstring(value.magnitude%value.scale);
        fraction.insert(0,std::to_wstring(value.scale).size()-1-fraction.size(),L'0');
        out+=L"."+fraction;
    }
    return out;
}
inline std::wstring ReportQuantityText(const std::wstring& raw) {
    EntryDecimal value;
    return ParseEntryDecimal(raw,value)?ReportDecimalText(value):raw;
}
inline std::wstring ReportPriceText(const std::wstring& raw,wchar_t hint=0) {
    EntryDecimal value; std::wstring currency;
    if(!EntryPriceNumber(raw,currency,value,hint))return raw;
    return ReportDecimalText(value)+(currency.empty()?L"":L" "+currency);
}
inline wchar_t ReportPriceHint(const std::wstring& raw) {
    const auto dot=raw.find_last_of(L'.'),comma=raw.find_last_of(L',');
    const auto pos=dot==std::wstring::npos?comma:comma==std::wstring::npos?dot:(std::max)(dot,comma);
    if(pos==std::wstring::npos)return 0;
    EntryDecimal value;std::wstring currency;
    return EntryPriceNumber(raw,currency,value)&&value.scale>1?raw[pos]:0;
}
// Stock entry value = |quantity| * reported average entry price, rounded once to cents.
// No instrument multiplier, FX conversion, or entry price reconstruction is assumed.
inline bool CalculateEntryValue(const std::wstring& quantityText, const std::wstring& priceText,
    std::wstring& currency, std::int64_t& cents, wchar_t decimalHint = 0) {
    cents = 0; EntryDecimal quantity, price;
    if (!ParseEntryDecimal(quantityText, quantity) || !quantity.magnitude || !EntryPriceNumber(priceText, currency, price, decimalHint)) return false;
    const auto maximum = (std::numeric_limits<std::uint64_t>::max)();
    if (quantity.magnitude > maximum / price.magnitude) return false;
    std::uint64_t product = quantity.magnitude * price.magnitude;
    const auto scale = quantity.scale * price.scale;
    if (scale >= 100) {
        const auto divisor = scale / 100;
        const auto remainder = product % divisor;
        product /= divisor;
        if (remainder >= divisor / 2 + divisor % 2) {
            if (product == maximum) return false;
            ++product;
        }
    } else {
        const auto factor = 100 / scale;
        if (product > maximum / factor) return false;
        product *= factor;
    }
    if (product > static_cast<std::uint64_t>((std::numeric_limits<std::int64_t>::max)())) return false;
    cents = static_cast<std::int64_t>(product); return true;
}
inline std::wstring EntryValueText(const std::wstring& quantity, const std::wstring& averageEntryPrice, wchar_t decimalHint = 0) {
    std::wstring currency; std::int64_t cents = 0;
    if (!CalculateEntryValue(quantity, averageEntryPrice, currency, cents, decimalHint)) return L"Unavailable";
    return ReportedMoneyText(cents) + (currency.empty() ? L" (native)" : L" " + currency);
}
}

#pragma once
#include "EntryValuePolicy.h"
#include <map>
#include <tuple>
#include <regex>

namespace mcst {
struct HistoryTradeDetails {
    std::wstring side, quantity, averageEntryPrice;
    wchar_t decimalSeparator = 0;
};
using HistoryPositionKey = std::tuple<std::wstring, std::wstring, std::wstring>;
inline std::wstring HistoryTrim(std::wstring text) {
    const auto start = text.find_first_not_of(L" \t\r\n");
    return start == std::wstring::npos ? L"" : text.substr(start, text.find_last_not_of(L" \t\r\n") - start + 1);
}
inline std::wstring HistoryClockTimestamp(const std::wstring& day,const std::wstring& original) {
    if(day.size()!=10)return {};
    // ISO day comes from the already validated collection date. Read only the clock
    // from the original displayed timestamp, accepting colon/dot and millisecond forms.
    static const std::wregex clock(LR"((?:^|\s|T)([0-9]{1,2})[:.]([0-9]{2})(?:[:.]([0-9]{2}))?(?:[.,]([0-9]{1,3}))?\s*$)");
    std::wsmatch match;
    const auto stamp = HistoryTrim(original);
    if (!std::regex_search(stamp, match, clock)) return {};
    const auto hour = std::stoi(match[1]), minute = std::stoi(match[2]);
    const auto second = match[3].matched ? std::stoi(match[3]) : 0;
    if (hour > 23 || minute > 59 || second > 59) return {};
    const auto pad = [](int value) { return (value < 10 ? L"0" : L"") + std::to_wstring(value); };
    auto milliseconds = match[4].matched ? match[4].str() : L"";
    milliseconds.append(3 - milliseconds.size(), L'0');
    return day + L" " + pad(hour) + L":" + pad(minute) + L":" + pad(second) + L"." + milliseconds;
}
inline std::wstring HistoryTimestampKey(const std::vector<std::wstring>& row) {
    return row.size()<9?L"":HistoryClockTimestamp(row[2],row[3]);
}
inline wchar_t HistoryPriceDecimalEvidence(std::wstring price) {
    price = HistoryTrim(price);
    // Ignore currency characters but require an otherwise valid price after extraction.
    for (auto i = price.begin(); i != price.end();) {
        if ((*i >= L'A' && *i <= L'Z') || *i == L'$' || *i == 0x20AC || *i == 0x00A3 || *i == 0x00A5) i = price.erase(i);
        else ++i;
    }
    price = HistoryTrim(price);
    const auto dot = price.find_last_of(L'.'), comma = price.find_last_of(L',');
    if (dot != std::wstring::npos && comma != std::wstring::npos) return dot > comma ? L'.' : L',';
    const auto at = dot != std::wstring::npos ? dot : comma;
    if (at == std::wstring::npos || price.find(price[at]) != at) return 0;
    const auto digits = price.size() - at - 1;
    EntryDecimal parsed;
    if (digits == 3 || !ParseEntryDecimal(price, parsed)) return 0;
    return price[at];
}
inline std::wstring HistoryDirectSide(const std::vector<std::wstring>& row, EntryDecimal& quantity) {
    if (!ParseEntryDecimal(row[6], quantity) || !quantity.magnitude) return {};
    const auto position = HistoryTrim(row[5]);
    if (position == L"Long" && !quantity.negative) return L"Long";
    if (position == L"Short" && quantity.negative) return L"Short";
    return {};
}
inline std::wstring HistoryQuantityText(std::uint64_t magnitude, std::uint64_t scale, bool negative) {
    const auto whole = magnitude / scale, fractional = magnitude % scale;
    std::wstring result = (negative ? L"-" : L"") + std::to_wstring(whole);
    if (fractional) {
        const auto digits = std::to_wstring(scale).size() - 1;
        auto part = std::to_wstring(fractional);
        part.insert(0, digits - part.size(), L'0');
        while (part.back() == L'0') part.pop_back();
        result += L"." + part;
    }
    return result;
}
inline std::map<std::vector<std::wstring>, HistoryTradeDetails> ResolveHistoryTradeDetails(
    const std::vector<std::vector<std::wstring>>& rows) {
    struct Record { std::vector<std::wstring> row; std::wstring stamp; };
    std::map<HistoryPositionKey, std::vector<Record>> positions;
    std::map<std::pair<std::wstring, std::wstring>, unsigned> formats;
    std::map<std::vector<std::wstring>, HistoryTradeDetails> out;
    for (const auto& source : rows) {
        if (source.size() < 9) continue;
        std::vector<std::wstring> row(source.begin(), source.begin() + 9);
        out.emplace(row, HistoryTradeDetails{});
        const auto separator = HistoryPriceDecimalEvidence(row[7]);
        formats[{row[0], row[1]}] |= separator == L'.' ? 1u : separator == L',' ? 2u : 0u;
        positions[{row[0], row[1], row[4]}].push_back({row, HistoryTimestampKey(row)});
    }
    for (auto& position : positions) {
        auto& records = position.second;
        const unsigned format = formats[{std::get<0>(position.first), std::get<1>(position.first)}];
        const wchar_t decimal = format == 1 ? L'.' : format == 2 ? L',' : 0;
        const bool reliableClock = std::all_of(records.begin(), records.end(), [](const Record& r) { return !r.stamp.empty(); });
        std::stable_sort(records.begin(), records.end(), [](const Record& a, const Record& b) { return a.stamp < b.stamp; });
        HistoryTradeDetails active;
        for (std::size_t begin = 0; begin < records.size();) {
            auto end = begin + 1;
            while (end < records.size() && records[end].stamp == records[begin].stamp) ++end;
            bool conflicting = false;
            for (auto i = begin + 1; i < end; ++i) {
                for (std::size_t column : {5u, 6u, 7u})
                    if (HistoryTrim(records[i].row[column]) != HistoryTrim(records[begin].row[column])) conflicting = true;
            }
            const auto prior = active;
            if (!reliableClock || conflicting) active = {};
            for (auto i = begin; i < end; ++i) {
                const auto& row = records[i].row;
                auto& detail = out[row]; detail.decimalSeparator = decimal;
                EntryDecimal currentQuantity;
                detail.side = HistoryDirectSide(row, currentQuantity);
                std::wstring profitCurrency; std::int64_t profit = 0;
                const bool profitParsed = ParseReportedMoney(row[8], profitCurrency, profit);
                EntryDecimal bareProfit;
                const bool zeroProfit = profitParsed ? profit == 0 : ParseEntryDecimal(row[8], bareProfit) && bareProfit.magnitude == 0;
                const bool flat = HistoryTrim(row[5]) == L"Flat";
                if (!reliableClock || conflicting) continue;
                if (flat) {
                    EntryDecimal flatQuantity;
                    if (!ParseEntryDecimal(row[6], flatQuantity) || flatQuantity.magnitude || prior.side.empty()) continue;
                    detail = prior; detail.decimalSeparator = decimal;
                } else if (!detail.side.empty()) {
                    if (zeroProfit) {
                        detail.quantity = row[6]; detail.averageEntryPrice = row[7];
                    } else if (prior.side == detail.side) {
                        EntryDecimal previousQuantity;
                        if (ParseEntryDecimal(prior.quantity, previousQuantity) &&
                            previousQuantity.scale == currentQuantity.scale && previousQuantity.magnitude > currentQuantity.magnitude) {
                            detail.quantity = HistoryQuantityText(previousQuantity.magnitude - currentQuantity.magnitude,
                                currentQuantity.scale, currentQuantity.negative);
                            detail.averageEntryPrice = prior.averageEntryPrice;
                        }
                    }
                }
            }
            const auto& row = records[begin].row;
            EntryDecimal quantity;
            const auto side = HistoryDirectSide(row, quantity);
            if (reliableClock && !conflicting && !side.empty()) active = {side, row[6], row[7], decimal};
            else active = {};
            begin = end;
        }
    }
    return out;
}
}

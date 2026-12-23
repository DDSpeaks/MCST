#pragma once
#include "EntryValuePolicy.h"
#include <map>
#include <set>
#include <tuple>
#include <cmath>
#include <cwctype>

namespace mcst {
using PerformanceRows = std::vector<std::vector<std::wstring>>;
inline std::wstring PerformanceToken(const std::wstring& value)
{
    std::wstring out;
    for (wchar_t c : value) if (iswalnum(c)) out += static_cast<wchar_t>(towlower(c));
    return out;
}
inline bool PerformanceNumber(const std::wstring& text, long double& value)
{
    EntryDecimal decimal;
    if (!ParseEntryDecimal(text, decimal)) return false;
    value = static_cast<long double>(decimal.magnitude) / decimal.scale;
    if (decimal.negative) value = -value;
    return std::isfinite(value) && std::fabs(value) <= 1.0e12L;
}
inline bool PerformanceCents(long double value, std::int64_t& cents)
{
    if (!std::isfinite(value) || std::fabs(value) > 1.0e12L) return false;
    cents = static_cast<std::int64_t>(std::round(value * 100));
    return true;
}

/** Timestamp coordinate in local civil minutes; avoids spacing samples uniformly across outages. */
inline bool PerformanceMinute(const std::wstring& stamp, std::int64_t& minute)
{
    if (stamp.size() < 16 || stamp[4] != L'-' || stamp[7] != L'-' || stamp[10] != L' ' || stamp[13] != L':') return false;
    for (std::size_t i = 0; i < 16; ++i) if (i != 4 && i != 7 && i != 10 && i != 13 && (stamp[i] < L'0' || stamp[i] > L'9')) return false;
    int year = std::stoi(stamp.substr(0, 4)), month = std::stoi(stamp.substr(5, 2)), day = std::stoi(stamp.substr(8, 2));
    const int hour = std::stoi(stamp.substr(11, 2)), min = std::stoi(stamp.substr(14, 2));
    const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    const bool leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
    if (year < 1 || month < 1 || month > 12 || day < 1 || day > days[month - 1] + (month == 2 && leap ? 1 : 0) || hour > 23 || min > 59) return false;
    const auto previous = static_cast<std::int64_t>(year - 1);
    std::int64_t ordinal = previous * 365 + previous / 4 - previous / 100 + previous / 400 + day - 1;
    for (int i = 1; i < month; ++i) ordinal += days[i - 1] + (i == 2 && leap ? 1 : 0);
    minute = ordinal * 1440 + hour * 60 + min;
    return true;
}

struct PerformanceAmount
{
    std::int64_t cents = 0;
    std::size_t count = 0, missing = 0;
    bool overflow = false;
    void Add(std::int64_t value)
    {
        ++count;
        if (!overflow && !AddReportedMoney(cents, value)) overflow = true;
    }
    bool Available() const { return count > 0 && !overflow; }
    bool Complete() const { return Available() && missing == 0; }
};
struct PerformanceSeries
{
    std::wstring profile, account, currency;
    bool operator<(const PerformanceSeries& b) const
    {
        return std::tie(profile, account, currency) < std::tie(b.profile, b.account, b.currency);
    }
    bool operator==(const PerformanceSeries& b) const
    {
        return profile == b.profile && account == b.account && currency == b.currency;
    }
};
struct InstrumentTerms
{
    std::wstring currency;
    long double pointValue = 0;
    InstrumentTerms() = default;
    InstrumentTerms(const std::wstring& priceCurrency, long double multiplier)
        : currency(priceCurrency), pointValue(multiplier) {}
    std::wstring conversionTarget;
    long double conversionRate = 0;
};
inline long double InstrumentConversionFactor(const InstrumentTerms& terms, const std::wstring& target)
{
    if (terms.currency.empty() || target.empty()) return 0;
    if (terms.currency == target) return 1;
    return terms.conversionTarget == target && std::isfinite(terms.conversionRate) && terms.conversionRate > 0
        ? terms.conversionRate : 0;
}
using InstrumentKey = std::tuple<std::wstring, std::wstring, std::wstring>;
using InstrumentTermsMap = std::map<InstrumentKey, InstrumentTerms>;
// Canonical Orders schema, independent of user column order. No internal offsets.
inline const std::vector<std::wstring>& PerformanceOrderColumns()
{
    static const std::vector<std::wstring> columns = {L"Profile", L"Account", L"Instrument", L"Action",
        L"Order Category", L"State", L"Quantity Left", L"Stop", L"Broker Order ID", L"OCO ID"};
    return columns;
}
struct PositionPerformance
{
    InstrumentKey key;
    std::wstring instrument, side, quantityText, entryText, update, currency, entryCurrency;
    long double quantity = 0, entry = 0;
    int direction = 0;
    bool currentKnown = false, stopKnown = false, logStop = false;
    bool stale=false, staleCurrentKnown=false;
    std::wstring lastConfirmed;
    bool bridgeStopCandidate = false; // validated order evidence, not display text
    std::wstring stopPriceText, stopSource;
    std::int64_t current = 0, stop = 0;
    std::wstring stopStatus = L"Orders unavailable", stopPrices;
};
inline PositionPerformance ReadPositionPerformance(const std::vector<std::wstring>& row)
{
    PositionPerformance out;
    if (row.size() < 8) { out.stopStatus = L"Incomplete position row"; return out; }
    out.key = {row[0], row[1], row[2]}; out.instrument = row[2];
    out.quantityText = row[4]; out.entryText = row[5]; out.update = row[7];
    const auto side = PerformanceToken(row[3]);
    if (side == L"long" || side == L"buy") { out.direction = 1; out.side = L"Long"; }
    if (side == L"short" || side == L"sellshort") { out.direction = -1; out.side = L"Short"; }
    long double quantity = 0;
    if (PerformanceNumber(row[4], quantity)) out.quantity = std::fabs(quantity);
    EntryDecimal price;
    std::wstring priceCurrency;
    if (EntryPriceNumber(row[5], priceCurrency, price)) {
        out.entry = static_cast<long double>(price.magnitude) / price.scale; out.entryCurrency = priceCurrency;
    }
    out.currentKnown = ParseReportedMoney(row[6], out.currency, out.current);
    if (!out.direction || out.quantity <= 0 || out.entry <= 0) out.stopStatus = L"Position side/quantity/entry unavailable";
    return out;
}
inline bool ClosingAction(int direction, const std::wstring& action)
{
    const auto token = PerformanceToken(action);
    return direction > 0 ? token == L"sell" : token == L"buytocover" || token == L"buy";
}
// Render price/quantity fields without changing the original broker records.
inline std::wstring ReportPositionEntry(const PositionPerformance& p) {
    return ReportPriceText(p.entryText,ReportPriceHint(p.stopPriceText));
}
inline std::wstring ReportPositionStop(const PositionPerformance& p) {
    auto raw=p.stopPriceText;
    if(raw.empty())return raw;
    std::wstring result;
    std::size_t start=0;
    while(start<raw.size()){
        const auto end=raw.find(L"; ",start);
        auto part=raw.substr(start,end==std::wstring::npos?end:end-start);
        const auto at=part.find(L" @ ");
        if(at!=std::wstring::npos)part=ReportQuantityText(part.substr(0,at))+L" @ "+ReportPriceText(part.substr(at+3),ReportPriceHint(p.entryText));
        else {
            const auto suffix=part.find(L" (");
            part=ReportPriceText(part.substr(0,suffix),ReportPriceHint(p.entryText))+(suffix==std::wstring::npos?L"":part.substr(suffix));
        }
        if(!result.empty())result+=L"; ";
        result+=part;
        if(end==std::wstring::npos)break;
        start=end+2;
    }
    return result;
}
inline void CalculatePositionStop(PositionPerformance& position, const PerformanceRows& orders,
    bool ordersAvailable, const InstrumentTermsMap& terms)
{
    position.stopKnown = false; position.stopPrices.clear();
    if (!ordersAvailable) { position.stopStatus = L"Orders unavailable / not accessible"; return; }
    if (!position.direction || position.quantity <= 0 || position.entry <= 0) return;
    const auto metadata = terms.find(position.key);
    if (metadata == terms.end() || metadata->second.pointValue <= 0 || metadata->second.currency.empty()) {
        position.stopStatus = L"Verify instrument currency and point value"; return;
    }
    const auto conversion = InstrumentConversionFactor(metadata->second, position.currency);
    if (!position.currentKnown || conversion <= 0 ||
        (!position.entryCurrency.empty() && position.entryCurrency != metadata->second.currency)) {
        position.stopStatus = L"Price/P&L currency mismatch or unknown; no FX assumed"; return;
    }
    std::map<std::wstring, std::vector<std::wstring>> identities;
    std::set<std::wstring> ocoGroups;
    long double covered = 0, result = 0;
    std::size_t count = 0;
    for (const auto& order : orders) {
        if (order.size() != PerformanceOrderColumns().size()) continue;
        if (std::make_tuple(order[0], order[1], order[2]) != position.key || !ClosingAction(position.direction, order[3])) continue;
        const auto category = PerformanceToken(order[4]);
        if (category != L"stop" && category != L"stoploss" && category != L"stoplimit") continue;
        const auto state = PerformanceToken(order[5]);
        if (state == L"cancelled" || state == L"canceled" || state == L"filled" || state == L"rejected" || state == L"expired") continue;
        if (state != L"submitted" && state != L"working" && state != L"accepted" && state != L"partiallyfilled") {
            position.stopStatus = L"Stop state is not confirmed working"; return;
        }
        if (category == L"stoplimit") { position.stopStatus = L"Stop-limit does not define a stop-market exit"; return; }
        if (order[8].empty()) { position.stopStatus = L"Stop has no broker order identity"; return; }
        const auto inserted = identities.emplace(order[8], order);
        if (!inserted.second) {
            if (inserted.first->second == order) continue;
            position.stopStatus = L"Conflicting updates for the same stop"; return;
        }
        if (!order[9].empty() && order[9] != L"0" && !ocoGroups.insert(order[9]).second) {
            position.stopStatus = L"Multiple stop alternatives in an OCO group"; return;
        }
        long double quantity = 0;
        EntryDecimal stopPrice;
        std::wstring stopCurrency;
        if (!PerformanceNumber(order[6], quantity) || quantity <= 0 ||
            !EntryPriceNumber(order[7], stopCurrency, stopPrice) ||
            (!stopCurrency.empty() && stopCurrency != metadata->second.currency)) {
            position.stopStatus = L"Stop quantity/price/currency unavailable"; return;
        }
        const long double price = static_cast<long double>(stopPrice.magnitude) / stopPrice.scale;
        if (!position.stopPrices.empty()) position.stopPrices += L"; ";
        position.stopPrices += order[6] + L" @ " + order[7];
        covered += quantity;
        result += position.direction * (price - position.entry) * quantity * metadata->second.pointValue;
        ++count;
    }
    if (!count) { position.stopStatus = L"No matching active closing stop"; return; }
    if (std::fabs(covered - position.quantity) > 1.0e-8L) {
        position.stopStatus = covered < position.quantity ? L"Stop covers only part of the position" : L"Stop quantity exceeds position; ambiguous";
        return;
    }
    if (!PerformanceCents(result * conversion, position.stop)) { position.stopStatus = L"Stop result exceeds supported amount"; return; }
    position.stopKnown = true;
    position.stopPriceText = position.stopPrices;
    position.stopSource = L"MultiCharts Orders";
    position.stopStatus = position.stopPrices + L" | full quantity; before costs";
    if (metadata->second.currency != position.currency)
        position.stopStatus += L" | MC currency conversion estimate; quote timestamp unavailable";
}
inline constexpr std::size_t kPositionChartPageSize = 10;
inline void SortPositionReports(std::vector<PositionPerformance>& positions)
{
    const auto key = [](const PositionPerformance& p) {
        auto ticker = p.instrument;
        for (auto& ch : ticker) if (ch >= L'a' && ch <= L'z') ch -= L'a' - L'A';
        return std::make_tuple(ticker, p.key, p.side);
    };
    std::stable_sort(positions.begin(), positions.end(), [&](const auto& a, const auto& b) { return key(a) < key(b); });
}
struct PositionChartSlot { int left, right, barWidth, firstBar, secondBar; };
inline PositionChartSlot PositionSlot(int left, int right, std::size_t index, std::size_t count)
{
    const int n = static_cast<int>((std::max)(std::size_t{1}, count));
    const int a = left + (right-left)*static_cast<int>(index)/n;
    const int b = left + (right-left)*static_cast<int>(index+1)/n;
    const int half = (b-a)/2;
    const int bw = (std::max)(1, half - (std::min)(8, (std::max)(2, half/3)));
    return {a,b,bw,a+(half-bw)/2,a+half+(b-a-half-bw)/2};
}
// Layout labels at their own bar tips; stagger vertically only when necessary.
struct PositionLabelRect { int left, top, right, bottom; };
inline bool PositionLabelOverlap(const PositionLabelRect& a, const PositionLabelRect& b)
{
    return a.left < b.right+2 && a.right+2 > b.left && a.top < b.bottom+1 && a.bottom+1 > b.top;
}
inline PositionLabelRect PositionTipLabel(int center, int tip, bool negative, int w, int h,
    int left, int right, int top, int bottom, const std::vector<PositionLabelRect>& occupied)
{
    w=(std::min)(w,right-left);
    const int x=(std::max)(left,(std::min)(right-w,center-w/2));
    const int ideal=negative?tip+3:tip-h-3;
    const auto rectAt=[&](int y){return PositionLabelRect{x,y,x+w,y+h};};
    const int start=(std::max)(top,(std::min)(bottom-h,ideal));
    for(int distance=0;distance<=bottom-top;++distance) {
        for(int direction : {negative?1:-1,negative?-1:1}) {
            const int y=start+direction*distance;
            if(y<top||y+h>bottom)continue;
            const auto candidate=rectAt(y);
            if(std::none_of(occupied.begin(),occupied.end(),[&](const auto& other){return PositionLabelOverlap(candidate,other);}))return candidate;
        }
    }
    return rectAt(start); // Extremely narrow windows: retain the value, never silently hide it.
}
struct OpenPerformanceData
{
    PerformanceSeries series;
    std::vector<PositionPerformance> positions;
    PerformanceAmount current, stop;
    std::size_t unknownCurrency = 0;
    bool displayStale=false;
    std::wstring lastConfirmed;
};
inline OpenPerformanceData BuildOpenPerformance(const PerformanceRows& rows, bool positionsAvailable,
    const PerformanceRows& orders, bool ordersAvailable, const InstrumentTermsMap& terms, const PerformanceSeries& series)
{
    OpenPerformanceData out; out.series = series;
    if (!positionsAvailable) { ++out.current.missing; ++out.stop.missing; return out; }
    std::map<InstrumentKey, std::size_t> keys;
    for (const auto& row : rows) {
        if (row.size() < 8) {
            if (row.size() < 2 || (row[0] == series.profile && row[1] == series.account)) {
                ++out.current.missing; ++out.stop.missing; ++out.unknownCurrency;
            }
            continue;
        }
        if (row[0] != series.profile || row[1] != series.account) continue;
        auto position = ReadPositionPerformance(row);
        // A price currency never establishes the native reporting currency.
        long double parsedQuantity = 0;
        if (PerformanceToken(row[3]) == L"flat" || (PerformanceNumber(row[4], parsedQuantity) && parsedQuantity == 0)) continue;
        if (!position.currentKnown || position.currency.empty()) {
            ++out.unknownCurrency;
            position.stopStatus = L"Open P/L or currency unavailable";
        } else if (position.currency != series.currency) continue;
        else CalculatePositionStop(position, orders, ordersAvailable, terms);
        ++keys[position.key];
        out.positions.push_back(std::move(position));
    }
    for (auto& position : out.positions) {
        if (keys[position.key] != 1) {
            position.currentKnown = position.stopKnown = false;
            position.stopStatus = L"Duplicate position key; result withheld";
        }
        if (position.currentKnown) out.current.Add(position.current);
        else ++out.current.missing;
        if (position.stopKnown) out.stop.Add(position.stop);
        else ++out.stop.missing;
    }
    // A confirmed empty account/currency scope is zero, unlike a failed read.
    if (out.positions.empty() && out.current.missing == 0) { out.current.Add(0); out.stop.Add(0); }
    return out;
}
inline PerformanceAmount ReportedPerformanceRange(const PerformanceRows& history,
    const PerformanceSeries& series, const std::wstring& from, const std::wstring& to)
{
    PerformanceAmount out;
    for (const auto& row : history) {
        if (row.size() < 9 || row[0] != series.profile || row[1] != series.account || row[2] < from || row[2] > to) continue;
        std::wstring currency; std::int64_t cents = 0;
        if (!ParseReportedMoney(row[8], currency, cents)) { if(HistoryZero(row[8])) out.Add(0); else ++out.missing; continue; }
        if (currency == series.currency) out.Add(cents);
    }
    return out;
}

using MoneyGroups=std::map<std::wstring,PerformanceAmount>;
inline MoneyGroups RealizedGroups(const PerformanceRows& rows,const PerformanceSeries& s,
    const std::wstring& from,const std::wstring& to,const std::wstring& zeroUnit=L""){
    MoneyGroups groups;
    size_t missing=0,zeros=0;
    for(const auto& r:rows){
        if(r.size()<9 || r[0]!=s.profile || r[1]!=s.account || r[2]<from || r[2]>to)continue;
        std::wstring unit;std::int64_t amount=0;
        if(ParseReportedMoney(r[8],unit,amount))groups[unit].Add(amount);
        else if(HistoryZero(r[8]))++zeros;
        else ++missing;
    }
    if(groups.empty() && zeros && !missing)groups[zeroUnit].Add(0);
    for(auto& g:groups)g.second.missing=missing;
    return groups;
}
inline MoneyGroups CombineGroups(MoneyGroups groups,const PerformanceAmount& current,const std::wstring& unit){
    if(groups.empty() || !current.Complete() || unit.empty())return {};
    groups.erase(L"");
    groups[unit].Add(current.cents);
    return groups;
}
}

#pragma once
#include "OpenPerformancePolicy.h"
#include <sstream>

namespace mcst {
inline std::wstring StopTrim(std::wstring text)
{
    const auto first = text.find_first_not_of(L" \t\r\n\ufeff");
    return first == std::wstring::npos ? L"" : text.substr(first, text.find_last_not_of(L" \t\r\n") - first + 1);
}
inline std::wstring StopIdentity(std::wstring text)
{
    text = StopTrim(text);
    for (auto& ch : text) ch = static_cast<wchar_t>(towlower(ch));
    return text;
}
// Only the documented interval prefix is removed. Instrument/exchange suffixes remain exact.
inline std::wstring StopSymbol(std::wstring text)
{
    text = StopIdentity(text);
    const auto dash = text.find(L'-');
    if (dash != std::wstring::npos) {
        const auto prefix = text.substr(0, dash);
        std::size_t digits = 0;
        while (digits < prefix.size() && iswdigit(prefix[digits])) ++digits;
        const auto unit = prefix.substr(digits);
        if (digits > 0 && (unit == L"min" || unit == L"hr" || unit == L"day")) text.erase(0, dash + 1);
    }
    return text;
}
inline bool StopCsvRow(const std::wstring& line, wchar_t delimiter, std::vector<std::wstring>& fields)
{
    fields.clear(); std::wstring value;
    bool quoted = false, closed = false;
    for (std::size_t i = 0; i < line.size(); ++i) {
        const auto ch = line[i];
        if (quoted) {
            if (ch == L'"') {
                if (i + 1 < line.size() && line[i + 1] == L'"') { value += L'"'; ++i; }
                else { quoted = false; closed = true; }
            } else value += ch;
        } else if (ch == delimiter) {
            fields.push_back(StopTrim(value)); value.clear(); closed = false;
        } else if (ch == L'"') {
            if (!value.empty() || closed) return false;
            quoted = true;
        } else {
            if (closed && ch != L' ' && ch != L'\r' && ch != L'\t') return false;
            value += ch;
        }
    }
    if (quoted) return false;
    fields.push_back(StopTrim(value));
    return fields.size() <= 128;
}
inline bool StopLogNumber(const std::wstring& text, long double& value)
{
    EntryDecimal number;
    // V4 writer explicitly uses decimal comma (some later exports use decimal dot).
    const auto hint = text.find(L',') != std::wstring::npos ? L',' : L'.';
    if (!ParseEntryDecimal(text, number, hint)) return false;
    value = static_cast<long double>(number.magnitude) / number.scale;
    if (number.negative) value = -value;
    return std::isfinite(value) && std::fabs(value) <= 1.0e12L;
}
struct StrategyStopEvent
{
    std::wstring run, trade, broker, account, symbol, origin, action, direction;
    std::wstring entryStamp, writeStamp, barStamp, priceCurrency, stopText, source;
    long double quantity = 0, entry = 0, stop = 0;
    bool confirmedOriginBug = false;
    wchar_t entrySeparator = 0;
    std::int64_t minute = 0;
};
struct StrategyStopRead
{
    bool complete = true;
    std::wstring diagnostic;
    std::vector<StrategyStopEvent> events;
};
inline bool LiveStopFileName(const std::wstring& filename)
{
    const auto name = StopIdentity(filename);
    return (name.find(L"_live_") == 0 || name.find(L"live_") == 0) &&
        name.find(L"backtest") == std::wstring::npos && name.find(L"tradesandstops") != std::wstring::npos &&
        name.size() > 4 && name.substr(name.size() - 4) == L".csv";
}
inline StrategyStopRead ParseStrategyStopLog(const std::wstring& content, const std::wstring& filename, const std::set<std::wstring>& confirmedTrades = {})
{
    StrategyStopRead out;
    if (!LiveStopFileName(filename)) return out;
    if (!content.empty() && content.back() != L'\n') {
        out.complete = false; out.diagnostic = L"Live log ends in an incomplete line; retry next refresh"; return out;
    }
    std::wistringstream input(content); std::wstring line;
    std::map<std::wstring, std::size_t> header;
    wchar_t delimiter = L';';
    while (std::getline(input, line)) {
        line = StopTrim(line);
        if (line.empty()) continue;
        std::vector<std::wstring> cells;
        if (line.find(L"SchemaVersion") != std::wstring::npos && line.find(L"Action") != std::wstring::npos)
            delimiter = line.find(L';') != std::wstring::npos ? L';' : L'\t';
        if (!StopCsvRow(line, delimiter, cells)) { out.complete = false; break; }
        if (std::find(cells.begin(), cells.end(), L"SchemaVersion") != cells.end() && std::find(cells.begin(), cells.end(), L"Action") != cells.end()) {
            header.clear();
            for (std::size_t i = 0; i < cells.size(); ++i) {
                auto name = PerformanceToken(cells[i]);
                if (name == L"sl") name = L"stopprice";
                if (name == L"brokername") name = L"broker";
                if (name == L"accountnumber") name = L"account";
                if (!header.emplace(name, i).second) { out.complete = false; break; }
            }
            for (const auto* required : {L"schemaversion",L"runid",L"tradeid",L"tradeorigin",L"action",L"logwritedatetime",L"symbol",L"entrydatetime",L"observedqty",L"entryprice",L"stopprice",L"broker",L"account"})
                if (header.find(required) == header.end()) out.complete = false;
            if (!out.complete) break;
            continue;
        }
        if (header.empty() || cells.size() != header.size()) { out.complete = false; break; }
        const auto get = [&](const wchar_t* name) {
            const auto found = header.find(name);
            return found == header.end() ? L"" : cells[found->second];
        };
        if (get(L"schemaversion") != L"4" && get(L"schemaversion") != L"5") { out.complete = false; break; }
        auto mode = PerformanceToken(get(L"calculationphase"));
        if (mode.empty()) mode = PerformanceToken(get(L"executionmode"));
        const auto origin = PerformanceToken(get(L"tradeorigin"));
        const bool confirmed = get(L"schemaversion") == L"5" && origin == L"backtest" && confirmedTrades.count(get(L"tradeid")) != 0;
        if ((origin == L"backtest" && !confirmed) || origin == L"paper" || (!mode.empty() && mode != L"live" && mode != L"realtime")) continue;
        StrategyStopEvent event;
        event.confirmedOriginBug = confirmed;
        event.run = get(L"runid"); event.trade = get(L"tradeid"); event.origin = origin;
        event.broker = get(L"broker"); event.account = get(L"account"); event.symbol = get(L"symbol");
        event.action = PerformanceToken(get(L"action")); event.direction = PerformanceToken(get(L"direction"));
        if (event.direction.empty() && get(L"schemaversion") == L"5" && origin == L"live") {
            const auto reason = PerformanceToken(get(L"logtradereason"));
            const bool longEntry = reason.find(L"golong") != std::wstring::npos;
            const bool shortEntry = reason.find(L"goshort") != std::wstring::npos;
            if (longEntry != shortEntry) event.direction = longEntry ? L"long" : L"short";
        }
        event.entryStamp = get(L"entrydatetime"); event.writeStamp = get(L"logwritedatetime"); event.barStamp = get(L"eventbardatetime");
        event.priceCurrency = get(L"pricecurrency");
        if (event.priceCurrency.empty()) event.priceCurrency = get(L"priceandprofitcurrency");
        event.stopText = get(L"stopprice"); event.source = filename;
        if (event.run.empty() || event.trade.empty() || event.broker.empty() || event.account.empty() || event.symbol.empty() ||
            !PerformanceMinute(event.writeStamp, event.minute)) { out.complete = false; break; }
        StopLogNumber(get(L"observedqty"), event.quantity);
        StopLogNumber(get(L"entryprice"), event.entry);
        event.entrySeparator = get(L"entryprice").find(L',') != std::wstring::npos ? L',' : L'.';
        StopLogNumber(event.stopText, event.stop);
        out.events.push_back(std::move(event));
        if (out.events.size() > 200000) { out.complete = false; break; }
    }
    if (!out.complete) { out.events.clear(); if (out.diagnostic.empty()) out.diagnostic = L"Unsupported or incomplete V4/V5 live stop log"; }
    return out;
}
struct StrategyStopMatch
{
    bool known = false, candidate = false;
    long double price = 0, matchedEntry = 0;
    std::wstring priceText, currency, source, stamp, status = L"No matching live strategy stop";
};
inline StrategyStopMatch MatchStrategyStop(const PositionPerformance& position, const StrategyStopRead& input,
    const std::wstring& logBroker, std::int64_t nowMinute, int maximumAgeHours)
{
    StrategyStopMatch result;
    if (!input.complete) { result.status = input.diagnostic; return result; }
    struct Trade {
        bool open = false, closed = false, conflict = false;
        int direction = 0;
        StrategyStopEvent observed, stop;
        bool hasStop = false;
    };
    std::map<std::pair<std::wstring, std::wstring>, Trade> trades;
    auto events = input.events;
    std::stable_sort(events.begin(), events.end(), [](const auto& a, const auto& b) { return a.writeStamp < b.writeStamp; });
    for (const auto& event : events) {
        if (StopIdentity(event.broker) != StopIdentity(logBroker) || event.account != std::get<1>(position.key) ||
            StopSymbol(event.symbol) != StopSymbol(position.instrument)) continue;
        auto& trade = trades[{event.run, event.trade}];
        if (event.action == L"buyorder") trade.direction = 1;
        if (event.action == L"shortorder") trade.direction = -1;
        if (event.confirmedOriginBug && trade.direction == 0) trade.direction = position.direction;
        if (event.direction == L"long") trade.direction = 1;
        if (event.direction == L"short") trade.direction = -1;
        if (event.action == L"sell" || event.action == L"buytocover" || event.action == L"positionclosed") {
            trade.closed = true; continue;
        }
        if (event.action == L"positionopen" || event.action == L"positionfound" || event.action == L"phasecarryover") {
            trade.open = true; trade.observed = event;
        }
        if (event.action == L"stopinitial" || event.action == L"stopchanged" || event.action == L"stoploss") {
            // A later uniquely timestamped stop supersedes an older same-second conflict.
            if (trade.hasStop && event.writeStamp > trade.stop.writeStamp) trade.conflict = false;
            if (trade.hasStop && trade.stop.writeStamp == event.writeStamp &&
                (std::fabs(trade.stop.stop - event.stop) > 1.0e-8L || trade.stop.entryStamp != event.entryStamp)) trade.conflict = true;
            trade.stop = event; trade.hasStop = true;
            if (event.entry > 0 && event.quantity > 0) {
                const auto entryStamp = trade.observed.entryStamp;
                trade.observed = event;
                if (trade.observed.entryStamp.empty()) trade.observed.entryStamp = entryStamp;
                trade.open = true;
            }
        }
    }
    std::size_t matches = 0, candidates = 0;
    StrategyStopMatch candidate;
    for (const auto& item : trades) {
        const auto& trade = item.second;
        if (!trade.open || trade.closed) continue;
        const auto& observed = trade.observed;
        long double nativeEntry = position.entry;
        if (nativeEntry <= 0 && (observed.confirmedOriginBug || observed.origin == L"live") && observed.entrySeparator) {
            EntryDecimal parsed; std::wstring currency;
            if (EntryPriceNumber(position.entryText, currency, parsed, observed.entrySeparator))
                nativeEntry = static_cast<long double>(parsed.magnitude) / parsed.scale;
        }
        if (trade.direction != position.direction || !position.direction || nativeEntry <= 0 ||
            std::fabs(observed.quantity - position.quantity) > 1.0e-8L) continue;
        const bool sameEntry = std::fabs(observed.entry - nativeEntry) <= (std::max)(0.00051L, std::fabs(nativeEntry) * 1.0e-7L);
        ++matches;
        const auto& stop = trade.stop;
        std::int64_t entryMinute = 0;
        if (!PerformanceMinute(observed.entryStamp, entryMinute) || entryMinute > nowMinute + 5 ||
            !trade.hasStop || trade.conflict || stop.stop <= 0 || observed.entryStamp.empty() ||
            stop.minute > nowMinute + 5 || nowMinute - stop.minute > static_cast<std::int64_t>(maximumAgeHours) * 60) {
            result.known = false; result.status = L"Live strategy stop is missing, conflicting, stale or not linked to an entry"; continue;
        }
        // If a populated entry identity changes, do not attach the previous trade's stop.
        if ((!stop.entryStamp.empty() && stop.entryStamp != observed.entryStamp) ||
            (stop.quantity > 0 && std::fabs(stop.quantity - observed.quantity) > 1.0e-8L)) {
            result.known = false; result.status = L"Log stop entry identity/quantity mismatch"; continue;
        }
        if (!position.entryCurrency.empty() && !stop.priceCurrency.empty() && position.entryCurrency != stop.priceCurrency) {
            result.known = false; result.status = L"Native/log entry currency mismatch"; continue;
        }
        if (!sameEntry) {
            ++candidates;
            candidate.candidate = true; candidate.price = stop.stop; candidate.priceText = stop.stopText;
            candidate.currency = stop.priceCurrency; candidate.source = stop.source; candidate.stamp = stop.writeStamp;
            candidate.status = L"Log candidate only: entry price differs; not included in stop P/L";
            continue;
        }
        result.known = true; result.price = stop.stop; result.matchedEntry = nativeEntry; result.priceText = stop.stopText;
        result.currency = stop.priceCurrency; result.source = stop.source; result.stamp = stop.writeStamp;
        result.status = L"Strategy log level, broker confirmation unavailable";
        if (stop.confirmedOriginBug) result.status += L"; origin bug explicitly confirmed for this TradeID";
    }
    if (!result.known && matches == 1 && candidates == 1) result = candidate;
    if (matches > 1) { result.known = false; result.candidate = false; result.status = L"Multiple matching live strategy trades; stop withheld"; }
    return result;
}
inline void ApplyStrategyStopFallback(OpenPerformanceData& view, const StrategyStopRead& input,
    bool ordersAvailable, const std::wstring& logBroker, std::int64_t nowMinute, int maximumAgeHours,
    const InstrumentTermsMap& terms)
{
    // Keep confirmed native protection first; a log remains an explicitly labelled estimate.
    const auto representedMissing = static_cast<std::size_t>(std::count_if(view.positions.begin(), view.positions.end(), [](const auto& p) { return !p.stopKnown; }));
    const auto extraMissing = view.stop.missing > representedMissing ? view.stop.missing - representedMissing : 0;
    for (auto& position : view.positions) {
        if (position.stopKnown || position.stopSource == L"Bridge sample" || position.stopStatus == L"Duplicate position key; result withheld") continue;
        const auto match = MatchStrategyStop(position, input, logBroker, nowMinute, maximumAgeHours);
        if (!match.known) {
            if (match.candidate) {
                position.stopPriceText = match.priceText + L" " + match.currency + L" (candidate)";
                position.stopSource = L"MLRS log: " + match.source + L" @ " + match.stamp;
                position.logStop = true;
            }
            position.stopStatus += L" | Log: " + match.status;
            continue;
        }
        position.stopPriceText = match.priceText + (match.currency.empty() ? L" (native)" : L" " + match.currency);
        position.stopSource = L"MLRS log: " + match.source + L" @ " + match.stamp;
        position.logStop = true;
        const auto nativeStatus = position.stopStatus;
        position.stopStatus = match.status + L" | " + position.stopSource;
        if (ordersAvailable) position.stopStatus += L" | Native: " + nativeStatus;
        const auto instrument = terms.find(position.key);
        if (instrument == terms.end() || instrument->second.pointValue <= 0 || match.currency.empty() ||
            instrument->second.currency != match.currency || InstrumentConversionFactor(instrument->second, position.currency) <= 0) {
            position.stopStatus += L" | Stop price shown; multiplier or matching currency/usable MC conversion unavailable";
            continue;
        }
        if (instrument->second.currency != position.currency) position.stopStatus += L" | MC currency conversion estimate; quote timestamp unavailable";
        if (PerformanceCents(position.direction * (match.price - match.matchedEntry) * position.quantity * instrument->second.pointValue * InstrumentConversionFactor(instrument->second, position.currency), position.stop)) position.stopKnown = true;
    }
    view.stop = {}; view.stop.missing = extraMissing;
    for (const auto& position : view.positions) {
        if (position.stopKnown) view.stop.Add(position.stop);
        else ++view.stop.missing;
    }
    if (view.positions.empty() && view.current.Complete()) view.stop.Add(0);
}
}

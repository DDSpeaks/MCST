#include "../MCST.Shared/MonthlyChartPolicy.h"
#include <iostream>
#include <stdexcept>
int main() {
    using Row = std::vector<std::wstring>;
    const auto check = [](bool ok, const char* message) { if (!ok) throw std::runtime_error(message); };
    const auto row = [](const wchar_t* day, const wchar_t* stamp, const wchar_t* position, const wchar_t* quantity, const wchar_t* price, const wchar_t* pl) {
        return Row{L"Broker", L"Account", day, stamp, L"TEST", position, quantity, price, pl};
    };
    const auto entry = row(L"2026-10-30", L"30/10/2026 16.30.00", L"Long", L"100", L"25,415", L"EUR 0,00");
    const auto refresh = row(L"2026-10-31", L"31/10/2026 18.30.00", L"Long", L"100", L"25,415", L"0");
    const auto close = row(L"2026-11-02", L"02/11/2026 17.30.00", L"Flat", L"0", L"", L"EUR -12,50");
    const auto evidence = row(L"2026-10-29", L"29/10/2026 16.00.00", L"Long", L"1", L"12,50", L"0");
    auto different = evidence; different[4] = L"OTHER";
    auto details = mcst::ResolveHistoryTradeDetails({close, refresh, entry, different});
    check(details[close].side == L"Long" && details[close].quantity == L"100", "Flat close did not use previous position state");
    check(mcst::EntryValueText(details[close].quantity, details[close].averageEntryPrice, details[close].decimalSeparator) == L"2541.50 (native)", "Three-decimal entry price or entry value incorrect");
    auto chart = mcst::BuildMonthlyChart({close}, L"2026-11-01", L"2026-11-30", L"Account", L"Broker", {close, refresh, entry, different});
    check(chart.events.size() == 1 && chart.events[0].trade.side == L"Long", "Pre-range metadata missing or context rows entered selected P/L");
    const auto bucket = mcst::MonthlyChartBuckets(chart, chart.series[0])[0];
    check(bucket.cents == -1250 && bucket.counted == 1, "Context changed the monthly result");
    auto shortEntry = entry; shortEntry[5] = L"Short"; shortEntry[6] = L"-100";
    details = mcst::ResolveHistoryTradeDetails({shortEntry, close, different});
    check(details[close].side == L"Short" && details[close].quantity == L"-100", "Short signed quantity/direction lost");
    auto unrelated = shortEntry; unrelated[0] = L"Other broker";
    check(mcst::ResolveHistoryTradeDetails({unrelated, close})[close].side.empty(), "Side leaked across brokers");
    unrelated = shortEntry; unrelated[1] = L"Other account";
    check(mcst::ResolveHistoryTradeDetails({unrelated, close})[close].side.empty(), "Side leaked across accounts");
    unrelated = shortEntry; unrelated[4] = L"OTHER";
    check(mcst::ResolveHistoryTradeDetails({unrelated, close})[close].side.empty(), "Side leaked across instruments");
    auto repeatedClose = close; repeatedClose[3] = L"02/11/2026 17.31.00";
    check(mcst::ResolveHistoryTradeDetails({entry, close, repeatedClose})[repeatedClose].side.empty(), "Closed position reused for a later Flat row");
    auto contradictory = entry; contradictory[6] = L"-100";
    check(mcst::ResolveHistoryTradeDetails({contradictory, close})[close].side.empty(), "Contradictory direction/quantity accepted");
    auto sameTime = entry; sameTime[2] = close[2]; sameTime[3] = close[3];
    check(mcst::ResolveHistoryTradeDetails({entry, sameTime, close})[close].side.empty(), "Same-time close/open assigned a guessed direction");
    auto invalidTime = entry; invalidTime[3] = L"unknown time";
    check(mcst::ResolveHistoryTradeDetails({invalidTime, close})[close].side.empty(), "Unknown chronology was guessed");
    auto partial = close; partial[5] = L"Long"; partial[6] = L"40"; partial[7] = L"25,415";
    details = mcst::ResolveHistoryTradeDetails({entry, partial, different});
    check(details[partial].quantity == L"60" && details[partial].side == L"Long", "Partial close used remaining quantity");
    check(mcst::EntryValueText(details[partial].quantity, details[partial].averageEntryPrice, details[partial].decimalSeparator) == L"1524.90 (native)", "Partial entry value incorrect");
    auto noReduction = partial; noReduction[6] = entry[6];
    check(mcst::ResolveHistoryTradeDetails({entry, noReduction})[noReduction].quantity.empty(), "Nonzero P/L without position reduction assigned a guessed trade size");
    check(mcst::HistoryTimestampKey(row(L"2026-11-02",L" 02/11/2026 17:30:00.125",L"Flat",L"0",L"",L"0")) == L"2026-11-02 17:30:00.125", "Millisecond clock parsing incorrect");
    std::cout << "History direction/entry-context tests passed.\n";
}

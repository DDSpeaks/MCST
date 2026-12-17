// Read normalized History TSV from stdin; print aggregate diagnostics only.
#include "../MCST.Shared/MonthlyChartPolicy.h"
#include <iostream>
#include <sstream>
#include <codecvt>
#include <locale>
int main() {
    std::wstring_convert<std::codecvt_utf8<wchar_t>> convert;
    std::vector<std::vector<std::wstring>> rows;
    std::string input;
    while (std::getline(std::cin, input)) {
        if (!input.empty() && input.back() == '\r') input.pop_back();
        std::vector<std::wstring> row; std::stringstream line(input); std::string cell;
        while (std::getline(line, cell, '\t')) row.push_back(convert.from_bytes(cell));
        if (row.size() == 9) rows.push_back(std::move(row));
    }
    const auto resolved = mcst::ResolveHistoryTradeDetails(rows);
    std::size_t flat = 0, longClose = 0, shortClose = 0, unknownClose = 0, entryAvailable = 0;
    for (const auto& row : rows) {
        if (row[5] != L"Flat") continue;
        ++flat; const auto& detail = resolved.at(row);
        if (detail.side == L"Long") ++longClose;
        else if (detail.side == L"Short") ++shortClose;
        else ++unknownClose;
        if (mcst::EntryValueText(detail.quantity, detail.averageEntryPrice, detail.decimalSeparator) != L"Unavailable") ++entryAvailable;
    }
    std::cout << "rows=" << rows.size() << " flat=" << flat << " long=" << longClose << " short=" << shortClose
        << " unavailable_side=" << unknownClose << " available_entry=" << entryAvailable << '\n';
    return rows.empty() ? 1 : 0;
}

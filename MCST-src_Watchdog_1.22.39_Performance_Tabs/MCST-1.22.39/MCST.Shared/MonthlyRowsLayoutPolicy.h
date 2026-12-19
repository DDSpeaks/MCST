#pragma once
#include <algorithm>
#include <cstddef>

namespace mcst {
struct MonthlyExpandedRows {
    int height = 0;
    bool capped = false;
};
// Keep child-control coordinates safely below the Win32 16-bit size boundary.
// A very large table retains its own scroll range rather than overflowing geometry.
inline MonthlyExpandedRows MonthlyExpandedRowsHeight(std::size_t count, int header, int row, int border) {
    constexpr int maximumHeight = 32000;
    const int fixed = (std::min)(maximumHeight, (std::max)(0, header) + (std::max)(0, border) + 4);
    row = (std::max)(1, row);
    const auto visible = (std::max)(std::size_t{1}, count);
    const auto limit = static_cast<std::size_t>((maximumHeight - fixed) / row);
    if (visible > limit) return {maximumHeight, true};
    return {fixed + static_cast<int>(visible) * row, false};
}
}

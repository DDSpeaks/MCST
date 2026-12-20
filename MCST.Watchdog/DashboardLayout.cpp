#define NOMINMAX
#include "DashboardLayout.h"

#include <algorithm>

DashboardRowLayout CalculateDashboardRowLayout(int clientWidth)
{
    DashboardRowLayout layout;

    // Keep one reserved overflow-menu column for every System Status row.
    // Rows without a menu intentionally leave this area empty so all
    // descriptions terminate on the same visual boundary.
    layout.overflowButtonX = (std::max)(690, clientWidth - 58);
    layout.descriptionRight = (std::max)(layout.descriptionLeft + 40, layout.overflowButtonX - 14);
    return layout;
}

DeveloperToolbarLayout CalculateDeveloperToolbarLayout(int productionButtonY)
{
    DeveloperToolbarLayout layout;
    // Developer tools occupy their own labelled panel. The button row remains
    // clearly separated from the normal 34 px production controls below it.
    layout.panelTop = productionButtonY - 74;
    layout.panelBottom = productionButtonY - 18;
    layout.labelTop = layout.panelTop + 6;
    layout.top = productionButtonY - layout.buttonHeight - 22;
    return layout;
}

RECT CalculateDeveloperToolbarButtonRect(const DeveloperToolbarLayout& layout, int buttonIndex)
{
    const int left = layout.left + buttonIndex * (layout.buttonWidth + layout.horizontalGap);
    return RECT{ left, layout.top, left + layout.buttonWidth, layout.top + layout.buttonHeight };
}

int DashboardDpi(HWND window)
{
    HDC dc = GetDC(window);
    const int dpi = dc ? GetDeviceCaps(dc, LOGPIXELSY) : 96;
    if (dc) ReleaseDC(window, dc);
    return dpi > 0 ? dpi : 96;
}

HistoryTabsLayout CalculateHistoryTabsLayout(int clientWidth, int bottom, int dpi, bool collapsed)
{
    HistoryTabsLayout layout;
    const int statusAreaEnd = collapsed ? 112 : 462;
    const int gapAbove = MulDiv(16, dpi, 96);
    const int tabTop = statusAreaEnd + gapAbove;
    const int tabBottom = tabTop + 30;
    const int grooveHeight = (std::max)(4, MulDiv(8, dpi, 96));
    layout.activity = {28, tabTop, 184, tabBottom};
    layout.emails = {190, tabTop, 346, tabBottom};
    layout.trading = {352, tabTop, 496, tabBottom};
    layout.open = {502, tabTop, 656, tabBottom};
    layout.performance = {662, tabTop, 850, tabBottom};
    layout.developer = {(std::max)(856,clientWidth - 202), tabTop, (std::max)(1028,clientWidth - 28), tabBottom};
    layout.separator = {28, tabBottom, clientWidth - 28, tabBottom + grooveHeight};
    layout.content = {28, layout.separator.bottom, clientWidth - 28, bottom};
    return layout;
}

void DrawHistorySeparator(HDC dc, const RECT& bounds)
{
    if (bounds.right <= bounds.left || bounds.bottom <= bounds.top) return;
    const int height = static_cast<int>(bounds.bottom - bounds.top);
    const int edge = (std::max)(1, height / 8);
    const auto fill = [&](RECT area, COLORREF color) {
        HBRUSH brush = CreateSolidBrush(color);
        FillRect(dc, &area, brush);
        DeleteObject(brush);
    };
    // Dark upper lip, softer inner shadow, grey trough and lower light form an inset groove.
    fill(bounds, RGB(214, 218, 223));
    fill(RECT{bounds.left, bounds.top, bounds.right, bounds.top + edge}, RGB(139, 146, 154));
    fill(RECT{bounds.left, bounds.top + edge, bounds.right, bounds.top + edge * 2}, RGB(178, 184, 191));
    fill(RECT{bounds.left, bounds.bottom - edge * 2, bounds.right, bounds.bottom}, RGB(247, 249, 251));
}

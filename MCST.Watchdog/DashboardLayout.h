#pragma once

#include <windows.h>

/**
 * @brief Fixed horizontal geometry shared by every System Status row.
 *
 * The description column always ends before the overflow-menu column, even
 * on rows that do not currently expose a menu button. This keeps the table
 * visually aligned and prevents long status text from entering the menu area.
 */
struct DashboardRowLayout
{
    int indicatorX = 42;
    int labelLeft = 71;
    int labelRight = 250;
    int stateLeft = 250;
    int stateRight = 410;
    int descriptionLeft = 405;
    int descriptionRight = 0;
    int overflowButtonX = 0;
    int overflowButtonWidth = 30;
};

DashboardRowLayout CalculateDashboardRowLayout(int clientWidth);
/**
 * @brief Compact geometry for Developer Mode research controls.
 *
 * Developer controls are intentionally smaller than normal production buttons.
 * Keeping their geometry centralized leaves room for additional compatibility
 * research actions without changing the production button row.
 */
struct DeveloperToolbarLayout
{
    int left = 28;
    int panelTop = 0;
    int panelBottom = 0;
    int labelTop = 0;
    int top = 0;
    int buttonWidth = 104;
    int buttonHeight = 22;
    int horizontalGap = 6;
};

DeveloperToolbarLayout CalculateDeveloperToolbarLayout(int productionButtonY);
RECT CalculateDeveloperToolbarButtonRect(const DeveloperToolbarLayout& layout, int buttonIndex);

/** Shared geometry for tab painting, hit targets and the embedded report panel. */
struct HistoryTabsLayout
{
    RECT activity{}, emails{}, trading{}, open{}, performance{}, developer{};
    RECT separator{}, content{};
};
int DashboardDpi(HWND window);
HistoryTabsLayout CalculateHistoryTabsLayout(int clientWidth, int bottom, int dpi = 96, bool collapsed = false);
void DrawHistorySeparator(HDC dc, const RECT& bounds);

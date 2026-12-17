#pragma once
#include <windows.h>
#include "../MCST.TrackerBridge/TrackerBridgeReader.h"
void CollectTradingPerformance(const TrackerStatusSnapshot&, const std::wstring& dateOrder) noexcept;
/** Shows a persistent child panel within the existing history tab area. */
void SetTradingPerformanceVisible(HWND owner, bool visible, const RECT& bounds);
/** Handles keyboard navigation only for messages addressed to the visible panel. */
bool HandleTradingPerformanceMessage(MSG* message);

/** Flushes the last selection before the main window destroys child controls. */
void SaveTradingPerformanceView();

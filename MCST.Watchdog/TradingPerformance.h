#pragma once
#include <windows.h>
#include <atomic>
inline constexpr UINT openRefreshMessage=WM_APP+87;
inline std::atomic<bool> openPanelActive{false};
void RefreshVisiblePositions();
inline std::atomic<bool> requestStopSample{false};
#include "../MCST.TrackerBridge/TrackerBridgeReader.h"
void CollectTradingPerformance(const TrackerStatusSnapshot&, const std::wstring& dateOrder) noexcept;
/** Shows a persistent child panel within the existing history tab area. */
void SetTradingPerformanceVisible(HWND owner, bool visible, const RECT& bounds);
/** Handles keyboard navigation only for messages addressed to the visible panel. */
bool HandleTradingPerformanceMessage(MSG* message);

/** Flushes the last selection before the main window destroys child controls. */
void SaveTradingPerformanceView();

/** General account-level open P/L and conditional stop scenarios; no strategy dependency. */
void CollectOpenPerformance(const TrackerStatusSnapshot&, const TrackerBridgeSection& orders) noexcept;
void SetOpenPerformanceVisible(HWND owner, bool visible, const RECT& bounds);
bool HandleOpenPerformanceMessage(MSG* message);
void SaveOpenPerformanceView();

void SetHistoryPerformanceVisible(HWND owner,bool visible,const RECT& bounds);
bool HandleHistoryPerformanceMessage(MSG* message);
void SaveHistoryPerformanceView();

void ShowPerformanceCellDetail(HWND owner, const std::wstring& title, const std::wstring& value, POINT point);

void StartReportingFxService();
void StopReportingFxService();
void SetReportingRefreshInterval(int seconds);
void ShowReportingCurrencySettings(HWND owner);

TrackerStatusSnapshot MakeReportingStatusSnapshot(TrackerStatusSnapshot snapshot,const std::wstring& dateOrder);
std::wstring ReportingCurrencyNote();

#pragma once
#include <windows.h>
#include "../MCST.TrackerBridge/TrackerBridgeReader.h"
void CollectTradingPerformance(const TrackerStatusSnapshot&, const std::wstring& dateOrder) noexcept;
void OpenTradingPerformance(HWND owner);

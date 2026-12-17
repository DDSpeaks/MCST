#pragma once
#include <windows.h>
#include <algorithm>

/** Keeps report-only window growth separate from the ordinary dashboard placement. */
class ReportTabWindowPlacement
{
public:
    bool Enter(HWND window)
    {
        if (!hasOriginal_) {
            WINDOWPLACEMENT placement{};
            placement.length = sizeof(placement);
            if (!GetWindowPlacement(window, &placement)) return false;
            original_ = placement;
            hasOriginal_ = true;
        }
        // Retain the existing report-tab enlargement, after remembering the normal view.
        RECT frame{}, work{};
        MONITORINFO monitor{};
        monitor.cbSize = sizeof(monitor);
        if (!GetWindowRect(window, &frame)) return true;
        if (GetMonitorInfoW(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST), &monitor)) work = monitor.rcWork;
        else if (!SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0)) return true;
        const int targetHeight = (std::min)(1280, static_cast<int>(work.bottom - work.top));
        if (!IsZoomed(window) && frame.bottom - frame.top < targetHeight) {
            const int top = (std::max)(static_cast<int>(work.top), (std::min)(static_cast<int>(frame.top), static_cast<int>(work.bottom) - targetHeight));
            SetWindowPos(window, nullptr, frame.left, top, frame.right - frame.left, targetHeight, SWP_NOZORDER | SWP_NOACTIVATE);
        }
        return true;
    }

    bool Leave(HWND window)
    {
        if (!hasOriginal_) return false;
        const auto placement = original_;
        // Clear before the synchronous size messages so the restored view is normal.
        hasOriginal_ = false;
        if (SetWindowPlacement(window, &placement)) return true;
        hasOriginal_ = true;
        return false;
    }

    /** Use this on shutdown so temporary report growth is not saved as normal size. */
    bool GetOriginal(WINDOWPLACEMENT& placement) const
    {
        if (!hasOriginal_) return false;
        placement = original_;
        return true;
    }

private:
    WINDOWPLACEMENT original_{};
    bool hasOriginal_ = false;
};

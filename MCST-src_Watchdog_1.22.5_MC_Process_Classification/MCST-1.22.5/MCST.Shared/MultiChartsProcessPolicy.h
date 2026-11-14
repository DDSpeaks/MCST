#pragma once
#include "WatchdogSystemStatus.h"

namespace mcst
{
    // Missing windows and tested-but-unresponsive windows have separate histories.
    // Three observations retain the existing warning/critical thresholds.
    inline void UpdateMainWindowObservation(bool found, bool responsive,
        int& missingSamples, int& unresponsiveSamples)
    {
        missingSamples = found ? 0 : (missingSamples < 3 ? missingSamples + 1 : 3);
        unresponsiveSamples = found && !responsive
            ? (unresponsiveSamples < 3 ? unresponsiveSamples + 1 : 3) : 0;
    }

    inline HealthState MainWindowHealth(bool found, bool responsive,
        int missingSamples, int unresponsiveSamples)
    {
        if (!found && missingSamples >= 3) return HealthState::Attention;
        if (found && !responsive && unresponsiveSamples >= 3) return HealthState::Critical;
        return HealthState::Healthy;
    }

    inline const wchar_t* MainWindowStatusText(const MultiChartsProcessStatus& process)
    {
        if (!process.mainWindowFound) return L"No main window; UI response not tested";
        return process.responsive ? L"Main window responsive" : L"Main window not responding";
    }

    inline void ClassifyMultiChartsProcesses(MultiChartsHealthSnapshot& snapshot)
    {
        snapshot.processCount = snapshot.processes.size();
        snapshot.mainWindowProcessCount = 0;
        snapshot.otherProcessCount = 0;
        snapshot.unresponsiveProcessCount = 0;
        for (const auto& process : snapshot.processes)
        {
            if (process.mainWindowFound)
            {
                ++snapshot.mainWindowProcessCount;
                if (!process.responsive) ++snapshot.unresponsiveProcessCount;
            }
            else ++snapshot.otherProcessCount;
        }
        snapshot.value = std::to_wstring(snapshot.mainWindowProcessCount)
            + (snapshot.mainWindowProcessCount == 1 ? L" instance" : L" instances");
        if (snapshot.otherProcessCount != 0)
            snapshot.value += L" + " + std::to_wstring(snapshot.otherProcessCount)
                + (snapshot.otherProcessCount == 1 ? L" other MC process" : L" other MC processes");
    }

    inline std::wstring DescribeMultiChartsProcessWindows(const MultiChartsHealthSnapshot& snapshot)
    {
        std::wstring mainPids, otherPids, unresponsivePids;
        for (const auto& process : snapshot.processes)
        {
            auto& group = process.mainWindowFound ? mainPids : otherPids;
            if (!group.empty()) group += L", ";
            group += std::to_wstring(process.processId);
            if (process.mainWindowFound && !process.responsive)
            {
                if (!unresponsivePids.empty()) unresponsivePids += L", ";
                unresponsivePids += std::to_wstring(process.processId);
            }
        }
        std::wstring result = L"Main-window PIDs: " + (mainPids.empty() ? L"none" : mainPids);
        if (!otherPids.empty()) result += L"; no-main-window PIDs: " + otherPids;
        if (!unresponsivePids.empty()) result += L"; unresponsive-window PIDs: " + unresponsivePids;
        return result;
    }
}

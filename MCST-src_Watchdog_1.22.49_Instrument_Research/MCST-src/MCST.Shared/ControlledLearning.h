#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <utility>
#include "CompatibilityPolicy.h"

namespace mcst
{
    // Shared by live discovery and portable tests. Only a single stable object
    // following the documented ON, OFF, ON, OFF, ON sequence can qualify.
    template<class Snapshots, class Score>
    bool IsLearnableControlledField(const Snapshots& snapshots, const Score& score, int transitions)
    {
        if (snapshots.size() < 5 || transitions != static_cast<int>(snapshots.size() - 1) ||
            score.key.offset < sizeof(std::uintptr_t) || snapshots.front().processes.empty()) return false;
        std::pair<std::uint32_t, std::uintptr_t> selected{};
        bool haveSelected = false;
        int oneToZero = 0, zeroToOne = 0;
        for (std::size_t i = 1; i < snapshots.size(); ++i)
        {
            int changed = 0;
            const auto& before = snapshots[i - 1].processes;
            const auto& after = snapshots[i].processes;
            if (before.size() != after.size()) return false;
            for (const auto& process : before)
            {
                const auto nextProcess = std::find_if(after.begin(), after.end(), [&process](const auto& item) {
                    return item.processId == process.processId;
                });
                if (nextProcess == after.end() || nextProcess->peTimestamp != process.peTimestamp ||
                    nextProcess->chartingSize != process.chartingSize ||
                    nextProcess->chartingBase != process.chartingBase) return false;
                const auto candidate = std::find_if(process.candidates.begin(), process.candidates.end(), [&score](const auto& item) {
                    return item.rva == score.key.rva;
                });
                const auto nextCandidate = std::find_if(nextProcess->candidates.begin(), nextProcess->candidates.end(), [&score](const auto& item) {
                    return item.rva == score.key.rva;
                });
                if (candidate == process.candidates.end() || nextCandidate == nextProcess->candidates.end() ||
                    candidate->objects.size() < 2 || candidate->objects.size() != nextCandidate->objects.size()) return false;
                for (const auto& object : candidate->objects)
                {
                    const auto next = std::find_if(nextCandidate->objects.begin(), nextCandidate->objects.end(), [&object](const auto& item) {
                        return item.address == object.address;
                    });
                    if (next == nextCandidate->objects.end() || score.key.offset >= object.bytes.size() ||
                        score.key.offset >= next->bytes.size()) return false;
                    const auto oldValue = object.bytes[score.key.offset];
                    const auto newValue = next->bytes[score.key.offset];
                    if (oldValue > 1 || newValue > 1) return false;
                    if (oldValue == newValue) continue;
                    if (newValue != (i % 2 == 1 ? 0 : 1)) return false;
                    ++changed;
                    oldValue == 1 ? ++oneToZero : ++zeroToOne;
                    const auto identity = std::make_pair(static_cast<std::uint32_t>(process.processId),
                        static_cast<std::uintptr_t>(object.address));
                    if (haveSelected && identity != selected) return false;
                    selected = identity;
                    haveSelected = true;
                }
            }
            if (changed != 1) return false;
        }
        return haveSelected && IsControlledAutoTradingEvidenceValid(transitions, score.exact,
            oneToZero, zeroToOne, score.ambiguous, score.unchanged, true, true);
    }

    template<class Snapshots, class Scores>
    const typename Scores::value_type* UniqueControlledField(const Snapshots& snapshots,
        const Scores& scores, int transitions)
    {
        const typename Scores::value_type* selected = nullptr;
        for (const auto& score : scores)
        {
            if (!IsLearnableControlledField(snapshots, score, transitions)) continue;
            if (selected) return nullptr;
            selected = &score;
        }
        return selected;
    }
}

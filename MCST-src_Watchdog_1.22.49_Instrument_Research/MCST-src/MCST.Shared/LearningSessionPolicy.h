#pragma once
#include <cstddef>

namespace mcst
{
    // Continue only when the evidence is otherwise valid but candidate selection
    // is ambiguous, and only while additional snapshots remain available.
    inline bool ShouldContinueAmbiguousLearning(
        std::size_t verifiedCandidates,
        std::size_t snapshots,
        std::size_t maximumSnapshots)
    {
        return verifiedCandidates > 1 && snapshots < maximumSnapshots;
    }
}

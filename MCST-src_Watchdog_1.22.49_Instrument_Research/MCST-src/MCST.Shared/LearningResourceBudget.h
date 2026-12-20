#pragma once
#include <cstddef>

namespace mcst
{
    // Retained object-prefix data per snapshot, across all MC processes.
    // Five snapshots normally; at most nine. Container/scanner overhead is extra.
    inline constexpr std::size_t kLearningObjectPrefixBytes = 0x300;
    inline constexpr std::size_t kLearningSnapshotObjectBytes = 256u * 1024u * 1024u;
    inline constexpr std::size_t kLearningSnapshotCandidates = 65536;

    enum class LearningResourceLimit { None, ObjectBytes, Candidates };

    constexpr LearningResourceLimit CheckLearningObjectBudget(
        std::size_t retainedObjects, std::size_t retainedCandidates)
    {
        // Division avoids overflow, even for malformed counter values.
        if (retainedObjects >= kLearningSnapshotObjectBytes / kLearningObjectPrefixBytes)
            return LearningResourceLimit::ObjectBytes;
        if (retainedCandidates >= kLearningSnapshotCandidates)
            return LearningResourceLimit::Candidates;
        return LearningResourceLimit::None;
    }
}

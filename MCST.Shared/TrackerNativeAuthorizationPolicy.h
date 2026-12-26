#pragma once
#include <cstdint>

namespace mcst {
inline constexpr bool IsTrackerResearchOnly30625(std::uint32_t timestamp, std::uint64_t size) {
    return timestamp == 0x6B2D7A2Cu && size == 3371008;
}
inline constexpr bool IsPreviouslyGuidedTracker(std::uint32_t timestamp, std::uint64_t size) {
    return timestamp == 0x6B0349D7u && size == 3354624;
}
inline constexpr bool MayReadExternalTracker(std::uint32_t timestamp, std::uint64_t size,
        bool olderEmbedded, bool userApproved, bool fullGetterWitness) {
    if (!timestamp || !size || IsTrackerResearchOnly30625(timestamp, size)) return false;
    return olderEmbedded || IsPreviouslyGuidedTracker(timestamp,size) || (userApproved && fullGetterWitness);
}
}

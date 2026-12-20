#pragma once
#include <string_view>

namespace mcst
{
    // Checking/Waiting/UNKNOWN are provisional; only a completed compatibility
    // check that explicitly requests an update should offer guided learning.
    constexpr bool ShouldOfferCompatibilityLearning(std::wstring_view compatibilityValue)
    {
        return compatibilityValue == L"Update required";
    }
}

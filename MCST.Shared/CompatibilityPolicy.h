#pragma once
#include <string_view>

namespace mcst
{
    // An exact fingerprint is mandatory. Historical explicitly verified and
    // controlled-learned profiles remain readable. Structurally guessed profiles
    // require explicit user approval; nearby image sizes are never evidence.
    inline constexpr bool IsApprovedAutoTradingProfileMode(std::wstring_view mode,
        bool userApproved)
    {
        return mode == L"verified" || mode == L"controlled_learned" ||
            (mode == L"auto_adapted" && userApproved);
    }

    inline constexpr bool IsAutoTradingAggregateReadValid(int detectedProcesses,
        int completelyReadProcesses, int objects, int active, int readFailures, bool allExactMapped=false)
    {
        return detectedProcesses > 0 && completelyReadProcesses == detectedProcesses &&
            (objects > 0 || (objects == 0 && allExactMapped)) && active >= 0 && active <= objects && readFailures == 0;
    }

    inline bool IsAutomaticAutoTradingProfileStructurallyValid(
        int objects, int active, int readFailures)
    {
        return objects >= 2 && active >= 0 && active <= objects && readFailures == 0;
    }
    inline bool IsControlledAutoTradingEvidenceValid(
        int transitions, int exact, int oneToZero, int zeroToOne,
        int ambiguous, int unchanged, bool stablePopulation, bool booleanFields)
    {
        return transitions >= 4 && exact == transitions && oneToZero >= 2 &&
            zeroToOne >= 2 && ambiguous == 0 && unchanged == 0 &&
            stablePopulation && booleanFields;
    }
}


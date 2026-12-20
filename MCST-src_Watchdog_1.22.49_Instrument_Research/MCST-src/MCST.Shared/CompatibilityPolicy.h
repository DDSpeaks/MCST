#pragma once

namespace mcst
{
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


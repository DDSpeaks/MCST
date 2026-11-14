#pragma once

namespace mcst
{
    constexpr bool ShouldOfferCompatibilityLearning(bool updateRequired,
        bool monitoringEnabled, bool autoTradingUnknown)
    {
        return updateRequired || (monitoringEnabled && autoTradingUnknown);
    }
}

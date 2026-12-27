#pragma once
#include "TrackerValidationPolicy.h"

namespace mcst {
inline const char* TrackerPageName(std::size_t page) {
    static const char* names[] = {"Accounts", "Open Positions", "Recent Logs", "Position History", "Orders"};
    return page < 5 ? names[page] : "Unknown page";
}
inline const char* TrackerPhaseName(unsigned phase) {
    static const char* names[] = {"read cell", "read row", "read full table", "compare and confirm", "CONFIRMED"};
    return phase < 5 ? names[phase] : "invalid stage";
}
struct TrackerPageComparison {
    std::string observedRows;
    std::string reference; // Exact UTF-8 from the complete result; never retyped through an edit control.
    std::size_t expectedRows = 0;
    bool fullRead = false;
    bool compared = false;
};
inline std::string TrackerConfirmProblem(unsigned phase, const TrackerPageComparison& page) {
    if (phase != 3 || !page.fullRead) return "Read the complete table before confirming this page.";
    if (!page.compared) return "Compare every returned row and column with MC, then tick the comparison checkbox.";
    std::size_t observed = 0;
    if (!ValidationUnsigned(page.observedRows, observed))
        return "Enter the non-empty row count observed in MC (0 for an empty page). Capacity is not the row count.";
    if (observed != page.expectedRows)
        return "Row count differs: full read returned " + std::to_string(page.expectedRows) +
            " non-empty rows; you entered " + std::to_string(observed) + ". Check MC before confirming.";
    return {};
}
inline std::string TrackerSaveProblem(const std::array<unsigned,4>& phases,
    const std::array<TrackerPageComparison,4>& pages, bool connected, bool busy, bool saved, bool cancelling) {
    if (saved) return "PROFILE SAVED. Close the test window and check normal monitoring.";
    if (cancelling) return "Cancellation pending. Do not start another test yet.";
    if (busy) return "Wait for the current request, or cancel it.";
    if (!connected) return "Start preflight to open a test session.";
    std::string missing;
    for (std::size_t p=0;p<4;++p) {
        if (phases[p] != 4 || !pages[p].fullRead) {
            if (!missing.empty()) missing += "; ";
            missing += std::string(TrackerPageName(p)) + ": " + TrackerPhaseName(phases[p]);
        }
    }
    if (!missing.empty()) return "Cannot save yet - " + missing;
    if (!pages[0].expectedRows && !pages[1].expectedRows && !pages[2].expectedRows && !pages[3].expectedRows)
        return "All four pages are empty. At least one page must contain data to authorize a profile.";
    return {};
}
}

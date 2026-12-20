#pragma once
#include <array>
#include <cstddef>
#include <string>
#include <vector>

namespace mcst {
// Session evidence, not module trust: only Commit may persist an approved profile.
struct TrackerValidationProgress {
    std::array<unsigned, 4> phase{}; // 0 ready, 1 cell, 2 row, 3 table, 4 manually compared
    std::array<std::size_t, 4> rows{};
    bool active = false;
    bool CanRead(std::size_t page, unsigned step) const {
        return active && page < phase.size() && step >= 1 && step <= 3 && phase[page] + 1 == step;
    }
    bool ReadPassed(std::size_t page, unsigned step, std::size_t count, bool complete) {
        if (!CanRead(page, step) || (step == 3 && !complete)) return false;
        phase[page] = step;
        if (step == 3) rows[page] = count;
        return true;
    }
    bool Confirm(std::size_t page, std::size_t observedRows, bool sampleMatches, bool comparedAllCells) {
        if (!active || page >= phase.size() || phase[page] != 3 || rows[page] != observedRows ||
            !sampleMatches || !comparedAllCells) return false;
        phase[page] = 4;
        return true;
    }
    bool CanCommit() const {
        return active && phase[0] == 4 && phase[1] == 4 && phase[2] == 4 && phase[3] == 4 &&
            (rows[0] > 0 || rows[1] > 0 || rows[2] > 0 || rows[3] > 0);
    }
    void Invalidate() { active = false; }
};
inline std::string ValidationEscape(const std::string& value) {
    std::string out;
    for (char c : value) {
        switch (c) {
        case '\\': out += "\\\\"; break;
        case '\t': out += "\\t"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        default: out += c; break;
        }
    }
    return out;
}
inline bool ValidationUnescape(const std::string& value, std::string& out) {
    out.clear();
    for (std::size_t i = 0; i < value.size(); ++i) {
        if (value[i] != '\\') { out += value[i]; continue; }
        if (++i == value.size()) return false;
        switch (value[i]) {
        case '\\': out += '\\'; break;
        case 't': out += '\t'; break;
        case 'r': out += '\r'; break;
        case 'n': out += '\n'; break;
        default: return false;
        }
    }
    return true;
}
inline std::vector<std::string> ValidationSplit(const std::string& text, char delimiter = '\t') {
    std::vector<std::string> result;
    std::size_t start = 0;
    for (;;) {
        const auto end = text.find(delimiter, start);
        result.push_back(text.substr(start, end == std::string::npos ? end : end - start));
        if (end == std::string::npos) return result;
        start = end + 1;
    }
}
inline bool ValidationUnsigned(const std::string& text, std::size_t& number, std::size_t maximum = 1000000) {
    if (text.empty() || text.size() > 10) return false;
    number = 0;
    for (char c : text) {
        if (c < '0' || c > '9') return false;
        const auto digit = static_cast<unsigned>(c - '0');
        if (number > maximum / 10 || (number == maximum / 10 && digit > maximum % 10)) return false;
        number = number * 10 + digit;
    }
    return true;
}
}

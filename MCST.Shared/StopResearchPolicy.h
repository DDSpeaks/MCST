#pragma once
#include <cstdint>
#include <string>
namespace mcst {
// Research only: absence of evidence is not evidence of absence.
struct StopResearchEpisode {
    std::wstring state;
    std::uint64_t since=0;
    bool warned=false;
    std::wstring update(const std::wstring& next, std::uint64_t tick, unsigned delaySeconds) {
        if(state!=next || tick<since) {state=next;since=tick;warned=false;return L"OBSERVATION_CHANGED";}
        if(!warned && tick-since>=static_cast<std::uint64_t>(delaySeconds)*1000) {warned=true;return L"RESEARCH_THRESHOLD";}
        return {};
    }
};
}

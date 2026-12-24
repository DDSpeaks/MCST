#include "../MCST.Shared/StopResearchPolicy.h"
#include <cassert>
int main(){mcst::StopResearchEpisode e;assert(e.update(L"missing",0,30)==L"OBSERVATION_CHANGED");assert(e.update(L"missing",29999,30).empty());assert(e.update(L"missing",30000,30)==L"RESEARCH_THRESHOLD");assert(e.update(L"missing",60000,30).empty());assert(e.update(L"unknown",60001,120)==L"OBSERVATION_CHANGED");assert(e.update(L"visible",60002,120)==L"OBSERVATION_CHANGED");assert(e.update(L"missing",60003,30)==L"OBSERVATION_CHANGED");}

#!/usr/bin/env python3
"""Compile actual AutoTrading selection/aggregate source with read-only mocks.
No Windows, MultiCharts, native DLL calls, process memory or INI writes.
"""
import pathlib
import subprocess
import tempfile
root = pathlib.Path(__file__).resolve().parents[1]
compat = (root / 'MCST.Watchdog/CompatibilityManager.cpp').read_text(encoding='utf-8-sig')
reader = (root / 'MCST.Watchdog/AutoTradingReader.cpp').read_text(encoding='utf-8-sig')
resolve = compat[compat.index('CompatibilityProfile ResolveCompatibilityProfile('):]
aggregate = reader[reader.index('    AutoTradingReadResult ReadNow()'):reader.index('\n}\n\nAutoTradingReadResult ReadAutoTradingStatus(')]
prefix = r'''
#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <cwchar>
#include <cwctype>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>
#include "MCST.Shared/CompatibilityPolicy.h"
using DWORD = std::uint32_t;
using ULONG_PTR = std::uintptr_t;
using SIZE_T = std::size_t;
struct CompatibilityProfile {
 bool matched=false, autoAdapted=false, controlledLearned=false;
 std::wstring name, source, diagnostic;
 DWORD chartingPeTimestamp=0;
 unsigned long long chartingImageSize=0;
 ULONG_PTR strategyVtableRva=0;
 SIZE_T autoTradingOffset=0;
};
struct AutoTradingReadResult {
 bool succeeded=false, dualValidation=false, autoAdapted=false;
 int activeStrategies=0, strategyObjectsFound=0, readFailures=0, processesScanned=0;
 std::chrono::system_clock::time_point lastAttempt{},lastSuccessfulRead{};
 std::wstring compatibilityProfile,compatibilitySource,diagnostic;
};
struct StrategyObjectCount {
 bool chartingFound=false, profileMatched=false, autoAdapted=false, dual=false, dualFailed=false, scanComplete=false, verifiedMappedPopulation=false;
 int objects=0, active=0, readFailures=0;
 std::wstring compatibilityProfile,compatibilitySource,compatibilityDiagnostic;
};
std::map<std::wstring,std::map<std::wstring,std::wstring>> profiles;
bool available=true;
bool EnsureCompatibilityDatabase(std::wstring& d){d=L"Mock config";return available;}
std::wstring GetCompatibilityDatabasePath(){return L"mock";}
std::vector<std::wstring> ReadSections(const std::wstring&){
 std::vector<std::wstring> result;for(const auto& item:profiles)result.push_back(item.first);return result;
}
std::wstring ReadValue(const std::wstring&,const std::wstring& s,const wchar_t* key,const wchar_t* fallback=L""){
 auto section=profiles.find(s);if(section==profiles.end())return fallback;
 auto i=section->second.find(key);return i==section->second.end()?fallback:i->second;
}
bool TryParseUnsigned(const std::wstring& s,unsigned long long& v){
 std::size_t n=0;try{v=std::stoull(s,&n,0);}catch(...){return false;}return n==s.size();
}
int _wcsicmp(const wchar_t* a,const wchar_t* b){while(*a&&*b&&std::towlower(*a)==std::towlower(*b)){++a;++b;}return std::towlower(*a)-std::towlower(*b);}
std::set<DWORD> initial, final;
std::map<DWORD,StrategyObjectCount> counts;
int enumerations=0;
std::set<DWORD> CollectMultiChartsProcessIds(){return enumerations++==0?initial:final;}
StrategyObjectCount CountStrategyObjects(DWORD pid){return counts.at(pid);}
'''
main = r'''
void install(const std::wstring& s,const std::wstring& ts,const std::wstring& image,const std::wstring& mode){
 profiles[s]={{L"enabled",L"true"},{L"name",s},{L"charting_pe_timestamp",ts},{L"charting_image_size",image},
 {L"strategy_vtable_rva",L"0x1000"},{L"autotrading_offset",L"0x20"},{L"mode",mode}};
}
AutoTradingReadResult run(std::set<DWORD> a,std::set<DWORD> b){initial=a;final=b;enumerations=0;return ReadNow();}
int main(){
 install(L"Profile.Old",L"0x6AB57EE6",L"18624512",L"verified");
 assert(ResolveCompatibilityProfile(0x6AB57EE6,18624512).matched);
 // New Charting image lies within former 512 KiB tolerance yet cannot match.
 assert(19120128-18624512<512*1024);
 assert(!ResolveCompatibilityProfile(0x6B2D686D,19120128).matched);
 install(L"Profile.IncorrectNew",L"0x6B2D686D",L"19120128",L"verified");
 profiles[L"Profile.IncorrectNew"][L"user_approved"]=L"true";
 assert(!ResolveCompatibilityProfile(0x6B2D686D,19120128).matched);
 // Previously adapted exact profiles on other historical builds require explicit approval.
 install(L"Profile.PreviouslyGuessed",L"0x6B2D686C",L"19120128",L"auto_adapted");
 assert(!ResolveCompatibilityProfile(0x6B2D686C,19120128).matched);
 profiles[L"Profile.PreviouslyGuessed"][L"user_approved"]=L"true";
 assert(ResolveCompatibilityProfile(0x6B2D686C,19120128).matched);
 profiles[L"Profile.PreviouslyGuessed"][L"enabled"]=L"false";
 assert(!ResolveCompatibilityProfile(0x6B2D686C,19120128).matched);
 install(L"Profile.HistoricalControlled",L"0xABC",L"19000000",L"controlled_learned");
 assert(ResolveCompatibilityProfile(0xABC,19000000).controlledLearned);
 assert(!ResolveCompatibilityProfile(0xABC,19000001).matched);
 install(L"Profile.Unrecognized",L"0xDEF",L"18990000",L"research");
 profiles[L"Profile.Unrecognized"][L"user_approved"]=L"true";
 assert(!ResolveCompatibilityProfile(0xDEF,18990000).matched);
 profiles[L"Profile.Old"][L"strategy_vtable_rva"]=L"99999999";
 assert(!ResolveCompatibilityProfile(0x6AB57EE6,18624512).matched);
 std::wstring diagnostic;const auto unchanged=profiles;
 assert(!PersistAutoAdaptedCompatibilityProfile(CompatibilityProfile{},diagnostic));
 assert(profiles==unchanged);
 available=false;assert(!ResolveCompatibilityProfile(0xABC,19000000).matched);available=true;
 StrategyObjectCount good;good.chartingFound=good.profileMatched=good.scanComplete=true;good.objects=4;good.active=3;good.compatibilityProfile=L"Exact";
 counts[1]=good;counts[2]=good;
 auto result=run({1,2},{1,2});assert(result.succeeded&&result.activeStrategies==6&&result.strategyObjectsFound==8);
 counts[1].active=counts[2].active=0;result=run({1,2},{1,2});assert(result.succeeded&&result.activeStrategies==0);
 counts[1]=good;counts[2]=good;counts[2].profileMatched=false;
 result=run({1,2},{1,2});assert(!result.succeeded&&result.compatibilityProfile.empty()&&result.diagnostic.find(L"active UNKNOWN")!=std::wstring::npos);
 counts[2]=good;counts[2].scanComplete=false;assert(!run({1,2},{1,2}).succeeded);
 counts[2]=good;counts[2].readFailures=1;assert(!run({1,2},{1,2}).succeeded);
 counts[2]=good;counts[2].chartingFound=false;assert(!run({1,2},{1,2}).succeeded);
 counts[2]=good;counts[2].dual=true;counts[2].dualFailed=true;assert(!run({1,2},{1,2}).succeeded);
 counts[2]=good;assert(!run({1,2},{1}).succeeded);
 assert(!run({},{}).succeeded);
 counts[1].objects=counts[1].active=0;assert(!run({1},{1}).succeeded);
 counts[1].verifiedMappedPopulation=true;assert(run({1},{1}).succeeded);
 counts[2]=good;counts[2].verifiedMappedPopulation=true;result=run({1,2},{1,2});assert(result.succeeded&&result.strategyObjectsFound==4&&result.activeStrategies==3);
 counts[1].readFailures=1;assert(!run({1,2},{1,2}).succeeded);
 std::cout << "Actual AutoTrading selection + aggregation via mocks: PASS\n";
}
'''
with tempfile.TemporaryDirectory() as d:
    cpp=pathlib.Path(d)/'autotrading.cpp'
    exe=pathlib.Path(d)/'autotrading'
    cpp.write_text(prefix+resolve+aggregate+main)
    subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-pedantic','-I',str(root),str(cpp),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)

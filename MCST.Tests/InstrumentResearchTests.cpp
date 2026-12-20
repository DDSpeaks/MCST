// Exercise the real research sampler with substitutes for the existing verified host primitives.
#include <algorithm>
#include <array>
#include <atomic>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <cwchar>
#include <functional>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>
using DWORD = unsigned long;
using ULONGLONG = std::uint64_t;
struct Snapshot { bool trackerFound=true,trackerInSameProcess=true; unsigned processId=1; std::uintptr_t atonpTrackerBase=0x100000; DWORD atonpTrackerPeTimestamp=1; std::size_t atonpTrackerSize=0x10000; };
struct TrackerCompatibilityProfile {
    bool matched=true; std::wstring mode=L"validated_current",requiredGetterCode=L"AB",diagnostic;
    std::uintptr_t flexGridVtableRva=0x1000,getTextRva=0x2000;
    std::size_t getTextSlot=4,rowsOffset1=0xD20,rowsOffset2=0xD24;
};
struct RttiVtableRecord { std::uintptr_t vtable=0; };
struct GuidedUiWork { std::function<void()> action; std::atomic<bool> cancelled{false}; };
static std::unordered_map<std::uintptr_t,std::uintptr_t> memory;
static ULONGLONG tick=100;
static bool deep=false;
static unsigned calls=0;
static bool codeMatches=true,damageGuard=false,cancelWork=false,linked=true;
static ULONGLONG tickStep=0;
ULONGLONG GetTickCount64() { return tick; }
bool DynamicTrackerWindowLinked(const Snapshot&,std::uintptr_t) { return linked; }
template<class T> bool SafeReadValue(void* address,T& value) {
    const auto item=memory.find(reinterpret_cast<std::uintptr_t>(address));
    if(item==memory.end()) return false;
    value=static_cast<T>(item->second); return true;
}
std::string WideToUtf8(const std::wstring& text) { return std::string(text.begin(),text.end()); }
std::string V153EscapeField(const std::wstring& text) { return WideToUtf8(text); }
std::string HexValue(std::uintptr_t value) { std::ostringstream s;s<<std::hex<<value;return s.str(); }
std::vector<RttiVtableRecord> ResolveRttiVtables(const Snapshot&,const char* type,std::string& diagnostic) {
    diagnostic="mock RTTI";
    return std::string(type)==".?AVCStrategyOrdersPage@ATOnPTracker@@"?std::vector<RttiVtableRecord>{{0x101234}}:std::vector<RttiVtableRecord>{};
}
bool TrackerGetterCodeIdentity(const Snapshot&,std::uintptr_t,std::wstring&,DWORD&,std::wstring* code) { *code=codeMatches?L"AB":L"BAD";return true; }
int MCBridge_CallFlexGridGetTextWithSeh(void*,void*,unsigned row,unsigned col,wchar_t* output,unsigned chars,DWORD*) {
    ++calls;tick+=tickStep;
    const auto value=deep && col==7 ? std::wstring(row==24999?L"Stop":L"") : std::wstring(L"value_")+std::to_wstring(row)+L"_"+std::to_wstring(col);
    std::wmemcpy(output,value.c_str(),value.size()+1);
    if(damageGuard)output[chars]=L'!';
    return 1;
}
bool RunGuidedOnTrackerUi(const Snapshot&,const std::shared_ptr<GuidedUiWork>& work,std::wstring&) {
    work->cancelled.store(cancelWork);work->action();return true;
}
#include "../MCST.TrackerBridgeHost/InstrumentResearch.inl"
void reset() {
    memory={{0x200060,0x300000},{0x300000,0x101234},{0x300118,0x400000},
        {0x400000,0x101000},{0x101020,0x102000},{0x400D20,2},{0x400D24,2}};
    tick=100;calls=0;codeMatches=true;damageGuard=false;cancelWork=false;linked=true;tickStep=0;
}
int main() {
    Snapshot snapshot;TrackerCompatibilityProfile profile;std::string output;
    reset();assert(BuildInstrumentResearch(snapshot,profile,0x200000,{},output));
    assert(calls==64 && output.find("CELL\t1\t31\tvalue_1_31")!=std::string::npos);
    reset();profile.matched=false;BuildInstrumentResearch(snapshot,profile,0x200000,{},output);
    assert(calls==0 && output.find("BLOCKED")!=std::string::npos);profile.matched=true;
    reset();codeMatches=false;BuildInstrumentResearch(snapshot,profile,0x200000,{},output);assert(calls==0);
    reset();memory[0x400D24]=3;BuildInstrumentResearch(snapshot,profile,0x200000,{},output);assert(calls==0);
    reset();memory[0x300000]=0xDEAD;BuildInstrumentResearch(snapshot,profile,0x200000,{},output);assert(calls==0);
    reset();linked=false;BuildInstrumentResearch(snapshot,profile,0x200000,{},output);assert(calls==0);
    reset();cancelWork=true;BuildInstrumentResearch(snapshot,profile,0x200000,{},output);assert(calls==0);
    reset();damageGuard=true;BuildInstrumentResearch(snapshot,profile,0x200000,{},output);
    assert(calls==1 && output.find("STOP")!=std::string::npos);
    reset();tickStep=1000;BuildInstrumentResearch(snapshot,profile,0x200000,{},output);
    assert(calls==2 && output.find("PARTIAL")!=std::string::npos);
    reset();deep=true;snapshot.atonpTrackerPeTimestamp=1795377623;snapshot.atonpTrackerSize=3354624;
    memory[0x400D20]=memory[0x400D24]=25000;
    BuildInstrumentResearch(snapshot,profile,0x200000,{},output,true);
    assert(calls==25012 && output.find("24999\tvalue_24999_2")!=std::string::npos && output.find("END\n")!=std::string::npos);
    tickStep=1;BuildInstrumentResearch(snapshot,profile,0x200000,{},output,true);
    assert(output=="PARTIAL");
    std::cout<<"Actual native research sampler: profile/code/window gates, RTTI, row bounds, coordinates, cancellation, guards and deadline passed (host primitives substituted).\n";
}

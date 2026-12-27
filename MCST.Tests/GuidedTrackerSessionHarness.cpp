// Portable component tests of the actual Bridge session implementation.
// Win32 scheduling, private MC calls and INI writes are mocks; this is NOT a Windows/MC integration test.
#include "../MCST.Shared/TrackerValidationPolicy.h"
#include "../MCST.Shared/MCBridgeProtocol.h"
#include "../MCST.Shared/BridgeStopSample.h"
#include "../MCST.Shared/NativeLayoutDiscovery.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <cwctype>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using DWORD=std::uint32_t;
using ULONGLONG=std::uint64_t;
using HANDLE=void*;
using HWND=void*;
constexpr bool TRUE=true,FALSE=false;
constexpr DWORD WAIT_OBJECT_0=0;
constexpr unsigned kGuidedTrackerDispatchMessage=191;
constexpr int kBridgeVersion=195;
ULONGLONG nowTick=100;
DWORD fakeThread=1;
bool badCode=false, failCall=false, overrun=false, truncated=false, emptyCells=false, alterRows=false, wrongWindow=false, pipeLive=true;
std::size_t getterCalls=0, writes=0, failWriteAt=0, dispatches=0, cancelAtCall=0;
bool sparseRows=false, largeCells=false, advanceTick=false,useMapped=false,badProviderInstance=false,changingCoordinates=false;
int emptyPage=-1;
bool normalMock=false,badSchema=false;
std::map<std::wstring,std::map<std::wstring,std::wstring>> database;
HANDLE CreateEventW(void*,bool,bool,const wchar_t*){return reinterpret_cast<HANDLE>(1);}
DWORD WaitForSingleObject(HANDLE,DWORD){return WAIT_OBJECT_0;}
ULONGLONG GetTickCount64(){return nowTick;}
DWORD GetCurrentThreadId(){return fakeThread;}
thread_local HANDLE g_guidedRequestPipe=reinterpret_cast<HANDLE>(1);
bool PeekNamedPipe(HANDLE,void*,unsigned,void*,void*,void*){return pipeLive;}
struct Snapshot {
    DWORD processId=123,trackerThreadId=1,atonpTrackerPeTimestamp=0x6B0349D7,atonpTrackerSize=3354624;
    std::uint64_t processCreationTime=456;
    std::uintptr_t atonpTrackerBase=0x10000000;
    HWND trackerWindow=reinterpret_cast<HWND>(2);
    bool trackerFound=true,trackerInSameProcess=true;
};
struct TrackerCompatibilityProfile {
    bool matched=false,externalVerified=false,isolatedTrial=false;
    ULONGLONG uiReadDeadline=0;
    std::wstring mode,requiredGetterCode,name,source,diagnostic;
    DWORD atonpTrackerPeTimestamp=0;
    std::uint64_t atonpTrackerImageSize=0;
    std::uintptr_t tabViewVtableRva=0,flexGridVtableRva=0,getTextRva=0;
    std::size_t accountsPageOffset=0,openPositionsPageOffset=0,logsPageOffset=0,positionHistoryPageOffset=0,
        gridMemberOffset=0,rowsOffset1=0,rowsOffset2=0,getTextSlot=0;
    std::array<std::vector<std::uintptr_t>,5> mappedPageTypes;
};
struct V153GridSectionResult {std::string name;std::wstring diagnostic;bool ok=false;std::uint32_t reportedRows=0;std::size_t callsAttempted=0,callsSucceeded=0;std::vector<std::vector<std::wstring>> rows;};
struct RttiVtableRecord {std::uintptr_t vtable=0,completeObjectLocator=0;};
struct V153GridReadLockGuard { ~V153GridReadLockGuard() {} };
struct GuidedUiWork {
    HANDLE event=reinterpret_cast<HANDLE>(1);
    std::atomic<bool> cancelled{false},complete{false};
    std::function<void()> action;
    bool failed=false;
};
std::mutex g_guidedUiMutex;
std::shared_ptr<GuidedUiWork> g_guidedUiPending;
std::atomic<bool> g_guidedUiRunning{false};
bool EnsureTrackerDispatchSubclass(HWND,std::string&){return true;}
bool PostMessageW(HWND,unsigned,std::uintptr_t,std::intptr_t) {
    ++dispatches;
    auto work=std::move(g_guidedUiPending);
    if(work){try{work->action();}catch(...){work->failed=true;}work->complete.store(true);g_guidedUiRunning.store(false);}
    return true;
}
std::string WideToUtf8(const std::wstring& value){return std::string(value.begin(),value.end());}
template<class T> bool SafeReadValue(void* address,T& out){if(!address)return false;std::memcpy(&out,address,sizeof(out));return true;}
std::wstring GuidedCurrentGetterCode();
bool TrackerGetterCodeIdentity(const Snapshot&,std::uintptr_t,std::wstring& hash,DWORD& bytes,std::wstring* code) {
    hash=L"identity";bytes=356;*code=badCode?L"mismatch":useMapped?L"11":GuidedCurrentGetterCode();return true;
}
std::array<std::uintptr_t,64> tabObject{};
std::array<std::array<std::uintptr_t,64>,5> pageObjects{};
std::array<std::array<std::uintptr_t,512>,5> gridObjects{};
std::array<std::uintptr_t,128> vtableObject{};
// Use a synthetic module base whose fixed vtable RVA maps to allocated mock memory.
Snapshot TestSnapshot(){Snapshot s;if(useMapped){s.atonpTrackerPeTimestamp=0x6B2D7A2C;s.atonpTrackerSize=3371008;}s.atonpTrackerBase=reinterpret_cast<std::uintptr_t>(vtableObject.data())-(useMapped?0x2126C8:0x20F8A8);return s;}
void PutRows(std::size_t page,std::uint32_t rows) {
    auto* bytes=reinterpret_cast<unsigned char*>(gridObjects[page].data());
    const auto offset=useMapped?0xC78:0xD20;std::memcpy(bytes+offset,&rows,4);std::memcpy(bytes+offset+4,&rows,4);
}
std::uintptr_t FindTabViewObject(const Snapshot&,std::string&,const TrackerCompatibilityProfile*,bool,
    ULONGLONG,std::size_t,const char*,ULONGLONG,std::size_t){return reinterpret_cast<std::uintptr_t>(tabObject.data());}
int MCBridge_CallFlexGridGetTextWithSeh(void* grid,void*,unsigned row,unsigned col,wchar_t* buffer,unsigned chars,DWORD* seh) {
    ++getterCalls;if(advanceTick)++nowTick;if(cancelAtCall&&getterCalls>=cancelAtCall)pipeLive=false;
    if(failCall){*seh=5;return 0;}
    std::wstring value=emptyCells?L"":L"r"+std::to_wstring(row)+L"c"+std::to_wstring(col);
    if(emptyPage>=0&&grid==gridObjects[static_cast<std::size_t>(emptyPage)].data())value.clear();
    if(sparseRows&&row!=0&&row!=9999)value.clear();
    if(normalMock&&grid==gridObjects[4].data()&&col==7&&!value.empty())value=row==9999?L"Stop":L"Market";
    if(largeCells)value.assign(1000,L'x');
    if(truncated)value.assign(chars-1,L'x');
    std::copy(value.begin(),value.end(),buffer);buffer[value.size()]=0;
    if(overrun)buffer[chars]=1;
    if(alterRows) {
        for(std::size_t i=0;i<4;++i)if(grid==gridObjects[i].data())PutRows(i,3);
    }
    return 1;
}
bool DynamicTrackerWindowLinked(const Snapshot&,std::uintptr_t){return !wrongWindow;}
bool V153RowIsEmpty(const std::vector<std::wstring>& row) {return std::all_of(row.begin(),row.end(),[](const auto& x){return x.empty();});}
V153GridSectionResult ReadV153GridSection(const Snapshot&,const std::vector<RttiVtableRecord>&,
    std::uintptr_t,const TrackerCompatibilityProfile&,const char*,std::size_t,unsigned,unsigned,unsigned,unsigned,unsigned){return {};}
std::wstring Lower(std::wstring value){for(auto& c:value)c=static_cast<wchar_t>(std::towlower(c));return value;}
std::wstring BridgeCompatibilityDatabasePath(){return L"mock-compatibility.ini";}
std::wstring CompatibilityReadValue(const std::wstring&,const std::wstring& section,const wchar_t* key) {return database[section][key];}
unsigned GetPrivateProfileIntW(const wchar_t* section,const wchar_t* key,int,const wchar_t*) {return database[section][key]==L"true"?1u:0u;}
bool WritePrivateProfileStringW(const wchar_t* section,const wchar_t* key,const wchar_t* value,const wchar_t*) {
    if(!section)return true;
    ++writes;if(failWriteAt&&writes==failWriteAt)return false;
    database[section][key]=value;return true;
}
std::wstring DescribeUnknownTrackerBuild(const Snapshot&) { return L"RESEARCH ONLY - no native reads or profile writes"; }
struct Research30625Coordinates {std::uint64_t columns=9,token=0;bool operator==(const Research30625Coordinates& o)const{return columns==o.columns&&token==o.token;}};
bool Research30625CoordinateCode(const Snapshot&){return useMapped;}
bool Research30625ProviderCode(const Snapshot&){return useMapped;}
bool Research30625ProviderInstance(const Snapshot&,const Research30625Coordinates&){return useMapped&&!badProviderInstance;}
bool Research30625ReadCoordinates(std::uintptr_t grid,Research30625Coordinates& c){c.columns=9;if(normalMock){constexpr unsigned sizes[]={8,9,7,9,23};for(unsigned i=0;i<5;++i)if(grid==reinterpret_cast<std::uintptr_t>(gridObjects[i].data()))c.columns=sizes[i]+(badSchema?1:0);}c.token=changingCoordinates?dispatches:0;return useMapped;}
const native_discovery::TrackerLayout& AutomaticTrackerLayout(const Snapshot&){
    static native_discovery::TrackerLayout l;l.found=useMapped;l.gridVtable=0x2126C8;l.rows1=0xC78;l.rows2=0xC7C;l.getter.rva=0x13CFD0;l.getter.slot=60;l.getter.code={0x11};return l;
}
bool AutomaticTrackerLiveWitness(const Snapshot&,const native_discovery::TrackerLayout&){return useMapped;}
std::vector<RttiVtableRecord> ResolveRttiVtables(const Snapshot& s,const char* name,std::string&){
    if(!useMapped)return {};
    static std::array<std::uint32_t,6> col{};
    auto ptr=reinterpret_cast<std::uintptr_t>(col.data());
    if(std::strstr(name,"TabView")) return {{s.atonpTrackerBase+0x1EB290,ptr}};
    const char* names[]={"CAccountsPage","COpenPositionsPage","CLogsPage","CPositionsHistoryPage","CStrategyOrdersPage"};
    for(unsigned i=0;i<5;++i)if(std::strstr(name,names[i]))return {{pageObjects[i][0],ptr}};
    return {};
}
bool ModuleContains(const Snapshot& s,std::uintptr_t a,std::size_t n){return a>=s.atonpTrackerBase&&n<=s.atonpTrackerSize&&a-s.atonpTrackerBase<=s.atonpTrackerSize-n;}

#include "../MCST.TrackerBridgeHost/GuidedTrackerValidation.inl"

void Require(bool value,const char* why){if(!value)throw std::runtime_error(why);}
void Reset() {
    g_guidedSession=GuidedSession{};badCode=failCall=overrun=truncated=emptyCells=alterRows=wrongWindow=false;
    getterCalls=writes=failWriteAt=dispatches=cancelAtCall=0;sparseRows=largeCells=advanceTick=useMapped=badProviderInstance=changingCoordinates=false;emptyPage=-1;normalMock=badSchema=false;pipeLive=true;database.clear();fakeThread=1;nowTick=100;
    tabObject={};pageObjects={};gridObjects={};vtableObject={};
    const auto s=TestSnapshot();
    vtableObject[60]=s.atonpTrackerBase+0x13EE40;
    for(std::size_t p=0;p<5;++p) {
        tabObject[kGuidedPageOffsets[p]/sizeof(std::uintptr_t)]=reinterpret_cast<std::uintptr_t>(pageObjects[p].data());
        pageObjects[p][0x118/sizeof(std::uintptr_t)]=reinterpret_cast<std::uintptr_t>(gridObjects[p].data());
        gridObjects[p][0]=reinterpret_cast<std::uintptr_t>(vtableObject.data());PutRows(p,2);
    }
}
mcbridge::Status Request(mcbridge::Command command,const std::string& payload,std::string& response) {
    return ProcessGuidedTrackerValidation(TestSnapshot(),command,payload,response);
}
void Begin() {
    std::string response;
    Require(Request(mcbridge::Command::BeginTrackerValidation,"TEST_HOST_NO_LIVE",response)==mcbridge::Status::Ok,"Preflight failed");
    Require(getterCalls==0&&writes==0,"Preflight called private function or wrote profile");
}
void ReadAndConfirmAll() {
    std::string response;
    for(std::size_t p=0;p<4;++p) {
        for(unsigned step=1;step<=3;++step)
            Require(Request(mcbridge::Command::ReadTrackerValidationStep,std::to_string(p)+"\t"+std::to_string(step),response)==mcbridge::Status::Ok,"Ordered step failed");
        Require(Request(mcbridge::Command::ConfirmTrackerValidationPage,std::to_string(p)+"\t2\tALL_CELLS_COMPARED\tr0c1",response)==mcbridge::Status::Ok,"Manual comparison failed");
        nowTick+=1001;
    }
}
int main() {
    try {
        std::string response;
        Reset();Require(Request(mcbridge::Command::BeginTrackerValidation,"",response)!=mcbridge::Status::Ok,"Missing test-host acknowledgment accepted");
        Reset();Snapshot unsupported=TestSnapshot();unsupported.atonpTrackerPeTimestamp=0x6B2D7A2C;unsupported.atonpTrackerSize=3371008;
        Require(ProcessGuidedTrackerValidation(unsupported,mcbridge::Command::BeginTrackerValidation,"TEST_HOST_NO_LIVE",response)==mcbridge::Status::Ok&&getterCalls==0&&writes==0&&!g_guidedSession.progress.active&&response.find("RESEARCH ONLY")!=std::string::npos,"Unsupported build failed passive research or authorized a getter");
        Require(ProcessGuidedTrackerValidation(unsupported,mcbridge::Command::ReadTrackerValidationStep,"0\t1",response)!=mcbridge::Status::Ok&&getterCalls==0,"Research allowed cell read");
        Require(ProcessGuidedTrackerValidation(unsupported,mcbridge::Command::CommitTrackerValidation,"SAVE_CONFIRMED_PROFILE",response)!=mcbridge::Status::Ok&&writes==0,"Research allowed profile commit");
        Reset();badCode=true;Require(Request(mcbridge::Command::BeginTrackerValidation,"TEST_HOST_NO_LIVE",response)!=mcbridge::Status::Ok,"Changed getter accepted");
        Require(getterCalls==0&&writes==0,"Rejected code executed");
        const auto CheckAnchorFailure = [&](const char* stage) {
            Require(Request(mcbridge::Command::BeginTrackerValidation,"TEST_HOST_NO_LIVE",response)!=mcbridge::Status::Ok,"Invalid anchor accepted");
            Require(response.find(std::string("stage=")+stage)!=std::string::npos,"Wrong anchor failure diagnostic");
            Require(getterCalls==0&&writes==0,"Rejected anchor executed getter or wrote profile");
        };
        Reset();tabObject[kGuidedPageOffsets[0]/sizeof(std::uintptr_t)]=0;
        CheckAnchorFailure("page_pointer_null");
        Reset();pageObjects[0][0x118/sizeof(std::uintptr_t)]=0;
        CheckAnchorFailure("grid_pointer_null");
        Reset();gridObjects[0][0]=0;
        CheckAnchorFailure("grid_vtable_mismatch");
        Reset();vtableObject[60]=0;
        CheckAnchorFailure("getter_pointer_mismatch");
        Reset();std::uint32_t mismatchedRows=3;
        std::memcpy(reinterpret_cast<char*>(gridObjects[0].data())+0xD24,&mismatchedRows,sizeof(mismatchedRows));
        CheckAnchorFailure("mirrored_rows_mismatch");
        Require(response.find("rows_1_address=")!=std::string::npos&&response.find("rows_2_address=")!=std::string::npos,"Missing mirrored row evidence");
        Reset();PutRows(0,100001);
        CheckAnchorFailure("row_capacity_exceeded");
        Require(response.find("maximum_rows=100000")!=std::string::npos,"Missing capacity evidence");
        Reset();badCode=true;
        CheckAnchorFailure("getter_code_mismatch");
        // Real reported capacity: scan every slot, including a late row after 9998 empty slots.
        Reset();sparseRows=true;
        for(std::size_t p=0;p<4;++p)PutRows(p,10000);
        Begin();ReadAndConfirmAll();
        Require(response.find("Page")!=std::string::npos||!response.empty(),"Missing page response");
        Require(g_guidedSession.tables[0].populatedSlots==std::vector<unsigned>{0,9999},"Sparse slot indices lost");
        Require(g_guidedSession.tables[0].scanned==10000&&g_guidedSession.tables[0].rows.size()==2,"Capacity confused with data count");
        Require(g_guidedSession.tables[0].calls==120000&&g_guidedSession.tables[0].rows.back()[0]==L"r9999c1","Late data after empty gap was skipped");
        Require(dispatches>200,"Large tables did not yield between UI chunks");
        Require(Request(mcbridge::Command::CommitTrackerValidation,"SAVE_CONFIRMED_PROFILE",response)==mcbridge::Status::Ok,"10000-slot end-to-end commit failed");
        Require(database[L"Profile.Guided-Tracker-History-6B0349D7-3354624"][L"validated_rows_0"]==L"2","Saved capacity as observed row count");
        Reset();PutRows(0,1000);Begin();advanceTick=true;
        Require(Request(mcbridge::Command::ReadTrackerValidationStep,"0\t1",response)==mcbridge::Status::Ok,"Timed cell failed");
        Require(Request(mcbridge::Command::ReadTrackerValidationStep,"0\t2",response)==mcbridge::Status::Ok,"Timed row failed");
        Require(Request(mcbridge::Command::ReadTrackerValidationStep,"0\t3",response)==mcbridge::Status::Ok&&dispatches>100,"Timed chunks did not yield");
        Reset();PutRows(0,10001);Begin();advanceTick=true;
        for(unsigned step=1;step<=2;++step)Require(Request(mcbridge::Command::ReadTrackerValidationStep,"0\t"+std::to_string(step),response)==mcbridge::Status::Ok,"Deadline setup failed");
        Require(Request(mcbridge::Command::ReadTrackerValidationStep,"0\t3",response)!=mcbridge::Status::Ok&&writes==0&&!g_guidedSession.progress.active,"Page deadline was ignored");
        Require(response.find("120-second")!=std::string::npos,"Missing total page deadline diagnostic");
        Reset();PutRows(0,10000);Begin();
        for(unsigned step=1;step<=2;++step)Require(Request(mcbridge::Command::ReadTrackerValidationStep,"0\t"+std::to_string(step),response)==mcbridge::Status::Ok,"Budget setup failed");
        largeCells=true;
        Require(Request(mcbridge::Command::ReadTrackerValidationStep,"0\t3",response)!=mcbridge::Status::Ok&&writes==0&&!g_guidedSession.progress.active,"Oversize table was accepted");
        Require(response.find("3 MiB")!=std::string::npos,"Missing aggregate size diagnostic");
        Reset();PutRows(0,10000);Begin();
        for(unsigned step=1;step<=2;++step)Require(Request(mcbridge::Command::ReadTrackerValidationStep,"0\t"+std::to_string(step),response)==mcbridge::Status::Ok,"Cancel setup failed");
        cancelAtCall=getterCalls+2000;
        Require(Request(mcbridge::Command::ReadTrackerValidationStep,"0\t3",response)!=mcbridge::Status::Ok&&writes==0&&!g_guidedSession.progress.active,"Disconnected chunk scan was accepted");
        Reset();Begin();
        Require(Request(mcbridge::Command::ReadTrackerValidationStep,"0\t3",response)!=mcbridge::Status::Ok,"Skipped cell/row stages accepted");
        Require(Request(mcbridge::Command::CommitTrackerValidation,"SAVE_CONFIRMED_PROFILE",response)!=mcbridge::Status::Ok&&writes==0,"Unconfirmed profile saved");
        ReadAndConfirmAll();
        Require(Request(mcbridge::Command::CommitTrackerValidation,"SAVE_CONFIRMED_PROFILE",response)==mcbridge::Status::Ok,"Confirmed profile did not commit");
        const auto section=L"Profile.Guided-Tracker-History-6B0349D7-3354624";
        Require(database[section][L"enabled"]==L"true"&&database[section][L"mode"]==L"validated_current","Saved profile invalid");
        Require(database[section][L"required_getter_code"].size()==712,"Full getter identity not saved");
        Require(!g_guidedSession.progress.active,"Committed session remains active");
        Reset();Begin();
        for(unsigned step=1;step<=3;++step)Require(Request(mcbridge::Command::ReadTrackerValidationStep,"0\t"+std::to_string(step),response)==mcbridge::Status::Ok,"Confirm correction setup failed");
        Require(Request(mcbridge::Command::ConfirmTrackerValidationPage,"0\t10000\tALL_CELLS_COMPARED\tr0c1",response)!=mcbridge::Status::Ok,"Capacity accepted as observed count");
        Require(response.find("returned 2 non-empty rows")!=std::string::npos&&response.find("10000")!=std::string::npos&&g_guidedSession.progress.active&&g_guidedSession.progress.phase[0]==3,"Row rejection omitted evidence or lost active page");
        Require(Request(mcbridge::Command::ConfirmTrackerValidationPage,"0\t2\tALL_CELLS_COMPARED\twrong reference",response)!=mcbridge::Status::Ok&&response.find("reference cell mismatch")!=std::string::npos,"Reference rejection not specific");
        Require(Request(mcbridge::Command::ConfirmTrackerValidationPage,"0\t2\tALL_CELLS_COMPARED\tr0c1",response)==mcbridge::Status::Ok&&response.find("CONFIRMED")!=std::string::npos,"Corrected confirmation failed");
        Reset();emptyPage=1;Begin();
        for(std::size_t p=0;p<4;++p) {
            for(unsigned step=1;step<=3;++step)Require(Request(mcbridge::Command::ReadTrackerValidationStep,std::to_string(p)+"\t"+std::to_string(step),response)==mcbridge::Status::Ok,"Mixed empty table read failed");
            Require(Request(mcbridge::Command::ConfirmTrackerValidationPage,std::to_string(p)+(p==1?"\t0\tALL_CELLS_COMPARED\t":"\t2\tALL_CELLS_COMPARED\tr0c1"),response)==mcbridge::Status::Ok,"Empty Positions confirmation failed");
            nowTick+=1001;
        }
        Require(Request(mcbridge::Command::CommitTrackerValidation,"SAVE_CONFIRMED_PROFILE",response)==mcbridge::Status::Ok,"Empty Positions blocked profile save");
        Require(database[section][L"validated_rows_1"]==L"0"&&database[section][L"enabled"]==L"true","Empty page receipt or profile enable incorrect");
        // An existing enabled three-page profile must survive the separate History upgrade.
        Reset();database[L"Profile.Guided-Tracker-6B0349D7-3354624"][L"enabled"]=L"true";
        database[L"Profile.Guided-Tracker-6B0349D7-3354624"][L"minimum_bridge_build"]=L"191";
        Begin();ReadAndConfirmAll();
        Require(Request(mcbridge::Command::CommitTrackerValidation,"SAVE_CONFIRMED_PROFILE",response)==mcbridge::Status::Ok,"History upgrade commit failed");
        Require(database[L"Profile.Guided-Tracker-6B0349D7-3354624"][L"enabled"]==L"true"&&database[L"Profile.Guided-Tracker-6B0349D7-3354624"][L"minimum_bridge_build"]==L"191","Old profile was modified");
        Require(database[section][L"tracker_position_history_page_offset"]==L"120"&&database[section][L"minimum_bridge_build"]==L"195","History authorization not persisted");
        Reset();sparseRows=true;for(std::size_t p=0;p<4;++p)PutRows(p,10000);Begin();
        const auto approved=g_guidedSession.profile;
        auto normal=ReadValidatedTrackerSectionOnUi(TestSnapshot(),{},g_guidedSession.tabView,approved,"position_history",0x78,1,8,5000,5000,3);
        Require(normal.ok&&normal.rows.size()==2&&normal.rows.back()[0]==L"r9999c1"&&normal.callsSucceeded==80000,"Normal history skipped a late row after empty slots");
        Reset();PutRows(3,5501);Begin();
        normal=ReadValidatedTrackerSectionOnUi(TestSnapshot(),{},g_guidedSession.tabView,g_guidedSession.profile,"position_history",0x78,1,8,5000,5000,3);
        Require(normal.ok&&normal.rows.size()==5501,"Approved complete History retained the legacy 5000-row truncation");
        Reset();PutRows(3,300);Begin();largeCells=true;
        normal=ReadValidatedTrackerSectionOnUi(TestSnapshot(),{},g_guidedSession.tabView,g_guidedSession.profile,"position_history",0x78,1,8,5000,5000,3);
        Require(!normal.ok&&normal.rows.empty()&&normal.diagnostic.find(L"2 MiB")!=std::wstring::npos,"Oversize normal History leaked a partial monthly dataset");
        Reset();tabObject[kGuidedPageOffsets[3]/sizeof(std::uintptr_t)]=reinterpret_cast<std::uintptr_t>(pageObjects[0].data());
        Require(Request(mcbridge::Command::BeginTrackerValidation,"TEST_HOST_NO_LIVE",response)!=mcbridge::Status::Ok&&getterCalls==0,"History alias was accepted as another grid");
        Reset();Begin();emptyCells=true;
        for(std::size_t p=0;p<4;++p) {
            for(unsigned step=1;step<=3;++step)Require(Request(mcbridge::Command::ReadTrackerValidationStep,std::to_string(p)+"\t"+std::to_string(step),response)==mcbridge::Status::Ok,"Empty table step failed");
            Require(Request(mcbridge::Command::ConfirmTrackerValidationPage,std::to_string(p)+"\t0\tALL_CELLS_COMPARED\t",response)==mcbridge::Status::Ok,"Empty comparison failed");
        }
        Require(Request(mcbridge::Command::CommitTrackerValidation,"SAVE_CONFIRMED_PROFILE",response)!=mcbridge::Status::Ok&&writes==0,"All-empty session approved a getter");
        for(unsigned problem=0;problem<6;++problem) {
            Reset();Begin();
            if(problem==0)failCall=true;
            if(problem==1)overrun=true;
            if(problem==2)truncated=true;
            if(problem==3)fakeThread=2;
            if(problem==4)alterRows=true;
            if(problem==5)wrongWindow=true;
            Require(Request(mcbridge::Command::ReadTrackerValidationStep,"0\t1",response)!=mcbridge::Status::Ok,"Invalid native call result accepted");
            Require(!g_guidedSession.progress.active&&writes==0,"Failed native read authorized profile");
        }
        Reset();Begin();ReadAndConfirmAll();failWriteAt=3;
        Require(Request(mcbridge::Command::CommitTrackerValidation,"SAVE_CONFIRMED_PROFILE",response)!=mcbridge::Status::Ok&&database[section][L"enabled"]==L"false","Failed INI write enabled a profile");
        Reset();Begin();ReadAndConfirmAll();database[section][L"enabled"]=L"true";database[section][L"mode"]=L"conflicting";
        Require(Request(mcbridge::Command::CommitTrackerValidation,"SAVE_CONFIRMED_PROFILE",response)!=mcbridge::Status::Ok&&writes==0&&database[section][L"enabled"]==L"true","Existing enabled profile was overwritten");
        Reset();Begin();ReadAndConfirmAll();pipeLive=false;
        Require(Request(mcbridge::Command::CommitTrackerValidation,"SAVE_CONFIRMED_PROFILE",response)!=mcbridge::Status::Ok&&writes==0,"Disconnected client committed profile");
        Reset();Begin();ReadAndConfirmAll();PutRows(1,3);
        Require(Request(mcbridge::Command::CommitTrackerValidation,"SAVE_CONFIRMED_PROFILE",response)!=mcbridge::Status::Ok&&writes==0,"Changed row count committed");
        Reset();Begin();
        Require(Request(mcbridge::Command::EndTrackerValidation,"",response)==mcbridge::Status::Ok&&writes==0,"Cancellation wrote a profile");
        Require(!g_guidedSession.progress.active,"Cancellation left active session");
        Reset();
        Require(Request(mcbridge::Command::BeginTrackerValidation,"TEST_HOST_NO_LIVE_MAPPED_TRIAL",response)!=mcbridge::Status::Ok&&getterCalls==0&&writes==0,"Mapped trial attempted on old build");
        Reset();useMapped=true;
        {const auto mapped=TestSnapshot();vtableObject[60]=mapped.atonpTrackerBase+0x13CFD0;
         for(unsigned i=0;i<5;++i){pageObjects[i][0]=mapped.atonpTrackerBase+0x200000+i*0x100;PutRows(i,2);}}
        Require(Request(mcbridge::Command::BeginTrackerValidation,"TEST_HOST_NO_LIVE",response)==mcbridge::Status::Ok&&!g_guidedSession.progress.active&&getterCalls==0,"Current passive preflight accidentally called native getter");
        Require(Request(mcbridge::Command::BeginTrackerValidation,"TEST_HOST_NO_LIVE_MAPPED_TRIAL",response)==mcbridge::Status::Ok&&g_guidedSession.researchTrial&&getterCalls==0&&writes==0,"Mapped mock trial preflight failed");
        Require(Request(mcbridge::Command::ReadTrackerValidationStep,"0\t1",response)==mcbridge::Status::Ok&&getterCalls==1,"Mapped single-cell sample did not pass");
        Require(Request(mcbridge::Command::ReadTrackerValidationStep,"0\t2",response)==mcbridge::Status::Ok&&response.find("COLUMNS\t8")!=std::string::npos,"Mapped bounded columns mismatch");
        Require(Request(mcbridge::Command::ReadTrackerValidationStep,"0\t3",response)==mcbridge::Status::Ok&&response.find("ROW_COUNT_STATUS\tUNCONFIRMED_NONEMPTY_SLOTS")!=std::string::npos,"Mapped full scan mislabeled count");
        Require(response.find("POPULATED_SLOT_LAST\t1")!=std::string::npos,"Mapped last populated slot missing");
        auto calls=getterCalls;
        badProviderInstance=true;
        Require(Request(mcbridge::Command::ReadTrackerValidationStep,"1\t1",response)!=mcbridge::Status::Ok&&getterCalls==calls&&!g_guidedSession.progress.active,"Wrong provider instance was called");
        badProviderInstance=false;
        Require(Request(mcbridge::Command::BeginTrackerValidation,"TEST_HOST_NO_LIVE_MAPPED_TRIAL",response)==mcbridge::Status::Ok,"Mapped re-preflight failed");
        g_guidedSession.progress.phase={4,4,4,4};g_guidedSession.progress.rows={1,1,1,1};
        Require(Request(mcbridge::Command::CommitTrackerValidation,"SAVE_CONFIRMED_PROFILE",response)!=mcbridge::Status::Ok&&writes==0&&getterCalls==calls,"Research trial committed production profile");
        // Complete five-page mapped research, including Orders and repeat receipt.
        Reset();useMapped=true;
        {const auto mapped=TestSnapshot();vtableObject[60]=mapped.atonpTrackerBase+0x13CFD0;
         for(unsigned i=0;i<5;++i){pageObjects[i][0]=mapped.atonpTrackerBase+0x200000+i*0x100;PutRows(i,2);}}
        Require(Request(mcbridge::Command::BeginTrackerValidation,"TEST_HOST_NO_LIVE_MAPPED_TRIAL",response)==mcbridge::Status::Ok,"Five-page trial preflight failed");
        Require(Request(mcbridge::Command::ReadTrackerValidationStep,"ORDERS_FULL",response)!=mcbridge::Status::Ok&&getterCalls==0,"Orders full read without sample");
        ReadAndConfirmAll();
        Require(Request(mcbridge::Command::ReadTrackerValidationStep,"ORDERS_SAMPLE",response)==mcbridge::Status::Ok&&response.find("ORDERS_PHASE\t2")!=std::string::npos,"Orders sample failed");
        Require(Request(mcbridge::Command::ReadTrackerValidationStep,"ORDERS_FULL",response)==mcbridge::Status::Ok&&response.find("ORDERS_PHASE\t3")!=std::string::npos&&response.find("COMPLETE\t1")!=std::string::npos,"Orders full scan failed");
        Require(Request(mcbridge::Command::ReadTrackerValidationStep,"RECHECK_MAPPED_CANDIDATE",response)!=mcbridge::Status::Ok,"Unconfirmed Orders allowed repeat receipt");
        Require(Request(mcbridge::Command::ConfirmTrackerValidationPage,"4\t3\tALL_CELLS_COMPARED\tr0c1",response)!=mcbridge::Status::Ok,"Incorrect Orders count accepted");
        Require(Request(mcbridge::Command::ConfirmTrackerValidationPage,"4\t2\tALL_CELLS_COMPARED\tr0c1",response)==mcbridge::Status::Ok,"Orders confirmation failed");
        nowTick+=1001;
        Require(Request(mcbridge::Command::ReadTrackerValidationStep,"RECHECK_MAPPED_CANDIDATE",response)==mcbridge::Status::Ok&&response.find("CANDIDATE_REPEAT_STABLE")!=std::string::npos&&response.find("production_authorized=false")!=std::string::npos&&writes==0,"Stable candidate receipt missing or wrote profile");
        PutRows(4,3);
        Require(Request(mcbridge::Command::ReadTrackerValidationStep,"RECHECK_MAPPED_CANDIDATE",response)==mcbridge::Status::Ok&&response.find("CANDIDATE_CHANGED_OR_UNSTABLE")!=std::string::npos&&writes==0,"Changed Orders accepted as stable");
        Require(Request(mcbridge::Command::CommitTrackerValidation,"SAVE_CONFIRMED_PROFILE",response)!=mcbridge::Status::Ok&&writes==0,"Five-page candidate saved production profile");
        Reset();useMapped=true;
        {const auto mapped=TestSnapshot();vtableObject[60]=mapped.atonpTrackerBase+0x13CFD0;
         for(unsigned i=0;i<5;++i){pageObjects[i][0]=mapped.atonpTrackerBase+0x200000+i*0x100;PutRows(i,2);}}
        Require(Request(mcbridge::Command::BeginTrackerValidation,"TEST_HOST_NO_LIVE_MAPPED_TRIAL",response)==mcbridge::Status::Ok,"Sparse Orders preflight");
        for(unsigned step=1;step<=2;++step)Require(Request(mcbridge::Command::ReadTrackerValidationStep,"0\t"+std::to_string(step),response)==mcbridge::Status::Ok,"Sample setup fail");
        PutRows(4,25000);sparseRows=true;
        Require(Request(mcbridge::Command::ReadTrackerValidationStep,"ORDERS_SAMPLE",response)==mcbridge::Status::Ok&&response.find("SCANNED\t24")!=std::string::npos,"Sample exceeded bounds");
        Require(Request(mcbridge::Command::ReadTrackerValidationStep,"ORDERS_FULL",response)==mcbridge::Status::Ok&&response.find("SCANNED\t25000")!=std::string::npos&&response.find("POPULATED_SLOT_LAST\t9999")!=std::string::npos,"Sparse Orders scan skipped late record");
        // Same coordinate-vector dimensions but a changed identity must fail.
        Reset();useMapped=true;
        {const auto mapped=TestSnapshot();vtableObject[60]=mapped.atonpTrackerBase+0x13CFD0;
         for(unsigned i=0;i<5;++i){pageObjects[i][0]=mapped.atonpTrackerBase+0x200000+i*0x100;PutRows(i,2);}}
        Require(Request(mcbridge::Command::BeginTrackerValidation,"TEST_HOST_NO_LIVE_MAPPED_TRIAL",response)==mcbridge::Status::Ok,"Coordinate churn preflight failed");
        for(unsigned step=1;step<=2;++step)Require(Request(mcbridge::Command::ReadTrackerValidationStep,"0\t"+std::to_string(step),response)==mcbridge::Status::Ok,"Coordinate churn sample failed");
        PutRows(0,200);changingCoordinates=true;
        Require(Request(mcbridge::Command::ReadTrackerValidationStep,"0\t3",response)!=mcbridge::Status::Ok&&!g_guidedSession.progress.active&&writes==0,"Inter-chunk coordinate identity change accepted");
        // Normal exact mapped reader uses the real chunked validation code,
        // never the old 12-column getter or missing history-row shortcut.
        Reset();useMapped=normalMock=true;
        const auto mapped=TestSnapshot();vtableObject[60]=mapped.atonpTrackerBase+0x13CFD0;
        for(unsigned i=0;i<5;++i){pageObjects[i][0]=mapped.atonpTrackerBase+0x200000+i*0x100;PutRows(i,i==4?25000:2);}
        Require(Request(mcbridge::Command::BeginTrackerValidation,"TEST_HOST_NO_LIVE_MAPPED_TRIAL",response)==mcbridge::Status::Ok,"Mapped normal fixture preflight");
        auto verified=g_guidedSession.profile;verified.mode=L"mapped_verified_current";verified.isolatedTrial=false;
        for(unsigned i=0;i<5;++i)verified.mappedPageTypes[i]={pageObjects[i][0]};
        auto current=ReadMappedCurrentTrackerSectionOnUi(mapped,g_guidedSession.tabView,verified,"accounts",0x58,1,100);
        Require(current.ok&&current.rows.size()==2&&current.rows[0].size()==12&&current.rows[0][7].empty()&&current.callsSucceeded==14,"Mapped Accounts schema/padding failed");
        emptyPage=1;current=ReadMappedCurrentTrackerSectionOnUi(mapped,g_guidedSession.tabView,verified,"open_positions",0x68,1,1000);
        Require(current.ok&&current.rows.empty(),"Mapped genuinely empty positions failed");emptyPage=-1;
        PutRows(3,10000);sparseRows=true;
        current=ReadMappedCurrentTrackerSectionOnUi(mapped,g_guidedSession.tabView,verified,"position_history",0x78,1,5000);
        Require(current.ok&&current.rows.size()==2&&current.rows.back()[0]==L"r9999c1"&&current.callsSucceeded==80000,"Mapped full history lost late populated slot");
        PutRows(2,10000);sparseRows=false;
        current=ReadMappedCurrentTrackerSectionOnUi(mapped,g_guidedSession.tabView,verified,"recent_logs",0x80,1,200);
        Require(current.ok&&current.rows.size()==200&&current.callsSucceeded<60000,"Mapped bounded recent logs failed");
        sparseRows=true;std::string stops;
        Require(ReadMappedCurrentOrderStops(mapped,g_guidedSession.tabView,verified,stops)&&stops.find("ORDERS198 123 25000\n")==0&&stops.find("9999\t")!=std::string::npos&&stops.find("\n0\t")==std::string::npos,"Mapped full Orders stop serialization failed");
        mcst::PerformanceRows parsed;Require(mcst::ParseOrderStops(std::wstring(stops.begin(),stops.end()),123,parsed)&&parsed.size()==1&&parsed[0][7]==L"Stop"&&parsed[0][3]==L"r9999c3"&&parsed[0][19]==L"r9999c19","Mapped normal Orders wire incompatible with actual Watchdog parser");
        badSchema=true;current=ReadMappedCurrentTrackerSectionOnUi(mapped,g_guidedSession.tabView,verified,"accounts",0x58,1,100);
        Require(!current.ok&&current.rows.empty(),"Changed exact mapped schema accepted");badSchema=false;
        pageObjects[1][0]^=1;calls=getterCalls;
        current=ReadMappedCurrentTrackerSectionOnUi(mapped,g_guidedSession.tabView,verified,"accounts",0x58,1,100);
        Require(!current.ok&&getterCalls==calls,"Changed page identity invoked native getter");pageObjects[1][0]^=1;
        badProviderInstance=true;current=ReadMappedCurrentTrackerSectionOnUi(mapped,g_guidedSession.tabView,verified,"accounts",0x58,1,100);
        Require(!current.ok&&current.rows.empty(),"Invalid mapped provider accepted");
        Require(writes==0,"Mapped normal flow wrote a profile");
        std::cout<<"Mapped normal Accounts/Open Positions/Logs/History/Orders, missing schema and page identity: PASS\n";
        std::cout<<"Guided Tracker component tests passed (Win32/MC calls mocked).\n";
    } catch(const std::exception& error) {std::cerr<<error.what()<<'\n';return 1;}
}

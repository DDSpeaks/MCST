"""Actual targeted research scan, compiled with a bounded simulated process.
No Windows/native MC/live memory; no production authorization.
"""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).resolve().parents[1]
src=(root/'MCST.Watchdog/AutoTradingReader.cpp').read_text(encoding='utf-8-sig')
core=src[src.index('    struct StrategyObjectCount'):src.index('    std::mutex g_cacheMutex')]+src[src.index('    struct DynamicObjectSnapshot'):src.index('    bool SaveDynamicBaseline')]
prefix=r'''
#include "MCST.Shared/NativeLayoutDiscovery.h"
#include <cassert>
#include <chrono>
#include <array>
#include <cstring>
#include <iostream>
#include <set>
#include "MCST.Shared/LearningResourceBudget.h"
using ULONG_PTR=std::uintptr_t;using SIZE_T=std::size_t;using DWORD=std::uint32_t;
using LPCVOID=const void*;using HANDLE=void*;
constexpr SIZE_T kDynamicPrefixSize=0x300,kDynamicMaxObjectsPerVtable=512;
constexpr DWORD MEM_COMMIT=1,MEM_PRIVATE=2,MEM_MAPPED=3,ERROR_INVALID_PARAMETER=87;
struct ModuleRange{ULONG_PTR base=0x180000000;SIZE_T size=19120128;std::wstring name=L"charting.dll";};
struct SYSTEM_INFO{void* lpMinimumApplicationAddress=nullptr;void* lpMaximumApplicationAddress=nullptr;};
struct MEMORY_BASIC_INFORMATION{void* BaseAddress=nullptr;SIZE_T RegionSize=0;DWORD State=0,Protect=0,Type=0;};
std::array<unsigned char,0x4000> memory{},emptyMemory{};
std::set<DWORD> detected{10,20};
native_discovery::ChartLayout fixtureLayout;
bool failRead=false;
void GetSystemInfo(SYSTEM_INFO* o){o->lpMinimumApplicationAddress=reinterpret_cast<void*>(0x10000);o->lpMaximumApplicationAddress=reinterpret_cast<void*>(0x14000);}
SIZE_T VirtualQueryEx(HANDLE,LPCVOID addr,MEMORY_BASIC_INFORMATION* m,SIZE_T n){
 if(reinterpret_cast<ULONG_PTR>(addr)!=0x10000)return 0;
 m->BaseAddress=reinterpret_cast<void*>(0x10000);m->RegionSize=memory.size();m->State=MEM_COMMIT;m->Protect=4;m->Type=MEM_PRIVATE;return n;
}
DWORD GetLastError(){return ERROR_INVALID_PARAMETER;}
bool IsReadableProtection(DWORD){return true;}
bool ReadProcessMemory(HANDLE process,LPCVOID a,void* out,SIZE_T n,SIZE_T* got){
 *got=0;auto p=reinterpret_cast<ULONG_PTR>(a);if(failRead||p<0x10000||p-0x10000>memory.size()||n>memory.size()-(p-0x10000))return false;
 const auto& data=reinterpret_cast<ULONG_PTR>(process)==10?emptyMemory:memory;std::memcpy(out,data.data()+p-0x10000,n);*got=n;return true;
}

constexpr bool FALSE=false;
constexpr DWORD PROCESS_QUERY_INFORMATION=0x400,PROCESS_VM_READ=0x10;
std::set<DWORD> CollectMultiChartsProcessIds(){return detected;}
std::vector<ModuleRange> EnumerateModules(DWORD){return {ModuleRange{}};}
std::wstring LowerCopy(const std::wstring& s){return s;}
HANDLE OpenProcess(DWORD,bool,DWORD p){return reinterpret_cast<HANDLE>(static_cast<ULONG_PTR>(p));}
bool CloseHandle(HANDLE){return true;}
bool ReadRemotePeTimestamp(HANDLE,ULONG_PTR,DWORD& t){t=0x6B2D686D;return true;}
native_discovery::ChartLayout AutomaticChartLayout(const ModuleRange&,DWORD){return fixtureLayout;}
bool AutomaticChartLiveWitness(HANDLE,const ModuleRange&,const native_discovery::ChartLayout&){return true;}
struct CandidateVtable{SIZE_T totalHits=0;ULONG_PTR address=0;std::vector<ULONG_PTR> objects;};
std::vector<CandidateVtable> CollectChartingPointerCandidates(HANDLE,const ModuleRange&,int&,int&,SIZE_T){return {};}
'''
main=r'''
int main(){
 ModuleRange chart;
 native_discovery::ChartLayout l;l.found=true;l.primary=0xAC9020;l.basePrimary=0xC1D7E0;l.field=0x18a;l.setter.rva=0x6BE280;l.subobject=0x30;l.relativeField=0x15a;
 for(unsigned i=0;i<13;++i){l.aliases.push_back({l.primary+i*0x80u,i*8u});l.baseAliases.push_back({l.basePrimary+i*0x80u,i*8u});}
 auto install=[&](unsigned pos,unsigned char state,bool base=false){for(auto v:(base?l.baseAliases:l.aliases)){auto pointer=chart.base+v.rva;std::memcpy(memory.data()+pos+v.offset,&pointer,sizeof(pointer));}memory[pos+l.field]=state;};
 install(0x1000,1);install(0x2000,0,true);
 auto falsePointer=chart.base+l.primary;std::memcpy(memory.data()+0x500,&falsePointer,sizeof(falsePointer));
 DynamicCandidateSnapshot candidate;std::wstring reason;
 assert(CollectTargetedResearchCandidate(nullptr,chart,l,candidate,reason)&&candidate.objects.size()==2);
 assert(candidate.objects[0].address==0x11000&&candidate.objects[0].bytes[l.field]==1&&candidate.objects[0].exactKind==1);
 assert(candidate.objects[1].address==0x12000&&candidate.objects[1].bytes[l.field]==0&&candidate.objects[1].exactKind==2);
 for(const auto& object:candidate.objects)for(std::size_t i=0;i<object.bytes.size();++i)if(i!=l.field)assert(object.bytes[i]==0xff);
 // Invalid state rejects the candidate, not silently OFF.
 memory[0x2000+l.field]=2;assert(!CollectTargetedResearchCandidate(nullptr,chart,l,candidate,reason)&&candidate.objects.empty());memory[0x2000+l.field]=0;
 // A changed alias is not accepted as a matching complete object.
 memory[0x2000+8]=0;assert(CollectTargetedResearchCandidate(nullptr,chart,l,candidate,reason)&&candidate.objects.size()==1);
 fixtureLayout=l;install(0x2000,0,true);
 std::vector<DynamicProcessSnapshot> snapshots;
 assert(!CollectDynamicSnapshots(snapshots,reason)&&snapshots.empty()&&reason.find(L"PID 10:")!=std::wstring::npos&&reason.find(L"PID 20:")!=std::wstring::npos);
 assert(CollectDynamicSnapshots(snapshots,reason,20)&&snapshots.size()==1&&snapshots[0].processId==20&&snapshots[0].candidates[0].objects.size()==2);
 assert(!CollectDynamicSnapshots(snapshots,reason,99)&&snapshots.empty());
 // Normal scan must reject partially explained anchors, then accept exactly two complete objects and the empty PID.
 assert(!CountVerifiedMappedStrategies(reinterpret_cast<HANDLE>(20),chart,20,0x6B2D686D).scanComplete);
 std::memset(memory.data()+0x500,0,sizeof(falsePointer));
 auto good=CountVerifiedMappedStrategies(reinterpret_cast<HANDLE>(20),chart,20,0x6B2D686D);assert(good.scanComplete&&good.verifiedMappedPopulation&&good.objects==2&&good.active==1);
 auto empty=CountVerifiedMappedStrategies(reinterpret_cast<HANDLE>(10),chart,10,0x6B2D686D);assert(empty.scanComplete&&empty.verifiedMappedPopulation&&empty.objects==0&&empty.active==0);
 assert(!CountVerifiedMappedStrategies(reinterpret_cast<HANDLE>(20),chart,20,1).profileMatched);
 memory.fill(0);assert(!CollectTargetedResearchCandidate(nullptr,chart,l,candidate,reason)&&reason.find(L"wrapper primary hits=0")!=std::wstring::npos);
 failRead=true;assert(!CollectTargetedResearchCandidate(nullptr,chart,l,candidate,reason)&&candidate.objects.empty());
 std::cout<<"Actual targeted chart scanner with mocked process: exact wrapper/base, two-PID fail-closed, explicit scope, normal exact-image populated and proven empty, zero anchors, alias checks, one-byte retention, invalid state and incomplete scan: PASS\n";
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'targeted.cpp';p.write_text(prefix+core+main)
 exe=Path(d)/'targeted'
 subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-pedantic','-I',str(root),str(p),'-o',str(exe)],check=True)
 subprocess.run([str(exe)],check=True)

"""Actual targeted research scan, compiled with a bounded simulated process.
No Windows/native MC/live memory; no production authorization.
"""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).resolve().parents[1]
src=(root/'MCST.Watchdog/AutoTradingReader.cpp').read_text(encoding='utf-8-sig')
core=src[src.index('    struct DynamicObjectSnapshot'):src.index('    struct DynamicProcessSnapshot')]
prefix=r'''
#include "MCST.Shared/NativeLayoutDiscovery.h"
#include <cassert>
#include <chrono>
#include <array>
#include <cstring>
#include <iostream>
#include <set>
using ULONG_PTR=std::uintptr_t;using SIZE_T=std::size_t;using DWORD=std::uint32_t;
using LPCVOID=const void*;using HANDLE=void*;
constexpr SIZE_T kDynamicPrefixSize=0x300,kDynamicMaxObjectsPerVtable=512;
constexpr DWORD MEM_COMMIT=1,MEM_PRIVATE=2,MEM_MAPPED=3,ERROR_INVALID_PARAMETER=87;
struct ModuleRange{ULONG_PTR base=0x180000000;SIZE_T size=0x1000000;};
struct SYSTEM_INFO{void* lpMinimumApplicationAddress=nullptr;void* lpMaximumApplicationAddress=nullptr;};
struct MEMORY_BASIC_INFORMATION{void* BaseAddress=nullptr;SIZE_T RegionSize=0;DWORD State=0,Protect=0,Type=0;};
std::array<unsigned char,0x4000> memory{};
bool failRead=false;
void GetSystemInfo(SYSTEM_INFO* o){o->lpMinimumApplicationAddress=reinterpret_cast<void*>(0x10000);o->lpMaximumApplicationAddress=reinterpret_cast<void*>(0x14000);}
SIZE_T VirtualQueryEx(HANDLE,LPCVOID addr,MEMORY_BASIC_INFORMATION* m,SIZE_T n){
 if(reinterpret_cast<ULONG_PTR>(addr)!=0x10000)return 0;
 m->BaseAddress=reinterpret_cast<void*>(0x10000);m->RegionSize=memory.size();m->State=MEM_COMMIT;m->Protect=4;m->Type=MEM_PRIVATE;return n;
}
DWORD GetLastError(){return ERROR_INVALID_PARAMETER;}
bool IsReadableProtection(DWORD){return true;}
bool ReadProcessMemory(HANDLE,LPCVOID a,void* out,SIZE_T n,SIZE_T* got){
 *got=0;auto p=reinterpret_cast<ULONG_PTR>(a);if(failRead||p<0x10000||p-0x10000>memory.size()||n>memory.size()-(p-0x10000))return false;
 std::memcpy(out,memory.data()+p-0x10000,n);*got=n;return true;
}
'''
main=r'''
int main(){
 ModuleRange chart;
 native_discovery::ChartLayout l;l.found=true;l.primary=0x1200;l.field=0x18a;
 for(unsigned i=0;i<13;++i)l.aliases.push_back({0x1200u+i*0x80u,i*8u});
 auto install=[&](unsigned pos,unsigned char state){for(auto v:l.aliases){auto pointer=chart.base+v.rva;std::memcpy(memory.data()+pos+v.offset,&pointer,sizeof(pointer));}memory[pos+l.field]=state;};
 install(0x1000,1);install(0x2000,0);
 auto falsePointer=chart.base+l.primary;std::memcpy(memory.data()+0x500,&falsePointer,sizeof(falsePointer));
 DynamicCandidateSnapshot candidate;std::wstring reason;
 assert(CollectTargetedResearchCandidate(nullptr,chart,l,candidate,reason)&&candidate.objects.size()==2);
 assert(candidate.objects[0].address==0x11000&&candidate.objects[0].bytes[l.field]==1);
 assert(candidate.objects[1].address==0x12000&&candidate.objects[1].bytes[l.field]==0);
 for(const auto& object:candidate.objects)for(std::size_t i=0;i<object.bytes.size();++i)if(i!=l.field)assert(object.bytes[i]==0xff);
 // Invalid value is retained as unknown, not silently counted as OFF.
 memory[0x2000+l.field]=2;assert(CollectTargetedResearchCandidate(nullptr,chart,l,candidate,reason)&&candidate.objects[1].bytes[l.field]==2);
 // A changed alias is not accepted as a matching complete object.
 memory[0x2000+8]=0;assert(CollectTargetedResearchCandidate(nullptr,chart,l,candidate,reason)&&candidate.objects.size()==1);
 failRead=true;assert(!CollectTargetedResearchCandidate(nullptr,chart,l,candidate,reason)&&candidate.objects.empty());
 std::cout<<"Actual targeted chart scanner with mocked process: alias checks, one-byte retention, invalid state and incomplete scan: PASS\n";
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'targeted.cpp';p.write_text(prefix+core+main)
 exe=Path(d)/'targeted'
 subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-pedantic','-I',str(root),str(p),'-o',str(exe)],check=True)
 subprocess.run([str(exe)],check=True)

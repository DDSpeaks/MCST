"""Compile the actual passive report function with read-only mocks; no MC code is called."""
from pathlib import Path
import tempfile
import subprocess
import re
root=Path(__file__).resolve().parents[1]
src=(root/'MCST.TrackerBridgeHost/MCTrackerBridge.cpp').read_text(encoding='utf-8-sig')
core=src[src.index('    bool Research30625CountCode('):src.index('    // Embeds only the exact user-tested 30625 image')]+src[src.index('    // Passive inventory only.'):src.index('    void CacheDynamicTrackerProfile(')]
# The production matcher is compiled separately by RunMappedProfileHarness.py.
prefix=r'''
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>
#include "MCST.Shared/NativeLayoutDiscovery.h"
using DWORD=uint32_t;
struct Module {std::wstring name,path;DWORD size=0;uintptr_t base=0;};
struct Snapshot {uintptr_t atonpTrackerBase=0x100000;DWORD atonpTrackerPeTimestamp=0x6B2D7A2C,atonpTrackerSize=3371008;std::vector<Module> modules;bool trackerFound=true,trackerInSameProcess=true;};
struct RttiVtableRecord {uintptr_t completeObjectLocator=0,vtable=0;};
struct TrackerCompatibilityProfile {bool matched=false;DWORD atonpTrackerImageSize=0,atonpTrackerPeTimestamp=0;uintptr_t tabViewVtableRva=0;};
int scans=0;
bool ambiguous=false, linked=true;
std::wstring Lower(std::wstring v){return v;}
bool ReadPeTimestampFromFile(const std::wstring&,DWORD& t){t=0x6B2D686D;return true;}
std::vector<RttiVtableRecord> ResolveRttiVtables(const Snapshot&,const char* n,std::string& detail){
 detail="mock RTTI"; if(std::strstr(n,"TabView")) return ambiguous?std::vector<RttiVtableRecord>{{1,10},{2,20}}:std::vector<RttiVtableRecord>{{1,10}};return {};
}
bool ModuleContains(const Snapshot& s,uintptr_t address,size_t n){return address>=s.atonpTrackerBase && n<=s.atonpTrackerSize && address-s.atonpTrackerBase<=s.atonpTrackerSize-n;}
std::map<uintptr_t,uint64_t> memory;
uint64_t GetTickCount64(){return 0;}
template<class T>bool SafeReadValue(void* address,T& v){ auto i=memory.find(reinterpret_cast<uintptr_t>(address));v=i==memory.end()?T{}:static_cast<T>(i->second);return true;}
bool TrackerGetterCodeIdentity(const Snapshot&,uintptr_t,std::wstring&,DWORD&,std::wstring*){return false;}
bool MemoryRangeHasProtection(const void*,size_t,bool){return true;}
bool SafeReadBytes(const void* a,void* out,size_t n){auto p=reinterpret_cast<uintptr_t>(a);for(size_t i=0;i<n;++i){auto it=memory.find(p+i);static_cast<unsigned char*>(out)[i]=it==memory.end()?0:static_cast<unsigned char>(it->second);}return true;}
uintptr_t FindTabViewObject(const Snapshot&,std::string& why,const TrackerCompatibilityProfile*,bool,int,size_t,const char*,int,size_t){++scans;why="mock locator";return 123;}
bool DynamicTrackerWindowLinked(const Snapshot&,uintptr_t){return linked;}
'''
main=r'''
int main(){
 Snapshot s;s.modules.push_back({L"charting.dll",L"mock",19120128});
 auto report=DescribeUnknownTrackerBuild(s);
 assert(report.find(L"RESEARCH ONLY")!=std::wstring::npos);
 assert(report.find(L"3371008")!=std::wstring::npos);
 assert(report.find(L"30625.400")!=std::wstring::npos);
 assert(report.find(L"Charting.dll SizeOfImage=19120128")!=std::wstring::npos);
 assert(report.find(L"CPositionsHistoryPage")!=std::wstring::npos);
 assert(report.find(L"CStrategyOrdersPage")!=std::wstring::npos);
 assert(report.find(L"automatic Tracker layout discovery inconclusive")!=std::wstring::npos);
 assert(report.find(L"page_index=3 page_candidates=0")!=std::wstring::npos);
 assert(scans==1);
 ambiguous=true;report=DescribeUnknownTrackerBuild(s);
 assert(report.find(L"Multiple primary")!=std::wstring::npos&&scans==1);
 ambiguous=false;linked=false;report=DescribeUnknownTrackerBuild(s);
 assert(report.find(L"Exact Tracker window link not established")!=std::wstring::npos);
 s.atonpTrackerSize=0;report=DescribeUnknownTrackerBuild(s);
 assert(report.find(L"image missing")!=std::wstring::npos&&scans==2);
 Snapshot exact;
 memory.clear();
 memory[exact.atonpTrackerBase+0x2126C8+51*8]=exact.atonpTrackerBase+0x13CEC0;
 memory[exact.atonpTrackerBase+0x2126C8+58*8]=exact.atonpTrackerBase+0x13CFC0;
 CODE_FIXTURE
 assert(Research30625CountCode(exact));
 assert(Research30625CoordinateCode(exact));
 memory[exact.atonpTrackerBase+0x16CC90]^=1;assert(!Research30625CoordinateCode(exact));
 memory[exact.atonpTrackerBase+0x16CC90]^=1;
 memory[exact.atonpTrackerBase+0x13CEC0]^=1;assert(!Research30625CountCode(exact));
 memory[exact.atonpTrackerBase+0x13CEC0]^=1;exact.atonpTrackerPeTimestamp=0;assert(!Research30625CountCode(exact));
 constexpr uintptr_t grid=0x100000,head=0x200000,node=0x300000;
 memory={{grid+0x2B8,head},{grid+0x2C0,1},{grid+0x2D8,0x400000},{grid+0x2E0,0x400018},{grid+0x2E8,0x400020},
 {head+0x19,1},{head+8,node},{node,head},{node+8,head},{node+0x10,head},{node+0x48,45}};
 Research30625Counts a,b;
 assert(Research30625ReadCounts(grid,a)&&a.sum==45&&a.nodes==1&&a.slots==3);
 assert(Research30625ReadCounts(grid,b)&&a==b);
 memory[node+0x48]=46;Research30625Counts changed;assert(Research30625ReadCounts(grid,changed)&&!(changed==a));
 memory[node]=node;Research30625Counts cycle;assert(!Research30625ReadCounts(grid,cycle));
 memory[node]=head;memory[node+8]=0;Research30625Counts badParent;assert(!Research30625ReadCounts(grid,badParent));
 memory[node+8]=head;memory[grid+0x2E0]=0x500000;Research30625Counts badVector;assert(!Research30625ReadCounts(grid,badVector));
 memory={{grid+0x2B8,head},{head+0x19,1},{head+8,head}};Research30625Counts empty;assert(Research30625ReadCounts(grid,empty)&&empty.sum==0);
 Research30625Coordinates c,d;
 memory={{grid+0x2F0,0x400000},{grid+0x2F8,0x400014},{grid+0x300,0x400020},{grid+0x2C8,0x500000},{0x500000,0x600000},{0x600000,0x700000}};
 assert(Research30625ReadCoordinates(grid,c)&&c.columns==5&&c.method==0x700000);
 assert(Research30625ReadCoordinates(grid,d)&&c==d);
 memory[0x400000]=1;Research30625Coordinates reordered;assert(Research30625ReadCoordinates(grid,reordered)&&!(reordered==c));
 memory[0x400000]=0;
 memory[grid+0x2F8]=0x400021;assert(!Research30625ReadCoordinates(grid,d));
 s.atonpTrackerSize=3371008; Research30625Coordinates pc; pc.provider=0x500000;pc.method=s.atonpTrackerBase+0x165430;pc.vtable=s.atonpTrackerBase+0x1000;
 assert(Research30625ProviderInstance(s,pc));
 auto wrong=pc;wrong.method++;assert(!Research30625ProviderInstance(s,wrong));
 wrong=pc;wrong.vtable=0x900000;assert(!Research30625ProviderInstance(s,wrong));
 memory={{pc.provider+0x18,0x600000},{pc.provider+0x20,0x600008},{0x600000,0x700000},{0x700000,s.atonpTrackerBase+0x21DF68},{0x700008,7},{0x700018,2},{0x70001C,9}};
 Research30625Ranges ra,rb;assert(Research30625ReadRanges(s,pc,ra)&&ra.ranges.size()==1&&ra.ranges[0][3]==9);
 assert(Research30625ReadRanges(s,pc,rb)&&ra==rb);
 memory[0x70001C]=1;Research30625Ranges bad;assert(!Research30625ReadRanges(s,pc,bad));
 memory[0x70001C]=9;memory[0x700000]=0;assert(!Research30625ReadRanges(s,pc,bad));
 std::cout<<"Passive research report tests passed (mocked RTTI, locator and memory).\n";
}
'''
# Build a synthetic exact match, then corrupt it to exercise the runtime gate.
# Independent source-vs-DLL comparison is Tools/Verify-30625CountEvidence.py.
witnesses=re.findall(r'\{0x([0-9A-F]+), "([0-9A-F]+)"\}', core)
assert len(witnesses)==5
coordinate_witnesses=re.findall(r'\{0x([0-9A-F]+), "([0-9A-F]+)" \}', core)
assert len(coordinate_witnesses)==6
witnesses+=coordinate_witnesses
setup=[]
for address,code in witnesses:
 for j,b in enumerate(bytes.fromhex(code)):
  setup.append(f'memory[exact.atonpTrackerBase+0x{address}+{j}]={b};')
main=main.replace('CODE_FIXTURE','\n'.join(setup))
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'research.cpp';p.write_text(prefix+core+main)
 exe=Path(d)/'research'
 subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-pedantic','-I',str(root),str(p),'-o',str(exe)],check=True)
 subprocess.run([str(exe)],check=True)

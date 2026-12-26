"""Compile the actual passive report function with read-only mocks; no MC code is called."""
from pathlib import Path
import tempfile
import subprocess
root=Path(__file__).resolve().parents[1]
src=(root/'MCST.TrackerBridgeHost/MCTrackerBridge.cpp').read_text(encoding='utf-8-sig')
core=src[src.index('    std::wstring DescribeUnknownTrackerBuild('):src.index('    void CacheDynamicTrackerProfile(')]
prefix=r'''
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
using DWORD=uint32_t;
struct Module {std::wstring name,path;DWORD size=0;};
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
bool ModuleContains(const Snapshot&,uintptr_t,size_t){return false;}
template<class T>bool SafeReadValue(void*,T& v){v={};return true;}
bool TrackerGetterCodeIdentity(const Snapshot&,uintptr_t,std::wstring&,DWORD&,std::wstring*){return false;}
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
 assert(report.find(L"page_index=3 page_candidates=0")!=std::wstring::npos);
 assert(scans==1);
 ambiguous=true;report=DescribeUnknownTrackerBuild(s);
 assert(report.find(L"Multiple primary")!=std::wstring::npos&&scans==1);
 ambiguous=false;linked=false;report=DescribeUnknownTrackerBuild(s);
 assert(report.find(L"Exact Tracker window link not established")!=std::wstring::npos);
 s.atonpTrackerSize=0;report=DescribeUnknownTrackerBuild(s);
 assert(report.find(L"image missing")!=std::wstring::npos&&scans==2);
 std::cout<<"Passive research report tests passed (mocked RTTI, locator and memory).\n";
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'research.cpp';p.write_text(prefix+core+main)
 exe=Path(d)/'research'
 subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-pedantic',str(p),'-o',str(exe)],check=True)
 subprocess.run([str(exe)],check=True)

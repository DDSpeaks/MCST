"""Compile the actual status builder with mocked readers. Tests routing, not MC's ABI."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).resolve().parents[1]
src=(root/'MCST.TrackerBridgeHost/MCTrackerBridge.cpp').read_text(encoding='utf-8-sig')
core=src[src.index('    bool BuildV153StatusReportSnapshot('):src.index('    void AppendV179RecoveryMetadata(')]
prefix=r'''
#include "MCST.Shared/TrackerNativeAuthorizationPolicy.h"
#include "MCST.Shared/MCBridgeProtocol.h"
#include "MCST.Shared/NativeLayoutDiscovery.h"
#include <cassert>
#include <iostream>
#include <sstream>
#include <vector>
#include <string>
using ULONGLONG=std::uint64_t;
constexpr int kBridgeVersion=210;
struct Snapshot {unsigned processId=123,atonpTrackerPeTimestamp=0x6B2D7A2C;std::uint64_t atonpTrackerSize=3371008;std::uintptr_t atonpTrackerBase=1;bool trackerFound=true,trackerInSameProcess=true;int capturedUtc=0;};
struct TrackerCompatibilityProfile {bool matched=false,externalVerified=false;std::wstring mode,name,source,diagnostic;std::size_t accountsPageOffset=0x58,openPositionsPageOffset=0x68,logsPageOffset=0x80,positionHistoryPageOffset=0x78;};
struct V153GridSectionResult {std::string name;bool ok=false;std::size_t sehFailures=0;std::wstring diagnostic;std::vector<std::vector<std::wstring>> rows;};
struct V153GridReadLockGuard{~V153GridReadLockGuard(){}};
struct RttiVtableRecord {};
struct DynamicTracker{TrackerCompatibilityProfile candidate;int firstComplete=0;std::wstring failure;} g_dynamicTracker;
bool good=true;std::string failure;int mappedProfile=0,external=0,orders=0,nativeCalls=0,tabCalls=0;
TrackerCompatibilityProfile PrepareVerifiedMappedTrackerProfile(const Snapshot&){++mappedProfile;TrackerCompatibilityProfile p;if(good){p.matched=p.externalVerified=true;p.mode=L"mapped_verified_current";}return p;}
TrackerCompatibilityProfile ResolveExternalTrackerCompatibilityProfile(const Snapshot&){++external;return {};}
TrackerCompatibilityProfile EmbeddedLegacyTrackerCompatibilityProfile(const Snapshot&){return {};}
std::uintptr_t VerifiedTabViewVtableRva(unsigned,std::uint64_t){return 0;}
native_discovery::TrackerLayout AutomaticTrackerLayout(const Snapshot&){return {};}
bool AutomaticTrackerLiveWitness(const Snapshot&,const native_discovery::TrackerLayout&){return false;}
bool PrepareDynamicTrackerProfile(const Snapshot&,TrackerCompatibilityProfile&){return false;}
std::uintptr_t FindTabViewObject(const Snapshot&,std::string&,const TrackerCompatibilityProfile*,bool force,ULONGLONG,std::size_t,const char*,ULONGLONG,std::size_t){assert(force);++tabCalls;return 1;}
bool DiscoverDynamicTrackerPages(const Snapshot&,std::uintptr_t,TrackerCompatibilityProfile&){return false;}
std::vector<RttiVtableRecord> ResolveRttiVtables(const Snapshot&,const char*,std::string&){return {};}
bool BuildInstrumentResearch(const Snapshot&,const TrackerCompatibilityProfile&,std::uintptr_t,const std::vector<RttiVtableRecord>&,std::string&,bool){return false;}
bool ReadMappedCurrentOrderStops(const Snapshot&,std::uintptr_t tab,const TrackerCompatibilityProfile& p,std::string& payload){assert(tab&&p.matched);++orders;payload="ORDERS198 test";return true;}
V153GridSectionResult ReadV153GridSection(const Snapshot&,const std::vector<RttiVtableRecord>&,std::uintptr_t tab,const TrackerCompatibilityProfile& p,const char* name,std::size_t,unsigned,unsigned cols,unsigned,unsigned,unsigned){
 V153GridSectionResult result;result.name=name;if(!p.matched||!tab)return result;
 ++nativeCalls;assert(p.mode==L"mapped_verified_current");if(failure==name)return result;
 result.ok=true;result.rows.assign(result.name=="recent_logs"?200:2,std::vector<std::wstring>(cols,L"x"));return result;
}
void CacheDynamicTrackerProfile(const Snapshot&,const TrackerCompatibilityProfile&,bool){}
std::string V153EscapeField(const std::wstring& s){return std::string(s.begin(),s.end());}
std::string V153EscapeFieldUtf8(const std::string& s){return s;}
std::string V153UtcText(int){return "2026-12-27";}
void AppendV153Section(std::ostringstream& out,const V153GridSectionResult& r,unsigned c){
 for(const auto& row:r.rows)assert(row.size()==c);
 out<<"SECTION\t"<<r.name<<"\t"<<(r.ok?"OK":"FAIL")<<"\t"<<c<<"\t"<<r.rows.size()<<"\n";
}
'''
main=r'''
int main(){
 Snapshot s;std::string payload;bool tab=false,matched=false;std::size_t pages=0,seh=0;
 assert(BuildV153StatusReportSnapshot(s,payload,false,tab,matched,pages,seh)&&tab&&matched&&pages==3&&nativeCalls==4&&mappedProfile==1&&external==0);
 assert(payload.find("SECTION\taccounts\tOK\t12\t2")!=std::string::npos);
 assert(payload.find("SECTION\trecent_logs\tOK\t6\t10")!=std::string::npos);
 assert(payload.find("SECTION\tmonitoring_logs\tOK\t6\t200")!=std::string::npos);
 nativeCalls=0;failure="accounts";
 assert(!BuildV153StatusReportSnapshot(s,payload,false,tab,matched,pages,seh)&&nativeCalls==1&&pages==0);
 nativeCalls=0;failure="position_history";
 assert(BuildV153StatusReportSnapshot(s,payload,false,tab,matched,pages,seh)&&nativeCalls==3&&pages==2);
 failure.clear();nativeCalls=0;
 assert(BuildV153StatusReportSnapshot(s,payload,false,tab,matched,pages,seh,100,8*1024*1024,"test",3000,512ull*1024*1024,nullptr,true,true)&&orders==1&&nativeCalls==0);
 s.atonpTrackerPeTimestamp++;nativeCalls=0;
 assert(!BuildV153StatusReportSnapshot(s,payload,false,tab,matched,pages,seh)&&!matched&&nativeCalls==0&&external==1);
 std::cout<<"Actual normal Tracker dispatch: exact profile, 4 status sections, 10/200 logs, Orders command, stop on failed mapped section and unknown image: PASS\n";
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'route.cpp';p.write_text(prefix+core+main)
 exe=Path(d)/'route'
 subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-pedantic','-I',str(root),str(p),'-o',str(exe)],check=True)
 subprocess.run([str(exe)],check=True)

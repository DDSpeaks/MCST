"""Compile/exercise actual new host logic and snapshot parser with Win32 substitutes.
Does not validate Windows ABI or MultiCharts/PowerLanguage runtime support.
"""
from pathlib import Path
import subprocess, tempfile
r=Path(__file__).resolve().parents[1]
host=(r/'MCST.TrackerBridgeHost/MCTrackerBridge.cpp').read_text(encoding='utf-8-sig')
core=host[host.index('    struct AutomaticRate'):host.index('    #include "GuidedTrackerValidation.inl"')]
exports=host[host.index('int __stdcall MCBridge_PublishInstrument'):]
prefix=r'''
#include "MCST.Shared/AutomaticBridgePolicy.h"
#include <algorithm>
#include <cassert>
#include <iomanip>
#include <iostream>
#include <locale>
#include <mutex>
#include <sstream>
#include <vector>
#define __stdcall
using ULONGLONG=std::uint64_t;
std::uint64_t mockTick=1000;
ULONGLONG GetTickCount64(){return mockTick;}
constexpr int CP_ACP=0, MC_BRIDGE_ERROR=-1, MC_BRIDGE_OK=1;
int MultiByteToWideChar(int,int,const char* text,int length,wchar_t* out,int){
    if(out) for(int i=0;i<length;++i)out[i]=static_cast<unsigned char>(text[i]);
    return length;
}
std::string V153EscapeField(const std::wstring& text){
    std::string out; for(auto c:text){if(c==L'\t')out+="\\t";else if(c==L'\n')out+="\\n";else out+=static_cast<char>(c);}return out;
}
'''
main=r'''
int main(){
 assert(!QueueAutomaticRate(0,2));assert(!QueueAutomaticRate(1,1));
 assert(QueueAutomaticRate(1,2));assert(QueueAutomaticRate(1,2));
 assert(automaticRates.size()==1);
 int id=static_cast<int>(MCBridge_CurrencyRequest(0));assert(id>0);
 assert(MCBridge_CurrencyRequest(1)==1 && MCBridge_CurrencyRequest(2)==2);
 assert(MCBridge_CompleteCurrencyRequest(id+1,45000,.9)==-1);
 assert(MCBridge_CompleteCurrencyRequest(id,45000,-1)==-1);
 assert(MCBridge_CompleteCurrencyRequest(id,45000,.9)==1);
 assert(MCBridge_CurrencyRequest(0)==0);
 assert(MCBridge_CompleteCurrencyRequest(id,45000,.9)==-1);
 assert(MCBridge_PublishInstrument("ABC","NASDAQ",2,"USD",1)==1);
 assert(MCBridge_PublishInstrument("CONFLICT","NASDAQ",2,"USD",1)==1);
 assert(MCBridge_PublishInstrument("CONFLICT","NASDAQ",2,"USD",50)==-1);
 assert(MCBridge_PublishInstrument("CONFLICT","NASDAQ",2,"USD",1)==-1);
 assert(MCBridge_PublishInstrument("BAD","NASDAQ",2,"USD",0)==-1);
 std::string payload="HEADER\nEND\n";AppendAutomaticData(payload);
 assert(payload.find("AUTO_TERM\tABC\tNASDAQ\t2\tUSD\t1\t0\n")!=std::string::npos);
 assert(payload.find("AUTO_TERM\tCONFLICT")==std::string::npos);
 assert(payload.find("AUTO_FX\tUSD\tEUR")!=std::string::npos);
 mockTick+=60001;assert(QueueAutomaticRate(1,2));
 auto next=static_cast<int>(MCBridge_CurrencyRequest(0));assert(next!=id);
 assert(MCBridge_CompleteCurrencyRequest(id,45000,.9)==-1);
 mockTick+=30001;assert(MCBridge_CurrencyRequest(0)==0);
 assert(MCBridge_CompleteCurrencyRequest(next,45000,.9)==-1);
 mockTick+=120001;payload="HEADER\nEND\n";AppendAutomaticData(payload);
 assert(payload.find("AUTO_")==std::string::npos);
 
 double serial=0;assert(FxDay("1899-12-30",serial)==false);
 assert(FxDay("1900-01-01",serial)&&serial==2);
 assert(!QueueAutomaticRate(1,2,"2026-02-30"));
 assert(QueueAutomaticRate(1,2,"2026-12-22"));
 assert(QueueAutomaticRate(2,1,"2026-12-22"));
 auto h1=MCBridge_ClaimCurrencyRequest(),h2=MCBridge_ClaimCurrencyRequest();
 assert(h1>0&&h2>0&&h1!=h2);
 assert(MCBridge_GetCurrencyField(h1,1)==1&&MCBridge_GetCurrencyField(h2,1)==2);
 const auto date1=MCBridge_GetCurrencyField(h1,3);
 assert(date1>46000&&MCBridge_CompleteCurrencyRequest(h1,date1+1,.92)==-1);
 assert(MCBridge_CompleteCurrencyRequest(h1,date1,.92)==1);
 assert(MCBridge_FailCurrencyRequest(h2)==1);
 payload="HEADER\nEND\n";AppendAutomaticData(payload);assert(payload.find("AUTO_HFX\tUSD\tEUR\t")!=std::string::npos);
 hostRequestedInterval=60;assert(MCBridge_GetRefreshInterval()==60);
 assert(MCBridge_AckRefreshInterval(5)==-1);assert(MCBridge_AckRefreshInterval(60)==1);
 assert(MCBridge_BeginHostCycle()==1);assert(MCBridge_BeginHostCycle()==0);
 mockTick+=59000;assert(MCBridge_BeginHostCycle()==0);mockTick+=1000;assert(MCBridge_BeginHostCycle()==1);
 std::cout<<"Actual host queue/cache exports passed: deduplication, IDs, retries, expiry and metadata validation (Win32 substituted).\n";
}
'''
reader=(r/'MCST.TrackerBridge/TrackerBridgeReader.cpp').read_text(encoding='utf-8-sig')
parser=reader[reader.index('namespace\n{'):reader.index('\nbool ReadTrackerStatusSnapshot(')]
parser_prefix='''#include "MCST.TrackerBridge/TrackerBridgeReader.h"
#include <windows.h>
#include <sstream>
#include <locale>
#include <cmath>
#include <cassert>
#include <iostream>
'''
parser_main=r'''
int main(){
 TrackerStatusSnapshot snapshot;std::wstring diagnostic;
 std::string raw="MC_TRACKER_STATUS_V1\nMETA\tbridge_version\t196\nMETA\tprotocol_version\t2\nMETA\tprocess_id\t1\n";
 raw+="AUTO_TERM\tABC\tNASDAQ\t2\tUSD\t1\t50\n";
 raw+="AUTO_TERM\tOLD\tNASDAQ\t2\tUSD\t1\t120001\n";
 raw+="AUTO_TERM\tBAD\tNASDAQ\t2\tUSD\tnan\t0\n";
 raw+="AUTO_FX\tUSD\tEUR\t0.9\t45000\t50\n";
 raw+="AUTO_FX\tUSD\tEUR\t0.9x\t45000\t0\n";
 raw+="SECTION\taccounts\tOK\t12\t0\t0\t0\t0\t0\tok\nSECTION\topen_positions\tOK\t8\t0\t0\t0\t0\t0\tok\nSECTION\trecent_logs\tOK\t6\t0\t0\t0\t0\t0\tok\nEND\n";
 const bool ok=ParsePayload(raw,snapshot,diagnostic);
 if(!ok){std::wcerr<<diagnostic<<L"\n";return 1;}
 assert(snapshot.automaticInstruments.size()==1 && snapshot.automaticInstruments[0].receivedTick==50);
 assert(snapshot.automaticRates.size()==1 && snapshot.automaticRates[0].receivedTick==50);
 std::cout<<"Actual snapshot parser passed: optional metadata/rates, invalid values and sender age preserved (Win32 substituted).\n";
}
'''
with tempfile.TemporaryDirectory() as directory:
 for name,source in [('host',prefix+core+exports+main),('parser',parser_prefix+parser+parser_main)]:
  path=Path(directory)/f'{name}.cpp';path.write_text(source)
  exe=Path(directory)/name
  subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-pedantic','-I',str(r),'-I',str(r/'MCST.Tests/Win32ValidationMocks'),str(path),'-o',str(exe)],check=True)
  subprocess.run([str(exe)],check=True)

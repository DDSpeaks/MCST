#include "../MCST.Shared/OpenPositionContinuity.h"
#include <iostream>
#include <stdexcept>
int main(){
 const auto check=[](bool ok,const char* why){if(!ok)throw std::runtime_error(why);};
 mcst::OpenPositionContinuity state;
 const mcst::PerformanceRows account={{L"Broker",L"T1",L"USD 1000",L"USD 1000"}};
 const std::vector<std::wstring> a={L"Broker",L"T1",L"A",L"Long",L"10",L"4.037",L"USD -3.26",L"now"};
 auto b=a;b[2]=L"B";
 const auto observe=[&](mcst::PerformanceRows rows,bool ok,unsigned long process,std::wstring source,std::uint64_t tick){state.Observe(rows,ok,account,true,process,source,L"2026-12-23 18:00",tick);};
 observe({a,b},true,10,L"1",1000);check(state.Ready(L"Broker",L"T1")&&state.positions.size()==2,"Valid read not accepted");
 observe({},false,10,L"2",2000);check(!state.Ready(L"Broker",L"T1")&&state.positions.size()==2,"Failure erased positions");
 observe({a,b},true,10,L"3",3000);check(state.Ready(L"Broker",L"T1"),"Recovery did not clear staleness");
 observe({b},true,10,L"4",4000);check(!state.Ready(L"Broker",L"T1")&&state.positions.size()==2,"Partial drop erased a position");
 observe({b},true,10,L"4",6000);check(state.positions.size()==2,"Repeated source stamp confirmed deletion");
 observe({b},true,10,L"5",6500);check(state.Ready(L"Broker",L"T1")&&state.positions.size()==1,"Second independent partial drop not accepted");
 observe({},true,10,L"6",7000);observe({},false,10,L"7",8000);observe({},true,10,L"8",9000);
 check(state.positions.size()==1&&!state.Ready(L"Broker",L"T1"),"Failure did not break consecutive confirmation");
 observe({},true,10,L"9",10000);check(state.positions.empty()&&state.Ready(L"Broker",L"T1"),"Confirmed closure not accepted");
 observe({a},true,10,L"10",11000);observe({},true,11,L"11",12000);observe({},true,11,L"12",13000);
 check(state.positions.size()==1&&!state.Ready(L"Broker",L"T1"),"Other process removed cached position");
 state.Observe({},true,{{L"Broker",L"T2"}},true,10,L"13",L"now",14000);
 state.Observe({},true,{{L"Broker",L"T2"}},true,10,L"14",L"now",15000);
 check(state.positions.size()==1&&!state.Ready(L"Broker",L"T1"),"Other account removed cached position");
 observe({a},true,10,L"15",16000);observe({a,a},true,10,L"16",17000);
 check(!state.accepted&&state.positions.size()==1,"Duplicate identity overwrote cache");
 auto bad=a;bad[4]=L"?";observe({bad},true,10,L"17",18000);check(!state.accepted,"Malformed quantity treated as closure");
 auto partial=a;partial[4]=L"5";observe({partial},true,10,L"18",19000);
 check(state.Ready(L"Broker",L"T1")&&state.positions.begin()->second.row[4]==L"5","Partial quantity change was delayed");
 auto shortRow=a;shortRow[3]=L"Short";observe({shortRow},true,10,L"19",20000);
 check(state.positions.size()==2&&!state.Ready(L"Broker",L"T1"),"Side change lost old-state confirmation");
 observe({shortRow},true,10,L"20",21000);check(state.positions.size()==1&&state.Ready(L"Broker",L"T1"),"Side transition did not settle");
 state={};observe({},true,10,L"21",22000);check(!state.Ready(L"Broker",L"T1"),"Startup empty read became a confirmed zero");
 observe({},true,10,L"22",22500);check(!state.Ready(L"Broker",L"T1"),"Two immediate reads confirmed closure");
 observe({},true,10,L"23",23000);check(state.Ready(L"Broker",L"T1"),"Verified startup empty not accepted");
 std::cout<<"Position continuity: failed/empty/partial reads, independent confirmations, duplicates, malformed rows, account/process isolation, quantity/side changes and startup empty passed.\n";
}

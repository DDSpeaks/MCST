#include "../MCST.Shared/BridgeStopSample.h"
#include <cassert>
#include <iostream>
using namespace mcst;
int main(){
 std::string raw((std::istreambuf_iterator<char>(std::cin)),{});
 if(raw.substr(0,3)=="\xef\xbb\xbf")raw.erase(0,3);
 std::wstring text(raw.begin(),raw.end());
 auto rows=ParseStopSample(text,10984);
 assert(rows.size()==24 && ParseStopSample(text,1).empty() && ParseStopSample(text.substr(0,2000),10984).empty());
 auto check=[&](const PerformanceRows& sample,int i=2){
    PositionPerformance p;
    p.key={rows[i][17],rows[i][18],rows[i][3]}; p.direction=1;p.quantity=i==0?203:14;
    ShowStopSample(p,sample);assert(!p.stopKnown);return p.stopPriceText;
 };
 assert(check(rows,0)==L"2,69" && check(rows,1)==L"26,88" && check(rows)==L"35,67");
 for(auto state:{L"Saved",L"Rejected",L"Cancelled",L"Filled",L"Expired"}) {
    auto x=rows;x[2][12]=state;assert(check(x).empty());
 }
 for(int j:{3,8,11,13,17,18,19}){auto x=rows;x[2][j]=L"";assert(check(x).empty());}
 auto x=rows;x.push_back(rows[2]);assert(check(x)==L"35,67");
 x.back()[19]=L"other";assert(check(x).empty());
 x.back()=rows[2];x.back()[12]=L"Cancelled";assert(check(x).empty());
 std::wostringstream wire;
 wire<<L"ORDERS198 10984 25000\n";
 for(int i=0;i<24;i++)if(rows[i][7]==L"Stop"){
    wire<<24976+i;
    for(int col:{2,3,8,9,10,11,12,13,17,18,19,20})wire<<L'\t'<<rows[i][col];
    wire<<L'\n';
 }
 PerformanceRows parsed;
 assert(!ParseOrderStops(wire.str(),10984,parsed));
 wire<<L"END\n";
 assert(ParseOrderStops(wire.str(),10984,parsed));
 OpenPerformanceData v;v.series={rows[0][17],rows[0][18],L"USD"};v.stop.missing=3;
 InstrumentTermsMap terms;
 for(int i=0;i<3;i++){
    auto p=ReadPositionPerformance({rows[i][17],rows[i][18],rows[i][3],L"Long",rows[i][9],
        i==0?L"2,244":i==1?L"32,880":L"32,470",L"1.00 USD",L""});
    if(i!=0)terms[p.key]=InstrumentTerms(L"USD",1);
    ShowStopSample(p,parsed);v.positions.push_back(p);
 }
 EstimateBridgeStops(v,terms);
 assert(v.positions[0].stop==9054 && v.positions[1].stop==-8400 && v.positions[2].stop==4480);
 assert(v.stop.Complete() && v.stop.cents==5134);
 std::cout<<"Bridge replay passed\n";
}

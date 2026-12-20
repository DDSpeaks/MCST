#include "../MCST.Shared/OpenPerformancePolicy.h"
#include "../MCST.Shared/MonthlyChartPolicy.h"
#include <cassert>
#include <iostream>
using namespace mcst;
int main(){
    PerformanceRows rows;
    auto add=[&](std::wstring day,std::wstring pl){
        rows.push_back({L"P",L"A",L"2026-12-"+day,L"",L"X",L"Flat",L"0",L"0",pl});
    };
#ifdef LOCAL_REPLAY
#include LOCAL_REPLAY
#else
    add(L"18",L"EUR -253,05");add(L"20",L" 0,00");add(L"20",L"0.00");
#endif
    const PerformanceSeries s{L"P",L"A",L"USD"};
    const std::wstring from=L"2026-12-01",to=L"2026-12-20";
    auto m=RealizedGroups(rows,s,from,to);
    assert(m.size()==1 && m.at(L"EUR").Complete() && m.at(L"EUR").cents==-25305);
    auto d=RealizedGroups(rows,s,to,to,L"EUR");
    assert(d.at(L"EUR").Complete() && d.at(L"EUR").cents==0);
    PerformanceAmount open;open.Add(18299);
    auto mixed=CombineGroups(m,open,L"USD");
    assert(mixed.size()==2 && mixed.at(L"USD").cents==18299 && mixed.at(L"EUR").cents==-25305);
    assert(CombineGroups(m,open,L"EUR").at(L"EUR").cents==-7006);
    auto chart=BuildMonthlyChart(rows,from,to,L"A",L"P");
    auto bucket=MonthlyChartBuckets(chart,{L"P",L"A",L"EUR"}).at(0);
    assert(!bucket.Partial() && bucket.cents==-25305);
    assert(RealizedGroups({},s,to,to).empty() && CombineGroups({},open,L"USD").empty());
    add(L"20",L"3,00");add(L"20",L"");
    assert(RealizedGroups(rows,s,from,to).at(L"EUR").missing==2);
    std::cout<<"History currency tests passed. Input rows: "<<rows.size()-2<<"\n";
}

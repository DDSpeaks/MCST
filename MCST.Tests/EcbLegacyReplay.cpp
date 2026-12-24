// Feed read-only DB extracts on stdin, print aggregate totals only.
#define main OldHarness
#include "TradingPerformanceHarness.cpp"
#undef main
#include <codecvt>
int main(){
    std::wstring_convert<std::codecvt_utf8<wchar_t>> cv;
    SaveReportingCurrency(L"USD");EnsureReportingSettings();historicalFxLoaded=true;
    mockLocalTime.wYear=2026;mockLocalTime.wMonth=12;mockLocalTime.wDay=23;mockLocalTime.wHour=23;
    mcst::PerformanceRows rows;std::int64_t open=0;
    for(std::string line;std::getline(std::cin,line);){
        std::vector<std::wstring> cells;std::stringstream in(line);
        for(std::string cell;std::getline(in,cell,'\t');)cells.push_back(cv.from_bytes(cell));
        if(cells.empty())continue;
        if(cells[0]==L"R"&&cells.size()==5){
            double rate=0;const auto text=cv.to_bytes(cells[4]);
            if(!mcst::FxParseRate(text,rate))return 2;
            reportingRates[{cells[1],cells[2],cells[3]}]={rate,0};
            ecbRates[cells[3]]=1.9; // Deliberately conflicting fixture: Legacy must win.
        }else if(cells[0]==L"H"&&cells.size()==10){cells.erase(cells.begin());rows.push_back(cells);}
        else if(cells[0]==L"O"&&cells.size()==3){std::wstring unit;std::int64_t cents=0;
            if(!mcst::ParseReportedMoney(cells[2]+L" "+cells[1],unit,cents)||unit!=L"USD")return 3;
            open+=cents;
        }else return 4;
    }
    if(rows.empty())return 7;
    const auto original=rows;NormalizeHistoryMoney(rows);
    const auto summary=mcst::RealizedGroups(rows,{rows.front()[0],rows.front()[1],L"USD"},L"2026-12-01",L"2026-12-23");
    if(summary.size()!=1||!summary.at(L"USD").Complete())return 5;
    const auto realized=summary.at(L"USD").cents;
    std::cout<<"Legacy replay cents: realized "<<realized<<", open "<<open<<", combined "<<realized+open<<"\n";
    return realized==-35933&&open==-4490&&realized+open==-40423&&original.size()==rows.size()?0:6;
}

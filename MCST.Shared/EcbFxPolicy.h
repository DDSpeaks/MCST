#pragma once
#include "ReportingCurrencyPolicy.h"
#include "OpenPerformancePolicy.h"
#include <map>
#include <sstream>
#include <locale>
#include <vector>
#include <cctype>
#include <set>
namespace mcst {
using EcbRates = std::map<std::wstring,double>; // USD per EUR, one observation per publication day.
inline bool FxDate(const std::wstring& day, std::int64_t& minute) {
    return day.size()==10 && PerformanceMinute(day+L" 00:00",minute);
}
inline bool FxValid(double rate) { return std::isfinite(rate)&&rate>0&&rate<1e9; }
inline bool FxParseRate(const std::string& value,double& result) {
    std::istringstream input(value);input.imbue(std::locale::classic());
    input>>std::noskipws>>result;
    return input&&input.peek()==std::char_traits<char>::eof()&&FxValid(result);
}
// Strict parser for the ECB's small, fixed XML format. No entity expansion,
// external resources or partial acceptance; reject malformed/duplicate days.
inline bool ParseEcbXml(const std::string& xml,EcbRates& output) {
    EcbRates rates;std::vector<std::string> stack;std::wstring day;
    std::set<std::wstring> seen;bool envelope=false,usd=false,outerCube=false;
    std::size_t p=0;
    if(xml.compare(0,3,"\xef\xbb\xbf")==0)p=3;
    auto ws=[&](){while(p<xml.size()&&std::isspace(static_cast<unsigned char>(xml[p])))++p;};
    auto name=[&](){const auto start=p;while(p<xml.size()&&(std::isalnum(static_cast<unsigned char>(xml[p]))||xml[p]==':'||xml[p]=='_'||xml[p]=='-'||xml[p]=='.'))++p;return xml.substr(start,p-start);};
    while(p<xml.size()){
        if(xml[p]!='<'){
            const auto start=p;while(p<xml.size()&&xml[p]!='<')++p;
            if(stack.empty()||stack.back()=="Cube")for(auto i=start;i<p;++i)if(!std::isspace(static_cast<unsigned char>(xml[i])))return false;
            continue;
        }
        if(xml.compare(p,5,"<?xml")==0&&!envelope&&stack.empty()){
            auto end=xml.find("?>",p+5);if(end==std::string::npos)return false;p=end+2;continue;
        }
        ++p;bool closing=p<xml.size()&&xml[p]=='/';if(closing)++p;
        if(p>=xml.size())return false;
        auto tag=name();if(tag.empty())return false;ws();
        if(closing){
            if(p>=xml.size()||xml[p++]!='>'||stack.empty()||stack.back()!=tag)return false;
            if(tag=="Cube"&&stack.size()==3){if(!usd)return false;day.clear();}
            stack.pop_back();continue;
        }
        std::map<std::string,std::string> attrs;
        while(p<xml.size()&&xml[p]!='>'&&xml[p]!='/'){
            auto key=name();ws();if(key.empty()||p>=xml.size()||xml[p++]!='=')return false;
            ws();if(p>=xml.size()||(xml[p]!='\''&&xml[p]!='"'))return false;
            const auto quote=xml[p++];auto end=xml.find(quote,p);if(end==std::string::npos)return false;
            const auto value=xml.substr(p,end-p);if(value.find_first_of("<>&")!=std::string::npos||!attrs.emplace(key,value).second)return false;
            p=end+1;ws();
        }
        bool self=p<xml.size()&&xml[p]=='/';if(self)++p;
        if(p>=xml.size()||xml[p++]!='>')return false;
        if(stack.empty()){
            if(envelope||tag!="gesmes:Envelope"||self||attrs["xmlns"]!="http://www.ecb.int/vocabulary/2002-08-01/eurofxref")return false;
            envelope=true;
        }else if(tag=="Cube"&&stack.size()==1){
            if(outerCube||self||!attrs.empty())return false;
            outerCube=true;
        }else if(tag=="Cube"&&stack.size()==2&&stack.back()=="Cube"){
            if(self||attrs.size()!=1||!attrs.count("time"))return false;
            const auto& d=attrs.at("time");day=std::wstring(d.begin(),d.end());std::int64_t minute=0;
            if(!FxDate(day,minute)||day<L"1999-01-04"||!seen.insert(day).second)return false;
            usd=false;
        }else if(tag=="Cube"&&stack.size()==3&&stack.back()=="Cube"){
            if(!self||day.empty()||attrs.size()!=2||!attrs.count("currency")||!attrs.count("rate"))return false;
            const auto& currency=attrs.at("currency");double value=0;
            if(currency.size()!=3||!FxParseRate(attrs.at("rate"),value))return false;
            if(currency=="USD"){if(usd)return false;usd=true;rates.emplace(day,value);}
        }else if(!((stack.size()==1&&(tag=="gesmes:subject"||tag=="gesmes:Sender"))||
            (stack.size()==2&&stack.back()=="gesmes:Sender"&&tag=="gesmes:name")))return false;
        if(!self)stack.push_back(tag);
    }
    if(!stack.empty()||!envelope||!outerCube||rates.empty()||rates.size()!=seen.size())return false;
    output=std::move(rates);return true;
}
inline std::wstring FxPreviousDay(const std::wstring& day) {
    std::int64_t minute=0;if(!FxDate(day,minute))return {};
    int y=std::stoi(day.substr(0,4)),m=std::stoi(day.substr(5,2)),d=std::stoi(day.substr(8,2));
    if(--d==0){if(--m==0){m=12;--y;}const int days[]={31,28,31,30,31,30,31,31,30,31,30,31};
        d=days[m-1]+(m==2&&y%4==0&&(y%100!=0||y%400==0)?1:0);}
    const auto two=[](int n){return (n<10?L"0":L"")+std::to_wstring(n);};
    return std::to_wstring(y)+L"-"+two(m)+L"-"+two(d);
}
inline bool EcbPublicationDay(const std::wstring& day) {
    std::int64_t minute=0,anchor=0;if(!FxDate(day,minute)||!FxDate(L"2000-01-03",anchor))return false;
    auto weekday=((minute-anchor)/1440%7+7)%7;if(weekday>=5)return false;
    const auto md=day.substr(5);if(md==L"01-01"||md==L"05-01"||md==L"12-25"||md==L"12-26")return false;
    const int y=std::stoi(day.substr(0,4)),a=y%19,b=y/100,c=y%100,d=b/4,e=b%4,f=(b+8)/25,g=(b-f+1)/3,h=(19*a+b-d-g+15)%30,i=c/4,k=c%4,l=(32+2*e+2*i-h-k)%7,m=(a+11*h+22*l)/451;
    const int em=(h+l-7*m+114)/31,ed=(h+l-7*m+114)%31+1;
    const auto easter=std::to_wstring(y)+L"-0"+std::to_wstring(em)+L"-"+(ed<10?L"0":L"")+std::to_wstring(ed);
    std::int64_t easterMinute=0;FxDate(easter,easterMinute);
    return minute!=easterMinute-2*1440&&minute!=easterMinute+1440;
}
inline std::wstring EcbExpectedDay(std::wstring day,bool afterPublication) {
    if(!afterPublication)day=FxPreviousDay(day);
    for(int i=0;i<10&&!day.empty()&&!EcbPublicationDay(day);++i)day=FxPreviousDay(day);
    return day;
}
struct EcbQuote {double rate=0;std::wstring reference;bool stale=false;};
inline EcbQuote EcbLookup(const EcbRates& rates,const std::wstring& source,const std::wstring& target,
                         const std::wstring& requested,const std::wstring& today,bool afterPublication) {
    if(source==target||!ReportingCurrencySupported(source)||!ReportingCurrencySupported(target)||rates.empty())return {};
    const auto expected=EcbExpectedDay(requested.empty()?today:requested,requested.empty()||requested==today?afterPublication:true);
    if(expected.empty()||(!requested.empty()&&requested>today))return {};
    // Today's actual published rate may be received before the conservative UTC cutoff.
    const auto upper=requested.empty()?today:requested;
    auto found=rates.upper_bound(upper);if(found==rates.begin())return {};
    --found;
    if(!requested.empty()&&requested<today&&found->first<expected)return {}; // no present-day substitution for historical gaps.
    if(!FxValid(found->second))return {};
    return {source==L"EUR"?found->second:1.0/found->second,found->first,found->first<expected};
}
}

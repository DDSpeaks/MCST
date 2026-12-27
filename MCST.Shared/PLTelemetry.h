#pragma once
#include <string>
#include <vector>
#include <sstream>
#include <cstdint>
#include <limits>
#include <set>
#include <map>
#include <algorithm>
#include <cmath>
#include <locale>

// Research only: no conversion to production orders, positions, balances or active count.
namespace pltelemetry {
constexpr std::size_t MaxBytes=32768, MaxRows=66, MaxFiles=512;
constexpr std::uint64_t MaxAgeMs=35000;
inline bool UInt(const std::string& s,std::uint64_t& v) {
    v=0;if(s.empty()||s.size()>20)return false;
    for(char c:s){if(c<'0'||c>'9'||v>(std::numeric_limits<std::uint64_t>::max()-(c-'0'))/10)return false;v=v*10+(c-'0');}return true;
}
inline bool Label(const std::string& s) {
    if(s.empty()||s.size()>40)return false;
    for(char c:s)if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'))return false;
    return true;
}
inline bool Field(const std::string& s,std::size_t limit=128) {
    if(s.empty()||s.size()>limit)return false;
    for(unsigned char c:s)if(c<32||c==127||c=='|')return false;
    return true;
}
inline std::vector<std::string> Split(const std::string& s,char sep='|'){
    std::vector<std::string> r;std::size_t p=0;for(;;){auto q=s.find(sep,p);r.push_back(s.substr(p,q==std::string::npos?q:q-p));if(q==std::string::npos)return r;p=q+1;}
}
inline bool Number(std::string s,bool unknown=true) {
    if(unknown&&s=="UNKNOWN")return true;
    if(s.empty()||s.size()>40)return false;
    unsigned decimal=0,digits=0;
    for(std::size_t i=0;i<s.size();++i){auto c=s[i]; if(c>='0'&&c<='9'){++digits;continue;}if((c=='.'||c==',')&&decimal++==0){s[i]='.';continue;}if(c=='-'&&i==0)continue;return false;}
    if(!digits)return false;
    std::istringstream is(s);is.imbue(std::locale::classic());double d;is>>d;return is&&is.eof()&&std::isfinite(d)&&std::abs(d)<1e15;
}
struct Frame {
    std::uint64_t pid=0,birth=0,tick=0,app=0;
    std::string kind,label;std::vector<std::vector<std::string>> rows;
    bool valid=false,accountComplete=false;int autoState=-1;
};
inline bool Count(const std::string& s,std::uint64_t max,std::uint64_t& v){return UInt(s,v)&&v<=max;}
inline bool Parse(const std::string& raw,Frame& f) {
    f=Frame{};if(raw.empty()||raw.size()>MaxBytes||raw.back()!='\n')return false;
    std::istringstream src(raw);std::string line;if(!std::getline(src,line))return false;
    const auto h=Split(line);
    if(h.size()!=7||h[0]!="MCSTPL2"||!UInt(h[1],f.pid)||f.pid==0||f.pid>0xffffffffu||!UInt(h[2],f.birth)||!f.birth||!UInt(h[3],f.tick)||!f.tick||!UInt(h[4],f.app)||!f.app||f.app>0x7fffffffu||!Label(h[6]))return false;
    f.kind=h[5];f.label=h[6];if(f.kind!="CHART"&&f.kind!="ACCOUNT")return false;
    while(std::getline(src,line)){if(line.empty()||line.size()>1024||f.rows.size()>=MaxRows)return false;f.rows.push_back(Split(line));}
    if(f.kind=="CHART"){
        if(f.rows.size()!=1)return false;
        auto& r=f.rows[0];
        if(r.size()!=7||r[0]!="CHART"||(r[1]!="0"&&r[1]!="1"&&r[1]!="UNKNOWN")||!Field(r[2])||!Field(r[3])||!Field(r[4],16)||!Number(r[5])||!Number(r[6]))return false;
        f.autoState=r[1]=="1"?1:r[1]=="0"?0:-1;
    }else{
        if(f.rows.size()<2)return false;
        const auto& a=f.rows.front();const auto& e=f.rows.back();
        std::uint64_t ac=0,m=0,pc=0,ac2=0,m2=0,pc2=0;
        if(a.size()!=6||a[0]!="ACCOUNT"||!Count(a[1],10000,ac)||!Count(a[2],10000,m)||!Number(a[4])||!Number(a[5])||
            e.size()!=4||e[0]!="END"||!Count(e[1],10000,ac2)||!Count(e[2],10000,m2))return false;
        if(m>ac||m2>ac2)return false;
        if(a[3]=="UNKNOWN"||e[3]=="UNKNOWN"){if(a[3]=="UNKNOWN"&&f.rows.size()!=2)return false;}
        else {
            if(!Count(a[3],10000,pc)||!Count(e[3],10000,pc2))return false;
            if(m==1&&m2==1&&ac>0&&ac<=64&&ac==ac2&&pc<=64&&pc==pc2&&f.rows.size()==pc+2){
                f.accountComplete=true;
            }
        }
        std::set<std::string> symbols,brokerSymbols;
        for(std::size_t i=1;i+1<f.rows.size();++i){
            const auto& r=f.rows[i];std::uint64_t index=0;
            if(r.size()!=8||r[0]!="POSITION"||!Count(r[1],64,index)||index!=i||!Field(r[2])||!Field(r[3])||!Number(r[4])||!Number(r[5])||!Number(r[6])||(r[7]!="0"&&r[7]!="1"))return false;
            if(r[7]!="1"||r[2]=="UNKNOWN"||r[3]=="UNKNOWN"||r[4]=="UNKNOWN"||r[5]=="UNKNOWN"||r[6]=="UNKNOWN"||!symbols.insert(r[2]).second||!brokerSymbols.insert(r[3]).second)f.accountComplete=false;
        }
    }
    f.valid=true;return true;
}
inline std::string Encode(std::uint64_t pid,std::uint64_t birth,std::uint64_t tick,std::uint64_t app,const std::string& kind,const std::string& label,const std::vector<std::string>& rows){
    std::string raw="MCSTPL2|"+std::to_string(pid)+"|"+std::to_string(birth)+"|"+std::to_string(tick)+"|"+std::to_string(app)+"|"+kind+"|"+label+"\n";
    for(const auto& row:rows){if(row.find('\n')!=std::string::npos||row.find('\r')!=std::string::npos)return {};raw+=row+"\n";}
    Frame validation;if(!Parse(raw,validation))return {};return raw;
}
inline bool Fresh(const Frame& f,std::uint64_t now,std::uint64_t actualBirth){return f.valid&&actualBirth&&actualBirth==f.birth&&now>=f.tick&&now-f.tick<=MaxAgeMs;}
inline std::string FileName(const Frame& f){return f.kind+"-"+std::to_string(f.pid)+"-"+std::to_string(f.birth)+"-"+std::to_string(f.app)+"-"+f.label+".pl2";}
struct Coverage {int on=0,off=0,unknown=0;bool complete=false;};
inline Coverage Evaluate(const std::vector<Frame>& charts,const std::set<std::string>& expected,bool scanComplete){
    Coverage c;std::map<std::string,unsigned> labels;std::map<std::pair<std::uint64_t,std::uint64_t>,unsigned> ids;
    for(const auto& f:charts){++labels[f.label];++ids[{f.pid,f.app}];}
    for(const auto& f:charts){if(labels[f.label]!=1||ids[{f.pid,f.app}]!=1||f.autoState<0){++c.unknown;continue;}if(f.autoState)c.on++;else c.off++;}
    c.complete=scanComplete&&!expected.empty()&&c.unknown==0&&labels.size()==expected.size();
    for(const auto& label:expected)if(labels[label]!=1)c.complete=false;
    return c;
}
}

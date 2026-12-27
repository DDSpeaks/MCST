#pragma once
#include "NativeDiscoveryPatterns.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <limits>
#include <map>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

// Passive PE/RTTI code-shape discovery. No module is loaded, no target
// functions are invoked, no supplied bytes are executed. Candidates are
// evidence for validation, NEVER proof of semantics or production approval.
namespace native_discovery {
using Bytes=std::vector<std::uint8_t>;
inline constexpr std::size_t MaxImage=32u*1024u*1024u;
inline bool InBounds(std::size_t p,std::size_t n,std::size_t size){return p<=size&&n<=size-p;}
inline std::uint64_t LE(const Bytes& b,std::size_t p,unsigned n){
    if(n>8||!InBounds(p,n,b.size()))throw std::runtime_error("bounds");
    std::uint64_t v=0;for(unsigned i=0;i<n;++i)v|=std::uint64_t(b[p+i])<<(i*8);
    return v;
}
inline std::uint32_t U32(const Bytes& b,std::size_t p){return static_cast<std::uint32_t>(LE(b,p,4));}
inline std::uint64_t U64(const Bytes& b,std::size_t p){return LE(b,p,8);}
inline int Hex(char c){return c>='0'&&c<='9'?c-'0':c>='A'&&c<='F'?c-'A'+10:-1;}
inline bool Match(const Bytes& b,const char* pattern,std::size_t at=0,bool full=true){
    const auto len=std::strlen(pattern);
    if(len%2||!InBounds(at,len/2,b.size())||(full&&b.size()!=len/2))return false;
    for(std::size_t i=0;i<len/2;++i){
        if(pattern[2*i]=='?'&&pattern[2*i+1]=='?')continue;
        int a=Hex(pattern[2*i]),c=Hex(pattern[2*i+1]);
        if(a<0||c<0||b[at+i]!=static_cast<unsigned>((a<<4)|c))return false;
    }
    return true;
}
inline std::wstring HexValue(std::uint64_t v){std::wostringstream o;o<<L"0x"<<std::hex<<std::uppercase<<v;return o.str();}
struct Section {std::uint32_t start=0,size=0;bool executable=false;};
struct Method {std::uint32_t rva=0,slot=0;Bytes code;};
struct Vtable {std::uint32_t rva=0,offset=0;};

struct PeImage {
    Bytes bytes;
    std::uint32_t timestamp=0,imageSize=0;
    std::uint64_t base=0;
    std::vector<Section> sections;
    std::map<std::uint32_t,std::uint32_t> functions; // exact unwind start -> end
    bool valid=false;

    bool Exec(std::uint32_t rva,std::size_t n=1) const {
        for(const auto& s:sections)if(s.executable&&rva>=s.start&&InBounds(rva-s.start,n,s.size))return true;
        return false;
    }
    bool NonExec(std::uint32_t rva,std::size_t n=1) const {
        for(const auto& s:sections)if(!s.executable&&rva>=s.start&&InBounds(rva-s.start,n,s.size))return true;
        return false;
    }
    bool Parse(const Bytes& raw,bool mapped=false,std::uint64_t loadedBase=0) {
        *this=PeImage{};
        try{
            if(raw.size()<64||raw.size()>MaxImage||LE(raw,0,2)!=0x5a4d)return false;
            auto pe=U32(raw,60);if(!InBounds(pe,24,raw.size())||U32(raw,pe)!=0x00004550||LE(raw,pe+4,2)!=0x8664)return false;
            const auto count=LE(raw,pe+6,2),opts=LE(raw,pe+20,2);const auto op=std::size_t(pe)+24;
            if(count==0||count>96||opts<144||!InBounds(op,opts,raw.size())||LE(raw,op,2)!=0x20b)return false;
            timestamp=U32(raw,pe+8);imageSize=U32(raw,op+56);base=mapped?loadedBase:U64(raw,op+24);
            if(!base||!timestamp||imageSize<4096||imageSize>MaxImage||base>std::numeric_limits<std::uint64_t>::max()-imageSize)return false;
            if(!InBounds(op+opts,count*40,raw.size()))return false;
            if(mapped){if(raw.size()!=imageSize)return false;bytes=raw;}
            else {bytes.assign(imageSize,0);auto heads=U32(raw,op+60);if(!InBounds(0,heads,raw.size())||heads>imageSize)return false;std::copy_n(raw.begin(),heads,bytes.begin());}
            for(std::size_t i=0;i<count;++i){
                auto h=op+opts+i*40;auto vs=U32(raw,h+8),va=U32(raw,h+12),rs=U32(raw,h+16),rp=U32(raw,h+20),flags=U32(raw,h+36);
                auto extent=mapped?vs:(std::max)(vs,rs);
                if(!extent)continue;
                if(!InBounds(va,extent,imageSize))return false;
                for(const auto& s:sections)if(va<s.start+s.size&&s.start<va+extent)return false;
                if(!mapped&&rs){if(!InBounds(rp,rs,raw.size())||!InBounds(va,rs,imageSize))return false;std::copy_n(raw.begin()+rp,rs,bytes.begin()+va);}
                sections.push_back({va,extent,(flags&0x20000000u)!=0});
            }
            auto pdata=U32(raw,op+136),size=U32(raw,op+140);
            if(!size||size%12||!InBounds(pdata,size,bytes.size())||size/12>250000)return false;
            for(std::size_t i=pdata;i<std::size_t(pdata)+size;i+=12){
                auto a=U32(bytes,i),b=U32(bytes,i+4);
                if(a>=b||!Exec(a,b-a)||!functions.emplace(a,b).second)return false;
            }
            valid=true;return true;
        }catch(...){*this=PeImage{};return false;}
    }
    bool Load(const std::filesystem::path& path){
        try{
            std::ifstream in(path,std::ios::binary|std::ios::ate);if(!in)return false;
            const auto size=in.tellg();if(size<=0||static_cast<std::uint64_t>(size)>MaxImage)return false;
            Bytes raw(static_cast<std::size_t>(size));in.seekg(0);in.read(reinterpret_cast<char*>(raw.data()),static_cast<std::streamsize>(raw.size()));
            return in&&Parse(raw);
        }catch(...){return false;}
    }
    std::vector<Vtable> Rtti(const std::string& name)const{
        std::vector<Vtable> out;if(!valid||name.empty()||name.size()>256)return out;
        try{
            std::map<std::uint32_t,unsigned> types;
            Bytes target(name.begin(),name.end());target.push_back(0);
            for(const auto& s:sections)if(!s.executable&&s.size>=target.size()){
                auto begin=bytes.begin()+s.start,end=begin+s.size,p=begin;
                while((p=std::search(p,end,target.begin(),target.end()))!=end){
                    auto rva=static_cast<std::uint32_t>(p-bytes.begin());if(rva>=16&&NonExec(rva-16,16+target.size()))types[rva-16]=0;
                    ++p;if(types.size()>16)return {};
                }
            }
            if(types.empty())return out;
            std::map<std::uint64_t,std::uint32_t> cols;
            for(const auto& s:sections)if(!s.executable){
                std::size_t start=(std::size_t(s.start)+3u)&~std::size_t(3);
                for(std::size_t p=start;p+24<=std::size_t(s.start)+s.size;p+=4){
                    if(U32(bytes,p)!=1||!types.count(U32(bytes,p+12))||U32(bytes,p+20)!=p)continue;
                    const auto off=U32(bytes,p+4),hier=U32(bytes,p+16);
                    if(off>0x10000||!NonExec(hier,16))continue;
                    cols[base+p]=off;if(cols.size()>128)return {};
                }
            }
            if(cols.empty())return out;
            for(const auto& s:sections)if(!s.executable){
                const auto start=(std::size_t(s.start)+7u)&~std::size_t(7);
                for(std::size_t p=start;p+16<=std::size_t(s.start)+s.size;p+=8){
                    auto it=cols.find(U64(bytes,p));if(it==cols.end())continue;
                    const auto f=U64(bytes,p+8);
                    if(f<base||f-base>=imageSize||!Exec(static_cast<std::uint32_t>(f-base)))continue;
                    out.push_back({static_cast<std::uint32_t>(p+8),it->second});
                    if(out.size()>128)return {};
                }
            }
            std::sort(out.begin(),out.end(),[](auto a,auto b){return std::tie(a.offset,a.rva)<std::tie(b.offset,b.rva);});
        }catch(...){return {};}
        return out;
    }
    std::vector<Method> Methods(std::uint32_t vt)const{
        std::vector<Method> out;if(!valid)return out;
        try{for(unsigned slot=0;slot<128;++slot){
            const auto address=std::size_t(vt)+slot*8;
            if(!InBounds(address,8,bytes.size()))break;
            auto ptr=U64(bytes,address);if(ptr<base||ptr-base>=imageSize||!Exec(static_cast<std::uint32_t>(ptr-base)))break;
            auto rva=static_cast<std::uint32_t>(ptr-base);auto it=functions.find(rva);
            if(it==functions.end()||it->second-rva>8192||it->second-rva<24)continue;
            out.push_back({rva,slot,Bytes(bytes.begin()+rva,bytes.begin()+it->second)});
        }}catch(...){return {};}
        return out;
    }
};
struct TrackerLayout {
    bool found=false;std::uint32_t gridVtable=0,rows1=0,rows2=0,model=0;
    Method compare,store,reset,getter;
};
inline TrackerLayout DiscoverTracker(const PeImage& image){
    TrackerLayout r;
    for(const auto& v:image.Rtti(".?AVCFlexGridImpl@implementation@UILayer@@")){
        if(v.offset!=0)continue;
        if(r.gridVtable)return {};
        r.gridVtable=v.rva;
    }
    if(!r.gridVtable)return {};
    for(const auto& m:image.Methods(r.gridVtable)){
        Method* dst=nullptr;
        if(Match(m.code,CompareRowsPattern))dst=&r.compare;
        else if(Match(m.code,StoreRowsPattern))dst=&r.store;
        else if(Match(m.code,ResetRowsPattern))dst=&r.reset;
        else if(Match(m.code,CellGetterPattern))dst=&r.getter;
        if(dst){if(dst->rva)return {};*dst=m;}
    }
    if(!r.compare.rva||!r.store.rva||!r.reset.rva||!r.getter.rva)return {};
    r.rows1=U32(r.compare.code,43);r.rows2=U32(r.reset.code,325);r.model=U32(r.getter.code,87);
    if(r.rows1<0x100||r.rows1>0x10000-8||r.rows1%4||r.rows2!=r.rows1+4||
       r.rows1!=U32(r.store.code,45)||r.rows1!=U32(r.reset.code,331)||
       r.model<0x100||r.model>0x10000-8||r.model%8)return {};
    r.found=true;return r;
}
struct ChartLayout {
    bool found=false;std::uint32_t primary=0,basePrimary=0,field=0,subobject=0,relativeField=0;
    Method setter;std::vector<Vtable> aliases,baseAliases;
};
// The matched dataflow is: preserve this in r15 and input in r13d; compare
// the byte to input; setne and write the very same byte. Also require the
// identical method in both class and ATL-wrapper vtables at the same offset.
inline std::optional<std::uint32_t> SetterDisplacement(const Bytes& code){
    if(!Match(code,"448BEA4C8BF9",45,false))return {};
    const char* pat="410FB687????????413BC5750733C0E9????????4585ED0F95C0418887????????";
    std::optional<std::uint32_t> value;unsigned hits=0;
    for(std::size_t i=0;i+33<=code.size();++i)if(Match(code,pat,i,false)){
        if(++hits!=1)return {};
        auto a=U32(code,i+4),b=U32(code,i+29);if(a!=b||a<0x40||a>0x1000)return {};
        value=a;
    }
    return value;
}
inline ChartLayout DiscoverChart(const PeImage& image){
    ChartLayout r;
    const auto wrappers=image.Rtti(".?AV?$CComObject@VCStrategyObject@@@ATL@@");
    const auto bases=image.Rtti(".?AVCStrategyObject@@");
    if(wrappers.empty()||bases.empty()||wrappers.size()!=bases.size()||wrappers.size()>32)return {};
    for(std::size_t i=0;i<wrappers.size();++i){
        if(wrappers[i].offset!=bases[i].offset||(i>0&&wrappers[i].offset==wrappers[i-1].offset))return {};
        if(wrappers[i].offset==0){r.primary=wrappers[i].rva;r.basePrimary=bases[i].rva;}
        auto wm=image.Methods(wrappers[i].rva),bm=image.Methods(bases[i].rva);
        for(const auto& m:wm){
            const auto same=std::find_if(bm.begin(),bm.end(),[&](const auto& a){return a.slot==m.slot&&a.rva==m.rva;});
            if(same==bm.end())continue;
            auto d=SetterDisplacement(m.code);if(!d)continue;
            if(r.setter.rva)return {}; // distinct competing candidates are not safe to pick
            r.setter=m;r.subobject=wrappers[i].offset;r.relativeField=*d;r.field=r.subobject+r.relativeField;
        }
    }
    if(!r.primary||!r.basePrimary||r.primary==r.basePrimary||!r.setter.rva||r.field<=wrappers.back().offset+7||r.field>0x1000)return {};
    r.aliases=wrappers;r.baseAliases=bases;r.found=true;return r;
}
inline std::wstring Describe(const TrackerLayout& v){
    if(!v.found)return L"automatic Tracker layout discovery inconclusive";
    return L"automatic Tracker candidate grid="+HexValue(v.gridVtable)+L", rows fields="+HexValue(v.rows1)+L"/"+HexValue(v.rows2)+L", getter slot="+std::to_wstring(v.getter.slot)+L" RVA="+HexValue(v.getter.rva)+L", model="+HexValue(v.model)+L" (not approved)";
}
inline std::wstring Describe(const ChartLayout& v){
    if(!v.found)return L"automatic Charting layout discovery inconclusive";
    return L"automatic Charting candidate primary="+HexValue(v.primary)+L", base primary="+HexValue(v.basePrimary)+L", field="+HexValue(v.field)+L", setter RVA="+HexValue(v.setter.rva)+L", subobject="+HexValue(v.subobject)+L", relative="+HexValue(v.relativeField)+L" (not approved)";
}
}

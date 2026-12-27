#include "../MCST.Shared/NativeLayoutDiscovery.h"
#include <cassert>
#include <iostream>
using namespace native_discovery;
void Put(Bytes& b,std::size_t p,std::uint64_t v,unsigned n){assert(InBounds(p,n,b.size()));for(unsigned i=0;i<n;++i)b[p+i]=static_cast<std::uint8_t>(v>>(8*i));}
Bytes Expand(const char* pat){
    Bytes b;for(std::size_t i=0;i<std::strlen(pat);i+=2)b.push_back(pat[i]=='?'?0:static_cast<unsigned char>((Hex(pat[i])<<4)|Hex(pat[i+1])));return b;
}
PeImage Fixture(){
    PeImage p;p.valid=true;p.base=0x180000000;p.imageSize=0x20000;p.timestamp=123;p.bytes.resize(p.imageSize);
    p.sections={{0x1000,0x7000,true},{0x9000,0x10000,false}};return p;
}
void Install(PeImage& p,std::uint32_t rva,const Bytes& code){std::copy(code.begin(),code.end(),p.bytes.begin()+rva);p.functions[rva]=rva+static_cast<std::uint32_t>(code.size());}
void Rtti(PeImage& p,const std::string& name,std::uint32_t td,std::uint32_t col,std::uint32_t vt,std::uint32_t sub){
    std::copy(name.begin(),name.end(),p.bytes.begin()+td+16);
    Put(p.bytes,col,1,4);Put(p.bytes,col+4,sub,4);Put(p.bytes,col+12,td,4);Put(p.bytes,col+16,0x9050,4);Put(p.bytes,col+20,col,4);
    Put(p.bytes,vt-8,p.base+col,8);
}
void Slot(PeImage& p,std::uint32_t vt,unsigned slot,std::uint32_t method){Put(p.bytes,vt+slot*8,p.base+method,8);}
int main(){
    auto t=Fixture();const auto vt=0xa000u;
    Rtti(t,".?AVCFlexGridImpl@implementation@UILayer@@",0x9200,0x9800,vt,0);
    auto c=Expand(CompareRowsPattern),s=Expand(StoreRowsPattern),r=Expand(ResetRowsPattern),g=Expand(CellGetterPattern);
    // Deliberately different relocations, object field offsets and vtable slots.
    Put(c,43,0xba0,4);Put(s,45,0xba0,4);Put(r,325,0xba4,4);Put(r,331,0xba0,4);Put(g,87,0x2b0,4);
    Install(t,0x1100,c);Install(t,0x1300,s);Install(t,0x1800,r);Install(t,0x2000,g);
    Slot(t,vt,0,0x1000);Slot(t,vt,1,0x1100);Slot(t,vt,2,0x1300);Slot(t,vt,3,0x1800);Slot(t,vt,4,0x2000);
    auto layout=DiscoverTracker(t);
    assert(layout.found&&layout.rows1==0xba0&&layout.rows2==0xba4&&layout.model==0x2b0&&layout.getter.slot==4);
    t.bytes[0x1100]^=1;assert(!DiscoverTracker(t).found);t.bytes[0x1100]^=1;
    Put(t.bytes,0x1800+325,0xba8,4);assert(!DiscoverTracker(t).found);Put(t.bytes,0x1800+325,0xba4,4);
    Slot(t,vt,5,0x1100);assert(!DiscoverTracker(t).found);Put(t.bytes,vt+40,0,8);
    assert(DiscoverTracker(t).found);
    auto a=Fixture();
    const auto wrapper=" .?AV?$CComObject@VCStrategyObject@@@ATL@@";const std::string w=std::string(wrapper).substr(1);
    Rtti(a,w,0x9200,0x9800,0xa000,0);Rtti(a,w,0x9200,0x9820,0xa100,0x38);
    Rtti(a,".?AVCStrategyObject@@",0x9300,0x9840,0xa200,0);Rtti(a,".?AVCStrategyObject@@",0x9300,0x9860,0xa300,0x38);
    Bytes setter(512,0x90);auto pro=Expand("448BEA4C8BF9");std::copy(pro.begin(),pro.end(),setter.begin()+45);
    auto pattern=Expand("410FB687????????413BC5750733C0E9????????4585ED0F95C0418887????????");
    Put(pattern,4,0x166,4);Put(pattern,29,0x166,4);std::copy(pattern.begin(),pattern.end(),setter.begin()+173);
    Install(a,0x2200,setter);
    for(const auto v:{0xa000u,0xa100u,0xa200u,0xa300u})Slot(a,v,0,0x1000);
    // Same exact underlying method belongs to both wrappers in slot 1, subobject offset 0x38.
    Slot(a,0xa100,1,0x2200);Slot(a,0xa300,1,0x2200);
    auto chart=DiscoverChart(a);
    assert(chart.found&&chart.primary==0xa000&&chart.basePrimary==0xa200&&chart.baseAliases.size()==2&&chart.field==0x19e&&chart.relativeField==0x166&&chart.setter.slot==1);
    Put(a.bytes,0x2200+173+29,0x167,4);assert(!DiscoverChart(a).found);Put(a.bytes,0x2200+173+29,0x166,4);
    Put(a.bytes,0xa300+8,0,8);assert(!DiscoverChart(a).found);
    PeImage invalid;assert(!invalid.Parse(Bytes(64,0))&&!DiscoverTracker(invalid).found&&!DiscoverChart(invalid).found);
    std::cout<<"Self-adaptive PE/RTTI signatures: relocated fields, changed vtable slots, corroborated setter, mismatch, duplicate and malformed image: PASS\n";
}

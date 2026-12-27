#include "../MCST.Shared/PLTelemetry.h"
#include <cassert>
#include <iostream>
using namespace pltelemetry;
int main(){
    Frame a,b,p;const auto A=Encode(100,111,1000,11,"CHART","TestA",{"CHART|1|SPY|NYSE|USD|1|1.0000"});
    assert(Parse(A,a)&&a.autoState==1&&Fresh(a,1000,111)&&Fresh(a,36000,111));
    assert(!Fresh(a,36001,111)&&!Fresh(a,999,111)&&!Fresh(a,1000,112)&&!Fresh(a,1000,0));
    assert(FileName(a)=="CHART-100-111-11-TestA.pl2");
    const auto B=Encode(100,111,1010,12,"CHART","TestB",{"CHART|0|MSFT|NASDAQ|USD|1|1,0000"});
    assert(Parse(B,b)&&b.autoState==0);
    auto c=Evaluate({a,b},{"TestA","TestB"},true);assert(c.complete&&c.on==1&&c.off==1&&c.unknown==0);
    assert(!Evaluate({a,b},{},true).complete&&!Evaluate({a},{"TestA","TestB"},true).complete);
    assert(!Evaluate({a,b},{"TestA","TestB"},false).complete);
    auto duplicate=b;duplicate.app=a.app;assert(!Evaluate({a,duplicate},{"TestA","TestB"},true).complete);
    duplicate=b;duplicate.label="TestA";assert(!Evaluate({a,duplicate},{"TestA","TestB"},true).complete);
    duplicate=b;duplicate.app=a.app;duplicate.pid=200;assert(Evaluate({a,duplicate},{"TestA","TestB"},true).complete);
    auto unknown=Encode(100,111,1000,11,"CHART","TestA",{"CHART|UNKNOWN|SPY|NYSE|USD|1|1"});
    assert(Parse(unknown,p)&&p.autoState==-1&&!Evaluate({p,b},{"TestA","TestB"},true).complete);
    auto invalid=Encode(100,111,1000,11,"CHART","TestA",{"CHART|2|SPY|NYSE|USD|1|1"});assert(invalid.empty());
    assert(!Parse(A.substr(0,A.size()-1),p));assert(Encode(100,111,1000,11,"CHART","../x",{"CHART|1|SPY|NYSE|USD|1|1"}).empty());
    assert(Encode(100,111,1000,11,"CHART","TestA",{"CHART|1|SPY\n|NYSE|USD|1|1"}).empty());
    assert(!Number("1,234.56")&&!Number("nan")&&!Number("1e4")&&!Number("1.2.3")&&Number("-123,45")&&Number("UNKNOWN"));
    const auto flat=Encode(100,111,1000,11,"ACCOUNT","TestA",{"ACCOUNT|4|1|0|12345.6789|0.0000","END|4|1|0"});
    assert(Parse(flat,p)&&p.accountComplete);
    const auto starting=Encode(100,111,1000,11,"ACCOUNT","TestA",{"ACCOUNT|0|0|UNKNOWN|UNKNOWN|UNKNOWN","END|4|1|UNKNOWN"});
    assert(Parse(starting,p)&&!p.accountComplete);
    const auto filled=Encode(100,111,1000,11,"ACCOUNT","TestA",{"ACCOUNT|4|1|2|12345.6789|0","POSITION|1|SPY|SPY|20|435.2|15.2|1","POSITION|2|MSFT|MSFT|-10|345.1|-0,5|1","END|4|1|2"});
    assert(Parse(filled,p)&&p.accountComplete);
    const auto unstable=Encode(100,111,1000,11,"ACCOUNT","TestA",{"ACCOUNT|4|1|1|12345|0","POSITION|1|SPY|SPY|20|435|15|0","END|4|1|1"});
    assert(Parse(unstable,p)&&!p.accountComplete);
    const auto partial=Encode(100,111,1000,11,"ACCOUNT","TestA",{"ACCOUNT|4|1|2|12345|0","POSITION|1|SPY|SPY|20|435|15|1","END|4|1|2"});
    assert(Parse(partial,p)&&!p.accountComplete);
    const auto changed=Encode(100,111,1000,11,"ACCOUNT","TestA",{"ACCOUNT|4|1|1|12345|0","POSITION|1|SPY|SPY|20|435|15|1","END|3|0|UNKNOWN"});
    assert(Parse(changed,p)&&!p.accountComplete);
    const auto dupPosition=Encode(100,111,1000,11,"ACCOUNT","TestA",{"ACCOUNT|4|1|2|12345|0","POSITION|1|SPY|SPY|20|435|15|1","POSITION|2|SPY|SPY|10|435|1|1","END|4|1|2"});
    assert(Parse(dupPosition,p)&&!p.accountComplete);
    assert(Encode(100,111,1000,11,"ACCOUNT","TestA",{"ACCOUNT|4|1|1|12345|0","POSITION|2|SPY|SPY|20|435|15|1","END|4|1|1"}).empty());
    std::cout<<"PL telemetry parser, fresh identity, coverage, duplicates, unknown positions, truncation and numeric locale: PASS\n";
}

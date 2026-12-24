#include "../MCST.Shared/StopLossProtectionMonitor.h"
#include <cassert>
int main(){
 using namespace mcst;
 PositionPerformance p; p.key={L"TS",L"A",L"FNKO"};p.direction=1;p.quantity=64;
 PerformanceRows rows={{L"TS",L"A",L"FNKO",L"Sell",L"Stop",L"Working",L"64",L"6.49",L"id",L""}};
 auto a=ObserveStopProtection(p,rows,true);assert(a.status==L"Unknown" && a.candidateQuantity==64);
 rows.push_back(rows[0]);assert(ObserveStopProtection(p,rows,true).candidateQuantity==64);
 rows[0][5]=rows[1][5]=L"Received";assert(ObserveStopProtection(p,rows,true).status==L"Pending / unverified");
 assert(ObserveStopProtection(p,rows,false).status==L"Unknown");
 rows.clear();assert(ObserveStopProtection(p,rows,true).candidateQuantity==0);
}

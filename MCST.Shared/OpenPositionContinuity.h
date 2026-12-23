#pragma once
#include "OpenPerformancePolicy.h"
#include <set>
namespace mcst {
using PositionAccount = std::pair<std::wstring,std::wstring>;
using PositionPresenceKey = std::tuple<std::wstring,std::wstring,std::wstring,int>;
struct PositionReadConfirmation {
    unsigned count=0;
    std::uint64_t firstTick=0;
    unsigned long process=0;
    std::wstring source;
    void Observe(unsigned long pid,const std::wstring& stamp,std::uint64_t tick) {
        if(!count||process!=pid||tick<firstTick){count=1;firstTick=tick;process=pid;source=stamp;return;}
        if(count<2&&tick-firstTick>=1000&&(stamp.empty()||stamp!=source)){count=2;source=stamp;}
    }
};
struct RetainedOpenPosition {
    std::vector<std::wstring> row;
    std::wstring confirmed;
    unsigned long process=0;
    bool stale=false;
    PositionReadConfirmation missing;
};
// Display continuity only. Raw snapshots stay separate and are never replaced
// by old rows for fresh calculations or durable history samples. Last-known
// display values are handled separately and carry an explicit stale marker.
class OpenPositionContinuity {
public:
    std::map<PositionPresenceKey,RetainedOpenPosition> positions;
    std::map<PositionAccount,PositionReadConfirmation> empty;
    std::set<PositionAccount> attested;
    bool observed=false,accepted=false;
    std::wstring reason;
    void Reject(const std::wstring& why) {
        observed=true;accepted=false;reason=why;attested.clear();empty.clear();
        for(auto& item:positions){item.second.stale=true;item.second.missing={};}
    }
    void Observe(const PerformanceRows& rows,bool available,const PerformanceRows& accounts,bool accountsAvailable,
        unsigned long process,const std::wstring& source,const std::wstring& local,std::uint64_t tick) {
        if(!available){Reject(L"Position read failed or is not authorized");return;}
        std::map<PositionPresenceKey,std::vector<std::wstring>> active;
        std::set<PositionAccount> currentAccounts;
        if(accountsAvailable)for(const auto& row:accounts)if(row.size()>=2&&!row[0].empty()&&!row[1].empty())currentAccounts.insert({row[0],row[1]});
        for(const auto& row:rows) {
            if(row.size()<8||row[0].empty()||row[1].empty()||row[2].empty()){Reject(L"Incomplete position identity/row");return;}
            currentAccounts.insert({row[0],row[1]});
            long double quantity=0;
            if(!PerformanceNumber(row[4],quantity)){Reject(L"Position quantity unreadable");return;}
            if(PerformanceToken(row[3])==L"flat"||quantity==0)continue;
            const auto position=ReadPositionPerformance(row);
            if(!position.direction){Reject(L"Position direction unreadable");return;}
            const PositionPresenceKey key{row[0],row[1],row[2],position.direction};
            if(!active.emplace(key,row).second){Reject(L"Duplicate position identity");return;}
        }
        observed=true;accepted=true;reason.clear();attested=std::move(currentAccounts);
        std::set<PositionAccount> occupied;
        for(const auto& item:active) {
            const auto& row=item.second;occupied.insert({row[0],row[1]});
            positions[item.first]={row,local,process,false,{}};
        }
        for(auto it=positions.begin();it!=positions.end();) {
            if(active.count(it->first)){++it;continue;}
            auto& old=it->second;old.stale=true;
            const PositionAccount account{old.row[0],old.row[1]};
            // An unrelated MC process/account cannot confirm a disappearance.
            if(old.process==process&&attested.count(account))old.missing.Observe(process,source,tick);
            else old.missing={};
            if(old.missing.count>=2)it=positions.erase(it);else ++it;
        }
        for(auto it=empty.begin();it!=empty.end();) {
            if(!attested.count(it->first)||occupied.count(it->first))it=empty.erase(it);else ++it;
        }
        for(const auto& account:attested)if(!occupied.count(account))empty[account].Observe(process,source,tick);
    }
    bool Ready(const std::wstring& profile,const std::wstring& account) const {
        const PositionAccount key{profile,account};
        if(!accepted||!attested.count(key))return false;
        bool live=false;
        for(const auto& item:positions)if(item.second.row[0]==profile&&item.second.row[1]==account) {
            if(item.second.stale)return false;
            live=true;
        }
        const auto evidence=empty.find(key);
        return live||(evidence!=empty.end()&&evidence->second.count>=2);
    }
};
}

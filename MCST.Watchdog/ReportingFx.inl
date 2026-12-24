// Reporting copies only. Call conversion helpers while holding guard.
struct ReportingFxKey {
    std::wstring source,target,day;
    bool operator<(const ReportingFxKey& b)const{return std::tie(source,target,day)<std::tie(b.source,b.target,b.day);}
};
struct ReportingFxRate { double rate=0; ULONGLONG received=0; };
std::map<ReportingFxKey,ReportingFxRate> reportingRates;
std::map<ReportingFxKey,ULONGLONG> reportingPending;
std::atomic<int> reportingRefreshSeconds{5};
std::wstring reportingTarget;
bool reportingInitialized=false;
std::uint64_t reportingRevision=0;
std::wstring reportingHealth=L"Awaiting Bridge Host";
void EnsureReportingSettings() {
    const auto selected=LoadReportingCurrency();
    if(!reportingInitialized||selected!=reportingTarget) {
        reportingTarget=selected;reportingInitialized=true;reportingPending.clear();
        ++reportingRevision;++historyStorageRevision;
    }
}
void EnsureFxTable(DB& db) {
    db.sql("CREATE TABLE IF NOT EXISTS reporting_fx_v1(source TEXT,target TEXT,day TEXT,rate TEXT,requested_datetime TEXT,received_local TEXT,quality TEXT,PRIMARY KEY(source,target,day));");
}
bool historicalFxLoaded=false;
void LoadHistoricalFx(DB& db) {
    EnsureReportingSettings();if(historicalFxLoaded)return;EnsureFxTable(db);
    for(const auto& row:db.query("SELECT source,target,day,rate FROM reporting_fx_v1",4)) {
        long double rate=0;std::wistringstream parsed(row[3]);parsed.imbue(std::locale::classic());parsed>>rate;
        if(parsed&&parsed.peek()==std::char_traits<wchar_t>::eof()&&std::isfinite(rate)&&mcst::ReportingCurrencySupported(row[0])&&mcst::ReportingCurrencySupported(row[1])&&mcst::ChartIsoDate(row[2])&&rate>0&&rate<1e9)
            reportingRates.emplace(ReportingFxKey{row[0],row[1],row[2]},ReportingFxRate{static_cast<double>(rate),0});
    }
    historicalFxLoaded=true;
}
bool ConvertReportAmount(std::int64_t source,const std::wstring& unit,const std::wstring& day,std::int64_t& output,bool& stale) {
    stale=false;
    if(reportingTarget.empty()||unit==reportingTarget){output=source;return !unit.empty();}
    if(!mcst::ReportingCurrencySupported(unit))return false;
    const ReportingFxKey key{unit,reportingTarget,day};
    const auto it=reportingRates.find(key);
    if(it==reportingRates.end() || (day.empty()&&!mcst::AutomaticFresh(GetTickCount64(),it->second.received))) {
        if(reportingPending.size()<2048)reportingPending.emplace(key,0);
        if(it==reportingRates.end())return false;
        stale=day.empty();
    }
    return mcst::ConvertReportingCents(source,it->second.rate,output);
}
std::wstring ConvertReportMoney(const std::wstring& original,const std::wstring& day) {
    if(reportingTarget.empty())return mcst::NormalizeReportedCurrencySymbols(original);
    std::wstring unit;std::int64_t cents=0,out=0;bool stale=false;
    if(!mcst::ParseReportedMoney(original,unit,cents)||!ConvertReportAmount(cents,unit,day,out,stale))return mcst::NormalizeReportedCurrencySymbols(original);
    return mcst::ReportedMoneyText(out)+L" "+reportingTarget;
}
std::wstring FxReportNote() {
    if(reportingTarget.empty())return L"Reporting currency not selected; native currencies shown separately.";
    bool stale=false;for(const auto& item:reportingRates)if(item.first.day.empty()&&item.first.target==reportingTarget&&!mcst::AutomaticFresh(GetTickCount64(),item.second.received))stale=true;
    return L"Reporting: "+reportingTarget+L" | "+reportingHealth+
        (reportingPending.empty()?L"":L" | FX pending/missing: "+std::to_wstring(reportingPending.size()))+
        (stale?L" | STALE FX: last known rate retained":L"")+L" | Daily FX cached: "+std::to_wstring(std::count_if(reportingRates.begin(),reportingRates.end(),[&](const auto& item){return !item.first.day.empty()&&item.first.target==reportingTarget;}))+
        L" | MC daily FX estimate; market quote time unavailable. Multiple currency lines are components, not a converted total.";
}
// Drop completed/obsolete jobs and prioritize the live account/month over old chart backfill.
// Caller holds guard. No pipe/MC calls occur in this function.
std::vector<ReportingFxKey> TakeReportingWork(const std::wstring& today,ULONGLONG tick) {
    const auto retry=(std::max)(30000ull,3000ull*static_cast<ULONGLONG>(reportingRefreshSeconds.load()));
    std::vector<ReportingFxKey> due;
    for(auto it=reportingPending.begin();it!=reportingPending.end();) {
        const auto cached=reportingRates.find(it->first);
        if(it->first.target!=reportingTarget || (cached!=reportingRates.end()&&
            (!it->first.day.empty()||mcst::AutomaticFresh(tick,cached->second.received)))) {
            it=reportingPending.erase(it);continue;
        }
        if(!it->second||(tick>=it->second&&tick-it->second>=retry))due.push_back(it->first);
        ++it;
    }
    const auto priority=[&](const ReportingFxKey& key){return key.day.empty()?0:key.day.substr(0,7)==today.substr(0,7)?1:2;};
    std::sort(due.begin(),due.end(),[&](const auto& a,const auto& b){
        const auto pa=priority(a),pb=priority(b);if(pa!=pb)return pa<pb;
        if(a.day!=b.day)return a.day>b.day;
        return a<b;
    });
    if(due.size()>4)due.resize(4);
    for(const auto& key:due)reportingPending[key]=tick;
    return due;
}
// Runs on the existing collection worker; no pipe or MC calls on the UI thread.
void ServiceReportingFx(const TrackerStatusSnapshot& snapshot) {
    std::vector<ReportingFxKey> work;
    {
        std::lock_guard<std::mutex> lock(guard);EnsureReportingSettings();
        reportingHealth=snapshot.bridgeVersion<199?L"Bridge V199 + updated Host required":
            snapshot.hostAgeMs<0?L"Host has not reported":
            snapshot.hostAgeMs>(std::max)(15000LL,6000LL*(std::max)(snapshot.hostActiveInterval,snapshot.hostRequestedInterval))?L"CRITICAL: Host heartbeat missing":
            snapshot.hostAgeMs>(std::max)(5000LL,3000LL*(std::max)(snapshot.hostActiveInterval,snapshot.hostRequestedInterval))?L"WARNING: Host heartbeat late":L"Host active";
        if(snapshot.hostRequestedInterval!=snapshot.hostActiveInterval)reportingHealth+=L" | refresh interval awaiting Host acknowledgement";
        DB db;LoadHistoricalFx(db);
        for(const auto& rate:snapshot.automaticRates) {
            ReportingFxKey key{rate.source,rate.target,L""};
            auto old=reportingRates.find(key);
            if(old==reportingRates.end()||old->second.rate!=rate.rate) {++historyStorageRevision;++reportingRevision;}
            reportingRates[key]={rate.rate,rate.receivedTick};reportingPending.erase(key);
        }
        for(const auto& rate:snapshot.historicalRates) {
            if(!mcst::ChartIsoDate(rate.day))continue;
            const ReportingFxKey key{rate.source,rate.target,rate.day};
            if(reportingRates.find(key)!=reportingRates.end()){reportingPending.erase(key);continue;} // Freeze first accepted daily observation.
            std::wostringstream value;value.imbue(std::locale::classic());value<<std::setprecision(17)<<rate.rate;
            db.insert("INSERT OR IGNORE INTO reporting_fx_v1 VALUES(?,?,?,?,?,?,?)",{rate.source,rate.target,rate.day,value.str(),std::to_wstring(rate.requestedDateTime),now(),L"MC requested day; actual market quote time unavailable"});
            reportingRates[key]={rate.rate,GetTickCount64()};reportingPending.erase(key);++historyStorageRevision;++reportingRevision;
        }
        work=TakeReportingWork(now().substr(0,10),GetTickCount64());
    }
    if(snapshot.bridgeVersion<199||!snapshot.processId)return;
    MCBridgeClient client;std::wstring diagnostic;
    if(!client.ConnectToProcess(100,snapshot.processId,diagnostic)) {
        std::lock_guard<std::mutex> lock(guard);reportingHealth=L"Bridge connection unavailable; last known values retained";return;
    }
    mcbridge::Status state{};std::string reply;
    if(!client.Request(mcbridge::Command::SetHostRefreshInterval,std::to_string(reportingRefreshSeconds.load()),state,reply,diagnostic)||state!=mcbridge::Status::Ok) {
        std::lock_guard<std::mutex> lock(guard);reportingHealth=L"Host refresh request failed; check Bridge V199";
    }
    for(const auto& key:work) {
        const std::string source(key.source.begin(),key.source.end()),target(key.target.begin(),key.target.end()),day(key.day.begin(),key.day.end());
        if(!client.Request(key.day.empty()?mcbridge::Command::QueueCurrencyRate:mcbridge::Command::QueueHistoricalCurrencyRate,
            source+"\t"+target+(day.empty()?"":"\t"+day),state,reply,diagnostic)||state!=mcbridge::Status::Ok) {
            std::lock_guard<std::mutex> lock(guard);reportingHealth=L"FX request pending / rejected (queue or protocol); retry scheduled";
        }
    }
}

// Reporting copies only. Call lookup/conversion helpers while holding guard.
// Legacy MC history is read-only. Independent ECB observations are stored in
// TradingData/EcbReferenceRates.db to avoid contention with Tracker writes.
struct ReportingFxKey {
    std::wstring source,target,day;
    bool operator<(const ReportingFxKey& b)const{return std::tie(source,target,day)<std::tie(b.source,b.target,b.day);}
};
struct ReportingFxRate { double rate=0; ULONGLONG received=0; };
std::map<ReportingFxKey,ReportingFxRate> reportingRates; // legacy historical only
std::map<ReportingFxKey,ULONGLONG> reportingPending;
mcst::EcbRates ecbRates;
std::map<ReportingFxKey,std::wstring> ecbUsed; // requested -> actual publication date, queued for audit
std::map<ReportingFxKey,std::wstring> ecbRecorded;
std::atomic<int> reportingRefreshSeconds{5}; // metadata Host only; not the HTTP interval
std::wstring reportingTarget;
bool reportingInitialized=false,ecbFetchFailed=false;
std::uint64_t reportingRevision=0;
std::wstring reportingHealth=L"ECB cache loading",ecbHistoryHealth=L"history pending",ecbLastFetch;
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
        const std::string value(row[3].begin(),row[3].end());double rate=0;
        if(mcst::FxParseRate(value,rate)&&mcst::ReportingCurrencySupported(row[0])&&mcst::ReportingCurrencySupported(row[1])&&mcst::ChartIsoDate(row[2]))
            reportingRates.emplace(ReportingFxKey{row[0],row[1],row[2]},ReportingFxRate{rate,0});
    }
    historicalFxLoaded=true;
    ++historyStorageRevision;++reportingRevision;
}
std::wstring EcbUtcNow() {
#ifdef _WIN32
    SYSTEMTIME t{};GetSystemTime(&t);wchar_t b[32];
    swprintf_s(b,L"%04u-%02u-%02u %02u:%02u:%02u",static_cast<unsigned>(t.wYear),static_cast<unsigned>(t.wMonth),static_cast<unsigned>(t.wDay),static_cast<unsigned>(t.wHour),static_cast<unsigned>(t.wMinute),static_cast<unsigned>(t.wSecond));
    return b;
#else
    return now(); // portable harness injects its clock
#endif
}
mcst::EcbQuote LookupReportingRate(const std::wstring& unit,const std::wstring& target,const std::wstring& requested) {
    const ReportingFxKey key{unit,target,requested};
    if(!requested.empty()){
        const auto legacy=reportingRates.find(key);
        if(legacy!=reportingRates.end()){reportingPending.erase(key);return {legacy->second.rate,requested,false};}
    }
    const auto utc=EcbUtcNow();
    auto quote=mcst::EcbLookup(ecbRates,unit,target,requested,utc.substr(0,10),utc.substr(11,5)>=L"15:30");
    if(quote.rate>0){
        reportingPending.erase(key);
        if(requested.empty()&&ecbFetchFailed)quote.stale=true;
        // Record historical and live valuation requests with the actual reference date.
        const ReportingFxKey audit{unit,target,requested.empty()?utc.substr(0,10):requested};
        const auto recorded=ecbRecorded.find(audit);
        if((recorded==ecbRecorded.end()||recorded->second!=quote.reference)&&ecbUsed.size()<32768)ecbUsed[audit]=quote.reference;
    }else if(mcst::ReportingCurrencySupported(unit)&&mcst::ReportingCurrencySupported(target)&&unit!=target&&reportingPending.size()<32768)
        reportingPending.emplace(key,0);
    return quote;
}
bool ConvertReportAmount(std::int64_t source,const std::wstring& unit,const std::wstring& day,std::int64_t& output,bool& stale) {
    stale=false;
    if(reportingTarget.empty()||unit==reportingTarget){output=source;return !unit.empty();}
    if(!mcst::ReportingCurrencySupported(unit))return false;
    const auto quote=LookupReportingRate(unit,reportingTarget,day);stale=quote.stale;
    return mcst::ConvertReportingCents(source,quote.rate,output);
}
std::wstring ConvertReportMoney(const std::wstring& original,const std::wstring& day) {
    if(reportingTarget.empty())return mcst::NormalizeReportedCurrencySymbols(original);
    std::wstring unit;std::int64_t cents=0,out=0;bool stale=false;
    if(!mcst::ParseReportedMoney(original,unit,cents)||!ConvertReportAmount(cents,unit,day,out,stale))return mcst::NormalizeReportedCurrencySymbols(original);
    return mcst::ReportedMoneyText(out)+L" "+reportingTarget;
}
std::wstring FxReportNote() {
    const auto utc=EcbUtcNow();
    const auto latest=mcst::EcbLookup(ecbRates,L"EUR",L"USD",L"",utc.substr(0,10),utc.substr(11,5)>=L"15:30");
    std::wostringstream shown;shown.imbue(std::locale::classic());shown<<std::fixed<<std::setprecision(4)<<latest.rate;
    const auto source=latest.reference.empty()?L"No ECB reference yet":L"ECB daily reference: "+latest.reference+L" (EUR/USD "+mcst::DisplayDecimal(shown.str())+L")";
    return (reportingTarget.empty()?L"Reporting: native currency parts":L"Reporting: "+reportingTarget)+L" | "+source+L" | "+reportingHealth+L"; "+ecbHistoryHealth+
        (ecbLastFetch.empty()?L"":L" | last download UTC "+ecbLastFetch)+
        (latest.stale||ecbFetchFailed?L" | STALE/UNAVAILABLE FX: last known reference retained":L"")+
        (reportingPending.empty()?L"":L" | Unresolved FX lookups: "+std::to_wstring(reportingPending.size()))+
        L" | Legacy MC dates preserved ("+std::to_wstring(reportingRates.size())+L"); ECB reference rates are estimates, not execution rates.";
}
#if defined(_WIN32) || defined(MCST_ECB_WORKER_TEST)
// SQLite/cache operations are confined to the FX worker, not the UI/Tracker.
void EnsureEcbTables(DB& db) {
    db.sql("CREATE TABLE IF NOT EXISTS ecb_reference_v1(pair TEXT,reference_day TEXT,rate TEXT,source TEXT,fetched_utc TEXT,policy TEXT,PRIMARY KEY(pair,reference_day));"
           "CREATE TABLE IF NOT EXISTS ecb_valuation_v1(pair TEXT,requested_day TEXT,reference_day TEXT,rate TEXT,source TEXT,fetched_utc TEXT,policy TEXT,PRIMARY KEY(pair,requested_day,reference_day,policy));"
           "CREATE TABLE IF NOT EXISTS ecb_meta_v1(key TEXT PRIMARY KEY,value TEXT);");
}
std::wstring EcbRateText(double rate){std::wostringstream s;s.imbue(std::locale::classic());s<<std::setprecision(17)<<rate;return s.str();}
struct EcbStore {
    mcst::EcbRates rates;
    std::map<std::wstring,std::wstring> fetched;
    bool full=false;
    std::wstring lastFetch;
};
EcbStore ReadEcbStore(DB& db){
    EnsureEcbTables(db);EcbStore store;
    for(const auto& row:db.query("SELECT reference_day,rate,fetched_utc FROM ecb_reference_v1 WHERE pair='EUR/USD' AND source='ECB' AND policy='ECB-daily-v1'",3)){
        double rate=0;std::int64_t minute=0;
        if(mcst::FxDate(row[0],minute)&&mcst::FxParseRate(std::string(row[1].begin(),row[1].end()),rate)){
            store.rates.emplace(row[0],rate);store.fetched.emplace(row[0],row[2]);}
    }
    const auto meta=db.query("SELECT value FROM ecb_meta_v1 WHERE key='full_history'",1);
    const auto fetch=db.query("SELECT value FROM ecb_meta_v1 WHERE key='last_fetch_utc'",1);
    if(!fetch.empty())store.lastFetch=fetch[0][0];
    store.full=!meta.empty()&&meta[0][0]==L"1"&&!store.rates.empty()&&store.rates.begin()->first==L"1999-01-04";
    return store;
}
void StoreEcbDownload(DB& db,EcbStore& store,const mcst::EcbRates& incoming,const std::wstring& fetched,bool full){
    db.sql("BEGIN IMMEDIATE");
    try {
        for(const auto& item:incoming)if(!store.rates.count(item.first))
            db.insert("INSERT OR IGNORE INTO ecb_reference_v1 VALUES(?,?,?,?,?,?)",{L"EUR/USD",item.first,EcbRateText(item.second),L"ECB",fetched,L"ECB-daily-v1"});
        db.insert("INSERT OR REPLACE INTO ecb_meta_v1 VALUES(?,?)",{L"last_fetch_utc",fetched});
        if(full)db.insert("INSERT OR REPLACE INTO ecb_meta_v1 VALUES(?,?)",{L"full_history",L"1"});
        db.sql("COMMIT");
    }catch(...){try{db.sql("ROLLBACK");}catch(...){}throw;}
    for(const auto& item:incoming)if(store.rates.emplace(item).second)store.fetched.emplace(item.first,fetched);
    store.lastFetch=fetched;
    if(full)store.full=true;
}
void SaveEcbAudit(DB& db,const EcbStore& store){
    std::map<ReportingFxKey,std::wstring> work;
    {std::lock_guard<std::mutex> lock(guard);work.swap(ecbUsed);}
    if(work.empty())return;
    try{
        db.sql("BEGIN IMMEDIATE");
        for(const auto& item:work){
            const auto rate=store.rates.find(item.second);if(rate==store.rates.end())continue;
            const auto value=item.first.source==L"EUR"?rate->second:1.0/rate->second;
            db.insert("INSERT OR IGNORE INTO ecb_valuation_v1 VALUES(?,?,?,?,?,?,?)",{item.first.source+L"/"+item.first.target,item.first.day,item.second,EcbRateText(value),L"ECB",store.fetched.at(item.second),L"ECB-daily-v1"});
        }
        db.sql("COMMIT");
        std::lock_guard<std::mutex> lock(guard);
        for(const auto& item:work)ecbRecorded[item.first]=item.second;
    }catch(...){
        try{db.sql("ROLLBACK");}catch(...){}
        std::lock_guard<std::mutex> lock(guard);ecbUsed.insert(work.begin(),work.end());throw;
    }
}
#endif
class EcbFxWorker {
    std::thread thread_;
    std::atomic<bool> stopped_{false};
    std::condition_variable wake_;
    std::mutex sleepMutex_;
#if defined(_WIN32) || defined(MCST_ECB_WORKER_TEST)
    void Run() noexcept {
        using Clock=std::chrono::steady_clock;
        auto nextDaily=Clock::now(),nextHistory=Clock::now();
        int dailyFailures=0,historyFailures=0;bool forceFull=false;
        while(!stopped_.load()){
            try{
                DB db(true);auto store=ReadEcbStore(db);
                {std::lock_guard<std::mutex> lock(guard);if(ecbRates!=store.rates){ecbRates=store.rates;++historyStorageRevision;++reportingRevision;}reportingHealth=L"ECB local cache loaded";if(ecbLastFetch.empty())ecbLastFetch=store.lastFetch;}
                while(!stopped_.load()){
                    const bool daily=Clock::now()>=nextDaily;
                    const bool backfill=!daily&&Clock::now()>=nextHistory;
                    if(daily||backfill){
                        const auto utc=EcbUtcNow(),today=utc.substr(0,10);
                        const auto expected=mcst::EcbExpectedDay(today,utc.substr(11,5)>=L"15:30");
                        const auto previous=mcst::EcbExpectedDay(mcst::FxPreviousDay(expected),true);
                        std::int64_t newest=0,expectedMinute=0;
                        const bool known=!store.rates.empty()&&mcst::FxDate(store.rates.rbegin()->first,newest)&&mcst::FxDate(expected,expectedMinute);
                        // Determine the gap BEFORE today's observation is inserted.
                        // A missing preceding publication warrants a historical catch-up.
                        if(!store.full||(known&&expectedMinute-newest>85*1440))forceFull=true;
                        if(daily&&(!store.full||!known||store.rates.rbegin()->first<previous)&&nextHistory==Clock::time_point::max())nextHistory=Clock::now();
                        const bool full=backfill&&forceFull;
                        const wchar_t* path=daily?L"/stats/eurofxref/eurofxref-daily.xml":full?L"/stats/eurofxref/eurofxref-hist.xml":L"/stats/eurofxref/eurofxref-hist-90d.xml";
                        try{
                            {std::lock_guard<std::mutex> lock(guard);if(daily)reportingHealth=L"ECB downloading";else ecbHistoryHealth=L"history downloading";}
                            const auto xml=mcst::FetchEcbXml(path,stopped_);mcst::EcbRates incoming;
                            if(!mcst::ParseEcbXml(xml,incoming)||incoming.rbegin()->first>today||
                               (full&&(incoming.begin()->first!=L"1999-01-04"||incoming.size()<6000))||
                               (backfill&&!full&&incoming.size()<40)||(daily&&incoming.size()!=1))
                                throw std::runtime_error("Invalid ECB XML");
                            StoreEcbDownload(db,store,incoming,EcbUtcNow()+L"Z",full);
                            {
                                std::lock_guard<std::mutex> lock(guard);
                                if(ecbRates!=store.rates){ecbRates=store.rates;++historyStorageRevision;++reportingRevision;}
                                if(daily){reportingHealth=L"ECB HTTPS OK";ecbFetchFailed=false;}
                                else ecbHistoryHealth=L"history cached";
                                ecbLastFetch=store.lastFetch;
                                for(auto it=reportingPending.begin();it!=reportingPending.end();){
                                    const auto& key=it->first;
                                    if(reportingRates.count(key)||mcst::EcbLookup(ecbRates,key.source,key.target,key.day,today,utc.substr(11,5)>=L"15:30").rate>0)it=reportingPending.erase(it);else ++it;
                                }
                            }
                            if(daily){dailyFailures=0;nextDaily=Clock::now()+std::chrono::minutes(30);}
                            else {historyFailures=0;forceFull=false;nextHistory=Clock::time_point::max();}
                        }catch(const std::exception& e){
                            const std::string detail=e.what();const std::wstring message(detail.begin(),detail.end());
                            {
                                std::lock_guard<std::mutex> lock(guard);
                                if(daily){reportingHealth=L"ECB fetch failed: "+message;ecbFetchFailed=true;}
                                else ecbHistoryHealth=L"history fetch failed: "+message;
                            }
                            auto& failures=daily?dailyFailures:historyFailures;
                            auto& next=daily?nextDaily:nextHistory;
                            failures=(std::min)(failures+1,6);next=Clock::now()+std::chrono::minutes((std::min)(30,1<<(failures-1)));
                        }
                    }
                    SaveEcbAudit(db,store);
                    std::unique_lock<std::mutex> lock(sleepMutex_);wake_.wait_for(lock,std::chrono::seconds(5),[&]{return stopped_.load();});
                }
                SaveEcbAudit(db,store);
            }catch(...){
                {std::lock_guard<std::mutex> lock(guard);reportingHealth=L"ECB cache unavailable; last known reference retained";ecbFetchFailed=true;}
                std::unique_lock<std::mutex> lock(sleepMutex_);wake_.wait_for(lock,std::chrono::minutes(1),[&]{return stopped_.load();});
            }
        }
    }
#endif
public:
    void Start() noexcept {
#if defined(_WIN32) || defined(MCST_ECB_WORKER_TEST)
        if(thread_.joinable())return;
        try{stopped_=false;thread_=std::thread([this]{Run();});}
        catch(...){std::lock_guard<std::mutex> lock(guard);reportingHealth=L"ECB worker could not start";ecbFetchFailed=true;}
#endif
    }
    void Stop() noexcept {stopped_=true;wake_.notify_all();if(thread_.joinable())thread_.join();}
    ~EcbFxWorker(){Stop();}
};
EcbFxWorker fxWorker;
// Preserve only the non-FX Host interval control. No FX request or snapshot ingestion.
void ServiceReportingFx(const TrackerStatusSnapshot& snapshot) {
    {std::lock_guard<std::mutex> lock(guard);EnsureReportingSettings();if(!historicalFxLoaded){DB db;LoadHistoricalFx(db);}}
    if(snapshot.bridgeVersion<199||!snapshot.processId||snapshot.hostRequestedInterval==reportingRefreshSeconds.load())return;
    MCBridgeClient client;std::wstring diagnostic;mcbridge::Status state{};std::string reply;
    if(client.ConnectToProcess(100,snapshot.processId,diagnostic))
        client.Request(mcbridge::Command::SetHostRefreshInterval,std::to_string(reportingRefreshSeconds.load()),state,reply,diagnostic);
}

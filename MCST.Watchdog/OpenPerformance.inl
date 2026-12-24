// Included within TradingPerformance.cpp; worker state is guarded, UI state stays on the UI thread.
TrackerStatusSnapshot openLatest;
TrackerBridgeSection openLatestOrders;
std::wstring openCaptured, openCollectionError;
mcst::OpenPositionContinuity openContinuity;
ULONGLONG openReadTick=0;
bool OpenReadExpired(){
    const auto tick=GetTickCount64();std::int64_t captured=0,current=0;
    return !openContinuity.observed||tick<openReadTick||tick-openReadTick>60000||
        !mcst::PerformanceMinute(openCaptured,captured)||!mcst::PerformanceMinute(now(),current)||current<captured||current-captured>1;
}
void ObserveOpenPositionRead(const TrackerStatusSnapshot& snapshot) {
    const auto& section=snapshot.openPositions;
    const bool authorized=section.ok&&section.sehFailures==0&&
        (section.expectedColumns==0||section.expectedColumns==8)&&
        (!section.present||section.declaredRows==section.rows.size())&&
        snapshot.trackerCompatibilityProfile.find(L"ISOLATED TEST ONLY")==std::wstring::npos&&
        section.diagnostic.find(L"UI Automation:")!=0;
    openContinuity.Observe(section.rows,authorized,snapshot.accounts.rows,snapshot.accounts.ok,
        snapshot.processId,snapshot.capturedUtc,openCaptured,GetTickCount64());
}
// Bounded transition log for live troubleshooting; does not drive UI state.
std::wstring openReadDiagnosticKey;
void LogOpenPositionRead(const TrackerStatusSnapshot& snapshot) noexcept {
    try {
        std::size_t held=0;for(const auto& item:openContinuity.positions)if(item.second.stale)++held;
        auto detail=snapshot.openPositions.diagnostic;
        for(auto& c:detail)if(c==L'\r'||c==L'\n')c=L' ';
        const auto key=std::to_wstring(snapshot.processId)+L"|"+std::to_wstring(snapshot.openPositions.ok)+L"|"+
            std::to_wstring(openContinuity.accepted)+L"|"+std::to_wstring(snapshot.openPositions.rows.size())+L"|"+
            std::to_wstring(held)+L"|"+openContinuity.reason+L"|"+detail;
        if(key==openReadDiagnosticKey)return;
        const auto directory=std::filesystem::path(GetApplicationDirectory())/L"TradingData";
        std::filesystem::create_directories(directory);
        const auto path=directory/L"OpenPositionReads.log";
        if(std::filesystem::exists(path)&&std::filesystem::file_size(path)>=256*1024) {
            const auto prior=directory/L"OpenPositionReads.previous.log";
            if(std::filesystem::exists(prior))std::filesystem::remove(prior);
            std::filesystem::rename(path,prior);
        }
        const auto line=openCaptured+L" | pid|read_ok|accepted|rows|held|reason|diagnostic: "+key+L" | source="+snapshot.capturedUtc+L"\r\n";
        const int length=static_cast<int>(line.size());
        const int count=WideCharToMultiByte(CP_UTF8,0,line.data(),length,nullptr,0,nullptr,nullptr);
        if(count<=0)return;
        std::string bytes(static_cast<std::size_t>(count),'\0');
        if(WideCharToMultiByte(CP_UTF8,0,line.data(),length,bytes.data(),count,nullptr,nullptr)!=count)return;
        std::ofstream output(path,std::ios::binary|std::ios::app);output.write(bytes.data(),count);
        if(output)openReadDiagnosticKey=key;
    } catch(...) {} // Diagnostics cannot interrupt monitoring or collection.
}
using OpenSeries = mcst::PerformanceSeries;
struct KnownOpenView {mcst::OpenPerformanceData view;std::wstring confirmed;};
std::map<OpenSeries,KnownOpenView> openKnownViews;
bool OpenAccountReady(const OpenSeries& scope) {
    return !OpenReadExpired()&&openContinuity.Ready(scope.profile,scope.account);
}
TrackerStatusSnapshot ReportCurrencySnapshot(TrackerStatusSnapshot snapshot)
{
    for (auto& row : snapshot.openPositions.rows)
        if (row.size() >= 8) row[6] = mcst::NormalizeReportedCurrencySymbols(row[6]);
    for (auto& row : snapshot.accounts.rows)
        if (row.size() >= 4)
            for (std::size_t column = 2; column < (std::min)(row.size(), std::size_t{5}); ++column)
                row[column] = mcst::NormalizeReportedCurrencySymbols(row[column]);
    // Position History is kept raw for its persistent event identity. Its
    // eight-column P/L is at index 7, not 8. Normalize copies after DB reads.
    return snapshot;
}

#include "StrategyStopLogs.inl"
mcst::InstrumentTermsMap OpenTerms(const TrackerStatusSnapshot& snapshot)
{
    mcst::InstrumentTermsMap result;
    for (const auto& row : snapshot.openPositions.rows) {
        if (row.size() < 8) continue;
        const auto stored = LoadPerformanceInstrumentTerms(row[0], row[1], row[2]);
        long double value = 0;
        if (stored.first.size() == 3 && mcst::PerformanceNumber(stored.second, value) && value > 0)
            result[{row[0], row[1], row[2]}] = {stored.first, value};
        else {
            mcst::AutomaticInstrument item;
            if (mcst::ResolveAutomaticInstrument(snapshot.automaticInstruments, row[2], GetTickCount64(), item))
                result[{row[0], row[1], row[2]}] = {item.currency, item.pointValue};
        }
    }
    return result;
}
std::vector<OpenSeries> OpenSeriesList(const TrackerStatusSnapshot& original)
{
    const auto snapshot = ReportCurrencySnapshot(original);
    std::set<OpenSeries> found;
    for (const auto& row : snapshot.openPositions.rows) {
        if (row.size() < 8) continue;
        std::wstring currency; std::int64_t amount = 0;
        if (!mcst::ParseReportedMoney(row[6], currency, amount)) {
            // Price currency is not evidence of the Tracker reporting currency.
            currency.clear();
        }
        found.insert({row[0], row[1], currency});
    }
    for (const auto& row : snapshot.accounts.rows) {
        if (row.size() < 4) continue;
        std::wstring currency; std::int64_t amount = 0;
        mcst::ParseReportedMoney(row[3], currency, amount); found.insert({row[0], row[1], currency});
    }
    return {found.begin(), found.end()};
}
// Display-only merge. Old numbers stay visible with explicit provenance;
// only raw, confirmed observations are eligible for durable sample storage.
mcst::OpenPerformanceData NativeDisplayOpenView(const OpenSeries& scope) {
    mcst::OpenPerformanceData view;view.series=scope;
    if(!OpenReadExpired())view=BuildOpenViewWithLogs(openLatest,openLatestOrders,OpenTerms(openLatest),scope);
    view.displayStale=!OpenAccountReady(scope);
    const auto known=openKnownViews.find(scope);
    const auto oldPosition=[&](const mcst::PositionPerformance& p)->const mcst::PositionPerformance* {
        if(known!=openKnownViews.end())for(const auto& old:known->second.view.positions)
            if(old.key==p.key&&old.direction==p.direction)return &old;
        return nullptr;
    };
    const auto markStale=[&](mcst::PositionPerformance& p,const std::wstring& stamp){
        p.stale=true;p.staleCurrentKnown=p.currentKnown;p.lastConfirmed=stamp;
        p.stopStatus=L"STALE - last confirmed "+stamp+L"; values are last known, not a new observation";
        view.displayStale=true;
        if(view.lastConfirmed.empty()||stamp<view.lastConfirmed)view.lastConfirmed=stamp;
    };
    for(auto& p:view.positions)if(!p.currentKnown) {
        if(const auto* old=oldPosition(p)) {
            p.current=old->current;p.currentKnown=old->currentKnown;
            if(p.currency.empty())p.currency=old->currency;
            if(!p.stopKnown&&old->stopKnown){p.stop=old->stop;p.stopKnown=true;p.stopPriceText=old->stopPriceText;}
            markStale(p,known->second.confirmed);
        }
    }
    for(const auto& item:openContinuity.positions) {
        const auto& retained=item.second;
        if((!retained.stale&&!OpenReadExpired())||retained.row[0]!=scope.profile||retained.row[1]!=scope.account)continue;
        auto p=mcst::ReadPositionPerformance(retained.row);
        if(const auto* old=oldPosition(p))p=*old;
        if(!p.currency.empty()&&p.currency!=scope.currency)continue;
        markStale(p,known!=openKnownViews.end()?known->second.confirmed:retained.confirmed);
        view.positions.push_back(std::move(p));
    }
    if(view.displayStale) {
        view.current={};view.stop={};
        for(const auto& p:view.positions) {
            if(p.currentKnown)view.current.Add(p.current);else ++view.current.missing;
            if(p.stopKnown)view.stop.Add(p.stop);else ++view.stop.missing;
        }
        const bool sameMembers=known!=openKnownViews.end()&&view.positions.size()==known->second.view.positions.size()&&
            std::all_of(view.positions.begin(),view.positions.end(),[&](const auto& p){return oldPosition(p)!=nullptr;});
        if(sameMembers) {
            if(!view.current.Complete())view.current=known->second.view.current;
            if(!view.stop.Complete())view.stop=known->second.view.stop;
            if(view.lastConfirmed.empty())view.lastConfirmed=known->second.confirmed;
        }
    }
    mcst::SortPositionReports(view.positions);return view;
}
mcst::OpenPerformanceData DisplayOpenView(const OpenSeries& scope) {
    EnsureReportingSettings();
    if(reportingTarget.empty()||scope.currency!=reportingTarget)return NativeDisplayOpenView(scope);
    mcst::OpenPerformanceData output;output.series=scope;
    std::set<std::wstring> sources;
    for(const auto& item:OpenSeriesList(openLatest))if(item.profile==scope.profile&&item.account==scope.account)sources.insert(item.currency);
    for(const auto& item:openKnownViews)if(item.first.profile==scope.profile&&item.first.account==scope.account)sources.insert(item.first.currency);
    for(const auto& retained:openContinuity.positions)if(retained.second.row[0]==scope.profile&&retained.second.row[1]==scope.account)sources.insert(mcst::ReadPositionPerformance(retained.second.row).currency);
    for(const auto& source:sources) {
        auto native=NativeDisplayOpenView({scope.profile,scope.account,source});
        output.displayStale=output.displayStale||native.displayStale;
        if(!native.lastConfirmed.empty()&&(output.lastConfirmed.empty()||native.lastConfirmed<output.lastConfirmed))output.lastConfirmed=native.lastConfirmed;
        for(auto position:native.positions) {
            const auto originalUnit=position.currency;const auto originalCurrent=position.current;
            bool staleCurrent=false,staleStop=false;std::int64_t current=0,stop=0;
            const bool currentOk=position.currentKnown&&ConvertReportAmount(position.current,originalUnit,L"",current,staleCurrent);
            const bool stopOk=position.stopKnown&&ConvertReportAmount(position.stop,originalUnit,L"",stop,staleStop);
            if(currentOk){position.current=current;output.current.Add(current);}else ++output.current.missing;
            if(stopOk){position.stop=stop;output.stop.Add(stop);}else ++output.stop.missing;
            if(currentOk||stopOk) {
                if(originalUnit!=reportingTarget){
                    const auto quote=LookupReportingRate(originalUnit,reportingTarget,L"");
                    position.stopStatus+=L" | Original P/L: "+mcst::ReportedMoneyText(originalCurrent)+L" "+originalUnit+L" | ECB reference "+quote.reference;
                }
                position.currency=reportingTarget;
                // A failed component must not be relabelled as converted money.
                position.currentKnown=currentOk;position.stopKnown=stopOk;
            } else position.stopStatus+=L" | FX missing; source values retained and excluded from target totals";
            if(staleCurrent||staleStop){position.stale=true;output.displayStale=true;position.stopStatus+=L" | STALE FX: last known rate";}
            output.positions.push_back(std::move(position));
        }
        if(native.positions.empty()&&native.current.Complete()&&native.current.cents==0)output.current.Add(0);
        if(native.positions.empty()&&native.stop.Complete()&&native.stop.cents==0)output.stop.Add(0);
    }
    mcst::SortPositionReports(output.positions);return output;
}
// Account discovery is deliberately independent of current open positions.
// A known account can be selectable even with no current positions or currency.
std::set<OpenSeries> ObservedPerformanceScopes(const TrackerStatusSnapshot& snapshot,const TrackerBridgeSection& orders)
{
    std::set<OpenSeries> found;
    if(snapshot.trackerCompatibilityProfile.find(L"ISOLATED TEST ONLY")!=std::wstring::npos)return found;
    std::map<std::pair<std::wstring,std::wstring>,std::wstring> currencyCache;
    const auto add=[&](const std::wstring& profile,const std::wstring& account,const std::wstring& money){
        if(profile.empty()||account.empty())return;
        std::wstring currency;std::int64_t amount=0;
        const auto key=std::make_pair(profile,account);auto it=currencyCache.find(key);if(it==currencyCache.end())it=currencyCache.emplace(key,LoadPerformanceReportCurrency(profile,account)).first;
        const auto& configured=it->second;
        if(!mcst::ParseReportedMoney(mcst::NormalizeReportedCurrencySymbols(money),currency,amount))currency.clear();
        if(currency.empty())currency=configured;
        found.insert({profile,account,currency});
    };
    if(snapshot.openPositions.ok)for(const auto& r:snapshot.openPositions.rows)if(r.size()>=8)add(r[0],r[1],r[6]);
    if(snapshot.accounts.ok)for(const auto& r:snapshot.accounts.rows)if(r.size()>=4)add(r[0],r[1],r[3]);
    if(snapshot.positionHistory.ok)for(const auto& r:snapshot.positionHistory.rows)if(r.size()>=8)add(r[1],r[2],r[7]);
    if(orders.ok)for(const auto& r:orders.rows)if(r.size()>=3&&!r[0].empty()&&!r[1].empty()){
        const bool known=std::any_of(found.begin(),found.end(),[&](const OpenSeries& item){return item.profile==r[0]&&item.account==r[1];});
        if(!known)add(r[0],r[1],L"");
    }
    return found;
}
std::vector<OpenSeries> PerformanceScopeChoices(const TrackerStatusSnapshot& snapshot)
{
    auto found=ObservedPerformanceScopes(snapshot,openLatestOrders);
    for(const auto& item:openContinuity.positions) {
        const auto position=mcst::ReadPositionPerformance(item.second.row);
        found.insert({item.second.row[0],item.second.row[1],position.currency});
    }
    std::map<std::pair<std::wstring,std::wstring>,std::wstring> currencyCache;
    const auto add=[&](const std::wstring& profile,const std::wstring& account,const std::wstring& money){
        if(profile.empty()||account.empty())return;
        std::wstring currency;std::int64_t amount=0;
        const auto key=std::make_pair(profile,account);auto it=currencyCache.find(key);if(it==currencyCache.end())it=currencyCache.emplace(key,LoadPerformanceReportCurrency(profile,account)).first;
        const auto& configured=it->second;
        if(!mcst::ParseReportedMoney(mcst::NormalizeReportedCurrencySymbols(money),currency,amount))currency.clear();
        if(currency.empty())currency=configured;
        found.insert({profile,account,currency});
    };
    try {
        DB db;
        for(const auto& r:db.query("SELECT DISTINCT profile,account,currency FROM performance_samples",3))if(!r[0].empty()&&!r[1].empty())found.insert({r[0],r[1],r[2]});
        for(const auto& r:db.query("SELECT DISTINCT profile,account,pl FROM history",3))add(r[0],r[1],r[2]);
        for(const auto& r:db.query("SELECT DISTINCT profile,account,equity FROM monthly_latest",3))add(r[0],r[1],r[2]);
        for(const auto& r:db.query("SELECT DISTINCT profile,account,currency FROM performance_scope_catalog",3))if(!r[0].empty()&&!r[1].empty())found.insert({r[0],r[1],r[2].empty()?LoadPerformanceReportCurrency(r[0],r[1]):r[2]});
    }catch(...){}
    for(const auto& item:openKnownViews)found.insert(item.first);
    // Do not offer a redundant unknown-currency row if a known series exists.
    for(auto it=found.begin();it!=found.end();){if(it->currency.empty()&&std::any_of(found.begin(),found.end(),[&](const OpenSeries& other){return other.profile==it->profile&&other.account==it->account&&!other.currency.empty();}))it=found.erase(it);else ++it;}
    EnsureReportingSettings();
    if(!reportingTarget.empty()) {
        std::set<OpenSeries> converted;
        for(const auto& item:found)converted.insert({item.profile,item.account,reportingTarget});
        return {converted.begin(),converted.end()};
    }
    return {found.begin(),found.end()};
}
// Account summaries retain every reported currency. Stored open samples are
// chart observations only; current cards use the same live read as Open Positions.
using AccountSummary = std::array<mcst::MoneyGroups,4>; // realized, combined, stop, open
AccountSummary BuildAccountSummary(const mcst::PerformanceRows& rows,const OpenSeries& scope,
    const std::wstring& from,const std::wstring& to) {
    AccountSummary result;
    result[0]=ReportingRealizedGroups(rows,scope,from,to);
    const auto stamp=now();
    if(from>stamp.substr(0,10)||to<stamp.substr(0,10))return result;
    if(!reportingTarget.empty()) {
        const auto view=DisplayOpenView({scope.profile,scope.account,reportingTarget});
        // Every still-unconverted component keeps its own currency. Do not lose
        // foreign realized P/L when adding open P/L in the selected target.
        auto combined=result[0];
        mcst::MoneyGroups openParts,stopParts;
        for(const auto& position:view.positions) {
            const auto unit=position.currency.empty()?reportingTarget:position.currency;
            if(position.currentKnown&&!position.currency.empty())openParts[unit].Add(position.current);
            else ++openParts[unit].missing;
            if(position.stopKnown&&!position.currency.empty())stopParts[unit].Add(position.stop);
            else ++stopParts[unit].missing;
        }
        if(view.positions.empty()) {
            openParts[reportingTarget]=view.current;
            stopParts[reportingTarget]=view.stop;
        }
        for(const auto& part:openParts) {
            auto& total=combined[part.first];
            if(part.second.Available())total.Add(part.second.cents);
            total.missing+=part.second.missing;
            total.overflow=total.overflow||part.second.overflow;
        }
        // No known open amount is an unavailable read, not a confirmed zero.
        if(openParts.empty())++combined[reportingTarget].missing;
        result[1]=std::move(combined);result[3]=std::move(openParts);result[2]=result[0];
        for(const auto& part:stopParts) {
            if(!part.second.Complete()){result[2][part.first]={};++result[2][part.first].missing;continue;}
            const auto realized=result[0].find(part.first);
            if(realized!=result[0].end())result[2][part.first]=realized->second;
            result[2][part.first].Add(part.second.cents);
        }
        return result;
    }
    const auto live=OpenSeriesList(openLatest);
    std::set<std::wstring> currencies;
    for(const auto& item:result[0])if(!item.first.empty())currencies.insert(item.first);
    for(const auto& item:live)if(item.profile==scope.profile&&item.account==scope.account&&!item.currency.empty())currencies.insert(item.currency);
    for(const auto& item:openKnownViews)if(item.first.profile==scope.profile&&item.first.account==scope.account&&!item.first.currency.empty())currencies.insert(item.first.currency);
    if(!reportingTarget.empty()){currencies.clear();currencies.insert(reportingTarget);}
    for(const auto& currency:currencies) {
        auto view=DisplayOpenView({scope.profile,scope.account,currency});
        result[3][currency]=view.current;
        for(int curve=1;curve<=2;++curve) {
            auto total=result[0].find(currency);
            const auto& extra=curve==1?view.current:view.stop;
            // No native closed evidence means unavailable, never an invented zero.
            if(total!=result[0].end()&&extra.Complete()) {
                result[curve][currency]=total->second;
                result[curve][currency].Add(extra.cents);
            } else ++result[curve][currency].missing;
        }
    }
    return result;
}
#include "StopResearch.inl"
void CollectOpenSnapshot(const TrackerStatusSnapshot& snapshot, const TrackerBridgeSection& orders)
{
    const auto logSettings = LoadStrategyStopLogSettings();
    const auto logData = ReadStrategyStopFiles(snapshot, logSettings);
    std::lock_guard<std::mutex> lock(guard);
    openLogSettings = logSettings; openStrategyLogs = logData;
    openLatest = snapshot; openLatestOrders = orders; openCaptured = now(); openCollectionError.clear();
    openReadTick=GetTickCount64();ObserveOpenPositionRead(snapshot);LogOpenPositionRead(snapshot);
    CollectStopResearch(snapshot,orders);
    if(!openContinuity.accepted) {
        openLatest.openPositions.ok=false;
        openLatest.openPositions.diagnostic=openContinuity.reason+L" | "+snapshot.openPositions.diagnostic;
    }
    try {
        DB db;
        // Catalog only: never generate a P/L sample for a historical or order-only account.
        for(const auto& scope:ObservedPerformanceScopes(snapshot,orders))
            db.insert("INSERT OR IGNORE INTO performance_scope_catalog VALUES(?,?,?)",{scope.profile,scope.account,scope.currency});
        if (!openContinuity.accepted) return;
        ++historyStorageRevision;
        const auto terms = OpenTerms(snapshot);
        const auto today = openCaptured.substr(0, 10), month = today.substr(0, 7) + L"-01";
        auto rows = db.query("SELECT profile,account,day,stamp,instrument,position,quantity,price,pl FROM history WHERE day>=? AND day<=? ORDER BY day,stamp", 9, {month, today});
        NormalizeHistoryMoney(rows,false);
        auto observedSeries=OpenSeriesList(snapshot);
        for(const auto& item:openKnownViews)if(std::find(observedSeries.begin(),observedSeries.end(),item.first)==observedSeries.end())observedSeries.push_back(item.first);
        for (const auto& series : observedSeries) {
            if (series.currency.empty()||!OpenAccountReady(series)) continue;
            const auto view = BuildOpenViewWithLogs(snapshot, orders, terms, series);
            if(view.current.Complete())openKnownViews[series]={view,openCaptured};
            const auto realized = mcst::ReportedPerformanceRange(rows, series, month, today);
            // One durable sample per minute and scope. No historical curve is invented on first launch.
            db.insert("INSERT OR REPLACE INTO performance_samples VALUES(?,?,?,?,?,?,?,?)",
                {series.profile, series.account, series.currency, openCaptured.substr(0, 16),
                 view.current.Complete() ? mcst::ReportedMoneyText(view.current.cents) : L"",
                 view.stop.Complete() ? mcst::ReportedMoneyText(view.stop.cents) : L"",
                 realized.Complete() ? mcst::ReportedMoneyText(realized.cents) : L"", snapshot.capturedUtc});
        }
    } catch (const std::exception& error) {
        const std::string message = error.what();
        openCollectionError = L"Snapshot storage failed: " + std::wstring(message.begin(), message.end());
    }
}
constexpr int kOpenSeries = 301, kOpenPeriod = 302, kOpenFrom = 303, kOpenTo = 304, kOpenRefresh = 305;
constexpr int kOpenPrevious = 306, kOpenNext = 307, kOpenTable = 308, kOpenTerms = 309, kOpenLogSettings = 310, kOpenPrint = 311, kOpenCurrency = 312;
constexpr UINT_PTR kOpenTimer = 2039;
HWND openWindow = nullptr;
HFONT openBody = nullptr, openHeading = nullptr, openNumber = nullptr;
int openScroll = 0, openHeight = 1310, openWheel = 0;
int openTableExtra=0;
void LayoutOpenPanel(HWND h);
std::size_t openPage = 0;
OpenPerformancePreferences openPreferences;
std::vector<OpenSeries> openChoices;
OpenSeries openSelection;
mcst::MoneyGroups openCombinedGroups;
mcst::OpenPerformanceData openView;
mcst::MoneyGroups openDayGroups, openMonthGroups;
mcst::HistoryPeriod openHistory;
OpenSeries openHistoryScope;
bool openHistoryPeak=false,openHistoryDrawdown=false;
std::wstring openHistoryKey;
ULONGLONG openHistoryLoadTick=0;
std::wstring openStatus = L"Waiting for first Tracker snapshot", openStamp;
std::vector<std::array<std::wstring, 8>> openTableRows;
std::vector<std::wstring> openProtectionDetails;
bool openSaveFailed = false, openHistoryDirty = false;

int OpenScale(HWND windowHandle, int value) { return MonthlyScale(windowHandle, value); }
std::wstring OpenAmount(const mcst::PerformanceAmount& amount, const std::wstring& currency)
{
    if (!amount.Available()) return L"Unavailable";
    return SignedMonthlyMoney(amount.cents) + L" " + currency + (amount.missing ? L" *" : L"");
}
std::wstring GroupAmount(const mcst::MoneyGroups::value_type& g) {
    return g.first.empty() ? mcst::DisplayMoneyText(0) : !g.second.Available()?L"Unavailable "+g.first:OpenAmount(g.second,g.first);
}
std::wstring GroupText(const mcst::MoneyGroups& groups) {
    std::wstring result;
    for(const auto& g:groups){
        if(!result.empty())result+=L" / ";
        result+=GroupAmount(g);
    }
    return result.empty()?L"Unavailable":result;
}
void SaveOpenView()
{
    openPreferences.profile = openSelection.profile; openPreferences.account = openSelection.account;
    openPreferences.currency = openSelection.currency;
    if (openWindow && !openHistoryDirty) {
        const auto from = text(openWindow, kOpenFrom), to = text(openWindow, kOpenTo);
        if (mcst::ChartIsoDate(from) && mcst::ChartIsoDate(to) && from <= to) {
            openPreferences.from = from; openPreferences.to = to;
        }
    }
    openSaveFailed = !SaveOpenPerformancePreferences(openPreferences);
}
void RefreshOpenView(HWND h, bool rebuildChoices, bool forceHistory=true)
{
    std::lock_guard<std::mutex> lock(guard);
    if (rebuildChoices) {
        auto choices = PerformanceScopeChoices(openLatest);
        std::sort(choices.begin(),choices.end()); choices.erase(std::unique(choices.begin(),choices.end()),choices.end());
        if (!(choices == openChoices)) {
            openChoices = choices;
            SendDlgItemMessageW(h, kOpenSeries, CB_RESETCONTENT, 0, 0);
            for (const auto& choice : openChoices) {
                const auto label = choice.profile + L" / " + choice.account + L" / " + (choice.currency.empty() ? L"Unknown currency" : choice.currency);
                SendDlgItemMessageW(h, kOpenSeries, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label.c_str()));
            }
            const auto existing = std::find(openChoices.begin(), openChoices.end(), openSelection);
            if (existing != openChoices.end()) SendDlgItemMessageW(h, kOpenSeries, CB_SETCURSEL, static_cast<WPARAM>(existing - openChoices.begin()), 0);
            else if (openSelection.profile.empty() && !openChoices.empty()) {
                openSelection = openChoices.front(); SendDlgItemMessageW(h, kOpenSeries, CB_SETCURSEL, 0, 0);
            }
        }
    }
    if (std::find(openChoices.begin(), openChoices.end(), openSelection) == openChoices.end()) {
        std::vector<OpenSeries> replacements;
        for (const auto& choice : openChoices)
            if (choice.profile == openSelection.profile && choice.account == openSelection.account && !choice.currency.empty()) replacements.push_back(choice);
        if(replacements.empty() && openChoices.size()==1 && !openChoices.front().currency.empty())
            replacements.push_back(openChoices.front());
        if (replacements.size() == 1) {
            openSelection = replacements.front();
            SendDlgItemMessageW(h, kOpenSeries, CB_SETCURSEL,
                static_cast<WPARAM>(std::find(openChoices.begin(), openChoices.end(), openSelection) - openChoices.begin()), 0);
        }
    }
    openStamp = openCaptured;
    openView=DisplayOpenView(openSelection);
    openStatus = openCaptured.empty() ? L"Loading Tracker positions..." : openLatest.openPositions.ok ? L"Updated " + openCaptured : L"POSITIONS UNAVAILABLE: " + openLatest.openPositions.diagnostic;
    if(requestStopSample.load()) openStatus += L" | Bridge sample requested";
    else if(!openLatestOrders.stopSample.empty() && GetTickCount64()-openLatestOrders.stopSampleTick<90000)
        openStatus += L" | Bridge: 25000 slots, " + std::to_wstring((GetTickCount64()-openLatestOrders.stopSampleTick)/1000) + L"s old, unverified";
    else openStatus += L" | Orders unavailable: check Bridge V198 / Refresh";
    if(openLogSettings.enabled) openStatus += L" | " + openStrategyLogs.diagnostic;
    openStatus += L" | "+FxReportNote();
    if (!openCollectionError.empty()) openStatus += L" | " + openCollectionError;
    if (openSaveFailed) openStatus += L" | Could not save preferences.";
    const bool selectionPresent = std::find(openChoices.begin(), openChoices.end(), openSelection) != openChoices.end();
    const auto liveScopes = OpenSeriesList(openLatest);
    if (std::none_of(liveScopes.begin(),liveScopes.end(),[&](const auto& scope){return scope.profile==openSelection.profile&&scope.account==openSelection.account;})) {
        openStatus += L" | Live data unavailable for selected account.";
    }
    if (!selectionPresent || openSelection.currency.empty()) {
        openView.current = {}; openView.stop = {};
        openStatus += L" | P/L currency unresolved: native reporting currency is missing; instrument price currency cannot establish it.";
    }
    if(openView.displayStale) {
        openStatus=(openView.lastConfirmed.empty()?L"POSITION READ UNCONFIRMED - awaiting data. ":
            L"STALE VALUES - showing last known P/L; last confirmed "+openView.lastConfirmed+L". ")+openStatus;
    }
    openStatus += L" | Instrument terms available: " + std::to_wstring(OpenTerms(openLatest).size())
        + L"; FX source: ECB (Legacy MC historical dates retained)";
    openDayGroups.clear(); openMonthGroups.clear(); openCombinedGroups.clear();
    try {
        DB db;
        const auto today = now().substr(0, 10), month = today.substr(0, 7) + L"-01";
        auto history = db.query("SELECT profile,account,day,stamp,instrument,position,quantity,price,pl FROM history WHERE day>=? AND day<=? AND profile=? AND account=? ORDER BY day,stamp", 9,
            {month, today, openSelection.profile, openSelection.account});
        NormalizeHistoryMoney(history);
        openMonthGroups=ReportingRealizedGroups(history,openSelection,month,today);
        openCombinedGroups=BuildAccountSummary(history,openSelection,month,today)[1];
        openDayGroups=ReportingRealizedGroups(history,openSelection,today,today,
            openMonthGroups.size()==1 ? openMonthGroups.begin()->first : L"");
        auto from = openPreferences.period == 0 ? today : openPreferences.period == 1 ? month : openPreferences.from;
        auto to = openPreferences.period == 2 ? openPreferences.to : today;
        openHistoryScope=openSelection;openHistoryPeak=false;openHistoryDrawdown=false;
        // Both calendar-month modes use the same persistent history scope and
        // curve options. Only the time range differs: MTD is always this month.
        // The live positions table remains independently selectable.
        if(openPreferences.period==1||openPreferences.period==3) {
            const auto prefs=ActiveHistoryPreferences();
            openHistoryScope=ResolveHistoryScope(openChoices,PreferredHistoryScope(prefs));
            openHistoryPeak=prefs.peak;openHistoryDrawdown=prefs.drawdown;
            if(openPreferences.period==3) {
                const int year=prefs.year>=1000?prefs.year:std::stoi(today.substr(0,4));
                const int selectedMonth=prefs.month>=1?prefs.month:std::stoi(today.substr(5,2));
                from=date(year,selectedMonth,1);
            }
            to=from;
        }
        // A current-month view has exactly the same interval and observations
        // as the corresponding monthly Performance History chart.
        const auto end=openPreferences.period==3?HistoryNextMonth(from):openPreferences.period==1?HistoryNextMonth(month):HistoryNextDay(to);
        if(mcst::ChartIsoDate(from)&&mcst::ChartIsoDate(to)&&from<=to&&!end.empty()) {
            const auto key=raw({openHistoryScope.profile,openHistoryScope.account,openHistoryScope.currency,from,end,openCaptured.substr(0,16),std::to_wstring(reportingRevision)});
            const auto tick=GetTickCount64();
            // Avoid re-reading an entire month's minute samples every five seconds.
            if(forceHistory||key!=openHistoryKey||tick-openHistoryLoadTick>=60000) {
                openHistory=ReadOpenHistory(db,openHistoryScope,from,end,forceHistory);
                openHistoryKey=key;openHistoryLoadTick=tick;
            }
            if(openHistory.excluded)openStatus+=L" | Partial history: "+std::to_wstring(openHistory.excluded)+L" excluded events.";
            if(openHistory.foreignClosed)openStatus+=L" | "+HistoryForeignNote(openHistory);
        } else {
            openHistory={};openHistoryKey.clear();openStatus+=L" | Enter a valid custom date range (YYYY-MM-DD).";
        }
    } catch (const std::exception&) { openHistory={};openHistoryKey.clear();openStatus += L" | Stored history unavailable."; }
    openTableRows.clear();
    openProtectionDetails.clear();
    for (const auto& position : openView.positions) {
        auto protection=position.stopStatus;
        if(!position.stopPrices.empty() && protection.find(position.stopPrices)==0)
            protection.replace(0,position.stopPrices.size(),mcst::ReportPositionStop(position));
        const auto observation=mcst::ObserveStopProtection(position,openLatestOrders.rows,
            !OpenReadExpired() && openContinuity.accepted && openLatestOrders.ok);
        openProtectionDetails.push_back(observation.status+L" | "+observation.detail+L" | Scenario: "+protection);
        if(position.stopKnown) {
            if(position.logStop) protection=L"Log estimate";
            else if(position.stopSource==L"Bridge sample") protection=L"Bridge estimate / unverified";
            else protection=L"Orders / full quantity";
        } else if(protection.size()>48) protection=protection.substr(0,45)+L"...";
        protection=observation.status+L" | "+observation.detail;
        openTableRows.push_back({position.instrument+(position.stale?L" (stale)":L""), position.side.empty() ? L"Unknown" : position.side,
            mcst::ReportQuantityText(position.quantityText), mcst::ReportPositionEntry(position),
            position.currentKnown ? SignedMonthlyMoney(position.current)+(LoadReportingCurrency().empty()?L"":L" "+position.currency) : L"Unavailable",
            position.stopKnown ? SignedMonthlyMoney(position.stop)+(LoadReportingCurrency().empty()?L"":L" "+position.currency) + (position.logStop ? L" (log)" : position.stopSource==L"Bridge sample" ? L" est." : L"") : L"Unavailable", mcst::ReportPositionStop(position), protection});
    }
    ListView_SetItemCountEx(GetDlgItem(h, kOpenTable), static_cast<int>(openTableRows.size()), 0);
    const int extra=24*(std::max)(0,static_cast<int>((std::min)(openTableRows.size(),std::size_t{20}))-6);
    if(extra!=openTableExtra){openTableExtra=extra;LayoutOpenPanel(h);}
    openPage = (std::min)(openPage, openView.positions.empty() ? std::size_t{0} : (openView.positions.size() - 1) / mcst::kPositionChartPageSize);
    EnableWindow(GetDlgItem(h, kOpenPrevious), openPage > 0);
    EnableWindow(GetDlgItem(h, kOpenNext), (openPage + 1) * mcst::kPositionChartPageSize < openView.positions.size());
    InvalidateRect(h, nullptr, FALSE);
    InvalidateRect(GetDlgItem(h, kOpenTable), nullptr, FALSE);
}
void LayoutOpenPanel(HWND h)
{
    RECT client{}; GetClientRect(h, &client);
    const int dpi = MonthlyDpi(h);
    const auto px = [dpi](int value) { return MulDiv(value, dpi, 96); };
    openHeight = px(1340+openTableExtra);
    openScroll = (std::max)(0, (std::min)(openScroll, openHeight - static_cast<int>(client.bottom)));
    SCROLLINFO info{}; info.cbSize = sizeof(info); info.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
    info.nMax = openHeight - 1; info.nPage = static_cast<UINT>((std::max)(0, static_cast<int>(client.bottom))); info.nPos = openScroll;
    SetScrollInfo(h, SB_VERT, &info, TRUE);
    GetClientRect(h, &client);
    const int width = MulDiv(static_cast<int>(client.right), 96, dpi);
    const auto move = [&](int id, int x, int y, int w, int height) {
        MoveWindow(GetDlgItem(h, id), px(x), px(y+(y>=930?openTableExtra:0)) - openScroll, px((std::max)(1, w)), px(height), FALSE);
    };
    move(kOpenCurrency, width - 352, 12, 144, 28);
    move(kOpenPrint, width - 196, 12, 180, 28);
    move(kOpenSeries, 16, 56, width - 492, 260); move(kOpenRefresh, width - 464, 56, 92, 28);
    move(kOpenTerms, width - 360, 56, 204, 28); move(kOpenLogSettings, width - 144, 56, 128, 28);
    move(kOpenPrevious, width - 246, 422, 110, 26); move(kOpenNext, width - 126, 422, 110, 26);
    move(kOpenTable, 16, 733, width - 32, 180+openTableExtra);
    const int fractions[] = {12, 7, 6, 12, 10, 10, 14, 29};
    for (int i = 0; i < 8; ++i) ListView_SetColumnWidth(GetDlgItem(h, kOpenTable), i, px(width - 54) * fractions[i] / 100);
    move(kOpenPeriod, 16, 966, 170, 180);
    move(kOpenFrom, 196, 966, 124, 26); move(kOpenTo, 330, 966, 124, 26);
    const bool custom=openPreferences.period==2;
    ShowWindow(GetDlgItem(h,kOpenFrom),custom?SW_SHOW:SW_HIDE);
    ShowWindow(GetDlgItem(h,kOpenTo),custom?SW_SHOW:SW_HIDE);
    EnableWindow(GetDlgItem(h, kOpenFrom), openPreferences.period == 2);
    EnableWindow(GetDlgItem(h, kOpenTo), openPreferences.period == 2);
    RedrawWindow(h, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}
void OpenText(HDC dc, std::wstring value, RECT bounds, HFONT font, COLORREF color, UINT flags = DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS)
{
    const auto previousFont = SelectObject(dc, font);
    const auto previousColor = SetTextColor(dc, color);
    DrawTextW(dc, value.c_str(), static_cast<int>(value.size()), &bounds, flags);
    SetTextColor(dc, previousColor); SelectObject(dc, previousFont);
}
COLORREF OpenSign(std::int64_t value) { return value < 0 ? RGB(176, 59, 53) : value > 0 ? RGB(36, 117, 68) : RGB(31, 45, 65); }
void OpenFill(HDC dc, RECT bounds, COLORREF color)
{
    const auto brush = CreateSolidBrush(color); FillRect(dc, &bounds, brush); DeleteObject(brush);
}
void OpenGroove(HDC dc, RECT area)
{
    const int edge = (std::max)(1, static_cast<int>(area.bottom - area.top) / 8);
    OpenFill(dc, area, RGB(214, 218, 223));
    OpenFill(dc, RECT{area.left, area.top, area.right, area.top + edge}, RGB(139, 146, 154));
    OpenFill(dc, RECT{area.left, area.top + edge, area.right, area.top + 2 * edge}, RGB(178, 184, 191));
    OpenFill(dc, RECT{area.left, area.bottom - 2 * edge, area.right, area.bottom}, RGB(247, 249, 251));
}
void PaintOpenPanel(HWND h, HDC dc)
{
    RECT client{}; GetClientRect(h, &client);
    OpenFill(dc, client, RGB(255, 255, 255)); SetBkMode(dc, TRANSPARENT);
    const int dpi = MonthlyDpi(h), width = MulDiv(static_cast<int>(client.right), 96, dpi);
    const auto px = [dpi](int v) { return MulDiv(v, dpi, 96); };
    const auto box = [&](int x, int y, int w, int height) { const int offset=y>=930?openTableExtra:0; return RECT{px(x), px(y+offset) - openScroll, px(x + w), px(y + offset + height) - openScroll}; };
    const auto label = [&](const std::wstring& value, int x, int y, int w, int height, HFONT font, COLORREF color) {
        OpenText(dc, value, box(x, y, w, height), font, color);
    };
    const COLORREF navy = RGB(26, 43, 62), muted = RGB(97, 109, 124);
    OpenFill(dc, box(0, 0, width, 260), RGB(225, 229, 235));
    label(L"Open Positions", 16, 10, width - 32, 28, openHeading, navy);
    OpenText(dc, openStatus, box(16, 90, width - 32, 40), openBody, muted, DT_LEFT | DT_WORDBREAK | DT_NOPREFIX);
    const bool combinedHasCurrencies=openCombinedGroups.size()>1;
    const wchar_t* labels[] = {L"Realized today", L"Realized this month", openView.displayStale?L"Open P/L (stale)":L"Open P/L now", combinedHasCurrencies?L"Month + open (FX pending)":openView.displayStale?L"Month + open (stale)":L"Month realized + open"};
    const mcst::MoneyGroups amounts[] = {openDayGroups,openMonthGroups,
        {{openSelection.currency,openView.current}},openCombinedGroups};
    const int cardWidth = (width - 68) / 4;
    for (int i = 0; i < 4; ++i) {
        const int x = 16 + i * (cardWidth + 12);
        OpenFill(dc, box(x, 140, cardWidth, 82), RGB(248, 250, 252));
        label(labels[i], x + 14, 150, cardWidth - 26, 22, openBody, RGB(77, 91, 109));
        const auto& groups=amounts[i];
        if(groups.empty())label(L"Unavailable",x+14,174,cardWidth-26,32,ReportCardValueFont(dc,L"Unavailable",box(x+14,174,cardWidth-26,32),openNumber,openHeading),muted);
        int line=0;
        for(const auto& g:groups){
            if(line==2){label(L"More in Print / PDF",x+10,204,cardWidth-20,17,openBody,muted);break;}
            const auto v=g.first.empty() && !g.second.Available()?std::wstring(L"Unavailable"):GroupAmount(g);
            const bool useCompactFont=groups.size()>1;
            label(v,x+14,useCompactFont?169+line*(groups.size()>2?17:23):174,cardWidth-26,
                useCompactFont?(groups.size()>2?17:23):32,useCompactFont?openBody:ReportCardValueFont(dc,v,box(x+14,174,cardWidth-26,32),openNumber,openHeading),
                g.second.Available()?OpenSign(g.second.cents):muted);
            ++line;
        }
    }
    label(combinedHasCurrencies?L"FX pending: Month + open includes every known currency on separate lines; no single-currency total yet. * = partial.":L"Watchdog reporting currency applies to P/L. * = partial history or missing data.",16,228,width-32,26,openBody,muted);
    OpenGroove(dc, box(0, 260, width, 8));
    label(L"All open positions", 16, 278, width - 32, 28, openHeading, navy);
    const auto& current = openView.current; const auto& stop = openView.stop;
    long double maximum = 100;
    if (current.Available()) maximum = (std::max)(maximum, std::fabs(static_cast<long double>(current.cents)));
    if (stop.Available()) maximum = (std::max)(maximum, std::fabs(static_cast<long double>(stop.cents)));
    const mcst::PerformanceAmount barAmounts[] = {current, stop};
    const wchar_t* barLabels[] = {openView.displayStale?L"Last known P/L (stale)":L"Current P/L", openView.displayStale?L"Last stop P/L (stale)":L"Est. P/L at stops"};
    for (int i = 0; i < 2; ++i) {
        const auto& amount = barAmounts[i]; const int y = 316 + i * 36;
        label(barLabels[i], 16, y, 170, 28, openBody, navy);
        if (amount.Available()) {
            const int barWidth = static_cast<int>((width - 430) * std::fabs(static_cast<long double>(amount.cents)) / maximum);
            const RECT area = box(194, y + 3, (std::max)(2, barWidth), 22);
            if (i == 1) {
                const auto brush = CreateHatchBrush(HS_BDIAGONAL, OpenSign(amount.cents));
                SetBkColor(dc, RGB(241, 249, 243)); FillRect(dc, &area, brush); DeleteObject(brush);
            } else OpenFill(dc, area, OpenSign(amount.cents));
        }
        label(OpenAmount(amount, openSelection.currency), width - 218, y, 202, 28, openBody, amount.Available() ? OpenSign(amount.cents) : muted);
    }
    std::wstring coverage = std::to_wstring(std::count_if(openView.positions.begin(), openView.positions.end(), [](const auto& position) { return position.stopKnown; })) + L" of " + std::to_wstring(openView.positions.size()) + L" positions with stop estimates";
    if (current.Complete() && stop.Complete()) {
        auto room = current.cents;
        if (mcst::AddReportedMoney(room, -stop.cents)) coverage += L" | Room to stops: " + SignedMonthlyMoney(room) + L" " + openSelection.currency;
    } else coverage += L" | Missing/ambiguous protection excluded; totals may be partial";
    if (std::any_of(openView.positions.begin(), openView.positions.end(), [](const auto& p) { return p.logStop; })) coverage += L" | LOG ESTIMATE: not broker-confirmed";
    label(coverage, 16, 390, width - 32, 26, openBody, muted);
    label(L"By position", 16, 424, width - 276, 28, openHeading, navy);
    const std::size_t begin = openPage * mcst::kPositionChartPageSize, end = (std::min)(begin + mcst::kPositionChartPageSize, openView.positions.size());
    long double lo = 0, hi = 0;
    for (const auto& p : openView.positions) {
        if (p.currentKnown && (p.currency==openView.series.currency)) { lo = (std::min)(lo, static_cast<long double>(p.current)); hi = (std::max)(hi, static_cast<long double>(p.current)); }
        if (p.stopKnown && (p.currency==openView.series.currency)) { lo = (std::min)(lo, static_cast<long double>(p.stop)); hi = (std::max)(hi, static_cast<long double>(p.stop)); }
    }
    const auto axis=mcst::HistoryNiceAxis(lo,hi);lo=axis.lo;hi=axis.hi;
    const int left = 110, right = width - 20, top = 490, bottom = 655;
    const auto yValue = [&](long double value) { return top + static_cast<int>((hi - value) * (bottom - top) / (hi - lo)); };
    for (auto value=hi; value>=lo-axis.step/2; value-=axis.step) {
        const int y = yValue(value);
        OpenFill(dc, box(left, y, right - left, 1), RGB(220, 226, 234));
        label(mcst::DisplayMoneyText(static_cast<std::int64_t>(value)), 4, y - 10, 100, 20, openBody, muted);
    }
    const int zero = yValue(0);
    OpenFill(dc, box(left, zero, right - left, 2), navy);
    struct Tip { std::wstring text; int center, point; bool negative; COLORREF color; };
    std::vector<Tip> tips;
    std::vector<mcst::PositionLabelRect> occupied;
    for (std::size_t i = begin; i < end; ++i) {
        const auto& position = openView.positions[i];
        const auto slot = mcst::PositionSlot(left, right, i-begin, end-begin);
        const int columnWidth = slot.right-slot.left;
        for (int j = 0; j < 2; ++j) {
            const bool known = (position.currency==openView.series.currency)&&(j == 0 ? position.currentKnown : position.stopKnown);
            const auto amount = j == 0 ? position.current : position.stop;
            const int bx = j ? slot.secondBar : slot.firstBar;
            const int point = known ? yValue(static_cast<long double>(amount)) : zero;
            if (known) {
                const auto area = box(bx, (std::min)(zero, point), slot.barWidth, (std::max)(2, std::abs(point - zero)));
                occupied.push_back({bx,(std::min)(zero,point),bx+slot.barWidth,(std::max)(zero,point)+2});
                if (j) {
                    const auto brush = CreateHatchBrush(HS_BDIAGONAL, OpenSign(amount));
                    SetBkColor(dc, RGB(241, 249, 243)); FillRect(dc, &area, brush); DeleteObject(brush);
                } else OpenFill(dc, area, OpenSign(amount));
            }
            const auto value = known ? SignedMonthlyMoney(amount) : std::wstring(L"N/A");
            tips.push_back({value,bx+slot.barWidth/2,point,known&&amount<0,known?OpenSign(amount):muted});
        }
        OpenText(dc, position.instrument+(position.stale?L" (stale)":L""), box(slot.left+1, 687, columnWidth-2, 18), openBody, navy, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
    }
    // Draw after all bars, using measured text width and a short connector when staggered.
    for(const auto& tip:tips) {
        SIZE extent{};
        const auto oldFont=SelectObject(dc,openBody);
        GetTextExtentPoint32W(dc,tip.text.c_str(),static_cast<int>(tip.text.size()),&extent);
        SelectObject(dc,oldFont);
        const int tw=MulDiv(static_cast<int>(extent.cx),96,dpi)+4;
        const int th=(std::max)(16,MulDiv(static_cast<int>(extent.cy),96,dpi)+2);
        const auto r=mcst::PositionTipLabel(tip.center,tip.point,tip.negative,tw,th,left,right,459,684,occupied);
        occupied.push_back(r);
        const auto bounds=box(r.left,r.top,r.right-r.left,r.bottom-r.top);
        const int edge=tip.negative?r.top:r.bottom;
        if(std::abs(edge-tip.point)>5||std::abs((r.left+r.right)/2-tip.center)>2) {
            const auto anchor=box(tip.center,tip.point,0,0);
            const auto target=box((r.left+r.right)/2,edge,0,0);
            const auto pen=CreatePen(PS_SOLID,1,tip.color);
            const auto previous=SelectObject(dc,pen);
            MoveToEx(dc,anchor.left,anchor.top,nullptr); LineTo(dc,target.left,target.top);
            SelectObject(dc,previous); DeleteObject(pen);
        }
        OpenFill(dc,bounds,RGB(255,255,255));
        OpenText(dc,tip.text,bounds,openBody,tip.color,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);
    }
    if (openView.positions.empty()) label(OpenAccountReady(openSelection)?L"No open positions in the selected scope":L"Position data unavailable / awaiting confirmation", 120, 554, width - 150, 26, openBody, muted);
    label(L"Solid: current P/L   |   Hatched: stop estimate, fills unverified.", 16, 707, width - 32, 24, openBody, muted);
    OpenGroove(dc, box(0, 930, width, 8));
    label(L"P/L history", 16, 940, width - 32, 26, openHeading, navy);
    if(openPreferences.period==3)label(L"Linked to Performance History month and account/currency",196,966,width-212,26,openBody,muted);
    else if(openPreferences.period==1)label(L"Current month; account/currency follows Performance History",196,966,width-212,26,openBody,muted);
    else if(openPreferences.period==2)label(L"From / To (YYYY-MM-DD); press Refresh after editing",466,966,width-482,26,openBody,muted);
    else label(L"Today; follows the live position selection",196,966,width-212,26,openBody,muted);
    const int plotLeft = 110, plotRight = width - 22, plotTop = 1040, plotBottom = 1220;
    const auto& period=openHistory;
    const auto range=ReportHistoryAxis(period,3,openHistoryPeak,openHistoryDrawdown);
    const auto historyY=[&](std::int64_t value){return plotTop+HistoryY(range,value,plotBottom-plotTop);};
    for(long double v=range.hi;v>=range.lo-range.step/100;v-=range.step) {
        if(v<static_cast<long double>(INT64_MIN)||v>=static_cast<long double>(INT64_MAX))continue;
        const auto value=static_cast<std::int64_t>(std::round(v));const int y=historyY(value);
        const bool zero=value==0;
        OpenFill(dc,box(plotLeft,y,plotRight-plotLeft,zero?2:1),zero?RGB(130,145,160):RGB(220,226,234));
        label(mcst::DisplayMoneyText(value),4,y-10,100,20,openBody,muted);
    }
    label(openHistoryScope.currency,4,1012,100,20,openBody,muted);
    auto chartScope=L"History: "+openHistoryScope.profile+L" / "+openHistoryScope.account+L" / "+openHistoryScope.currency;
    std::int64_t sampleMinute=0,currentMinute=0;
    const bool stale=!mcst::HistoryPeriodEnded(period,now()) && (!mcst::PerformanceMinute(period.lastSample,sampleMinute)||!mcst::PerformanceMinute(now(),currentMinute)||currentMinute-sampleMinute>15);
    if(stale)chartScope+=L" | STALE / NO LIVE SAMPLE";
    if(period.foreignClosed||period.fxMissingSamples)chartScope=L"PARTIAL FX - known subtotal | "+chartScope;
    label(chartScope,plotLeft,994,width-plotLeft-22,22,openBody,stale?RGB(154,88,0):navy);
    const auto chartStatus=L"Samples: "+std::to_wstring(period.sampleCount)+L" | Events: "+std::to_wstring(period.closedCount)+L" | Last sample: "+(period.lastSample.empty()?L"Unavailable":period.lastSample);
    label(chartStatus,plotLeft,1016,width-plotLeft-22,22,openBody,muted);
    if((openPreferences.period==1||openPreferences.period==3)&&period.from.size()==10&&period.endMinute>period.firstMinute) {
        for(int day=1;day<=28;day+=7) {
            std::int64_t minute=0;
            const auto stamp=period.from.substr(0,8)+(day<10?L"0":L"")+std::to_wstring(day)+L" 00:00";
            if(!mcst::PerformanceMinute(stamp,minute)||minute>=period.endMinute)continue;
            const int x=plotLeft+HistoryX(period,minute,plotRight-plotLeft);
            OpenFill(dc,box(x,plotTop,1,plotBottom-plotTop),RGB(230,235,241));
            OpenText(dc,std::to_wstring(day),box(x-17,plotBottom+3,34,22),openBody,muted,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        }
    }
    for(int series:{3,4,0,2,1}) {
        if((series==3&&!openHistoryPeak)||(series==4&&!openHistoryDrawdown))continue;
        const auto pen=CreatePen(PS_SOLID,(std::max)(1,px(series==1?3:2)),reportHistoryColors[series]);
        const auto oldPen=SelectObject(dc,pen);
        for(const auto& point:HistoryTrace(period,series,range,(std::max)(1,plotRight-plotLeft),plotBottom-plotTop,true)) {
            const int x=plotLeft+point.x,y=plotTop+point.y;
            if(point.connect)LineTo(dc,px(x),px(y+openTableExtra)-openScroll);
            else {MoveToEx(dc,px(x),px(y+openTableExtra)-openScroll,nullptr);OpenFill(dc,box(x-2,y-2,5,5),reportHistoryColors[series]);}
        }
        SelectObject(dc,oldPen);DeleteObject(pen);
    }
    const bool usable=std::any_of(period.points.begin(),period.points.end(),[](const auto& point){return point.value[0]||point.value[1]||point.value[2];});
    if(!usable)label(period.points.empty()?L"No stored observations for this period":(period.foreignClosed?L"No usable selected-currency P/L; historical FX unavailable":L"No usable P/L observations for this period"),120,1120,width-150,30,openBody,muted);
    else if(openPreferences.period!=3&&openPreferences.period!=1) {
        label(period.from,110,1224,230,22,openBody,muted);
        OpenText(dc,period.to+L" (exclusive)",box(width-290,1224,270,22),openBody,muted,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
    }
    label(L"Navy: realized MTD | Green: realized + open | Orange: realized + estimated stop P/L",16,1252,width-32,24,openBody,muted);
    if(openHistoryPeak||openHistoryDrawdown)
        label(L"Purple: observed peak | Red: drawdown from peak (not open P/L)",16,1276,width-32,24,openBody,muted);
    const bool monthlyMode=openPreferences.period==1||openPreferences.period==3;
    auto note=monthlyMode?L"Month: "+period.from.substr(0,7)+L" | Purple: peak; red: drawdown. Stop fills estimated.":L"Calendar-month basis; custom ranges reset at month boundaries. Missing data not invented.";
    if(period.foreignClosed)note=HistoryForeignNote(period);
    label(note,16,(openHistoryPeak||openHistoryDrawdown)?1300:1280,width-32,24,openBody,muted);
}
HWND logSettingsWindow = nullptr;
LRESULT CALLBACK StrategyLogSettingsProc(HWND h, UINT message, WPARAM w, LPARAM l)
{
    if (message == WM_CREATE) {
        auto settings = LoadStrategyStopLogSettings();
        if (settings.profile.empty()) settings.profile = openSelection.profile;
        const auto add = [&](const wchar_t* type, const std::wstring& value, DWORD style, int id, int x, int y, int width, int height) {
            HWND child = CreateWindowExW(0, type, value.c_str(), WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | style, x, y, width, height,
                h, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), GetModuleHandleW(nullptr), nullptr);
            SendMessageW(child, WM_SETFONT, reinterpret_cast<WPARAM>(openBody), FALSE);
        };
        add(L"BUTTON", L"Use MLRS live logs when MC Orders cannot be read", WS_TABSTOP | BS_AUTOCHECKBOX, 1, 16, 16, 590, 28);
        SendDlgItemMessageW(h, 1, BM_SETCHECK, settings.enabled ? BST_CHECKED : BST_UNCHECKED, 0);
        add(L"STATIC", L"Live log folder", 0, 0, 16, 58, 160, 24);
        add(L"EDIT", settings.folder, WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 2, 184, 56, 410, 28);
        add(L"STATIC", L"MC broker/profile", 0, 0, 16, 98, 160, 24);
        add(L"EDIT", settings.profile, WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 3, 184, 96, 410, 28);
        add(L"STATIC", L"Broker in log (blank = same)", 0, 0, 16, 138, 166, 32);
        add(L"EDIT", settings.broker, WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 4, 184, 136, 410, 28);
        add(L"STATIC", L"Maximum stop age (hours)", 0, 0, 16, 182, 170, 24);
        add(L"EDIT", std::to_wstring(settings.maximumAgeHours), WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 5, 210, 178, 100, 28);
        add(L"STATIC", L"Only LIVE TradesAndStops CSV files are read. Account, symbol, Long/Short, quantity and entry price must match. A log level is not broker-confirmed. Different price/P&L currencies are never added together; the stop price is still shown.", 0, 0, 16, 222, 578, 70);
        add(L"STATIC", L"Confirmed V5 origin-bug TradeIDs (separate with |)", 0, 0, 16, 300, 578, 22);
        add(L"EDIT", settings.confirmedTradeIds, WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 8, 16, 326, 578, 28);
        add(L"STATIC", L"Only list real live trades you have verified. This does not rewrite strategy logs.", 0, 0, 16, 362, 578, 30);
        add(L"BUTTON", L"Save", WS_TABSTOP | BS_PUSHBUTTON, 6, 344, 402, 120, 32);
        add(L"BUTTON", L"Cancel", WS_TABSTOP | BS_PUSHBUTTON, 7, 474, 402, 120, 32);
        return 0;
    }
    if (message == WM_COMMAND) {
        if (LOWORD(w) == 7) { DestroyWindow(h); return 0; }
        if (LOWORD(w) == 6) {
            StrategyStopLogSettings settings;
            settings.enabled = SendDlgItemMessageW(h, 1, BM_GETCHECK, 0, 0) == BST_CHECKED;
            settings.confirmedTradeIds = text(h, 8);
            settings.folder = text(h, 2); settings.profile = text(h, 3); settings.broker = text(h, 4);
            try { settings.maximumAgeHours = std::stoi(text(h, 5)); } catch (...) { settings.maximumAgeHours = 0; }
            if (!SaveStrategyStopLogSettings(settings)) {
                MessageBoxW(h, L"Check the folder/profile, age (1..720 hours) and INI write access.", L"MLRS live stop logs", MB_OK | MB_ICONERROR); return 0;
            }
            MessageBoxW(h, L"Saved. Logs will be read on the next normal Watchdog refresh. Native Orders keep priority.", L"MLRS live stop logs", MB_OK);
            DestroyWindow(h); return 0;
        }
    }
    if (message == WM_DESTROY) { logSettingsWindow = nullptr; return 0; }
    return DefWindowProcW(h, message, w, l);
}
void ShowStrategyLogSettings(HWND parent)
{
    if (logSettingsWindow) { SetForegroundWindow(logSettingsWindow); return; }
    WNDCLASSW type{}; type.lpfnWndProc = StrategyLogSettingsProc; type.hInstance = GetModuleHandleW(nullptr);
    type.lpszClassName = L"MCSTStrategyLogSettings"; type.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    type.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    if (!RegisterClassW(&type) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return;
    RECT owner{}; GetWindowRect(GetAncestor(parent, GA_ROOT), &owner);
    logSettingsWindow = CreateWindowExW(WS_EX_CONTROLPARENT, type.lpszClassName, L"MLRS live stop logs",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU, owner.left + 35, owner.top + 55, 640, 492,
        GetAncestor(parent, GA_ROOT), nullptr, type.hInstance, nullptr);
    if (logSettingsWindow) ShowWindow(logSettingsWindow, SW_SHOW);
}

HWND reportCurrencyWindow = nullptr;
OpenSeries reportCurrencyScope;
LRESULT CALLBACK ReportCurrencyProc(HWND h, UINT message, WPARAM w, LPARAM l)
{
    if (message == WM_CREATE)
    {
        const auto add = [&](const wchar_t* type, const std::wstring& value, DWORD style, int id, int x, int y, int width, int height) {
            HWND child = CreateWindowExW(0, type, value.c_str(), WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | style, x, y, width, height,
                h, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), GetModuleHandleW(nullptr), nullptr);
            SendMessageW(child, WM_SETFONT, reinterpret_cast<WPARAM>(openBody), FALSE);
        };
        add(L"STATIC", L"Reporting currency for all Watchdog accounts", 0, 0, 16, 12, 500, 28);
        add(L"STATIC", L"Choose EUR or USD. This affects all performance tabs, charts and exports. Original values remain unchanged. You can change this while Watchdog is running. Historical conversions may take several refresh cycles.", 0, 0, 16, 48, 500, 80);
        add(L"COMBOBOX", L"", WS_TABSTOP | CBS_DROPDOWNLIST, 1, 16, 138, 150, 120);
        SendDlgItemMessageW(h,1,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(L"EUR"));
        SendDlgItemMessageW(h,1,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(L"USD"));
        const auto currency=LoadReportingCurrency();
        SendDlgItemMessageW(h,1,CB_SETCURSEL,currency==L"EUR"?0:currency==L"USD"?1:static_cast<WPARAM>(-1),0);
        add(L"BUTTON", L"Save", WS_TABSTOP | BS_PUSHBUTTON, 2, 266, 182, 116, 30);
        add(L"BUTTON", L"Cancel", WS_TABSTOP | BS_PUSHBUTTON, 3, 396, 182, 116, 30);
        return 0;
    }
    if (message == WM_COMMAND)
    {
        if (LOWORD(w) == 3) { DestroyWindow(h); return 0; }
        if (LOWORD(w) == 2)
        {
            auto currency = text(h, 1);
            for (auto& ch : currency) ch = static_cast<wchar_t>(towupper(ch));
            if (!SaveReportingCurrency(currency))
            {
                MessageBoxW(h, L"Enter EUR or USD. Check INI write access.", L"P/L reporting currency", MB_OK | MB_ICONERROR);
                return 0;
            }
            ReportingCurrencyChanged();
            DestroyWindow(h); return 0;
        }
    }
    if (message == WM_DESTROY) { reportCurrencyWindow = nullptr; return 0; }
    return DefWindowProcW(h, message, w, l);
}
void ShowReportCurrency(HWND parent)
{
    if (reportCurrencyWindow) { SetForegroundWindow(reportCurrencyWindow); return; }
    reportCurrencyScope = openSelection;
    WNDCLASSW type{}; type.lpfnWndProc = ReportCurrencyProc; type.hInstance = GetModuleHandleW(nullptr);
    type.lpszClassName = L"MCSTReportCurrency"; type.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    type.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    if (!RegisterClassW(&type) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return;
    RECT owner{}; GetWindowRect(GetAncestor(parent, GA_ROOT), &owner);
    reportCurrencyWindow = CreateWindowExW(WS_EX_CONTROLPARENT, type.lpszClassName, L"Watchdog reporting currency",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU, owner.left + 40, owner.top + 60, 552, 274,
        GetAncestor(parent, GA_ROOT), nullptr, type.hInstance, nullptr);
    if (reportCurrencyWindow) ShowWindow(reportCurrencyWindow, SW_SHOW);
}

HWND termsWindow = nullptr;
mcst::InstrumentKey termsKey;
LRESULT CALLBACK PerformanceTermsProc(HWND h, UINT message, WPARAM w, LPARAM l)
{
    if (message == WM_CREATE) {
        const auto add = [&](const wchar_t* type, const std::wstring& value, DWORD style, int id, int x, int y, int width, int height) {
            HWND child = CreateWindowExW(0, type, value.c_str(), WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | style, x, y, width, height,
                h, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), GetModuleHandleW(nullptr), nullptr);
            SendMessageW(child, WM_SETFONT, reinterpret_cast<WPARAM>(openBody), FALSE);
        };
        const auto stored = LoadPerformanceInstrumentTerms(std::get<0>(termsKey), std::get<1>(termsKey), std::get<2>(termsKey));
        add(L"STATIC", std::get<0>(termsKey) + L" / " + std::get<1>(termsKey) + L" / " + std::get<2>(termsKey), 0, 0, 16, 12, 552, 36);
        add(L"STATIC", L"Price currency (ISO code, e.g. USD or EUR)", 0, 0, 16, 54, 350, 24);
        add(L"EDIT", stored.first, WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 1, 382, 52, 164, 28);
        add(L"STATIC", L"Value per 1.0 price point per unit/contract", 0, 0, 16, 94, 350, 24);
        add(L"EDIT", stored.second, WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 2, 382, 92, 164, 28);
        add(L"STATIC", L"Current chart metadata is used automatically when available. Entering values here overrides it for this broker/account/instrument. Specify the price currency and actual contract point value; P/L may use a different currency.", 0, 0, 16, 140, 540, 78);
        add(L"BUTTON", L"Save verified values", WS_TABSTOP | BS_PUSHBUTTON, 3, 184, 232, 190, 32);
        add(L"BUTTON", L"Cancel", WS_TABSTOP | BS_PUSHBUTTON, 4, 390, 232, 156, 32);
        return 0;
    }
    if (message == WM_COMMAND) {
        if (LOWORD(w) == 4) { DestroyWindow(h); return 0; }
        if (LOWORD(w) == 3) {
            auto currency = text(h, 1); const auto value = text(h, 2);
            for (auto& ch : currency) ch = static_cast<wchar_t>(towupper(ch));
            long double pointValue = 0;
            if (!mcst::PerformanceNumber(value, pointValue) || pointValue <= 0 || pointValue > 1.0e9L ||
                !SavePerformanceInstrumentTerms(std::get<0>(termsKey), std::get<1>(termsKey), std::get<2>(termsKey), currency, value)) {
                MessageBoxW(h, L"Enter a three-letter currency and a positive unambiguous point value. Check INI write access.", L"Instrument details", MB_OK | MB_ICONERROR);
                return 0;
            }
            RefreshOpenView(openWindow, false);
            DestroyWindow(h); return 0;
        }
    }
    if (message == WM_DESTROY) { termsWindow = nullptr; return 0; }
    return DefWindowProcW(h, message, w, l);
}
void ShowPerformanceTerms(HWND parent)
{
    if (termsWindow) { SetForegroundWindow(termsWindow); return; }
    const int selected = ListView_GetNextItem(GetDlgItem(parent, kOpenTable), -1, LVNI_SELECTED);
    if (selected < 0 || static_cast<std::size_t>(selected) >= openView.positions.size()) {
        MessageBoxW(parent, L"Select a position row first.", L"Instrument details", MB_OK); return;
    }
    termsKey = openView.positions[static_cast<std::size_t>(selected)].key;
    WNDCLASSW type{}; type.lpfnWndProc = PerformanceTermsProc; type.hInstance = GetModuleHandleW(nullptr);
    type.lpszClassName = L"MCSTPerformanceInstrumentTerms"; type.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    type.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    if (!RegisterClassW(&type) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return;
    RECT owner{}; GetWindowRect(GetAncestor(parent, GA_ROOT), &owner);
    termsWindow = CreateWindowExW(WS_EX_CONTROLPARENT, type.lpszClassName, L"Verify instrument details",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU, owner.left + 40, owner.top + 60, 590, 322,
        GetAncestor(parent, GA_ROOT), nullptr, type.hInstance, nullptr);
    if (termsWindow) ShowWindow(termsWindow, SW_SHOW);
}
void ScrollOpenPanel(HWND h, int requested)
{
    RECT area{}; GetClientRect(h, &area);
    openScroll = (std::max)(0, (std::min)(requested, openHeight - static_cast<int>(area.bottom)));
    LayoutOpenPanel(h);
}
LRESULT CALLBACK OpenPerformanceProc(HWND h, UINT message, WPARAM w, LPARAM l)
{
    if (message == WM_CREATE) {
        const int dpi = MonthlyDpi(h);
        openBody=CreateReportFont(dpi,ReportFontRole::Body);
        openHeading=CreateReportFont(dpi,ReportFontRole::Heading);
        openNumber=CreateReportFont(dpi,ReportFontRole::Number);
        openPreferences = LoadOpenPerformancePreferences();
        openSelection = {openPreferences.profile, openPreferences.account, openPreferences.currency};
        const auto today = now().substr(0, 10);
        if (openPreferences.from.empty()) { openPreferences.from = today.substr(0, 7) + L"-01"; openPreferences.to = today; }
        const auto add = [&](const wchar_t* type, const wchar_t* caption, DWORD style, int id) {
            HWND child = CreateWindowExW(0, type, caption, WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | style, 0, 0, 10, 10,
                h, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), GetModuleHandleW(nullptr), nullptr);
            SendMessageW(child, WM_SETFONT, reinterpret_cast<WPARAM>(openBody), FALSE);
            return child;
        };
        add(L"COMBOBOX", L"", WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL, kOpenSeries);
        add(L"BUTTON", L"Report currency...", WS_TABSTOP | BS_PUSHBUTTON, kOpenCurrency);
        add(L"BUTTON", L"Print / PDF...", WS_TABSTOP | BS_PUSHBUTTON, kOpenPrint);
        add(L"BUTTON", L"Refresh", WS_TABSTOP | BS_PUSHBUTTON, kOpenRefresh);
        add(L"BUTTON", L"Instrument details...", WS_TABSTOP | BS_PUSHBUTTON, kOpenTerms);
        add(L"BUTTON", L"MLRS logs...", WS_TABSTOP | BS_PUSHBUTTON, kOpenLogSettings);
        add(L"BUTTON", L"Previous", WS_TABSTOP | BS_PUSHBUTTON, kOpenPrevious);
        add(L"BUTTON", L"Next", WS_TABSTOP | BS_PUSHBUTTON, kOpenNext);
        add(L"COMBOBOX", L"", WS_TABSTOP | CBS_DROPDOWNLIST, kOpenPeriod);
        for (const auto* caption : {L"Today", L"Month to date", L"Custom range", L"Performance History"}) SendDlgItemMessageW(h, kOpenPeriod, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(caption));
        SendDlgItemMessageW(h, kOpenPeriod, CB_SETCURSEL, openPreferences.period, 0);
        add(L"EDIT", openPreferences.from.c_str(), WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, kOpenFrom);
        add(L"EDIT", openPreferences.to.c_str(), WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, kOpenTo);
        HWND table = add(WC_LISTVIEWW, L"", WS_BORDER | WS_TABSTOP | LVS_REPORT | LVS_OWNERDATA | LVS_SHOWSELALWAYS, kOpenTable);
        ListView_SetExtendedListViewStyle(table, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_GRIDLINES);
        const wchar_t* columns[] = {L"Instrument", L"Side", L"Qty", L"Avg entry", L"Open P/L", L"Stop P/L", L"Stop price", L"Protection / source"};
        for (int i = 0; i < 8; ++i) {
            LVCOLUMNW column{}; column.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT;
            column.pszText = const_cast<wchar_t*>(columns[i]); column.cx = 100; column.fmt = i >= 2 && i <= 5 ? LVCFMT_RIGHT : LVCFMT_LEFT;
            ListView_InsertColumn(table, i, &column);
        }
        openScroll = openWheel = openTableExtra = 0; openChoices.clear(); openHistoryDirty = false; openHistory={};openHistoryKey.clear();
        SetTimer(h, kOpenTimer, 5000, nullptr);
        RefreshOpenView(h, true); LayoutOpenPanel(h); return 0;
    }
    if (message == WM_COMMAND) {
        const auto id = LOWORD(w), notification = HIWORD(w);
        if (id == kOpenSeries && notification == CBN_SELCHANGE) {
            const auto selected = SendDlgItemMessageW(h, kOpenSeries, CB_GETCURSEL, 0, 0);
            if (selected >= 0 && static_cast<std::size_t>(selected) < openChoices.size()) {
                openSelection = openChoices[static_cast<std::size_t>(selected)]; openPage = 0;
                SaveOpenView(); RefreshOpenView(h, false);
            }
            return 0;
        }
        if (id == kOpenPeriod && notification == CBN_SELCHANGE) {
            const auto selected = SendDlgItemMessageW(h, kOpenPeriod, CB_GETCURSEL, 0, 0);
            openPreferences.period = selected >= 0 && selected <= 3 ? static_cast<int>(selected) : 3;
            SaveOpenView(); RefreshOpenView(h, false); LayoutOpenPanel(h); return 0;
        }
        if ((id == kOpenFrom || id == kOpenTo) && notification == EN_CHANGE) { openHistoryDirty = true; return 0; }
        if (id == kOpenRefresh && notification == BN_CLICKED) {
            const auto from = text(h, kOpenFrom), to = text(h, kOpenTo);
            if (openPreferences.period == 2 && (!mcst::ChartIsoDate(from) || !mcst::ChartIsoDate(to) || from > to)) {
                MessageBoxW(h, L"Use valid YYYY-MM-DD dates, From <= To.", L"Open Positions", MB_OK | MB_ICONERROR); return 0;
            }
            requestStopSample.store(true); PostMessageW(GetParent(h),openRefreshMessage,0,0); openHistoryDirty = false; SaveOpenView(); RefreshOpenView(h, true); return 0;
        }
        if (id == kOpenPrint && notification == BN_CLICKED) { PrintOpenReport(h); return 0; }
        if (id == kOpenLogSettings && notification == BN_CLICKED) { ShowStrategyLogSettings(h); return 0; }
        if (id == kOpenCurrency && notification == BN_CLICKED) { ShowReportCurrency(h); return 0; }
        if (id == kOpenTerms && notification == BN_CLICKED) { ShowPerformanceTerms(h); return 0; }
        if ((id == kOpenPrevious || id == kOpenNext) && notification == BN_CLICKED) {
            if (id == kOpenPrevious && openPage) --openPage;
            if (id == kOpenNext && (openPage + 1) * mcst::kPositionChartPageSize < openView.positions.size()) ++openPage;
            RefreshOpenView(h, false); return 0;
        }
        if (notification == EN_SETFOCUS || notification == CBN_SETFOCUS || notification == BN_SETFOCUS) {
            RECT area{}, client{}; GetWindowRect(reinterpret_cast<HWND>(l), &area); GetClientRect(h, &client);
            MapWindowPoints(nullptr, h, reinterpret_cast<POINT*>(&area), 2);
            if (area.top < 0) ScrollOpenPanel(h, openScroll + static_cast<int>(area.top) - OpenScale(h, 8));
            else if (area.bottom > client.bottom) ScrollOpenPanel(h, openScroll + static_cast<int>(area.bottom - client.bottom) + OpenScale(h, 8));
        }
    }
    if (message == WM_TIMER && w == kOpenTimer) {
        if (IsWindowVisible(h) && !termsWindow) RefreshOpenView(h, true, false);
        return 0;
    }
    if (message == WM_NOTIFY && l) {
        const auto* header = reinterpret_cast<NMHDR*>(l);
        if (header->idFrom == kOpenTable && header->code == NM_CLICK) {
            const auto& click = *reinterpret_cast<const NMITEMACTIVATE*>(l);
            if (click.iItem >= 0 && static_cast<size_t>(click.iItem) < openTableRows.size() && click.iSubItem >= 0 && click.iSubItem < 8)
                ShowClippedPerformanceCell(h, click, click.iSubItem==7 && static_cast<std::size_t>(click.iItem)<openProtectionDetails.size()?openProtectionDetails[click.iItem]:openTableRows[click.iItem][click.iSubItem], click.iSubItem==7);
            return 0;
        }
        if (header->idFrom == kOpenTable && header->code == LVN_GETDISPINFOW) {
            auto* info = reinterpret_cast<NMLVDISPINFOW*>(l);
            if ((info->item.mask & LVIF_TEXT) && info->item.iItem >= 0 && static_cast<std::size_t>(info->item.iItem) < openTableRows.size() &&
                info->item.iSubItem >= 0 && info->item.iSubItem < 8)
                info->item.pszText = const_cast<wchar_t*>(openTableRows[static_cast<std::size_t>(info->item.iItem)][info->item.iSubItem].c_str());
            return 0;
        }
        if (header->idFrom == kOpenTable && header->code == NM_CUSTOMDRAW) {
            auto* draw = reinterpret_cast<NMLVCUSTOMDRAW*>(l);
            if (draw->nmcd.dwDrawStage == CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW;
            if (draw->nmcd.dwDrawStage == CDDS_ITEMPREPAINT) return CDRF_NOTIFYSUBITEMDRAW;
            if (draw->nmcd.dwDrawStage == (CDDS_ITEMPREPAINT | CDDS_SUBITEM) && (draw->iSubItem == 4 || draw->iSubItem == 5) && draw->nmcd.dwItemSpec < openTableRows.size() && draw->nmcd.dwItemSpec < openView.positions.size()) {
                const auto& position = openView.positions[draw->nmcd.dwItemSpec];
                const bool valid = draw->iSubItem == 4 ? position.currentKnown : position.stopKnown;
                draw->clrText = valid ? OpenSign(draw->iSubItem == 4 ? position.current : position.stop) : RGB(97, 109, 124);
                return CDRF_NEWFONT;
            }
        }
    }
    if (message == WM_VSCROLL && l == 0) {
        SCROLLINFO info{}; info.cbSize = sizeof(info); info.fMask = SIF_ALL; GetScrollInfo(h, SB_VERT, &info);
        int requested = openScroll;
        switch (LOWORD(w)) {
        case SB_LINEUP: requested -= OpenScale(h, 28); break;
        case SB_LINEDOWN: requested += OpenScale(h, 28); break;
        case SB_PAGEUP: requested -= static_cast<int>(info.nPage); break;
        case SB_PAGEDOWN: requested += static_cast<int>(info.nPage); break;
        case SB_THUMBTRACK: case SB_THUMBPOSITION: requested = info.nTrackPos; break;
        case SB_TOP: requested = 0; break;
        case SB_BOTTOM: requested = openHeight; break;
        default: break;
        }
        ScrollOpenPanel(h, requested); return 0;
    }
    if (message == WM_MOUSEWHEEL) {
        openWheel += GET_WHEEL_DELTA_WPARAM(w); const int ticks = openWheel / WHEEL_DELTA; openWheel %= WHEEL_DELTA;
        ScrollOpenPanel(h, openScroll - ticks * OpenScale(h, 84)); return 0;
    }
    if (message == WM_SIZE) { LayoutOpenPanel(h); return 0; }
    if (message == WM_ERASEBKGND) return 1;
    if (message == WM_PAINT) { PAINTSTRUCT paint{}; auto dc = BeginPaint(h, &paint); PaintOpenPanel(h, dc); EndPaint(h, &paint); return 0; }
    if (message == WM_DESTROY) {
        KillTimer(h, kOpenTimer);
        if (termsWindow) DestroyWindow(termsWindow);
        if (reportCurrencyWindow) DestroyWindow(reportCurrencyWindow);
        if (logSettingsWindow) DestroyWindow(logSettingsWindow);
        for (HFONT font : {openBody, openHeading, openNumber}) if (font) DeleteObject(font);
        openBody = openHeading = openNumber = nullptr; openWindow = nullptr; return 0;
    }
    return DefWindowProcW(h, message, w, l);
}

#define MCST_ECB_WORKER_TEST
#define main OldHarness
#include "TradingPerformanceHarness.cpp"
#undef main
#include <cassert>
std::atomic<bool> entered{false},releaseFetch{false};
std::atomic<int> requests{0};
// Simulate a slow/invalid public HTTPS response. No network permissions needed.
namespace mcst {
std::string FetchEcbXml(const wchar_t*,const std::atomic<bool>& stopped){
    ++requests;entered=true;
    while(!releaseFetch.load()&&!stopped.load())std::this_thread::sleep_for(std::chrono::milliseconds(2));
    return "<bad>";
}
}
int main(){
    mockLoadLibrary=true;
    mockProcAddresses={{"sqlite3_open16",reinterpret_cast<void*>(mockOpen)},{"sqlite3_close",reinterpret_cast<void*>(mockClose)},{"sqlite3_exec",reinterpret_cast<void*>(mockExec)},{"sqlite3_prepare_v2",reinterpret_cast<void*>(mockPrepare)},{"sqlite3_bind_text16",reinterpret_cast<void*>(mockBind)},{"sqlite3_step",reinterpret_cast<void*>(mockStep)},{"sqlite3_finalize",reinterpret_cast<void*>(mockFinalize)},{"sqlite3_column_text16",reinterpret_cast<void*>(mockColumn)}};
    mockLocalTime.wYear=2026;mockLocalTime.wMonth=12;mockLocalTime.wDay=24;mockLocalTime.wHour=10;
    SaveReportingCurrency(L"EUR");EnsureReportingSettings();historicalFxLoaded=true;
    {DB db(true);EcbStore store;EnsureEcbTables(db);StoreEcbDownload(db,store,{{L"2026-12-23",1.25}},L"2026-12-23 15:10:00Z",false);
     StoreEcbDownload(db,store,{{L"2026-12-23",1.6}},L"2026-12-24 10:00:00Z",false);
     assert(ReadEcbStore(db).rates.at(L"2026-12-23")==1.25);}
    StartReportingFxService();
    const auto timeout=std::chrono::steady_clock::now()+std::chrono::seconds(3);
    while(!entered.load()&&std::chrono::steady_clock::now()<timeout)std::this_thread::sleep_for(std::chrono::milliseconds(2));
    assert(entered.load());
    const auto started=std::chrono::steady_clock::now();
    {
        std::lock_guard<std::mutex> lock(guard);
        std::int64_t amount=0;bool stale=false;
        assert(ConvertReportAmount(10000,L"USD",L"",amount,stale)&&amount==8000&&!stale);
        assert(FxReportNote().find(L"2026-12-23")!=std::wstring::npos);
    }
    assert(std::chrono::steady_clock::now()-started<std::chrono::milliseconds(250));
    releaseFetch=true;
    bool failed=false;
    while(std::chrono::steady_clock::now()<timeout){
        {std::lock_guard<std::mutex> lock(guard);failed=ecbFetchFailed;if(failed){
            std::int64_t amount=0;bool stale=false;assert(ConvertReportAmount(10000,L"USD",L"",amount,stale)&&amount==8000&&stale);}}
        if(failed)break;
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    assert(failed&&requests==1);
    StopReportingFxService();
    assert(ecbReferenceRows.size()==1&&ecbValuationRows.size()==1);
    assert(ecbValuationRows.begin()->second[1]==L"2026-12-24"&&ecbValuationRows.begin()->second[2]==L"2026-12-23");
    assert(ecbValuationRows.begin()->second[4]==L"ECB");
    std::cout<<"Independent FX worker: cold cache restore, immutable data, slow invalid response, nonblocking lookup, offline retention, audit date, retry delay and joined shutdown passed.\n";
}

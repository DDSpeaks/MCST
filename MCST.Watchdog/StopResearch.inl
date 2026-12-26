// Called by the existing refresh worker, independently of the selected UI account.
void CollectStopResearch(const TrackerStatusSnapshot& snapshot, const TrackerBridgeSection& orders) noexcept {
    try {
        const auto dir=std::filesystem::path(L"C:\\MCExtras");
        const auto ini=dir/L"StopLossResearch.ini";
        if(!GetPrivateProfileIntW(L"Research",L"Enabled",1,ini.c_str())) return;
        const auto delay=[](UINT n){return (std::max)(5u,(std::min)(3600u,n));};
        const auto missing=delay(GetPrivateProfileIntW(L"Research",L"CandidateDelaySeconds",30,ini.c_str()));
        const auto unknown=delay(GetPrivateProfileIntW(L"Research",L"UnknownDelaySeconds",120,ini.c_str()));
        static std::map<std::wstring,mcst::StopResearchEpisode> episodes;
        static std::wstring previous;
        const auto tick=GetTickCount64();
        std::wstring evidence, events;
        auto field=[](std::wstring s){for(auto& c:s)if(c==L'\r'||c==L'\n'||c==L'\t')c=L' ';return s;};
        auto rowText=[&](const auto& row){std::wstring s;for(const auto& f:row)s+=L"\t"+field(f);return s;};
        const bool fresh=openContinuity.accepted && snapshot.openPositions.ok && orders.ok;
        evidence=L"QUALITY\t"+std::to_wstring(snapshot.processId)+L"\t"+std::to_wstring(fresh)+L"\t"+field(snapshot.openPositions.diagnostic)+L"\t"+field(orders.diagnostic)+L"\n";
        std::set<std::wstring> active;
        for(const auto& item:openContinuity.positions) {
            auto p=mcst::ReadPositionPerformance(item.second.row);p.stale=item.second.stale;
            const auto o=mcst::ObserveStopProtection(p,orders.rows,fresh);
            const auto key=rowText(std::vector<std::wstring>{std::get<0>(p.key),std::get<1>(p.key),std::get<2>(p.key),p.side});
            active.insert(key);
            const auto state=(!fresh||p.stale)?L"DATA_UNCERTAIN":o.candidateQuantity<p.quantity?L"CANDIDATE_SHORTFALL_UNVERIFIED":L"CANDIDATE_VISIBLE_UNVERIFIED";
            auto& episode=episodes[key];
            const auto event=episode.update(state,tick,state==std::wstring(L"CANDIDATE_SHORTFALL_UNVERIFIED")?missing:unknown);
            if(!event.empty() && (event!=L"RESEARCH_THRESHOLD"||state!=std::wstring(L"CANDIDATE_VISIBLE_UNVERIFIED")))events+=event+key+L"\t"+state+L"\n";
            evidence+=L"POSITION"+key+L"\t"+field(p.quantityText)+L"\t"+std::to_wstring(o.candidateQuantity)+L"\t"+field(o.detail)+L"\n";
        }
        if(fresh)for(auto it=episodes.begin();it!=episodes.end();) {if(!active.count(it->first)) {events+=L"POSITION_NO_LONGER_OBSERVED"+it->first+L"\n";it=episodes.erase(it);}else ++it;}
        std::vector<std::wstring> raw;for(const auto& row:orders.rows)raw.push_back(L"ORDER"+rowText(row)+L"\n");
        std::sort(raw.begin(),raw.end());for(const auto& r:raw)evidence+=r;
        if(evidence==previous && events.empty())return;
        std::filesystem::create_directories(dir);
        const auto path=dir/L"StopLossResearch.tsv";
        if(std::filesystem::exists(path)&&std::filesystem::file_size(path)>=8*1024*1024) {
            const auto archive=dir/(L"StopLossResearch-"+std::to_wstring(GetTickCount64())+L".tsv");
            std::filesystem::rename(path,archive);
        }
        const auto line=L"SNAPSHOT\t"+field(snapshot.capturedUtc)+L"\t"+std::to_wstring(tick)+L"\n"+events+(evidence==previous?L"":evidence);
        const int length=static_cast<int>(line.size());const int count=WideCharToMultiByte(CP_UTF8,0,line.data(),length,nullptr,0,nullptr,nullptr);
        if(count<=0)return;
        std::string bytes(static_cast<std::size_t>(count),'\0');
        if(WideCharToMultiByte(CP_UTF8,0,line.data(),length,bytes.data(),count,nullptr,nullptr)!=count)return;
        std::ofstream output(path,std::ios::binary|std::ios::app);output.write(bytes.data(),count);
        if(output)previous=evidence;
    } catch(...) {} // Research must not interfere with existing monitoring.
}

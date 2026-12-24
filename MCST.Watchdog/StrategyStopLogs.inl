// Read-only log file enrichment. Included after DB and before the open-panel implementation.
mcst::StrategyStopRead openStrategyLogs;
StrategyStopLogSettings openLogSettings;
std::wstring openLogDiagnostic;
std::wstring DecodeStopLogBytes(const std::string& bytes)
{
    if (bytes.size() >= 2 && static_cast<unsigned char>(bytes[0]) == 0xff && static_cast<unsigned char>(bytes[1]) == 0xfe) {
        if (bytes.size() % 2) throw std::runtime_error("Incomplete UTF-16 log");
        std::wstring text;
        for (std::size_t i = 2; i < bytes.size(); i += 2)
            text += static_cast<wchar_t>(static_cast<unsigned char>(bytes[i]) | (static_cast<unsigned>(static_cast<unsigned char>(bytes[i + 1])) << 8));
        return text;
    }
    const std::size_t skip = bytes.size() >= 3 && bytes.compare(0, 3, "\xef\xbb\xbf") == 0 ? 3 : 0;
    const int size = static_cast<int>(bytes.size() - skip);
    if (!size) return {};
    const int count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, bytes.data()+skip, size, nullptr, 0);
    if (count <= 0) throw std::runtime_error("Invalid UTF-8 log");
    std::wstring result(static_cast<std::size_t>(count), L'\0');
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, bytes.data()+skip, size, result.data(), count) != count) throw std::runtime_error("UTF-8 conversion failed");
    return result;
}
mcst::StrategyStopRead ReadStrategyStopFiles(const TrackerStatusSnapshot& snapshot, const StrategyStopLogSettings& settings)
{
    mcst::StrategyStopRead output;
    if (!settings.enabled) return output;
    try {
        std::set<std::wstring> confirmedTrades;
        std::wistringstream list(settings.confirmedTradeIds); std::wstring trade;
        while (std::getline(list, trade, L'|')) if (!mcst::StopTrim(trade).empty()) confirmedTrades.insert(mcst::StopTrim(trade));
        const auto started = std::chrono::steady_clock::now();
        std::set<std::wstring> instruments;
        for (const auto& row : snapshot.openPositions.rows)
            if (row.size() >= 8 && mcst::StopIdentity(row[0]) == mcst::StopIdentity(settings.profile)) instruments.insert(mcst::StopSymbol(row[2]));
        if (instruments.empty()) return output;
        std::uintmax_t total = 0;
        std::size_t files = 0;
        for (const auto& file : std::filesystem::directory_iterator(std::filesystem::path(settings.folder))) {
            if (std::chrono::steady_clock::now() - started > std::chrono::seconds(3)) throw std::runtime_error("Live log scan exceeded time budget");
            if (!file.is_regular_file()) continue;
            const auto filename = file.path().filename().wstring();
            if (!mcst::LiveStopFileName(filename)) continue;
            const auto lower = mcst::StopIdentity(filename);
            bool relevant = false;
            for (const auto& instrument : instruments) {
                // Filename filtering is an I/O optimization only; CSV identity still must match exactly.
                if (!instrument.empty() && lower.find(instrument) != std::wstring::npos) relevant = true;
            }
            if (!relevant) continue;
            const auto size = file.file_size(); const auto modified = file.last_write_time();
            if (++files > 64 || size > 32u * 1024u * 1024u || (total += size) > 64u * 1024u * 1024u) throw std::runtime_error("Live stop log scan exceeds file/byte limits");
            std::ifstream stream(file.path(), std::ios::binary);
            if (!stream) throw std::runtime_error("Cannot open live stop log");
            std::string bytes(static_cast<std::size_t>(size), '\0');
            if (size) stream.read(bytes.data(), static_cast<std::streamsize>(size));
            if ((!stream && size) || static_cast<std::uintmax_t>(stream.gcount()) != size ||
                file.file_size() != size || file.last_write_time() != modified) throw std::runtime_error("Live stop log changed during read; retry next refresh");
            auto parsed = mcst::ParseStrategyStopLog(DecodeStopLogBytes(bytes), filename, confirmedTrades);
            if (std::chrono::steady_clock::now() - started > std::chrono::seconds(3)) throw std::runtime_error("Live log parsing exceeded time budget");
            if (!parsed.complete) { output.complete = false; output.diagnostic = parsed.diagnostic; output.events.clear(); return output; }
            if (output.events.size() + parsed.events.size() > 200000) throw std::runtime_error("Too many live stop events");
            output.events.insert(output.events.end(), parsed.events.begin(), parsed.events.end());
        }
        output.diagnostic = L"MLRS live logs read: " + std::to_wstring(files) + L" file(s); levels are not broker-confirmed";
    } catch (const std::exception& error) {
        output.complete = false; output.events.clear();
        const std::string message = error.what(); output.diagnostic = L"MLRS log fallback unavailable: " + std::wstring(message.begin(), message.end());
    }
    return output;
}
mcst::OpenPerformanceData BuildOpenViewWithLogs(const TrackerStatusSnapshot& snapshot, const TrackerBridgeSection& orders,
    const mcst::InstrumentTermsMap& terms, const OpenSeries& series)
{
    const auto reported = ReportCurrencySnapshot(snapshot);
    auto convertedTerms = terms;
    std::map<mcst::InstrumentTermsMap::key_type,mcst::EcbQuote> stopFx;
    for (auto& item : convertedTerms) {
        if (item.second.currency == series.currency) continue;
        item.second.conversionTarget.clear();item.second.conversionRate=0;
        const auto quote=LookupReportingRate(item.second.currency,series.currency,L"");
        if(quote.rate>0){
            item.second.conversionTarget=series.currency;item.second.conversionRate=quote.rate;
            stopFx.emplace(item.first,quote);
        }
    }
    auto view = mcst::BuildOpenPerformance(reported.openPositions.rows, snapshot.openPositions.ok, orders.rows, orders.ok, convertedTerms, series);
    if (!orders.stopSample.empty() && GetTickCount64()-orders.stopSampleTick<90000)
        for(auto& position:view.positions) mcst::ShowStopSample(position,orders.stopSample);
    if (snapshot.openPositions.ok && openLogSettings.enabled && mcst::StopIdentity(series.profile) == mcst::StopIdentity(openLogSettings.profile)) {
        std::int64_t minute = 0;
        if (mcst::PerformanceMinute(now(), minute))
            mcst::ApplyStrategyStopFallback(view, openStrategyLogs, orders.ok,
                openLogSettings.broker.empty() ? series.profile : openLogSettings.broker, minute, openLogSettings.maximumAgeHours, convertedTerms);
    }
    for(auto& p:view.positions) {
        if(p.logStop) p.stopStatus=L"WARNING: log only | "+p.stopStatus;
        else if(!p.stopKnown && p.stopStatus.find(L"WARNING:")!=0)
            p.stopStatus=L"WARNING: stop unverified | "+p.stopStatus;
    }
    mcst::EstimateBridgeStops(view,convertedTerms);
    for(auto& position:view.positions) {
        const auto fx=stopFx.find(position.key);
        if(position.stopKnown&&fx!=stopFx.end())
            position.stopStatus+=L" | ECB reference "+fx->second.reference+(fx->second.stale?L" (last known / stale)":L"");
    }
    mcst::SortPositionReports(view.positions);
    return view;
}

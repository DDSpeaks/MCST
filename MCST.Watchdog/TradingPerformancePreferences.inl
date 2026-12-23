// Included by AppConfig.cpp after its local INI helpers.

TradingPerformancePreferences LoadTradingPerformancePreferences()
{
    const auto path = GetConfigPath();
    TradingPerformancePreferences out;
    out.from = ReadString(path, L"TradingPerformance", L"from", L"");
    out.to = ReadString(path, L"TradingPerformance", L"to", L"");
    if (!mcst::ChartIsoDate(out.from) || !mcst::ChartIsoDate(out.to) || out.from > out.to)
        out.from = out.to = L"";
    const auto bounded = [&](const wchar_t* key) {
        auto value = ReadString(path, L"TradingPerformance", key, L"");
        if (value.size() > 255 || value.find_first_of(L"\r\n") != std::wstring::npos) value.clear();
        return value;
    };
    out.profile = bounded(L"profile"); out.account = bounded(L"account");
    out.seriesProfile = bounded(L"series_profile"); out.seriesAccount = bounded(L"series_account");
    out.currency = bounded(L"currency"); out.selectedMonth = bounded(L"selected_month");
    if (!mcst::ChartIsoDate(out.selectedMonth + L"-01")) out.selectedMonth.clear();
    out.visibleMonth = bounded(L"visible_month");
    if (!mcst::ChartIsoDate(out.visibleMonth + L"-01")) out.visibleMonth.clear();
    out.showAllRows = ReadBool(path, L"TradingPerformance", L"show_all_rows", false);
    return out;
}
bool SaveTradingPerformancePreferences(const TradingPerformancePreferences& preferences)
{
    if (!mcst::ChartIsoDate(preferences.from) || !mcst::ChartIsoDate(preferences.to) || preferences.from > preferences.to)
        return false;
    const auto path = GetConfigPath();
    const std::pair<const wchar_t*, std::wstring> values[] = {
        {L"from", preferences.from}, {L"to", preferences.to}, {L"profile", preferences.profile}, {L"account", preferences.account},
        {L"series_profile", preferences.seriesProfile}, {L"series_account", preferences.seriesAccount},
        {L"currency", preferences.currency}, {L"selected_month", preferences.selectedMonth}, {L"visible_month", preferences.visibleMonth}, {L"show_all_rows", preferences.showAllRows ? L"true" : L"false"}};
    for (const auto& value : values)
        if (value.second.size() > 255 || value.second.find_first_of(L"\r\n") != std::wstring::npos) return false;
    bool ok = true;
    for (const auto& value : values)
        ok = WritePrivateProfileStringW(L"TradingPerformance", value.first, value.second.c_str(), path.c_str()) && ok;
    WritePrivateProfileStringW(nullptr, nullptr, nullptr, path.c_str());
    return ok;
}

bool SaveTradingPerformanceShowAllRows(bool showAllRows)
{
    const auto path = GetConfigPath();
    const bool ok = WritePrivateProfileStringW(L"TradingPerformance", L"show_all_rows", showAllRows ? L"true" : L"false", path.c_str()) != FALSE;
    WritePrivateProfileStringW(nullptr, nullptr, nullptr, path.c_str());
    return ok;
}

OpenPerformancePreferences LoadOpenPerformancePreferences()
{
    OpenPerformancePreferences out;
    const auto path = GetConfigPath();
    const auto read = [&](const wchar_t* key) {
        auto value = ReadString(path, L"OpenPerformance", key, L"");
        if (value.size() > 255 || value.find_first_of(L"\r\n") != std::wstring::npos) value.clear();
        return value;
    };
    out.profile = read(L"profile"); out.account = read(L"account"); out.currency = read(L"currency");
    out.from = read(L"from"); out.to = read(L"to");
    // New key intentionally defaults existing installations to linked mode; old custom dates are retained.
    const auto period = read(L"history_period_v2");
    out.period = period == L"0" ? 0 : period == L"1" ? 1 : period == L"2" ? 2 : 3;
    if (!mcst::ChartIsoDate(out.from) || !mcst::ChartIsoDate(out.to) || out.from > out.to) out.from = out.to = L"";
    return out;
}
bool SaveOpenPerformancePreferences(const OpenPerformancePreferences& preferences)
{
    const auto path = GetConfigPath();
    bool ok = true;
    const std::pair<const wchar_t*, std::wstring> fields[] = {{L"profile", preferences.profile},
        {L"account", preferences.account}, {L"currency", preferences.currency}, {L"from", preferences.from},
        {L"to", preferences.to}, {L"period", std::to_wstring(preferences.period)}, {L"history_period_v2", std::to_wstring(preferences.period)}};
    for (const auto& field : fields) if (field.second.size() > 255 || field.second.find_first_of(L"\r\n") != std::wstring::npos) return false;
    for (const auto& field : fields) ok = WritePrivateProfileStringW(L"OpenPerformance", field.first, field.second.c_str(), path.c_str()) && ok;
    WritePrivateProfileStringW(nullptr, nullptr, nullptr, path.c_str());
    return ok;
}
std::wstring PerformanceInstrumentKey(const std::wstring& profile, const std::wstring& account, const std::wstring& instrument)
{
    std::wostringstream output;
    output << std::hex;
    // Encode lengths and every UTF-16 code unit. Names cannot inject INI sections or collide.
    for (const auto& field : {profile, account, instrument}) {
        output << field.size() << L"_";
        for (const auto character : field) output << std::setw(4) << std::setfill(L'0') << static_cast<unsigned>(character);
        output << L"_";
    }
    return output.str();
}
std::pair<std::wstring, std::wstring> LoadPerformanceInstrumentTerms(const std::wstring& profile,
    const std::wstring& account, const std::wstring& instrument)
{
    const auto key = PerformanceInstrumentKey(profile, account, instrument);
    const auto stored = ReadString(GetConfigPath(), L"OpenPerformance.Instruments", key.c_str(), L"");
    const auto separator = stored.find(L'|');
    if (separator == std::wstring::npos) return {};
    return {stored.substr(0, separator), stored.substr(separator + 1)};
}
bool SavePerformanceInstrumentTerms(const std::wstring& profile, const std::wstring& account,
    const std::wstring& instrument, const std::wstring& currency, const std::wstring& pointValue)
{
    if (profile.empty() || account.empty() || instrument.empty() || currency.size() != 3 || pointValue.empty() || pointValue.size() > 24) return false;
    for (wchar_t c : currency) if (c < L'A' || c > L'Z') return false;
    for (wchar_t c : pointValue) if ((c < L'0' || c > L'9') && c != L'.' && c != L',') return false;
    const auto key = PerformanceInstrumentKey(profile, account, instrument);
    const auto value = currency + L"|" + pointValue;
    const auto path = GetConfigPath();
    const bool ok = WritePrivateProfileStringW(L"OpenPerformance.Instruments", key.c_str(), value.c_str(), path.c_str()) != FALSE;
    WritePrivateProfileStringW(nullptr, nullptr, nullptr, path.c_str());
    return ok;
}

StrategyStopLogSettings LoadStrategyStopLogSettings()
{
    const auto path = GetConfigPath();
    StrategyStopLogSettings result;
    result.enabled = ReadBool(path, L"StrategyStopLogs", L"enabled", false);
    result.folder = ReadString(path, L"StrategyStopLogs", L"folder", result.folder.c_str());
    result.profile = ReadString(path, L"StrategyStopLogs", L"profile", L"");
    result.broker = ReadString(path, L"StrategyStopLogs", L"broker", L"");
    result.confirmedTradeIds = ReadString(path, L"StrategyStopLogs", L"confirmed_trade_ids", L"");
    const auto age = ReadString(path, L"StrategyStopLogs", L"maximum_age_hours", L"168");
    try { result.maximumAgeHours = std::stoi(age); } catch (...) { result.maximumAgeHours = 168; }
    result.maximumAgeHours = (std::max)(1, (std::min)(720, result.maximumAgeHours));
    return result;
}
bool SaveStrategyStopLogSettings(const StrategyStopLogSettings& settings)
{
    if (settings.enabled && (settings.folder.empty() || settings.profile.empty())) return false;
    const std::pair<const wchar_t*, std::wstring> values[] = {{L"enabled", settings.enabled ? L"true" : L"false"},
        {L"folder", settings.folder}, {L"profile", settings.profile}, {L"broker", settings.broker},
        {L"maximum_age_hours", std::to_wstring(settings.maximumAgeHours)}, {L"confirmed_trade_ids", settings.confirmedTradeIds}};
    const auto path = GetConfigPath();
    bool ok = settings.maximumAgeHours >= 1 && settings.maximumAgeHours <= 720;
    for (const auto& value : values) if (value.second.size() > 1024 || value.second.find_first_of(L"\r\n") != std::wstring::npos) return false;
    for (const auto& value : values) ok = WritePrivateProfileStringW(L"StrategyStopLogs", value.first, value.second.c_str(), path.c_str()) && ok;
    WritePrivateProfileStringW(nullptr, nullptr, nullptr, path.c_str());
    return ok;
}

std::wstring LoadPerformanceReportCurrency(const std::wstring& profile, const std::wstring& account)
{
    const auto key = PerformanceInstrumentKey(profile, account, L"");
    return ReadString(GetConfigPath(), L"PerformanceReportCurrency", key.c_str(), L"");
}
bool SavePerformanceReportCurrency(const std::wstring& profile, const std::wstring& account, const std::wstring& currency)
{
    if (profile.empty() || account.empty() || (!currency.empty() && currency != L"USD")) return false;
    const auto key = PerformanceInstrumentKey(profile, account, L"");
    const auto path = GetConfigPath();
    const bool ok = WritePrivateProfileStringW(L"PerformanceReportCurrency", key.c_str(), currency.c_str(), path.c_str()) != FALSE;
    WritePrivateProfileStringW(nullptr, nullptr, nullptr, path.c_str());
    return ok;
}

PerformanceHistoryPreferences LoadPerformanceHistoryPreferences() {
    PerformanceHistoryPreferences p;const auto path=GetConfigPath();
    const auto read=[&](const wchar_t* key){auto v=ReadString(path,L"PerformanceHistory",key,L"");if(v.size()>255||v.find_first_of(L"\r\n")!=std::wstring::npos)v.clear();return v;};
    p.profile=read(L"profile");p.account=read(L"account");p.currency=read(L"currency");
    auto year=read(L"year"),month=read(L"month");
    if(year.size()==4&&year!=L"9999"&&mcst::ChartIsoDate(year+L"-01-01"))p.year=std::stoi(year);
    if(!month.empty()&&month.size()<=2&&month.find_first_not_of(L"0123456789")==std::wstring::npos){const int m=std::stoi(month);if(m>=1&&m<=12)p.month=m;}
    p.peak=ReadBool(path,L"PerformanceHistory",L"high_water_mark",false);p.drawdown=ReadBool(path,L"PerformanceHistory",L"drawdown",false);return p;
}
bool SavePerformanceHistoryPreferences(const PerformanceHistoryPreferences& p) {
    if(p.year<1000||p.year>9998||p.month<1||p.month>12)return false;
    const auto path=GetConfigPath();
    const std::pair<const wchar_t*,std::wstring> fields[]={{L"profile",p.profile},{L"account",p.account},{L"currency",p.currency},{L"year",std::to_wstring(p.year)},{L"month",std::to_wstring(p.month)},{L"high_water_mark",p.peak?L"true":L"false"},{L"drawdown",p.drawdown?L"true":L"false"}};
    for(const auto& f:fields)if(f.second.size()>255||f.second.find_first_of(L"\r\n")!=std::wstring::npos)return false;
    bool ok=true;for(const auto& f:fields)ok=WritePrivateProfileStringW(L"PerformanceHistory",f.first,f.second.c_str(),path.c_str())&&ok;
    WritePrivateProfileStringW(nullptr,nullptr,nullptr,path.c_str());return ok;
}

std::wstring LoadReportingCurrency() {
    const auto c=ReadString(GetConfigPath(),L"Reporting",L"currency",L"");
    return c==L"EUR"||c==L"USD"?c:L"";
}
bool SaveReportingCurrency(const std::wstring& c) {
    if(c!=L"EUR"&&c!=L"USD")return false;
    const auto path=GetConfigPath();
    if(!WritePrivateProfileStringW(L"Reporting",L"currency",c.c_str(),path.c_str()))return false;
    WritePrivateProfileStringW(nullptr,nullptr,nullptr,path.c_str());
    return true;
}

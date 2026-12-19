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
    return WritePrivateProfileStringW(nullptr, nullptr, nullptr, path.c_str()) && ok;
}

bool SaveTradingPerformanceShowAllRows(bool showAllRows)
{
    const auto path = GetConfigPath();
    const bool ok = WritePrivateProfileStringW(L"TradingPerformance", L"show_all_rows", showAllRows ? L"true" : L"false", path.c_str()) != FALSE;
    return WritePrivateProfileStringW(nullptr, nullptr, nullptr, path.c_str()) && ok;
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
    const auto period = read(L"period");
    out.period = period == L"0" ? 0 : period == L"2" ? 2 : 1;
    if (!mcst::ChartIsoDate(out.from) || !mcst::ChartIsoDate(out.to) || out.from > out.to) out.from = out.to = L"";
    return out;
}
bool SaveOpenPerformancePreferences(const OpenPerformancePreferences& preferences)
{
    const auto path = GetConfigPath();
    bool ok = true;
    const std::pair<const wchar_t*, std::wstring> fields[] = {{L"profile", preferences.profile},
        {L"account", preferences.account}, {L"currency", preferences.currency}, {L"from", preferences.from},
        {L"to", preferences.to}, {L"period", std::to_wstring(preferences.period)}};
    for (const auto& field : fields) if (field.second.size() > 255 || field.second.find_first_of(L"\r\n") != std::wstring::npos) return false;
    for (const auto& field : fields) ok = WritePrivateProfileStringW(L"OpenPerformance", field.first, field.second.c_str(), path.c_str()) && ok;
    return WritePrivateProfileStringW(nullptr, nullptr, nullptr, path.c_str()) && ok;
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
    return WritePrivateProfileStringW(L"OpenPerformance.Instruments", key.c_str(), value.c_str(), path.c_str()) &&
        WritePrivateProfileStringW(nullptr, nullptr, nullptr, path.c_str());
}

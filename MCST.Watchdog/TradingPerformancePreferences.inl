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

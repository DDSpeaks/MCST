// Research only. Uses the approved current-build getter; never promotes page offsets.
bool BuildInstrumentResearch(const Snapshot& snapshot, const TrackerCompatibilityProfile& profile,
    std::uintptr_t tab, const std::vector<RttiVtableRecord>& gridTypes, std::string& payload, bool orderStops = false)
{
    (void)gridTypes;
    const auto report = std::make_shared<std::string>();
    const auto work = std::make_shared<GuidedUiWork>();
    std::weak_ptr<GuidedUiWork> weakWork = work;
    work->action = [snapshot, profile, tab, report, weakWork, orderStops]() {
        const auto activeWork = weakWork.lock();
        if (!activeWork) return;
        std::ostringstream out;
        out << "MCST instrument research 1.22.51\n"
            << "PID=" << snapshot.processId << " module_timestamp=" << snapshot.atonpTrackerPeTimestamp
            << " module_size=" << snapshot.atonpTrackerSize << "\n"
            << "Research samples only; no column semantics or production Orders authorization inferred.\n"
            << "No tab changes, order actions, configuration writes or unknown function calls.\n";
        if (!snapshot.trackerFound || !snapshot.trackerInSameProcess || !tab || !profile.matched ||
            profile.mode != L"validated_current" || profile.requiredGetterCode.empty() ||
            !profile.flexGridVtableRva || !profile.getTextRva || !profile.rowsOffset1 || !profile.rowsOffset2 || !DynamicTrackerWindowLinked(snapshot, tab))
        {
            out << "BLOCKED: exact approved current profile and Tracker linkage required.\n";
            out << WideToUtf8(profile.diagnostic) << "\n";
            *report = out.str(); return;
        }
        const auto deadline = GetTickCount64() + 2000;
        std::size_t samples = 0;
        for (const char* type : {".?AVCStrategyOrdersPage@ATOnPTracker@@", ".?AVCOrdersPage@ATOnPTracker@@",
            ".?AVCAccountsPage@ATOnPTracker@@", ".?AVCOpenPositionsPage@ATOnPTracker@@",
            ".?AVCPositionsHistoryPage@ATOnPTracker@@", ".?AVCLogsPage@ATOnPTracker@@",
            ".?AVCStrategyPositionsPage@ATOnPTracker@@", ".?AVCAlertsPage@ATOnPTracker@@"})
        {
            if (orderStops && std::string(type)!=".?AVCStrategyOrdersPage@ATOnPTracker@@") break;
            if (GetTickCount64() >= deadline || samples >= 8) { out << "PARTIAL: time/sample limit reached\n"; break; }
            std::string diagnostic;
            const auto identities = ResolveRttiVtables(snapshot, type, diagnostic);
            out << "TYPE " << type << " identities=" << identities.size() << " " << diagnostic << "\n";
            for (std::size_t pageOffset = 0x20; pageOffset < 0x200 && GetTickCount64() < deadline; pageOffset += sizeof(std::uintptr_t))
            {
                if(orderStops && pageOffset!=0x60) continue;
                std::uintptr_t page = 0, pageVtable = 0;
                if (!SafeReadValue(reinterpret_cast<void*>(tab + pageOffset), page) || !page ||
                    !SafeReadValue(reinterpret_cast<void*>(page), pageVtable)) continue;
                const bool typed = std::any_of(identities.begin(), identities.end(), [&](const RttiVtableRecord& item) {
                    return pageVtable == item.vtable;
                });
                if (!typed) continue;
                out << "PAGE candidate tab_offset=" << HexValue(pageOffset) << " object=" << HexValue(page) << "\n";
                for (std::size_t gridOffset = 0x20; gridOffset < 0x300 && GetTickCount64() < deadline && samples < 8; gridOffset += sizeof(std::uintptr_t))
                {
                    if(orderStops && gridOffset!=0x118) continue;
                    std::uintptr_t grid = 0, table = 0, method = 0;
                    if (!SafeReadValue(reinterpret_cast<void*>(page + gridOffset), grid) || !grid ||
                        !SafeReadValue(reinterpret_cast<void*>(grid), table) ||
                        table != snapshot.atonpTrackerBase + profile.flexGridVtableRva ||
                        !SafeReadValue(reinterpret_cast<void*>(table + profile.getTextSlot * sizeof(std::uintptr_t)), method) ||
                        method != snapshot.atonpTrackerBase + profile.getTextRva) continue;
                    out << "GRID candidate page_offset=" << HexValue(gridOffset) << " object=" << HexValue(grid)
                        << " sample_coordinates: rows 0..23, columns 0..31; headers NOT assumed\n";
                    std::uint32_t rows = 0, mirror = 0;
                    std::wstring hash, code;
                    DWORD codeBytes = 0;
                    if (!SafeReadValue(reinterpret_cast<void*>(grid + profile.rowsOffset1), rows) ||
                        !SafeReadValue(reinterpret_cast<void*>(grid + profile.rowsOffset2), mirror) ||
                        rows != mirror || rows > 100000 ||
                        !TrackerGetterCodeIdentity(snapshot, method, hash, codeBytes, &code) || code != profile.requiredGetterCode)
                    {
                        out << "BLOCKED: row layout or exact getter code mismatch\n"; continue;
                    }
                    ++samples;
                    out << "capacity=" << rows << "\n";
                    if(orderStops) {
                        if(snapshot.atonpTrackerPeTimestamp!=1795377623 || snapshot.atonpTrackerSize!=3354624 || rows!=25000) {
                            *report="UNSUPPORTED";return;
                        }
                        std::ostringstream stops;
                        stops<<"ORDERS198 "<<snapshot.processId<<" "<<rows<<"\n";
                        const auto cell=[&](unsigned row,unsigned col,std::wstring& value) {
                            if(activeWork->cancelled.load() || GetTickCount64()>=deadline) return false;
                            constexpr unsigned chars=256;
                            std::array<wchar_t,chars+64> buffer{};
                            std::fill(buffer.begin()+chars,buffer.end(),wchar_t{0x55AA});
                            DWORD seh=0;
                            if(!MCBridge_CallFlexGridGetTextWithSeh(reinterpret_cast<void*>(grid),
                                reinterpret_cast<void*>(method),row,col,buffer.data(),chars,&seh) || seh ||
                                !std::all_of(buffer.begin()+chars,buffer.end(),[](wchar_t c){return c==wchar_t{0x55AA};})) return false;
                            auto end=std::find(buffer.begin(),buffer.begin()+chars,wchar_t{0});
                            if(end>=buffer.begin()+chars-1) return false;
                            value.assign(buffer.begin(),end);
                            return value.find_first_of(L"\t\r\n")==std::wstring::npos;
                        };
                        for(unsigned row=0;row<rows;++row) {
                            std::wstring value;
                            if(!cell(row,7,value)){*report="PARTIAL";return;}
                            if(value!=L"Stop") continue;
                            stops<<row;
                            for(unsigned col : {2u,3u,8u,9u,10u,11u,12u,13u,17u,18u,19u,20u}){
                                if(!cell(row,col,value)){*report="PARTIAL";return;}
                                stops<<'\t'<<WideToUtf8(value);
                            }
                            stops<<"\n";
                            if(static_cast<std::streamoff>(stops.tellp())>1800000){*report="PARTIAL";return;}
                        }
                        stops<<"END\n";*report=stops.str();return;
                    }
                    for (unsigned row = 0; row < (std::min)(rows, 24u); ++row)
                    {
                        for (unsigned column = 0; column < 32; ++column)
                        {
                            if (activeWork->cancelled.load() || GetTickCount64() >= deadline || static_cast<std::streamoff>(out.tellp()) > 1024 * 1024)
                            { out << "PARTIAL: cancelled or UI time budget exhausted\n"; *report = out.str(); return; }
                            constexpr unsigned chars = 2048, guards = 64;
                            std::array<wchar_t, chars + guards> buffer{};
                            std::fill(buffer.begin() + chars, buffer.end(), wchar_t{0x55AA});
                            DWORD seh = 0;
                            const int read = MCBridge_CallFlexGridGetTextWithSeh(reinterpret_cast<void*>(grid),
                                reinterpret_cast<void*>(method), row, column, buffer.data(), chars, &seh);
                            const bool intact = std::all_of(buffer.begin() + chars, buffer.end(), [](wchar_t c) { return c == wchar_t{0x55AA}; });
                            const auto terminator = std::find(buffer.begin(), buffer.begin() + chars, wchar_t{0});
                            if (!read || !intact || terminator == buffer.begin() + chars || terminator == buffer.begin() + chars - 1)
                            {
                                out << "STOP: getter failure/truncation row=" << row << " column=" << column << " seh=" << seh << " guard_ok=" << intact << "\n";
                                *report = out.str(); return;
                            }
                            out << "CELL\t" << row << '\t' << column << '\t'
                                << V153EscapeField(std::wstring(buffer.begin(), terminator)) << "\n";
                        }
                    }
                }
            }
        }
        out << "samples=" << samples << "\nUnlisted RTTI identities and all private instrument metadata remain unverified.\n";
        *report = out.str();
    };
    std::wstring diagnostic;
    if (!RunGuidedOnTrackerUi(snapshot, work, diagnostic))
    {
        payload = "MCST instrument research failed: " + WideToUtf8(diagnostic); return false;
    }
    payload = *report;
    return !payload.empty();
}

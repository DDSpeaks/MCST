// Included inside the Bridge implementation's anonymous namespace.
// No research dumps, no environment-variable opt-in, no normal read authorization before Commit.
struct GuidedPageResult
{
    bool ok = false;
    bool complete = false;
    std::wstring diagnostic;
    std::vector<std::vector<std::wstring>> rows;
    std::wstring sample;
    std::size_t scanned = 0;
    std::size_t capacity = 0;
    std::size_t calls = 0;
    std::size_t wireBytes = 0;
    unsigned columns=0;
};
struct GuidedSession
{
    mcst::TrackerValidationProgress progress;
    Snapshot baseline;
    TrackerCompatibilityProfile profile;
    std::uintptr_t tabView = 0;
    std::array<std::uintptr_t, 4> grids{};
    std::array<GuidedPageResult, 4> tables;
    std::array<ULONGLONG, 4> captured{};
    bool researchTrial=false; // Never persist a new-build test profile.
};
thread_local GuidedSession g_guidedSession; // One persistent pipe connection, one MC PID.
constexpr std::size_t kGuidedMaximumRows = 100000;
constexpr std::size_t kGuidedMaximumText = 3 * 1024 * 1024;
constexpr unsigned kGuidedColumns[] = {12, 8, 6, 8};
constexpr std::size_t kGuidedPageOffsets[] = {0x58, 0x68, 0x80, 0x78};
constexpr const char* kGuidedPageNames[] = {"Accounts", "Open Positions", "Recent Logs", "Position History"};

bool RunGuidedOnTrackerUi(const Snapshot& snapshot, const std::shared_ptr<GuidedUiWork>& work,
    std::wstring& diagnostic)
{
    if (!work->event) { diagnostic = L"Could not allocate UI completion event"; return false; }
    bool expected = false;
    if (!g_guidedUiRunning.compare_exchange_strong(expected, true))
    { diagnostic = L"A Tracker UI request is still pending. Wait or restart this MC instance if its UI is hung."; return false; }
    std::string why;
    if (!EnsureTrackerDispatchSubclass(snapshot.trackerWindow, why))
    { g_guidedUiRunning.store(false); diagnostic.assign(why.begin(), why.end()); return false; }
    {
        std::lock_guard<std::mutex> guard(g_guidedUiMutex);
        g_guidedUiPending = work;
    }
    if (!PostMessageW(snapshot.trackerWindow, kGuidedTrackerDispatchMessage, 0, 0))
    {
        std::lock_guard<std::mutex> guard(g_guidedUiMutex);
        g_guidedUiPending.reset(); g_guidedUiRunning.store(false);
        diagnostic = L"Could not post the Tracker UI read request"; return false;
    }
    if (WaitForSingleObject(work->event, 12000) != WAIT_OBJECT_0 || !work->complete.load())
    { work->cancelled.store(true); diagnostic = L"Tracker UI did not complete in 12 seconds; result rejected"; return false; }
    if (work->failed) { diagnostic = L"Tracker UI read raised a C++ exception; result rejected"; return false; }
    return true;
}

bool GuidedAnchors(const Snapshot&,const TrackerCompatibilityProfile&,std::uintptr_t,std::size_t,std::uintptr_t&,std::uint32_t&,std::wstring&);
bool GuidedRunPage(GuidedSession&,std::size_t,unsigned,GuidedPageResult&,std::wstring&);

// Approved current-build normal reads use the same Tracker UI thread as validation.
V153GridSectionResult ReadValidatedTrackerSectionOnUi(
    const Snapshot& snapshot, const std::vector<RttiVtableRecord>& types, std::uintptr_t tab,
    const TrackerCompatibilityProfile& profile, const char* name, std::size_t pageOffset,
    unsigned int firstColumn, unsigned int columnCount, unsigned int maxScan,
    unsigned int maxReturn, unsigned int emptyStop)
{
    if (name && std::string(name)=="position_history" && profile.positionHistoryPageOffset==0x78 && pageOffset==0x78) {
        V153GridSectionResult full;full.name=name;
        GuidedSession read;read.baseline=snapshot;read.profile=profile;read.tabView=tab;
        std::uint32_t capacity=0;
        if(!GuidedAnchors(snapshot,profile,tab,3,read.grids[3],capacity,full.diagnostic))return full;
        GuidedPageResult table;
        if(!GuidedRunPage(read,3,3,table,full.diagnostic)||!table.complete)return full;
        if(table.wireBytes>2*1024*1024){full.diagnostic=L"Complete history exceeds 2 MiB snapshot budget; monthly collection withheld";return full;}
        full.ok=true;full.reportedRows=static_cast<std::uint32_t>(table.capacity);
        full.callsAttempted=full.callsSucceeded=table.calls;full.rows=std::move(table.rows);
        full.diagnostic=L"Complete Position History scan; every allocated slot checked, including empty gaps; rows="+std::to_wstring(full.rows.size());
        return full;
    }
    auto result = std::make_shared<V153GridSectionResult>();
    auto work = std::make_shared<GuidedUiWork>();
    auto uiProfile = profile;
    uiProfile.mode = L"validated_current_ui"; // Avoid recursively dispatching.
    const std::string section = name ? name : "unknown";
    work->action = [result, snapshot, types, tab, uiProfile, section, pageOffset,
        firstColumn, columnCount, maxScan, maxReturn, emptyStop]() mutable {
        if (!DynamicTrackerWindowLinked(snapshot, tab))
        { result->name = section; result->diagnostic = L"Approved Tracker object is not linked to this Tracker window"; return; }
        uiProfile.uiReadDeadline = GetTickCount64() + 8000;
        *result = ReadV153GridSection(snapshot, types, tab, uiProfile, section.c_str(),
            pageOffset, firstColumn, columnCount, maxScan, maxReturn, emptyStop);
    };
    std::wstring diagnostic;
    if (!RunGuidedOnTrackerUi(snapshot, work, diagnostic))
    { V153GridSectionResult failed; failed.name = section; failed.diagnostic = diagnostic; return failed; }
    return *result;
}

std::wstring GuidedCurrentGetterCode()
{
    return L"405355565741564881EC8000000048C7442448FEFFFFFF488B050AF216004833C44889442470498BF1458BF08BEA488BD9488D4C2450E8E5CEECFF904885F60F84FA0000008BBC24D000000085FF0F84EB000000488D8B90020000488D4424404889442428488D44244448894424204C8D4C2450458BC68BD5E8A2CC020084C00F84B90000008D5FFF488D4C2450E80D9EECFF4C8BC08BD7448BCB488BCEFF153C62090085C00F8493000000E81F39EDFF488BD8E877B7FFFFE81239EDFF488BC8488D0578CF0A004889442430488D058C030D004889442428488D05F0030D00488944242041B8C1030000488D155E000D00E8D9F8ECFF83F8017508FF1596560900EB3B3D0440008075340FB6431084C07509488B03488BCBFF5008807B11007408488BCBE81638EDFFFF1588560900488BC8BAFFFFFFFFFF157256090090488D4C2450E887D3ECFF488B4C24704833CCE83AEA05004881C480000000415E5F5E5D5BC3";
}

bool GuidedAnchors(const Snapshot& snapshot, const TrackerCompatibilityProfile& profile,
    std::uintptr_t tab, std::size_t page, std::uintptr_t& grid, std::uint32_t& rows,
    std::wstring& diagnostic)
{
    std::uintptr_t pageObject = 0, vtable = 0, method = 0;
    std::uint32_t mirror = 0;
    std::wostringstream evidence;
    evidence << L"PID=" << snapshot.processId << L" page_index=" << page
        << L" tab=0x" << std::hex << std::uppercase << tab
        << L" module_base=0x" << snapshot.atonpTrackerBase;
    const auto fail = [&](const wchar_t* stage) {
        diagnostic = std::wstring(L"ANCHOR_FAILURE stage=") + stage + L"; " + evidence.str();
        return false;
    };
    if (page >= 4) return fail(L"page_index_out_of_range");
    const auto readPointer = [&](std::uintptr_t address, std::uintptr_t& value, const wchar_t* label) {
        const bool ok = SafeReadValue(reinterpret_cast<void*>(address), value);
        evidence << L"; " << label << L"_address=0x" << std::hex << address
            << L" read=" << (ok ? L"yes" : L"no");
        if (ok) evidence << L" value=0x" << value;
        return ok;
    };
    if (!readPointer(tab + kGuidedPageOffsets[page], pageObject, L"page_pointer")) return fail(L"page_pointer_unreadable");
    if (!pageObject) return fail(L"page_pointer_null");
    if (!readPointer(pageObject + profile.gridMemberOffset, grid, L"grid_pointer")) return fail(L"grid_pointer_unreadable");
    if (!grid) return fail(L"grid_pointer_null");
    if (!readPointer(grid, vtable, L"grid_vtable")) return fail(L"grid_vtable_unreadable");
    evidence << L"; expected_vtable=0x" << snapshot.atonpTrackerBase + profile.flexGridVtableRva;
    if (vtable != snapshot.atonpTrackerBase + profile.flexGridVtableRva) return fail(L"grid_vtable_mismatch");
    if (!readPointer(vtable + profile.getTextSlot * sizeof(std::uintptr_t), method, L"getter_pointer")) return fail(L"getter_pointer_unreadable");
    evidence << L"; expected_getter=0x" << snapshot.atonpTrackerBase + profile.getTextRva;
    if (method != snapshot.atonpTrackerBase + profile.getTextRva) return fail(L"getter_pointer_mismatch");
    const auto readRows = [&](std::size_t offset, std::uint32_t& value, const wchar_t* label) {
        const bool ok = SafeReadValue(reinterpret_cast<void*>(grid + offset), value);
        evidence << L"; " << label << L"_address=0x" << std::hex << grid + offset
            << L" read=" << (ok ? L"yes" : L"no");
        if (ok) evidence << L" value=" << std::dec << value << L" (0x" << std::hex << value << L")";
        return ok;
    };
    if (!readRows(profile.rowsOffset1, rows, L"rows_1")) return fail(L"rows_1_unreadable");
    if (!readRows(profile.rowsOffset2, mirror, L"rows_2")) return fail(L"rows_2_unreadable");
    if (rows != mirror) return fail(L"mirrored_rows_mismatch");
    evidence << L"; maximum_rows=" << std::dec << kGuidedMaximumRows;
    if (rows > kGuidedMaximumRows) return fail(L"row_capacity_exceeded");
    std::wstring hash, code; DWORD bytes = 0;
    const bool identityOk = TrackerGetterCodeIdentity(snapshot, method, hash, bytes, &code);
    evidence << L"; code_identity_read=" << (identityOk ? L"yes" : L"no")
        << L" function_bytes=" << bytes << L" expected_bytes=" << profile.requiredGetterCode.size() / 2;
    if (!identityOk) return fail(L"getter_code_identity_unreadable");
    if (code != profile.requiredGetterCode) return fail(L"getter_code_mismatch");
    return true;
}

GuidedPageResult GuidedReadPage(const Snapshot& snapshot, const TrackerCompatibilityProfile& profile,
    std::uintptr_t tab, std::uintptr_t expectedGrid, std::size_t page, unsigned step,
    const std::atomic<bool>& cancelled, HANDLE clientPipe, unsigned firstRow)
{
    GuidedPageResult result;
    if (GetCurrentThreadId() != snapshot.trackerThreadId)
    { result.diagnostic = L"Read blocked outside the Tracker UI thread"; return result; }
    if (!DynamicTrackerWindowLinked(snapshot, tab))
    { result.diagnostic = L"Tracker object is no longer linked to the selected Tracker window"; return result; }
    std::uintptr_t grid = 0; std::uint32_t capacity = 0;
    if (!GuidedAnchors(snapshot, profile, tab, page, grid, capacity, result.diagnostic) || grid != expectedGrid)
    { if (result.diagnostic.empty()) result.diagnostic = L"Grid object changed; restart validation"; return result; }
    result.capacity = capacity;
    const unsigned rowsToRead = step == 3 ? capacity : (std::min)(capacity, 1u);
    unsigned columns = step == 1 ? 1u : kGuidedColumns[page];
    Research30625Coordinates coordinateWitness;
    const bool mappedTrial=profile.mode==L"mapped_research_trial";
    if(mappedTrial){
        // Existing exact current-build coordinate code proves the valid index
        // vector bounds, not actual non-empty rows. Do not query beyond it.
        Research30625Coordinates a,b;
        if(!Research30625CoordinateCode(snapshot)||!Research30625ReadCoordinates(grid,a)||
           !Research30625ReadCoordinates(grid,b)||!(a==b)||a.columns<2||a.columns>4096){
            result.diagnostic=L"Trial column-coordinate witness missing or unstable";return result;
        }
        columns=(std::min)(columns,static_cast<unsigned>(a.columns-1));coordinateWitness=a;
    }
    result.columns=columns;
    const ULONGLONG started = GetTickCount64();
    const ULONGLONG deadline = started + 2000;
    const unsigned endRow = (std::min)(rowsToRead, firstRow + 128u);
    for (unsigned row = firstRow; row < endRow; ++row)
    {
        std::vector<std::wstring> cells;
        for (unsigned col = 1; col <= columns; ++col)
        {
            if (cancelled.load() || !PeekNamedPipe(clientPipe, nullptr, 0, nullptr, nullptr, nullptr) || GetTickCount64() >= deadline)
            { result.diagnostic = L"Read cancelled or exceeded two-second UI chunk budget; incomplete data rejected"; return result; }
            constexpr std::size_t chars = 2048, guardChars = 64;
            std::array<wchar_t, chars + guardChars> buffer{};
            std::fill(buffer.begin() + chars, buffer.end(), wchar_t{0x55AA});
            DWORD seh = 0;
            if (!MCBridge_CallFlexGridGetTextWithSeh(reinterpret_cast<void*>(grid),
                reinterpret_cast<void*>(snapshot.atonpTrackerBase + profile.getTextRva),
                row, col, buffer.data(), static_cast<unsigned>(chars), &seh) || seh)
            { result.diagnostic = L"GetText failed at row " + std::to_wstring(row) + L", column " + std::to_wstring(col) + L", SEH " + std::to_wstring(seh); return result; }
            if (!std::all_of(buffer.begin() + chars, buffer.end(), [](wchar_t c) { return c == wchar_t{0x55AA}; }))
            { result.diagnostic = L"GetText damaged its output guard; stop this MC test instance"; return result; }
            const auto terminator=std::find(buffer.begin(),buffer.begin()+chars,wchar_t{0});
            if(terminator>=buffer.begin()+chars-1)
            { result.diagnostic = L"Cell text may have been truncated; data rejected"; return result; }
            const std::wstring value(buffer.begin(),terminator);
            result.wireBytes += mcst::ValidationEscape(WideToUtf8(value)).size() + 1;
            if (result.wireBytes > kGuidedMaximumText)
            { result.diagnostic = L"Page exceeds 3 MiB escaped-result budget; incomplete data rejected"; return result; }
            ++result.calls; cells.push_back(value);
        }
        ++result.scanned;
        result.wireBytes += 4;
        if (!V153RowIsEmpty(cells))
        {
            if (result.sample.empty())
                for (const auto& value : cells) if (!value.empty()) { result.sample = value; break; }
            result.rows.push_back(std::move(cells));
        }
        if (GetTickCount64() - started >= 50) break; // Yield to MC between row-aligned chunks.
    }
    std::uintptr_t afterGrid = 0; std::uint32_t afterRows = 0;
    if (!GuidedAnchors(snapshot, profile, tab, page, afterGrid, afterRows, result.diagnostic) ||
        afterGrid != grid || afterRows != capacity)
    { result.diagnostic = L"Grid identity or row capacity changed during read; repeat the session"; return result; }
    if(mappedTrial){
        Research30625Coordinates after;
        if(!Research30625ReadCoordinates(grid,after)||!(coordinateWitness==after)){
            result.diagnostic=L"Trial column-coordinate identity changed; retry";return result;
        }
    }
    result.ok = true;
    result.complete = step == 3 && result.scanned == result.capacity;
    result.diagnostic = result.complete ? L"All row slots read; compare every returned non-empty row with MC" : L"Bounded preliminary read; not a complete table";
    return result;
}

bool GuidedRunPage(GuidedSession& session, std::size_t page, unsigned step, GuidedPageResult& result,
    std::wstring& diagnostic)
{
    result = GuidedPageResult{};
    const ULONGLONG deadline = GetTickCount64() + 120000;
    unsigned nextRow = 0;
    for (;;) {
        if (GetTickCount64() >= deadline || !PeekNamedPipe(g_guidedRequestPipe, nullptr, 0, nullptr, nullptr, nullptr))
        { diagnostic = L"Full read cancelled or exceeded 120-second page budget; incomplete data rejected"; return false; }
        auto output = std::make_shared<GuidedPageResult>();
        auto work = std::make_shared<GuidedUiWork>();
        const Snapshot snapshot = session.baseline;
        const auto profile = session.profile;
        const auto tab = session.tabView, grid = session.grids[page];
        std::weak_ptr<GuidedUiWork> weak = work;
        const HANDLE clientPipe = g_guidedRequestPipe;
        work->action = [output, weak, snapshot, profile, tab, grid, page, step, clientPipe, nextRow] {
            if (const auto live = weak.lock())
                *output = GuidedReadPage(snapshot, profile, tab, grid, page, step, live->cancelled, clientPipe, nextRow);
        };
        if (!RunGuidedOnTrackerUi(snapshot, work, diagnostic)) return false;
        if (!output->ok) { diagnostic = output->diagnostic; return false; }
        if (nextRow && (output->capacity != result.capacity || output->columns != result.columns))
        { diagnostic = L"Row capacity changed between UI chunks; restart validation"; return false; }
        result.capacity = output->capacity;result.columns=output->columns;
        result.scanned += output->scanned; result.calls += output->calls;
        result.wireBytes += output->wireBytes;
        if (result.wireBytes > kGuidedMaximumText)
        { diagnostic = L"Page exceeds 3 MiB escaped-result budget; incomplete data rejected"; return false; }
        if (result.sample.empty()) result.sample = output->sample;
        for (auto& row : output->rows) result.rows.push_back(std::move(row));
        nextRow += static_cast<unsigned>(output->scanned);
        const auto target = step == 3 ? result.capacity : (std::min)(result.capacity, std::size_t{1});
        if (nextRow >= target) break;
        if (!output->scanned) { diagnostic = L"UI chunk made no progress; incomplete data rejected"; return false; }
    }
    result.ok = true;
    result.complete = step == 3 && result.scanned == result.capacity;
    diagnostic = result.diagnostic = result.complete
        ? L"All capacity slots read in UI chunks; ROWS counts only non-empty rows. Compare every returned row with MC."
        : L"Preliminary read; CAPACITY is allocated slots, not the number of accounts or positions.";
    return true;
}

std::string GuidedStatePayload(const Snapshot& snapshot, const std::wstring& message,
    const GuidedPageResult* pageResult = nullptr, std::size_t page = 0)
{
    std::ostringstream out;
    out << "MCST_TRACKER_VALIDATION_V1\nPID\t" << snapshot.processId << "\nBRIDGE\t" << kBridgeVersion
        << "\nACTIVE\t" << (g_guidedSession.progress.active ? 1 : 0)
        << "\nNATIVE_TRIAL\t" << (g_guidedSession.researchTrial ? 1 : 0)
        << "\nMESSAGE\t" << mcst::ValidationEscape(WideToUtf8(message)) << "\nPHASES";
    for (const auto phase : g_guidedSession.progress.phase) out << '\t' << phase;
    out << "\n";
    if (pageResult)
    {
        out << "PAGE\t" << page << "\nROWS\t" << pageResult->rows.size()
            << "\nSCANNED\t" << pageResult->scanned << "\nCAPACITY\t" << pageResult->capacity
            << "\nCALLS\t" << pageResult->calls << "\nCOLUMNS\t" << pageResult->columns << "\nCOMPLETE\t" << (pageResult->complete ? 1 : 0)
            << "\nSAMPLE\t" << mcst::ValidationEscape(WideToUtf8(pageResult->sample)) << '\n';
        for (const auto& row : pageResult->rows)
        {
            out << "ROW";
            for (const auto& value : row) out << '\t' << mcst::ValidationEscape(WideToUtf8(value));
            out << '\n';
        }
    }
    out << "END\n";
    return out.str();
}

bool ReadMappedResearchOrders(GuidedSession& session,GuidedPageResult& report,std::wstring& diagnostic)
{
    if(!session.researchTrial)return false;
    auto output=std::make_shared<GuidedPageResult>();auto work=std::make_shared<GuidedUiWork>();
    auto weak=std::weak_ptr<GuidedUiWork>(work);
    const auto snapshot=session.baseline;const auto tab=session.tabView;const auto profile=session.profile;
    work->action=[output,weak,snapshot,tab,profile]{
        const auto active=weak.lock();if(!active)return;
        if(!DynamicTrackerWindowLinked(snapshot,tab)){output->diagnostic=L"Tracker window identity changed";return;}
        std::string detail;auto types=ResolveRttiVtables(snapshot,".?AVCStrategyOrdersPage@ATOnPTracker@@",detail);
        std::uintptr_t page=0,grid=0,vt=0,method=0,pt=0;std::uint32_t a=0,b=0;
        if(!SafeReadValue(reinterpret_cast<void*>(tab+0x60),page)||!page||
           !SafeReadValue(reinterpret_cast<void*>(page),pt)||
           !std::any_of(types.begin(),types.end(),[&](const auto& t){return t.vtable==pt;})||
           !SafeReadValue(reinterpret_cast<void*>(page+0x118),grid)||!grid||
           !SafeReadValue(reinterpret_cast<void*>(grid),vt)||vt!=snapshot.atonpTrackerBase+profile.flexGridVtableRva||
           !SafeReadValue(reinterpret_cast<void*>(vt+profile.getTextSlot*sizeof(std::uintptr_t)),method)||method!=snapshot.atonpTrackerBase+profile.getTextRva||
           !SafeReadValue(reinterpret_cast<void*>(grid+profile.rowsOffset1),a)||!SafeReadValue(reinterpret_cast<void*>(grid+profile.rowsOffset2),b)||a!=b||a>100000){
            output->diagnostic=L"Orders anchors or mapped capacity could not be verified";return;
        }
        std::wstring hash,code;DWORD size=0;Research30625Coordinates x,y;
        if(!TrackerGetterCodeIdentity(snapshot,method,hash,size,&code)||code!=profile.requiredGetterCode||
           !Research30625CoordinateCode(snapshot)||!Research30625ReadCoordinates(grid,x)||!Research30625ReadCoordinates(grid,y)||!(x==y)||x.columns<2){
            output->diagnostic=L"Orders getter or column witness missing";return;
        }
        const unsigned columns=static_cast<unsigned>((std::min)(x.columns-1,std::uint64_t{22}));
        const unsigned rows=(std::min)(a,24u);const auto deadline=GetTickCount64()+1500;
        output->capacity=a;output->columns=columns;
        for(unsigned row=0;row<rows;++row){
            std::vector<std::wstring> cells;
            for(unsigned col=1;col<=columns;++col){
                if(active->cancelled.load()||GetTickCount64()>=deadline){output->diagnostic=L"Orders sample cancelled or time budget reached";return;}
                constexpr unsigned chars=2048;std::array<wchar_t,chars+64> buffer{};
                std::fill(buffer.begin()+chars,buffer.end(),wchar_t{0x55AA});DWORD seh=0;
                if(!MCBridge_CallFlexGridGetTextWithSeh(reinterpret_cast<void*>(grid),reinterpret_cast<void*>(method),row,col,buffer.data(),chars,&seh)||seh||
                   !std::all_of(buffer.begin()+chars,buffer.end(),[](wchar_t c){return c==wchar_t{0x55AA};})){
                    output->diagnostic=L"Orders sample getter or output guard failed; stop this test MC";return;
                }
                auto end=std::find(buffer.begin(),buffer.begin()+chars,wchar_t{0});
                if(end>=buffer.begin()+chars-1){output->diagnostic=L"Orders sample cell potentially truncated";return;}
                cells.emplace_back(buffer.begin(),end);++output->calls;
                output->wireBytes+=mcst::ValidationEscape(WideToUtf8(cells.back())).size()+1;
                if(output->wireBytes>1024*1024){output->diagnostic=L"Orders sample text budget exceeded; rejected";return;}
            }
            ++output->scanned;
            if(!V153RowIsEmpty(cells))output->rows.push_back(std::move(cells));
        }
        std::uintptr_t pg=0,gr=0;std::uint32_t a2=0,b2=0;Research30625Coordinates z;
        if(!SafeReadValue(reinterpret_cast<void*>(tab+0x60),pg)||pg!=page||
           !SafeReadValue(reinterpret_cast<void*>(page+0x118),gr)||gr!=grid||
           !SafeReadValue(reinterpret_cast<void*>(grid+profile.rowsOffset1),a2)||a2!=a||
           !SafeReadValue(reinterpret_cast<void*>(grid+profile.rowsOffset2),b2)||b2!=b||
           !Research30625ReadCoordinates(grid,z)||!(z==x)){
            output->diagnostic=L"Orders sample object or coordinate identity changed";return;
        }
        output->ok=true;output->complete=false;
        output->diagnostic=L"ORDERS RESEARCH SAMPLE: first "+std::to_wstring(rows)+L" slots; "+std::to_wstring(columns)+L" bounded columns; no accepted stop coverage or live completeness inferred.";
    };
    if(!RunGuidedOnTrackerUi(snapshot,work,diagnostic))return false;
    report=*output;diagnostic=report.diagnostic;return report.ok;
}

bool GuidedSameHost(const Snapshot& snapshot, const GuidedSession& session)
{
    return snapshot.processId == session.baseline.processId &&
        snapshot.processCreationTime == session.baseline.processCreationTime &&
        snapshot.atonpTrackerBase == session.baseline.atonpTrackerBase &&
        snapshot.atonpTrackerPeTimestamp == session.baseline.atonpTrackerPeTimestamp &&
        snapshot.atonpTrackerSize == session.baseline.atonpTrackerSize &&
        snapshot.trackerWindow == session.baseline.trackerWindow &&
        snapshot.trackerThreadId == session.baseline.trackerThreadId;
}

mcbridge::Status ProcessGuidedTrackerValidation(const Snapshot& snapshot, mcbridge::Command command,
    const std::string& request, std::string& response)
{
    V153GridReadLockGuard lock;
    auto& session = g_guidedSession;
    const auto fail = [&](const std::wstring& message, bool invalidate = false) {
        if (invalidate) session.progress.Invalidate();
        response = GuidedStatePayload(snapshot, message);
        return mcbridge::Status::ExtractorCallFailed;
    };
    if (command == mcbridge::Command::EndTrackerValidation)
    { session = GuidedSession{}; response = GuidedStatePayload(snapshot, L"Session ended; no profile was written by cancellation"); return mcbridge::Status::Ok; }
    if (command == mcbridge::Command::BeginTrackerValidation)
    {
        session = GuidedSession{};
        const bool wantTrial=request=="TEST_HOST_NO_LIVE_MAPPED_TRIAL";
        if (request != "TEST_HOST_NO_LIVE" && !wantTrial) return fail(L"Start this action from Test Tracker in a no-live-trading test environment");
        if (!snapshot.trackerFound || !snapshot.trackerInSameProcess || !snapshot.trackerThreadId)
            return fail(L"Open Order and Position Tracker in the selected MC process and load Bridge V195 there");
        const bool legacy=snapshot.atonpTrackerPeTimestamp==0x6B0349D7&&snapshot.atonpTrackerSize==3354624;
        const bool exactTrial=wantTrial&&snapshot.atonpTrackerPeTimestamp==0x6B2D7A2C&&snapshot.atonpTrackerSize==3371008;
        if(wantTrial&&!exactTrial)return fail(L"Mapped guarded trial is only supported for the exact supplied 30625.400 image. Future candidates remain passive.");
        if (!legacy&&!exactTrial)
            {
                // Unknown builds can collect evidence but never enter the guided
                // read/confirm/commit state machine. OK means research completed,
                // not compatibility approved; ACTIVE remains zero.
                response = GuidedStatePayload(snapshot, DescribeUnknownTrackerBuild(snapshot));
                return mcbridge::Status::Ok;
            }
        auto& profile = session.profile;
        profile.matched = true; profile.externalVerified = true; profile.isolatedTrial = true;
        profile.mode = L"guided_validation_candidate";
        profile.atonpTrackerPeTimestamp = snapshot.atonpTrackerPeTimestamp;
        profile.atonpTrackerImageSize = snapshot.atonpTrackerSize;
        profile.tabViewVtableRva = 0x1E8510;
        profile.accountsPageOffset = 0x58; profile.openPositionsPageOffset = 0x68; profile.logsPageOffset = 0x80; profile.positionHistoryPageOffset = 0x78;
        profile.gridMemberOffset = 0x118; profile.rowsOffset1 = 0xD20; profile.rowsOffset2 = 0xD24;
        profile.getTextSlot = 60; profile.flexGridVtableRva = 0x20F8A8; profile.getTextRva = 0x13EE40;
        profile.requiredGetterCode = GuidedCurrentGetterCode();
        if(exactTrial){
            const auto& layout=AutomaticTrackerLayout(snapshot);
            if(!AutomaticTrackerLiveWitness(snapshot,layout)||
                layout.gridVtable!=0x2126C8||layout.rows1!=0xC78||layout.rows2!=0xC7C||
                layout.getter.rva!=0x13CFD0||layout.getter.slot!=60||
                !Research30625CoordinateCode(snapshot)||!Research30625ProviderCode(snapshot))
                return fail(L"Mapped trial blocked: exact code path, mapped capacity or getter witness mismatch.");
            std::string detail;auto rtti=ResolveRttiVtables(snapshot,".?AVCATPTTabView@ATOnPTracker@@",detail);
            std::uintptr_t primary=0;
            for(const auto& record:rtti){
                std::uint32_t off=0;
                if(!SafeReadValue(reinterpret_cast<void*>(record.completeObjectLocator+4),off)||off!=0)continue;
                if(primary&&primary!=record.vtable)return fail(L"Mapped trial blocked: ambiguous tab identity");
                primary=record.vtable;
            }
            if(!primary||!ModuleContains(snapshot,primary,sizeof(std::uintptr_t)))return fail(L"Mapped trial blocked: no primary tab identity");
            profile.tabViewVtableRva=primary-snapshot.atonpTrackerBase;
            profile.rowsOffset1=layout.rows1;profile.rowsOffset2=layout.rows2;
            profile.getTextSlot=layout.getter.slot;profile.flexGridVtableRva=layout.gridVtable;profile.getTextRva=layout.getter.rva;
            profile.mode=L"mapped_research_trial";session.researchTrial=true;
            profile.requiredGetterCode.clear();
            for(auto byte:layout.getter.code){
                const wchar_t* digits=L"0123456789ABCDEF";
                profile.requiredGetterCode+=digits[byte>>4];profile.requiredGetterCode+=digits[byte&15];
            }
        }
        std::string why;
        session.tabView = FindTabViewObject(snapshot, why, &profile, true, 100, 8ull * 1024 * 1024,
            "guided-validation", 3000, 512ull * 1024 * 1024);
        if (!session.tabView) return fail(L"Tracker object not found: " + std::wstring(why.begin(), why.end()));
        if (!DynamicTrackerWindowLinked(snapshot, session.tabView))
            return fail(L"Tracker object does not have the required exact link to the selected Tracker window");
        std::wstring capacities;
        for (std::size_t page = 0; page < 4; ++page)
        {
            if(exactTrial){
                constexpr const char* names[]={".?AVCAccountsPage@ATOnPTracker@@",".?AVCOpenPositionsPage@ATOnPTracker@@",
                    ".?AVCLogsPage@ATOnPTracker@@",".?AVCPositionsHistoryPage@ATOnPTracker@@"};
                std::string detail;auto rtti=ResolveRttiVtables(snapshot,names[page],detail);
                std::uintptr_t object=0,vtable=0;
                if(!SafeReadValue(reinterpret_cast<void*>(session.tabView+kGuidedPageOffsets[page]),object)||!object||
                   !SafeReadValue(reinterpret_cast<void*>(object),vtable)||
                   !std::any_of(rtti.begin(),rtti.end(),[&](const auto& t){return t.vtable==vtable;}))
                    return fail(L"Mapped trial blocked: page RTTI identity mismatch, page "+std::to_wstring(page));
            }
            std::uint32_t rows = 0; std::wstring diagnostic;
            if (!GuidedAnchors(snapshot, profile, session.tabView, page, session.grids[page], rows, diagnostic))
                return fail(std::wstring(kGuidedPageNames[page], kGuidedPageNames[page] + std::char_traits<char>::length(kGuidedPageNames[page])) + L": " + diagnostic);
            capacities += L" page[" + std::to_wstring(page) + L"] capacity=" + std::to_wstring(rows) + L";";
        }
        for(std::size_t i=0;i<4;++i)for(std::size_t j=i+1;j<4;++j)
            if(session.grids[i]==session.grids[j]) return fail(L"Pages unexpectedly share the same grid; candidate rejected");
        session.baseline = snapshot; session.progress.active = true;
        response = GuidedStatePayload(snapshot, L"Preflight passed. Capacities are allocated slots, not data row counts. " + capacities +
            (session.researchTrial?L" Isolated mapped trial ONLY. Columns bounded by verified coordinate vector; no profile may be saved. Stop if a sample differs.":L" Test only: no profile authorized.") + L" Select a page and read one cell.");
        return mcbridge::Status::Ok;
    }
    if (!session.progress.active || !GuidedSameHost(snapshot, session))
        return fail(L"No active session or MC/window/module identity changed. Start preflight again.", true);
    const auto fields = mcst::ValidationSplit(request);
    std::size_t page = 0;
    if (command == mcbridge::Command::ReadTrackerValidationStep)
    {
        if(request=="ORDERS_SAMPLE"){
            if(!session.researchTrial)return fail(L"Orders sample is restricted to the explicit mapped paper trial");
            // Only after at least one successful single-cell and row test.
            if(std::none_of(session.progress.phase.begin(),session.progress.phase.end(),[](unsigned p){return p>=2;}))
                return fail(L"Complete one cell and row test on a normal page before the Orders sample.");
            GuidedPageResult sample;std::wstring diagnostic;
            if(!ReadMappedResearchOrders(session,sample,diagnostic))return fail(diagnostic,true);
            response=GuidedStatePayload(snapshot,sample.diagnostic,&sample,4);return mcbridge::Status::Ok;
        }
        std::size_t step = 0;
        if (fields.size() != 2 || !mcst::ValidationUnsigned(fields[0], page) ||
            !mcst::ValidationUnsigned(fields[1], step) || !session.progress.CanRead(page, static_cast<unsigned>(step)))
            return fail(L"Invalid step order. Read one cell, one row, then the whole bounded table.");
        GuidedPageResult result; std::wstring diagnostic;
        if (!GuidedRunPage(session, page, static_cast<unsigned>(step), result, diagnostic)) return fail(L"Page " + std::to_wstring(page) + L": " + diagnostic, true);
        if (!session.progress.ReadPassed(page, static_cast<unsigned>(step), result.rows.size(), result.complete))
            return fail(L"Incomplete table cannot advance validation", true);
        if (step == 3) { session.tables[page] = result; session.captured[page] = GetTickCount64(); }
        response = GuidedStatePayload(snapshot, result.diagnostic, &result, page);
        return mcbridge::Status::Ok;
    }
    if (command == mcbridge::Command::ConfirmTrackerValidationPage)
    {
        std::size_t rows = 0; std::string decoded;
        if (fields.size() != 4 || !mcst::ValidationUnsigned(fields[0], page) || page >= 4 ||
            !mcst::ValidationUnsigned(fields[1], rows) || fields[2] != "ALL_CELLS_COMPARED" ||
            !mcst::ValidationUnescape(fields[3], decoded)) return fail(L"Expected page, visible non-empty row count, comparison confirmation and sample text");
        if (session.progress.phase[page] != 3)
            return fail(L"Page " + std::to_wstring(page) + L": complete the cell, row and full-table steps before Confirm. Current phase=" + std::to_wstring(session.progress.phase[page]));
        if (rows != session.progress.rows[page])
            return fail(L"Page " + std::to_wstring(page) + L": row count mismatch; full read returned " + std::to_wstring(session.progress.rows[page]) + L" non-empty rows, observed count was " + std::to_wstring(rows) + L". Capacity is not the data count.");
        if (decoded != WideToUtf8(session.tables[page].sample))
            return fail(L"Page " + std::to_wstring(page) + L": reference cell mismatch. The wizard reference must come from this session's complete table; no retyping is required in version 1.22.31.");
        if (!session.progress.Confirm(page, rows, decoded == WideToUtf8(session.tables[page].sample), true))
            return fail(L"Comparison did not match. Enter MC's non-empty row count and the exact first non-empty cell text from the full-table result.");
        response = GuidedStatePayload(snapshot, L"Page " + std::to_wstring(page) + L" CONFIRMED: " + std::to_wstring(rows) + L" non-empty rows. All four pages must say CONFIRMED before saving.");
        return mcbridge::Status::Ok;
    }
    if (command == mcbridge::Command::CommitTrackerValidation)
    {
        if(session.researchTrial)return fail(L"Mapped research trial cannot save or activate a production profile.",true);
        const auto connected = [] { return PeekNamedPipe(g_guidedRequestPipe, nullptr, 0, nullptr, nullptr, nullptr) != FALSE; };
        if (!connected()) return fail(L"Client disconnected; profile save cancelled", true);
        if (request != "SAVE_CONFIRMED_PROFILE" || !session.progress.CanCommit())
            return fail(L"All four complete tables must be manually compared; at least one table must contain data");
        for (std::size_t i = 0; i < 4; ++i)
        {
            if (GetTickCount64() - session.captured[i] < 1000) return fail(L"Wait at least one second after each full read before saving");
            GuidedPageResult again; std::wstring diagnostic;
            if (!GuidedRunPage(session, i, 3, again, diagnostic) || !again.complete ||
                again.rows.size() != session.progress.rows[i] || again.sample != session.tables[i].sample)
                return fail(L"Repeated table check failed on page " + std::to_wstring(i) + L" or row count/reference cell changed. Restart comparison. " + diagnostic, true);
        }
        if (!connected()) return fail(L"Client disconnected during recheck; no profile saved", true);
        const auto path = BridgeCompatibilityDatabasePath();
        const std::wstring section = L"Profile.Guided-Tracker-History-6B0349D7-3354624";
        std::vector<std::pair<std::wstring, std::wstring>> values = {
            {L"name", L"Guided validated MC17 Tracker + Position History - manual UI comparison"},
            {L"mode", L"validated_current"}, {L"minimum_bridge_build", L"195"},
            {L"atonptracker_pe_timestamp", std::to_wstring(snapshot.atonpTrackerPeTimestamp)},
            {L"atonptracker_image_size", std::to_wstring(snapshot.atonpTrackerSize)},
            {L"tracker_tabview_vtable_rva", std::to_wstring(session.profile.tabViewVtableRva)},
            {L"tracker_accounts_page_offset", L"88"}, {L"tracker_open_positions_page_offset", L"104"},
            {L"tracker_logs_page_offset", L"128"}, {L"tracker_position_history_page_offset", L"120"}, {L"tracker_grid_member_offset", L"280"},
            {L"tracker_rows_offset_1", L"3360"}, {L"tracker_rows_offset_2", L"3364"},
            {L"tracker_gettext_slot", L"60"}, {L"tracker_flexgrid_vtable_rva", std::to_wstring(session.profile.flexGridVtableRva)},
            {L"tracker_gettext_rva", std::to_wstring(session.profile.getTextRva)},
            {L"required_getter_code", session.profile.requiredGetterCode}
        };
        const auto priorEnabled = Lower(CompatibilityReadValue(path, section, L"enabled"));
        const bool alreadyEnabled = priorEnabled == L"true" || priorEnabled == L"1";
        if (alreadyEnabled)
        {
            for (const auto& item : values)
                if (CompatibilityReadValue(path, section, item.first.c_str()) != item.second)
                    return fail(L"Existing enabled guided profile differs. It was left unchanged.");
        }
        else
        {
            if (!WritePrivateProfileStringW(section.c_str(), L"enabled", L"false", path.c_str()))
                return fail(L"Cannot write the compatibility file beside the loaded Bridge DLL");
            for (const auto& item : values)
                if (!WritePrivateProfileStringW(section.c_str(), item.first.c_str(), item.second.c_str(), path.c_str()))
                    return fail(L"Profile write failed; new profile remains disabled");
            const std::wstring verification = L"Bridge V195 guided cell/row/full-table tests; manual UI comparison on all pages; repeated complete reads; exact 356-byte getter identity. Private-function side effects not statically proven.";
            if (!WritePrivateProfileStringW(section.c_str(), L"verification", verification.c_str(), path.c_str()))
                return fail(L"Could not save verification note; profile remains disabled");
            for (std::size_t i = 0; i < 4; ++i)
            {
                const auto key = L"validated_rows_" + std::to_wstring(i);
                if (!WritePrivateProfileStringW(section.c_str(), key.c_str(), std::to_wstring(session.progress.rows[i]).c_str(), path.c_str()))
                    return fail(L"Could not save comparison receipt; profile remains disabled");
            }
            for (const auto& item : values)
                if (CompatibilityReadValue(path, section, item.first.c_str()) != item.second)
                    return fail(L"Profile metadata read-back failed; prepared profile remains disabled");
            if (!connected()) return fail(L"Client disconnected; prepared profile remains disabled", true);
            if (!WritePrivateProfileStringW(section.c_str(), L"enabled", L"true", path.c_str()))
                return fail(L"Could not enable completed profile; check file permissions");
            if (!WritePrivateProfileStringW(nullptr, nullptr, nullptr, path.c_str()))
                return fail(L"Profile flush could not be confirmed; inspect the INI before retrying");
        }
        session.progress.Invalidate();
        response = GuidedStatePayload(snapshot, L"PROFILE_SAVED: " + path + L" [" + section + L"]. Normal reads will use the Tracker UI thread. Restart Watchdog later to verify profile reuse.");
        return mcbridge::Status::Ok;
    }
    return fail(L"Unknown validation command");
}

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
};
struct GuidedSession
{
    mcst::TrackerValidationProgress progress;
    Snapshot baseline;
    TrackerCompatibilityProfile profile;
    std::uintptr_t tabView = 0;
    std::array<std::uintptr_t, 3> grids{};
    std::array<GuidedPageResult, 3> tables;
    std::array<ULONGLONG, 3> captured{};
};
thread_local GuidedSession g_guidedSession; // One persistent pipe connection, one MC PID.
constexpr std::size_t kGuidedMaximumRows = 4096;
constexpr std::size_t kGuidedMaximumText = 512 * 1024;
constexpr unsigned kGuidedColumns[] = {12, 8, 6};
constexpr std::size_t kGuidedPageOffsets[] = {0x58, 0x68, 0x80};
constexpr const char* kGuidedPageNames[] = {"Accounts", "Open Positions", "Recent Logs"};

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

// Approved current-build normal reads use the same Tracker UI thread as validation.
V153GridSectionResult ReadValidatedTrackerSectionOnUi(
    const Snapshot& snapshot, const std::vector<RttiVtableRecord>& types, std::uintptr_t tab,
    const TrackerCompatibilityProfile& profile, const char* name, std::size_t pageOffset,
    unsigned int firstColumn, unsigned int columnCount, unsigned int maxScan,
    unsigned int maxReturn, unsigned int emptyStop)
{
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
    if (page >= 3 || !SafeReadValue(reinterpret_cast<void*>(tab + kGuidedPageOffsets[page]), pageObject) ||
        !pageObject || !SafeReadValue(reinterpret_cast<void*>(pageObject + profile.gridMemberOffset), grid) ||
        !grid || !SafeReadValue(reinterpret_cast<void*>(grid), vtable) ||
        vtable != snapshot.atonpTrackerBase + profile.flexGridVtableRva ||
        !SafeReadValue(reinterpret_cast<void*>(vtable + profile.getTextSlot * sizeof(std::uintptr_t)), method) ||
        method != snapshot.atonpTrackerBase + profile.getTextRva ||
        !SafeReadValue(reinterpret_cast<void*>(grid + profile.rowsOffset1), rows) ||
        !SafeReadValue(reinterpret_cast<void*>(grid + profile.rowsOffset2), mirror) || rows != mirror ||
        rows > kGuidedMaximumRows)
    { diagnostic = L"Page/grid identity or mirrored row count invalid; maximum validation capacity is 4096 rows"; return false; }
    std::wstring hash, code; DWORD bytes = 0;
    if (!TrackerGetterCodeIdentity(snapshot, method, hash, bytes, &code) || code != profile.requiredGetterCode)
    { diagnostic = L"Current getter body changed or does not match all 356 expected bytes"; return false; }
    return true;
}

GuidedPageResult GuidedReadPage(const Snapshot& snapshot, const TrackerCompatibilityProfile& profile,
    std::uintptr_t tab, std::uintptr_t expectedGrid, std::size_t page, unsigned step,
    const std::atomic<bool>& cancelled, HANDLE clientPipe)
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
    const unsigned columns = step == 1 ? 1u : kGuidedColumns[page];
    const ULONGLONG deadline = GetTickCount64() + 8000;
    std::size_t textBytes = 0;
    for (unsigned row = 0; row < rowsToRead; ++row)
    {
        std::vector<std::wstring> cells;
        for (unsigned col = 1; col <= columns; ++col)
        {
            if (cancelled.load() || !PeekNamedPipe(clientPipe, nullptr, 0, nullptr, nullptr, nullptr) || GetTickCount64() >= deadline)
            { result.diagnostic = L"Read cancelled or exceeded eight-second page budget; incomplete data rejected"; return result; }
            constexpr std::size_t chars = 2048, guardChars = 64;
            std::array<wchar_t, chars + guardChars> buffer{};
            std::fill(buffer.begin() + chars, buffer.end(), wchar_t{0x55AA});
            DWORD seh = 0;
            if (!MCBridge_CallFlexGridGetTextWithSeh(reinterpret_cast<void*>(grid),
                reinterpret_cast<void*>(snapshot.atonpTrackerBase + profile.getTextRva),
                row, col, buffer.data(), static_cast<unsigned>(chars), &seh))
            { result.diagnostic = L"GetText failed at row " + std::to_wstring(row) + L", column " + std::to_wstring(col) + L", SEH " + std::to_wstring(seh); return result; }
            if (!std::all_of(buffer.begin() + chars, buffer.end(), [](wchar_t c) { return c == wchar_t{0x55AA}; }))
            { result.diagnostic = L"GetText damaged its output guard; stop this MC test instance"; return result; }
            const std::wstring value(buffer.data());
            if (value.size() >= chars - 1)
            { result.diagnostic = L"Cell text may have been truncated; data rejected"; return result; }
            textBytes += WideToUtf8(value).size();
            if (textBytes > kGuidedMaximumText)
            { result.diagnostic = L"Page exceeds 512 KiB text budget; incomplete data rejected"; return result; }
            ++result.calls; cells.push_back(value);
        }
        ++result.scanned;
        if (!V153RowIsEmpty(cells))
        {
            if (result.sample.empty())
                for (const auto& value : cells) if (!value.empty()) { result.sample = value; break; }
            result.rows.push_back(std::move(cells));
        }
    }
    std::uintptr_t afterGrid = 0; std::uint32_t afterRows = 0;
    if (!GuidedAnchors(snapshot, profile, tab, page, afterGrid, afterRows, result.diagnostic) ||
        afterGrid != grid || afterRows != capacity)
    { result.diagnostic = L"Grid identity or row capacity changed during read; repeat the session"; return result; }
    result.ok = true;
    result.complete = step == 3 && result.scanned == result.capacity;
    result.diagnostic = result.complete ? L"All row slots read; compare every returned non-empty row with MC" : L"Bounded preliminary read; not a complete table";
    return result;
}

bool GuidedRunPage(GuidedSession& session, std::size_t page, unsigned step, GuidedPageResult& result,
    std::wstring& diagnostic)
{
    auto output = std::make_shared<GuidedPageResult>();
    auto work = std::make_shared<GuidedUiWork>();
    // The closure owns its data if a timeout returns before the UI callback completes.
    const Snapshot snapshot = session.baseline;
    const auto profile = session.profile;
    const auto tab = session.tabView, grid = session.grids[page];
    std::weak_ptr<GuidedUiWork> weak = work;
    const HANDLE clientPipe = g_guidedRequestPipe;
    work->action = [output, weak, snapshot, profile, tab, grid, page, step, clientPipe] {
        if (const auto live = weak.lock())
            *output = GuidedReadPage(snapshot, profile, tab, grid, page, step, live->cancelled, clientPipe);
    };
    if (!RunGuidedOnTrackerUi(snapshot, work, diagnostic)) return false;
    result = *output;
    diagnostic = result.diagnostic;
    return result.ok;
}

std::string GuidedStatePayload(const Snapshot& snapshot, const std::wstring& message,
    const GuidedPageResult* pageResult = nullptr, std::size_t page = 0)
{
    std::ostringstream out;
    out << "MCST_TRACKER_VALIDATION_V1\nPID\t" << snapshot.processId << "\nBRIDGE\t" << kBridgeVersion
        << "\nACTIVE\t" << (g_guidedSession.progress.active ? 1 : 0)
        << "\nMESSAGE\t" << mcst::ValidationEscape(WideToUtf8(message)) << "\nPHASES";
    for (const auto phase : g_guidedSession.progress.phase) out << '\t' << phase;
    out << "\n";
    if (pageResult)
    {
        out << "PAGE\t" << page << "\nROWS\t" << pageResult->rows.size()
            << "\nSCANNED\t" << pageResult->scanned << "\nCAPACITY\t" << pageResult->capacity
            << "\nCALLS\t" << pageResult->calls << "\nCOMPLETE\t" << (pageResult->complete ? 1 : 0)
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
        if (request != "TEST_HOST_NO_LIVE") return fail(L"Start this action from Test Tracker in a no-live-trading test environment");
        if (!snapshot.trackerFound || !snapshot.trackerInSameProcess || !snapshot.trackerThreadId)
            return fail(L"Open Order and Position Tracker in the selected MC process and load Bridge V191 there");
        if (snapshot.atonpTrackerPeTimestamp != 0x6B0349D7 || snapshot.atonpTrackerSize != 3354624)
            return fail(L"This validation recipe requires ATOnPTracker fingerprint 0x6B0349D7 / 3354624. No guessed calls are made for other builds.");
        auto& profile = session.profile;
        profile.matched = true; profile.externalVerified = true; profile.isolatedTrial = true;
        profile.mode = L"guided_validation_candidate";
        profile.atonpTrackerPeTimestamp = snapshot.atonpTrackerPeTimestamp;
        profile.atonpTrackerImageSize = snapshot.atonpTrackerSize;
        profile.tabViewVtableRva = 0x1E8510;
        profile.accountsPageOffset = 0x58; profile.openPositionsPageOffset = 0x68; profile.logsPageOffset = 0x80;
        profile.gridMemberOffset = 0x118; profile.rowsOffset1 = 0xD20; profile.rowsOffset2 = 0xD24;
        profile.getTextSlot = 60; profile.flexGridVtableRva = 0x20F8A8; profile.getTextRva = 0x13EE40;
        profile.requiredGetterCode = GuidedCurrentGetterCode();
        std::string why;
        session.tabView = FindTabViewObject(snapshot, why, &profile, true, 100, 8ull * 1024 * 1024,
            "guided-validation", 3000, 512ull * 1024 * 1024);
        if (!session.tabView) return fail(L"Tracker object not found: " + std::wstring(why.begin(), why.end()));
        if (!DynamicTrackerWindowLinked(snapshot, session.tabView))
            return fail(L"Tracker object does not have the required exact link to the selected Tracker window");
        for (std::size_t page = 0; page < 3; ++page)
        {
            std::uint32_t rows = 0; std::wstring diagnostic;
            if (!GuidedAnchors(snapshot, profile, session.tabView, page, session.grids[page], rows, diagnostic))
                return fail(std::wstring(kGuidedPageNames[page], kGuidedPageNames[page] + std::char_traits<char>::length(kGuidedPageNames[page])) + L": " + diagnostic);
        }
        if (session.grids[0] == session.grids[1] || session.grids[0] == session.grids[2] || session.grids[1] == session.grids[2])
            return fail(L"Pages unexpectedly share the same grid; candidate rejected");
        session.baseline = snapshot; session.progress.active = true;
        response = GuidedStatePayload(snapshot, L"Preflight passed. Test only: no profile authorized. Select a page and read one cell.");
        return mcbridge::Status::Ok;
    }
    if (!session.progress.active || !GuidedSameHost(snapshot, session))
        return fail(L"No active session or MC/window/module identity changed. Start preflight again.", true);
    const auto fields = mcst::ValidationSplit(request);
    std::size_t page = 0;
    if (command == mcbridge::Command::ReadTrackerValidationStep)
    {
        std::size_t step = 0;
        if (fields.size() != 2 || !mcst::ValidationUnsigned(fields[0], page) ||
            !mcst::ValidationUnsigned(fields[1], step) || !session.progress.CanRead(page, static_cast<unsigned>(step)))
            return fail(L"Invalid step order. Read one cell, one row, then the whole bounded table.");
        GuidedPageResult result; std::wstring diagnostic;
        if (!GuidedRunPage(session, page, static_cast<unsigned>(step), result, diagnostic)) return fail(diagnostic, true);
        if (!session.progress.ReadPassed(page, static_cast<unsigned>(step), result.rows.size(), result.complete))
            return fail(L"Incomplete table cannot advance validation", true);
        if (step == 3) { session.tables[page] = result; session.captured[page] = GetTickCount64(); }
        response = GuidedStatePayload(snapshot, result.diagnostic, &result, page);
        return mcbridge::Status::Ok;
    }
    if (command == mcbridge::Command::ConfirmTrackerValidationPage)
    {
        std::size_t rows = 0; std::string decoded;
        if (fields.size() != 4 || !mcst::ValidationUnsigned(fields[0], page) || page >= 3 ||
            !mcst::ValidationUnsigned(fields[1], rows) || fields[2] != "ALL_CELLS_COMPARED" ||
            !mcst::ValidationUnescape(fields[3], decoded)) return fail(L"Expected page, visible non-empty row count, comparison confirmation and sample text");
        if (!session.progress.Confirm(page, rows, decoded == WideToUtf8(session.tables[page].sample), true))
            return fail(L"Comparison did not match. Enter MC's non-empty row count and the exact first non-empty cell text from the full-table result.");
        response = GuidedStatePayload(snapshot, L"Manual UI comparison recorded for this page. Compare the remaining pages before saving.");
        return mcbridge::Status::Ok;
    }
    if (command == mcbridge::Command::CommitTrackerValidation)
    {
        const auto connected = [] { return PeekNamedPipe(g_guidedRequestPipe, nullptr, 0, nullptr, nullptr, nullptr) != FALSE; };
        if (!connected()) return fail(L"Client disconnected; profile save cancelled", true);
        if (request != "SAVE_CONFIRMED_PROFILE" || !session.progress.CanCommit())
            return fail(L"All three complete tables must be manually compared; at least one table must contain data");
        for (std::size_t i = 0; i < 3; ++i)
        {
            if (GetTickCount64() - session.captured[i] < 1000) return fail(L"Wait at least one second after each full read before saving");
            GuidedPageResult again; std::wstring diagnostic;
            if (!GuidedRunPage(session, i, 3, again, diagnostic) || !again.complete ||
                again.rows.size() != session.progress.rows[i] || again.sample != session.tables[i].sample)
                return fail(L"Repeated table check failed or row count/reference cell changed. Restart comparison. " + diagnostic, true);
        }
        if (!connected()) return fail(L"Client disconnected during recheck; no profile saved", true);
        const auto path = BridgeCompatibilityDatabasePath();
        const std::wstring section = L"Profile.Guided-Tracker-6B0349D7-3354624";
        std::vector<std::pair<std::wstring, std::wstring>> values = {
            {L"name", L"Guided validated MC17 Tracker - manual UI comparison"},
            {L"mode", L"validated_current"}, {L"minimum_bridge_build", L"191"},
            {L"atonptracker_pe_timestamp", std::to_wstring(snapshot.atonpTrackerPeTimestamp)},
            {L"atonptracker_image_size", std::to_wstring(snapshot.atonpTrackerSize)},
            {L"tracker_tabview_vtable_rva", std::to_wstring(session.profile.tabViewVtableRva)},
            {L"tracker_accounts_page_offset", L"88"}, {L"tracker_open_positions_page_offset", L"104"},
            {L"tracker_logs_page_offset", L"128"}, {L"tracker_grid_member_offset", L"280"},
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
            const std::wstring verification = L"Bridge V191 guided cell/row/full-table tests; manual UI comparison on all pages; repeated complete reads; exact 356-byte getter identity. Private-function side effects not statically proven.";
            if (!WritePrivateProfileStringW(section.c_str(), L"verification", verification.c_str(), path.c_str()))
                return fail(L"Could not save verification note; profile remains disabled");
            for (std::size_t i = 0; i < 3; ++i)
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

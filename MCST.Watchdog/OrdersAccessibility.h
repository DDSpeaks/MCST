#pragma once
#include "TrackerAccessibility.h"
#include "../MCST.Shared/OpenPerformancePolicy.h"

namespace tracker_uia {
inline bool ReadOrdersGrid(IUIAutomationElement* element, TrackerBridgeSection& result, ULONGLONG deadline)
{
    ComPtr<IUIAutomationGridPattern> grid;
    ComPtr<IUIAutomationTablePattern> table;
    if (FAILED(element->GetCurrentPatternAs(UIA_GridPatternId, __uuidof(IUIAutomationGridPattern), reinterpret_cast<void**>(&grid))) || !grid ||
        FAILED(element->GetCurrentPatternAs(UIA_TablePatternId, __uuidof(IUIAutomationTablePattern), reinterpret_cast<void**>(&table))) || !table) return false;
    int rows = 0, columns = 0, count = 0;
    ComPtr<IUIAutomationElementArray> headers;
    if (FAILED(grid->get_CurrentRowCount(&rows)) || FAILED(grid->get_CurrentColumnCount(&columns)) || rows < 0 || rows > 2000 || columns < 10 || columns > 64 ||
        FAILED(table->GetCurrentColumnHeaders(&headers)) || !headers || FAILED(headers->get_Length(&count)) || count != columns) return false;
    std::vector<std::wstring> names;
    for (int i = 0; i < columns; ++i) {
        if (GetTickCount64() >= deadline) return false;
        ComPtr<IUIAutomationElement> header;
        if (FAILED(headers->GetElement(i, &header)) || !header) return false;
        auto name = mcst::PerformanceToken(Name(header));
        if (name == L"category") name = L"ordercategory";
        if (name == L"status") name = L"state";
        if ((name == L"remainingquantity" || name == L"qtyleft")) name = L"quantityleft";
        if (name == L"stopprice") name = L"stop";
        names.push_back(name);
    }
    std::vector<int> mapping;
    for (const auto& wanted : mcst::PerformanceOrderColumns()) {
        int found = -1;
        for (int c = 0; c < columns; ++c) if (names[c] == mcst::PerformanceToken(wanted)) {
            if (found != -1) return false;
            found = c;
        }
        if (found == -1) return false;
        mapping.push_back(found);
    }
    const auto read = [&](mcst::PerformanceRows& output) {
        for (int r = 0; r < rows; ++r) {
            std::vector<std::wstring> row;
            for (int c : mapping) {
                if (GetTickCount64() >= deadline) return false;
                ComPtr<IUIAutomationElement> cell;
                if (FAILED(grid->GetItem(r, c, &cell)) || !cell) return false;
                ComPtr<IUIAutomationValuePattern> value;
                BSTR content = nullptr;
                HRESULT hr = E_FAIL;
                if (SUCCEEDED(cell->GetCurrentPatternAs(UIA_ValuePatternId, __uuidof(IUIAutomationValuePattern), reinterpret_cast<void**>(&value))) && value)
                    hr = value->get_CurrentValue(&content);
                if (FAILED(hr)) {
                    SysFreeString(content); content = nullptr;
                    hr = cell->get_CurrentName(&content);
                }
                if (FAILED(hr)) { SysFreeString(content); return false; }
                auto text = Take(content);
                if (text.size() > 1024) return false;
                row.push_back(std::move(text));
            }
            if (row[0].empty() || row[1].empty() || row[2].empty()) return false;
            output.push_back(std::move(row));
        }
        return true;
    };
    mcst::PerformanceRows first, second;
    if (!read(first) || !read(second) || first != second) return false;
    int finalRows = 0, finalColumns = 0;
    if (FAILED(grid->get_CurrentRowCount(&finalRows)) || FAILED(grid->get_CurrentColumnCount(&finalColumns)) || finalRows != rows || finalColumns != columns) return false;
    result.present = result.ok = true;
    result.expectedColumns = mapping.size(); result.declaredRows = first.size();
    result.rows = std::move(first);
    result.diagnostic = L"Read-only UI Automation Orders: named columns, two matching complete grid reads. MC filters still apply.";
    return true;
}
/** Independent read-only enrichment. Never selects a tab, invokes an order or changes Tracker health. */
inline TrackerBridgeSection ReadPerformanceOrders(const TrackerStatusSnapshot& snapshot)
{
    TrackerBridgeSection output;
    output.diagnostic = L"Orders unavailable. Expose Orders in the same MC instance with required columns and all active orders; UI Automation support is required.";
    if (!snapshot.processId || !snapshot.trackerFound || !snapshot.trackerSameProcess) return output;
    Apartment apartment;
    if (FAILED(apartment.hr)) return output;
    ComPtr<IUIAutomation2> automation;
    if (FAILED(CoCreateInstance(CLSID_CUIAutomation8, nullptr, CLSCTX_INPROC_SERVER, __uuidof(IUIAutomation2), reinterpret_cast<void**>(&automation))) || !automation) return output;
    if (FAILED(automation->put_ConnectionTimeout(400)) || FAILED(automation->put_TransactionTimeout(400))) return output;
    const auto deadline = GetTickCount64() + 3500;
    Windows windows{static_cast<DWORD>(snapshot.processId), {}};
    EnumWindows(Collect, reinterpret_cast<LPARAM>(&windows));
    ComPtr<IUIAutomationCondition> condition;
    VARIANT available; VariantInit(&available); available.vt = VT_BOOL; available.boolVal = VARIANT_TRUE;
    if (FAILED(automation->CreatePropertyCondition(UIA_IsGridPatternAvailablePropertyId, available, &condition)) || !condition) return output;
    int matches = 0;
    for (HWND handle : windows.handles) {
        if (GetTickCount64() >= deadline) { matches = -1; break; }
        ComPtr<IUIAutomationElement> root;
        ComPtr<IUIAutomationElementArray> grids;
        int count = 0;
        if (FAILED(automation->ElementFromHandle(handle, &root)) || !root ||
            FAILED(root->FindAll(TreeScope_Subtree, condition, &grids)) || !grids ||
            FAILED(grids->get_Length(&count)) || count > 64) { matches = -1; break; }
        for (int i = 0; i < count; ++i) {
            if (GetTickCount64() >= deadline) { matches = -1; break; }
            ComPtr<IUIAutomationElement> element;
            int process = 0;
            BOOL offscreen = TRUE;
            if (FAILED(grids->GetElement(i, &element)) || !element ||
                FAILED(element->get_CurrentProcessId(&process)) || static_cast<DWORD>(process) != snapshot.processId ||
                FAILED(element->get_CurrentIsOffscreen(&offscreen)) || offscreen) continue;
            TrackerBridgeSection candidate;
            if (ReadOrdersGrid(element, candidate, deadline)) { output = std::move(candidate); ++matches; }
        }
        if (matches < 0) break;
    }
    if (matches != 1 || GetTickCount64() >= deadline) {
        output.ok = false; output.rows.clear();
        output.diagnostic = L"Orders read unavailable, ambiguous or timed out. Use one exposed Orders grid in this MC instance with required columns. No stop result is assumed.";
    }
    return output;
}
}

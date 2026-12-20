#include "../MCST.Watchdog/OrdersAccessibility.h"
#include <iostream>
#include <stdexcept>
struct GridFixture {
    IUIAutomationElement element;
    IUIAutomationGridPattern grid;
    IUIAutomationTablePattern table;
    std::vector<std::unique_ptr<IUIAutomationElement>> storage;
    IUIAutomationElement* Make(const std::wstring& value) {
        auto item = std::make_unique<IUIAutomationElement>(); item->name = value;
        auto* result = item.get(); storage.push_back(std::move(item)); return result;
    }
    GridFixture() {
        element.grid = &grid; element.table = &table;
        auto columns = mcst::PerformanceOrderColumns(); std::reverse(columns.begin(), columns.end());
        columns.push_back(L"Unrelated extra column"); grid.columns = static_cast<int>(columns.size());
        const std::vector<std::wstring> values{L"Broker",L"Account",L"ABC",L"Sell",L"Stop",L"Working",L"10",L"110.00",L"ID",L""};
        for (const auto& column : columns) table.headers.items.push_back(Make(column));
        std::vector<IUIAutomationElement*> row;
        for (const auto& column : columns) {
            const auto& canonical = mcst::PerformanceOrderColumns();
            const auto found = std::find(canonical.begin(), canonical.end(), column);
            row.push_back(Make(found == canonical.end() ? L"ignored" : values[static_cast<std::size_t>(found - canonical.begin())]));
        }
        grid.cells.push_back(row);
    }
};
int main()
{
    const auto check = [](bool ok,const char* why){if(!ok)throw std::runtime_error(why);};
    GridFixture fixture; TrackerBridgeSection result;
    check(tracker_uia::ReadOrdersGrid(&fixture.element,result,1000),"Reordered/extra columns failed");
    check(result.rows.size()==1&&result.rows[0][0]==L"Broker"&&result.rows[0][7]==L"110.00"&&result.rows[0][9].empty(),"Canonical mapping or blank OCO failed");
    GridFixture abbreviated;
    for (auto* header : abbreviated.table.headers.items)
        if (header->name == L"Quantity Left") header->name = L"Qty Left";
    check(tracker_uia::ReadOrdersGrid(&abbreviated.element,result,1000),"MultiCharts Qty Left alias failed");
    fixture.grid.reads=0;fixture.grid.mutateAt=11;
    check(!tracker_uia::ReadOrdersGrid(&fixture.element,result,1000),"Changing grid accepted as stable");
    fixture.grid.mutateAt=0;
    check(!tracker_uia::ReadOrdersGrid(&fixture.element,result,99),"Expired deadline ignored");
    fixture.table.headers.items[0]->name=L"Missing required header";
    check(!tracker_uia::ReadOrdersGrid(&fixture.element,result,1000),"Missing required column accepted");
    GridFixture empty;empty.grid.cells.clear();
    check(tracker_uia::ReadOrdersGrid(&empty.element,result,1000)&&result.rows.empty(),"Confirmed empty grid rejected");
    GridFixture huge;huge.grid.cells.resize(2001);
    check(!tracker_uia::ReadOrdersGrid(&huge.element,result,1000),"Bounded row limit ignored");
    GridFixture live;
    mockAutomationRoot.descendants.items={&live.element};
    TrackerStatusSnapshot snapshot;snapshot.processId=1;snapshot.trackerFound=snapshot.trackerSameProcess=true;
    check(tracker_uia::ReadPerformanceOrders(snapshot).ok,"Exact single-process Orders grid not accepted");
    live.element.process=2;
    check(!tracker_uia::ReadPerformanceOrders(snapshot).ok,"Cross-process grid accepted");
    live.element.process=1;live.element.offscreen=TRUE;
    check(!tracker_uia::ReadPerformanceOrders(snapshot).ok,"Hidden grid accepted");
    live.element.offscreen=FALSE;mockAutomationRoot.descendants.items={&live.element,&live.element};
    check(!tracker_uia::ReadPerformanceOrders(snapshot).ok,"Multiple grids were guessed");
    std::cout<<"Actual read-only Orders UIA adapter passed named-column, stable-read, deadline, empty, capacity, process, visibility and ambiguity tests (COM provider substituted).\n";
}

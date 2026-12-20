#include "../MCST.Watchdog/DashboardLayout.h"
#include <iostream>
#include <stdexcept>
int main() {
    const auto check=[](bool ok,const char* why){if(!ok)throw std::runtime_error(why);};
    for(int dpi:{96,120,144,192})for(int width:{920,1280,1920}) {
        const auto layout=CalculateHistoryTabsLayout(width,1100,dpi);
        check(layout.activity.top>=462+16,"Tabs lack whitespace above them");
        check(layout.activity.bottom==layout.separator.top&&layout.emails.bottom==layout.separator.top&&layout.trading.bottom==layout.separator.top&&layout.open.bottom==layout.separator.top&&layout.developer.bottom==layout.separator.top,"Groove is not attached to the tabs");
        check(layout.separator.left==28&&layout.separator.right==width-28,"Groove does not span the content width");
        check(layout.content.top==layout.separator.bottom&&layout.content.top<layout.content.bottom,"Report content covers the groove");
        check(layout.separator.bottom-layout.separator.top==MulDiv(8,dpi,96),"Groove thickness did not scale with DPI");
        check(layout.trading.right < layout.open.left && layout.open.right < layout.developer.left,"New report tab overlaps another tab");
        const auto collapsed=CalculateHistoryTabsLayout(width,1100,dpi,true);
        check(collapsed.content.top==layout.content.top-350,"Collapsed status did not reclaim report height");
        check(collapsed.activity.bottom==collapsed.separator.top&&collapsed.content.top==collapsed.separator.bottom,"Collapsed tabs lost divider alignment");
        mockFilledRects.clear();DrawHistorySeparator(reinterpret_cast<HDC>(1),layout.separator);
        check(mockFilledRects.size()==4,"Etched groove shading missing");
        for(const auto& band:mockFilledRects)check(band.first.left==layout.separator.left&&band.first.right==layout.separator.right&&band.first.top>=layout.separator.top&&band.first.bottom<=layout.separator.bottom,"Groove paint extends into tabs or content");
    }
    std::cout<<"Shared tab layout, attached full-width groove, DPI and paint bounds passed.\n";
}

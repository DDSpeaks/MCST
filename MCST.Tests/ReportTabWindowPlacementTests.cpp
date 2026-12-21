#include "../MCST.Watchdog/ReportTabWindowPlacement.h"
#include <iostream>
#include <stdexcept>
int main() {
    const auto check=[](bool ok,const char* why){if(!ok)throw std::runtime_error(why);};
    const auto same=[](const RECT& a,const RECT& b){return a.left==b.left&&a.top==b.top&&a.right==b.right&&a.bottom==b.bottom;};
    MockWindow window;window.x=70;window.y=80;window.width=980;window.height=960;
    mockWorkArea=RECT{0,0,2560,2160};mockMaximized=false;
    ReportTabWindowPlacement state;WINDOWPLACEMENT original{};
    check(!state.GetOriginal(original),"A normal tab has a report snapshot");
    check(state.Enter(&window)&&window.height==1280,"Report entry did not retain the existing enlargement");
    check(state.GetOriginal(original)&&same(original.rcNormalPosition,RECT{70,80,1050,1040}),"Original size/position was not captured before enlargement");
    state.FitHistory(&window,true);check(window.width==1500,"History did not widen");
    state.FitHistory(&window,false);check(window.width==980,"Returning to another report did not restore report width");
    SetWindowPos(&window,nullptr,12,15,1400,1800,0);
    check(state.Enter(&window),"Repeated report entry failed");
    WINDOWPLACEMENT savedForClose{};
    check(state.GetOriginal(savedForClose)&&same(savedForClose.rcNormalPosition,original.rcNormalPosition),"Auto-fit/manual report sizing overwrote normal placement or shutdown baseline");
    check(state.Leave(&window)&&window.x==70&&window.y==80&&window.width==980&&window.height==960,"Leaving report did not restore original normal view");
    check(!state.GetOriginal(savedForClose)&&!state.Leave(&window),"Ordinary Activity/Emails switch reused a stale report snapshot");
    // A later normal-view resize becomes the baseline for the next report visit.
    SetWindowPos(&window,nullptr,110,120,1100,1000,0);
    check(state.Enter(&window)&&state.Leave(&window)&&window.x==110&&window.y==120&&window.width==1100&&window.height==1000,"Second report cycle did not use the latest normal size");
    // Maximize state and the underlying restore rectangle are retained together.
    mockMaximized=true;mockNormalWindowRect=RECT{50,60,1030,1020};
    window.x=0;window.y=0;window.width=2560;window.height=2160;
    const int before=mockWindowResizeCount;
    check(state.Enter(&window)&&mockWindowResizeCount==before,"Report entry resized an already maximized window");
    mockMaximized=false;SetWindowPos(&window,nullptr,200,200,1200,1600,0);
    check(state.Leave(&window)&&mockMaximized&&same(mockNormalWindowRect,RECT{50,60,1030,1020}),"Maximized normal state/restore geometry was not restored");
    // Negative screen coordinates are preserved rather than mixed with work-area offsets.
    mockMaximized=false;mockWorkArea=RECT{-1920,0,0,1080};
    SetWindowPos(&window,nullptr,-1800,100,980,900,0);
    check(state.Enter(&window)&&window.height==1080&&state.Leave(&window)&&window.x==-1800&&window.y==100&&window.height==900,"Secondary monitor placement was not restored");
    mockGetPlacementFailure=true;
    const int captureFailureCount=mockWindowResizeCount;
    check(!state.Enter(&window)&&mockWindowResizeCount==captureFailureCount&&!state.GetOriginal(original),"Failed capture enlarged the window or created a false snapshot");
    mockGetPlacementFailure=false;check(state.Enter(&window),"Capture failed after recovery");
    mockSetPlacementFailure=true;
    check(!state.Leave(&window)&&state.GetOriginal(original),"Failed restore lost the original placement");
    mockSetPlacementFailure=false;check(state.Leave(&window),"Restore retry failed");
    std::cout<<"Report tab window capture, restore, maximization and shutdown-baseline tests passed.\n";
}

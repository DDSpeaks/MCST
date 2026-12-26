#include "../MCST.Shared/TrackerNativeAuthorizationPolicy.h"
#include <cassert>
#include <iostream>
int main() {
    using namespace mcst;
    assert(!MayReadExternalTracker(0x6B2D7A2C,3371008,false,true,true));
    assert(!MayReadExternalTracker(0x6B2D7A2C,3371008,true,true,true));
    assert(MayReadExternalTracker(0x6AB58F4C,3534848,true,false,false));
    assert(MayReadExternalTracker(0x6B0349D7,3354624,false,false,true));
    assert(!MayReadExternalTracker(0x6B0349D7,3354625,false,false,true));
    assert(!MayReadExternalTracker(0x6B2D7A2D,3371008,false,false,true));
    assert(!MayReadExternalTracker(0x6B2D7A2D,3371008,false,true,false));
    assert(MayReadExternalTracker(0x6B2D7A2D,3371008,false,true,true));
    assert(!MayReadExternalTracker(0,0,false,true,true));
    assert(IsPreviouslyGuidedTracker(0x6B0349D7,3354624));
    assert(!IsPreviouslyGuidedTracker(0x6B2D7A2C,3371008));
    std::cout << "Tracker exact authorization policy: PASS (11 cases)\n";
}

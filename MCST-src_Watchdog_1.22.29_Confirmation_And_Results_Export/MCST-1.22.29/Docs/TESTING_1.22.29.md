# Standalone Linux tests (not a Windows build)

Run from the source root with g++ 17 support. The mocks are declarations and test doubles, not a Windows SDK or evidence of native Windows behavior.

```sh
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -pthread -I MCST.Tests/Win32ValidationMocks MCST.Tests/TrackerValidationUiHarness.cpp -o /tmp/mcst-ui-tests
/tmp/mcst-ui-tests
g++ -std=c++17 -Wall -Wextra -Werror -pedantic MCST.Tests/TrackerValidationUiPolicyTests.cpp -o /tmp/mcst-ui-policy-tests
/tmp/mcst-ui-policy-tests
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -pthread MCST.Tests/GuidedTrackerSessionHarness.cpp -o /tmp/mcst-guided-tests
/tmp/mcst-guided-tests
python3 Tools/Validate-Source.py
```

Windows release checks: build MCST.sln Release x64; run normal logic tests and Tools/Validate-Release.ps1. In the real Test Tracker window, test page switching/rejected Confirm, an actually empty Positions page, all three confirmations and profile save/reuse. Exercise Copy results and Save results... after saving a profile. Verify layout at the deployed display scaling. Mocks cannot validate those native operations.

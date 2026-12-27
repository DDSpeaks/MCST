# V210 exact mapped normal reader

See TESTI_1.22.89.txt and Docs/NATIVE_DISCOVERY_1.22.89.md for the integrated candidate. Historical details below remain for prior profiles. Experimental PL telemetry removed; old export is a dormant stub.

# Watchdog 1.22.83 / Bridge V204

Install V204 with Watchdog 1.22.83 only in an isolated no-live-trading test instance. The existing metadata-only Host contract remains compatible. Stop test MultiCharts before replacing its Bridge DLL. See Docs/MC17.3-Accessibility-Research.md.

# Watchdog 1.22.76: use the metadata-only Host with Bridge V199

For this candidate, use the new PowerLanguage Host only in isolated tests first. The ECB FX worker lives in Watchdog; the Host has no currency conversion calls. The old V199 DLL contract remains compatible. Keep the prior FX-calling indicator disabled.

Historical documentation follows.

# V188: expanded passive locator and staged window validation

# MCST Tracker Bridge 1.0

MCST Tracker Bridge is the MultiCharts-side runtime component that provides Order and Position Tracker snapshot data and Tracker compatibility metadata to MCST-Watchdog.

## Product identity

```text
Public product name: MCST Tracker Bridge
Product version:     1.0
DLL file:            MCST-TrackerBridge.dll
Internal build:      V183
Bridge protocol:     V2
Runtime location:    C:\MCExtras\MCST-TrackerBridge.dll
```

The internal V183 identifier describes this Bridge implementation. It is separate from the public product version and from exact MultiCharts module fingerprints. Production Tracker snapshots still have a V156 minimum. V175's optional `position_history`, V176's exact verified MC16 CATPTTabView vtable RVA `0x1D78C8`, and V179 recovery remain intact. V181 adds the exact MC17 fingerprint `0x6AB58F4C / 3534848` with CATPTTabView RVA `0x1D78D8`; later unknown fingerprints retain bounded RTTI discovery without inheriting a fixed address. Retry backoff is exercised by `MCST-LogicTests.exe`. The retained Position Currency command remains available from V171 onward.

## How the Bridge is loaded

MultiCharts loads `MCST-TrackerBridge.dll` through:

```text
PowerLanguage\MCST_Tracker_Bridge_Host.txt
```

Add the host as an indicator to one chart in each MultiCharts64 instance that owns the Order and Position Tracker monitored by MCST-Watchdog.

A shutdown helper is supplied as:

```text
PowerLanguage\MCST_Tracker_Bridge_Stop.txt
```

Both scripts use:

```text
C:\MCExtras\MCST-TrackerBridge.dll
```

## Relationship to Watchdog

`MCST-Watchdog.exe` does not load this DLL as a normal executable dependency. The DLL executes inside MultiCharts; Watchdog communicates with it through TrackerBridgeClient and Bridge Protocol V2.

## Data boundary

The Bridge provides:

- Accounts
- Open Positions
- Recent Logs
- Extended monitoring-only Logs history (up to 200 rows)
- Tracker/Bridge metadata
- `ATOnPTracker.dll` fingerprint and selected Tracker compatibility information
- passive Developer Mode research operations

## Tracker compatibility database

The Bridge reads:

```text
C:\MCExtras\MCST-Compatibility.ini
```

for each production Tracker snapshot request. An external Tracker profile must exactly match the running `ATOnPTracker.dll` PE timestamp and image size and contain the required verified layout fields.

When no complete profile exists for a newly detected fingerprint, the Bridge can create a disabled `Candidate.ATOnPTracker-*` section. Candidate sections are not production profiles and are never selected automatically.

This design allows a newly verified `Profile.*` section to be activated with a fresh snapshot/Reload Compat rather than recompiling the Bridge.

## Protocol stability

Bridge Protocol V2 remains the stable Watchdog/Bridge boundary. Command 50 was introduced in V157 and is retained unchanged. V173 added optional `monitoring_logs`; V175 similarly added optional `position_history`. Older parsers ignore unknown sections. V179 changed internal recovery behavior, and V181 extends the existing research-bundle command without changing the message header or command set. Internal layout discovery, recovery, profile selection, and bounded table capture stay inside the Bridge.

The recovery path never writes MultiCharts memory, changes Tracker UI state, sends synthetic input, or calls an unknown function. It is attempted at most once per snapshot request and only when a same-process Tracker has an authorized compatibility profile but fewer than all three table sections were read.

## V183 additions

Bounded memory traces replace recurring execution log writes. Unknown builds can
use bounded RTTI page/grid discovery and complete exact trusted getter-code
witnesses, followed by two complete matching snapshots before caching. Witnesses
require a supported/trusted build first. See ../Docs/UPGRADE_1.22.6.md.

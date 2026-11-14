# 1.22.4 project-reference repair

Fixes three MSB3107 errors caused by an ItemGroup inside ProjectReference/Project
GUID metadata in 1.22.3. Watchdog and Tests now declare LearningResourceBudget.h
once as a root-level item. No runtime C++ logic or memory-budget changes.

Copy the CONTENTS of MCST-1.22.4 into the existing solution root, not as another
complete nested project. Reload projects or close/reopen MCST.sln. Rebuild
Release/x64, then run MCST-LogicTests.exe and the Windows release checks.
The 1.22.3 five-instance teaching acceptance test remains necessary.

# Upgrade to MCST 1.22.4

## Visible learning button

In normal Release, `Learn MC version…` appears at the top left of the
compatibility strip when compatibility is Update required OR the enabled
AutoTrading monitor has UNKNOWN health. Developer mode is not required.
Both the button and existing AutoTrading menu start the same guided session.
The Bridge remains V183; this release changes only Watchdog UI and version metadata.

## Build and install

1. Preserve the existing `MCST-Watchdog.ini` and `MCST-Compatibility.ini`.
2. Open `MCST.sln` in Visual Studio 2022 with the C++ desktop workload.
3. Rebuild `Release|x64`. Run `bin\Release\MCST-LogicTests.exe`.
4. Run `Tools\Validate-Release.ps1`. Do not publish a binary until it passes
   the real Windows build, tests and installation checks.
5. Stop Watchdog and restart all MultiCharts instances when replacing
   `C:\MCExtras\MCST-TrackerBridge.dll`. Replace Watchdog and Bridge together
   from `bin\Release`. Do not replace the user's INI files with examples.
6. Use `ReleaseDeveloper|x64` only when additional passive research is needed.

The source ZIP does not contain compiled executables.

## AutoTrading learning

Use the `...` menu on the AutoTrading row and choose **Learn updated
MultiCharts...**. Keep the same chart and workspaces throughout the session.
Start with its AutoTrading ON; perform OFF, ON, OFF, ON when prompted.
Use an idle test chart suitable for changing AutoTrading. The program never
changes trading states itself. Cancelling leaves the chart in the state you set.

The first scan is read-only and budgeted (8 seconds and 2 GiB per process;
65,536 raw pointer candidates; at most 65,536 retained candidates and 256 MiB
of object prefixes across all processes per snapshot). Later captures reread
only baseline objects. A session has at most nine snapshots. The normal guided
session has five and writes no research report.

All open instances must use the same exact Charting.dll build. At least two
candidate objects must be present in every instance. Every accepted transition
must change exactly one boolean on the same object in the documented direction.
A unique field is required. A controlled learned profile takes precedence over
older automatic family caches. All learned fields are rechecked during reads.
A failed/ambiguous session does not enable a profile.

## Automatic Tracker discovery

V183 finds current RTTI type identities and uniquely identifiable page/grid
pointers. It can follow relocated vtables and page/grid member offsets and
can find a moved getter slot by complete exact getter-function bytes.

The getter must first be trusted: running V183 on a supported MC16/MC17 build
or using a verified external profile records `Witness.TrackerGetter.*` in
`MCST-Compatibility.ini`. Keep that file across upgrades. The compact witness
index is backed by complete byte-for-byte comparison, not a fuzzy signature.
If you have already upgraded MC and have no witness or current verified profile,
this release cannot silently establish trust in the changed getter. Capture
Developer Tracker evidence to prepare a verified profile, or establish the
witness on a supported installation first. Do not use unknown method addresses.

A dynamic layout is stored only after two complete, consistent snapshots at
least one second apart. Unknown method code, ambiguous structures and changed
mirrored row-counter offsets remain unavailable. Optional Position History
is not inferred from the three core pages. Externally verified profiles retain
that optional field. This is not universal support for arbitrary MC internals.

## Disk writes and memory limits

- Ordinary Bridge IPC/recovery traces: memory only, no execution trace file.
- Watchdog startup success/config normalization: memory only.
- Fatal startup failures: one `MCST-Watchdog-Startup.log`, maximum 256 KiB.
- Activity/Email/diagnostic buffers: at most 1,000 entries and 512 Ki characters
  each; each displayed/diagnostic entry is at most 4,096 characters. Windows
  uses two bytes per wchar_t, so the text budget is about 1 MiB per buffer.
- Exact alert event and suppression caches: at most 2,000 keys and 512 Ki
  characters per cache; suppression keys expire after the configured interval.
- Version/profiles/settings: changed values only. Broker state cache remains
  event-driven, supporting restart recovery.
- Scheduled local report copies: off by default. Enable explicitly with:

```ini
[StatusReport]
archive_locally=true
```

`Save Report` still exports one current report plus bounded Watchdog diagnostics.
An explicit Developer snapshot exports bounded Bridge diagnostics. Research
exports remain explicit; files are not used as a routine monitoring channel.
Temporary mail files are removed on normal completion, early returns and C++
exceptions; abrupt OS/process termination can still leave temporary files.

## Windows acceptance checks

Verify the supported MC build still reads Accounts, Open Positions, Logs and
AutoTrading correctly. Confirm that normal refreshes do not grow old trace logs
or rewrite unchanged profile data. Then test the actual new MC17 build: verify
both reader diagnostics separately, exercise AutoTrading learning on an idle
chart, restart Watchdog to confirm profile reuse, and cancel an incomplete
learning session to confirm that it does not create an enabled profile.

Keep old binaries for rollback. This package does not remove historical logs
or modify strategy code, parameters, positions or orders.

## Source-tree layout when copying an update

Copy the contents of the top-level MCST-1.22.4 directory into the existing
repository root containing MCST.sln. Do not retain a second complete extracted
project beneath that root. Move such an extra copy outside the Git working tree
once the root files have been updated. Then Rebuild Solution, Release / x64.

## 1.22.4 Windows UI acceptance

In normal Release with Developer mode off, check:

1. Update required: button visible with monitoring enabled and disabled.
2. Compatibility Verified/Auto-adapted/Limited + enabled UNKNOWN AutoTrading:
   button visible. Disabled AutoTrading alone: hidden. Known count alone: hidden.
3. Resize to minimum (920 x 880 outer window) and maximize: label remains
   readable at top left; no overlap with compatibility text, divider or rows.
4. Latest Activity and Latest Emails: same visibility; Developer build's tools
   tab also leaves the normal learning button available under the same condition.
5. Click button: introduction opens without Developer mode. Cancel introduction
   and each capture: no new profile; button usable again. Check the test chart's state.
6. Complete ON/OFF/ON/OFF/ON on a suitable idle chart: reader refreshes and button
   hides if compatibility is no longer Update required and AutoTrading is known.
7. Reload settings to enable/disable monitoring: visibility follows the new state;
   repeat through the existing AutoTrading menu to confirm identical behavior.

These live Windows checks have not been run in the Linux preparation environment.

## 1.22.4 expanded learning budget

The 256 MiB object-prefix data budget is per snapshot across all processes,
32 times the former 8 MiB. Candidate capacity is 65,536 across all processes,
16 times the former 4,096. The initial per-process scan limits remain unchanged.
Five normal snapshots allow up to 1.25 GiB of retained raw prefixes; nine allow
up to 2.25 GiB, plus vectors, scan buffers, comparison maps and temporary copies.
These are data budgets, not a total-process working-set limit or preallocation.
No candidate filtering or unique-field/profile acceptance requirement is relaxed.

For Windows acceptance, repeat the formerly failing five-instance baseline scan.
Confirm it proceeds to the first OFF instruction, then complete the four toggles.
Confirm a unique verified profile is reused after restart. If discovery still
fails, retain the complete new dialog text; it distinguishes the budget limits.
Normal monitoring and the visible Learn MC version… button must remain unchanged.

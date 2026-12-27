# Watchdog 1.22.85 / Bridge V206 – validation, 27 December 2026

**Source-only research candidate.** No Windows binary produced here.

- Prior actual 1.22.84/PL paper run successfully distinguished two separate charts, ON/OFF and unknown after expiry, account enumeration and raw metadata. Retained unchanged as a laboratory reference; no live strategy modification.
- Old and current Tracker images: source-independent PE/RTTI matching found the exact previous known layout and new homologous layout automatically. Old row capacity offsets 0xD20/0xD24 → 0xC78/0xC7C; getter slot 60; same-size getter and provider code shape. The two capacity fields are not actual rows.
- Old exact MC16 and current MC17 Charting images: automatic matcher located physical field 0x18A and same dataflow in the base and wrapper setter. 13 matching subobject offsets; proven 0x1A8 allocation. No native MC code invoked. No relocation overlap in current witness functions.
- Automatic PE discovery runs on unknown module identity, uses loaded-code identity gates, reports candidates only. Synthetic tests exercise moved RVAs, fields, changed vtable slots, ambiguity and malformed inputs. No future automatic production authorization.
- Current exact mapped paper trial is explicitly opt-in. Validates code, window, page RTTI, row capacity and bounded column coordinates; first cell, then row, then table. Never saves profile. Orders sample capped 24 slots and max 22 bounded columns, not proof of actual complete stop coverage. User must compare with MC; native getter risks a crash/hang.
- Targeted current Charting controlled validation checks all 13 known subobject pointers, retains only field byte within proven allocation, reports unknown/partial and confirms object population at final control. Future images are statically discovered but not automatically enabled.
- Preserved prior approved profiles, no order/stop change, no live strategy modification, no broker API dependency, no performance/FX/alert changes, no GitHub push.

## Executed here
- **41 C++ suites PASS** in portable runner. Actual-source mocks for Tracker trial and UI, previous supported validation, PL transport, accounting and other regressions.
- **451 static source/package checks PASS**, plus existing SQLite, JavaScript and other mocked harnesses.
- New targeted Charting actual-source mock PASS (alias identity, only state byte retained, invalid state and incomplete scan).
- Actual old + new user-supplied PE image offline automated discovery PASS. Old Tracker and old exact MC16 Charting field evidence matches previous working layout. Current Tracker and Charting match corroborated new candidates. See Docs/NATIVE_DISCOVERY_1.22.85.md and VALIDATION_1.22.85_PORTABLE.log.
- Final review reruns passed. No original DLLs, actual account records, test logs from MC or active configuration included in source archive.

## Still NOT RUN
- Windows/MSVC Release x64, actual selected MC17.0.30625.400 Bridge and UI test, native getter runtime side effects and returned cells, current chart counts and transitions, multi-process/restart and real accepted orders/data completeness.
- No current production compatibility approval; do not activate any candidate blindly. Use the one isolated paper-test package and explicit guarded trial if appropriate; native legacy production behavior stays fail-closed for this new image.

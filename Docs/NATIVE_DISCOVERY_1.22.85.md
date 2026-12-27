# Automatic native layout discovery – evidence, limits and future MC updates

## Verified offline from user-supplied historical and current images
The previous working Tracker loaded image 0x6B0349D7 / 3,354,624 was recovered from the user's saved project files. Its old exact 356-byte getter witness was verified. The current Tracker 0x6B2D7A2C / 3,371,008 provided by the user was not loaded/executed in this environment.

| Function / evidence | Verified old image | Supplied current image |
|---|---:|---:|
| FlexGrid primary vtable | 0x20F8A8 | 0x2126C8 |
| Getter slot / RVA / exact body length | 60 / 0x13EE40 / 356 | 60 / 0x13CFD0 / 356 |
| Getter model this displacement | 0x290 | 0x2A0 |
| Inner provider code boundary | 0x16BB60 / 632 | 0x16C5E0 / 632 |
| Row-compare method, slot 75 / bytes | 0x13FC50 / 157 | 0x13DDE0 / 157 |
| Row-pair store, slot 82 / bytes | 0x13FFF0 / 672 | 0x13E460 / 672 |
| Row-pair reset, slot 83 / bytes | 0x140290 / 650 | 0x13E700 / 650 |
| Old mapped row-capacity field pair | 0xD20 / 0xD24 | 0xC78 / 0xC7C |

The old/new instructions compare the first field, write the pair, and reset the same adjacent fields. The new addresses are within the independently evidenced 0xD20 allocation. They are **capacity/coordinate candidates**, not established populated row counts. The getter is highly homologous, with the same argument/dataflow shape and direct provider boundary, but is still undocumented and its real side effects are not proven. The guarded trial requires the supplied exact image, loaded getter and provider witnesses, stable mapped fields, window linkage, explicit isolation and bounded UI-thread reads. Production stays blocked and this test cannot save a new profile.

For Charting, recovered old user-supplied 0x6A5684BF / 18,493,440 exact MC16 image (previously approved). Its legacy verified subobject vtable 0xA457B8 is RTTI ATL::CComObject<CStrategyObject> at offset 0x48; previous 0x142 field maps to complete object +0x18A. Current 0x6B2D686D / 19,120,128 has same 13 subobject offsets, same 0x1A8 complete allocation in deleting destructors, and same word zero-init at +0x189. Old class + wrapper slot6 at subobject 0x30 points to 0x65D3D0; current both point to 0x6BE280. Both compare and set a byte at subobject +0x15A (physical +0x18A), after preserving input and this in the same registers. Complete primary 0xA46190 -> 0xAC9020; old +0x48 alias 0xA457B8 -> 0xAC8910. The setter is an **offline corroborated candidate**, not current state evidence. No mutation, internal calls or production profile activation used. Checked relocation tables: no relocation entries within the exact new witness functions.

## Automatic future compatibility research
NativeLayoutDiscovery parses bounded PE32+ sections and x64 unwind entries from the module file; recognizes exact RTTI identity and candidate methods by masked code shapes, not a date, filename or old fixed RVA. Three independent field-access functions must agree, the adjacent mirror must be +4, and getter shape must be unambiguous. Chart candidate requires same underlying setter via both base and ATL wrapper vtables, matching read/write displacement and input/this dataflow. Synthetic tests move fields and vtable slots; mismatch, duplicate, malformed and ambiguous structures reject. A changed compiler/function structure may no longer match; UNKNOWN is intentional.

Watchdog and Bridge automatically run this static discovery when encountering an unapproved module identity and cache the result for that image. Live bytes and slot pointers are compared with the discovered on-disk witness. Current exact Tracker capacity candidates are also read passively in Test Tracker with object identities and two repeated stable reads. Orders page is included in passive RTTI discovery. The guarded test for the exact current image uses a separate explicit confirmation; future unknown images do not inherit this permission. Targeted Charting research for the exact current image verifies all 13 vtable pointers within the known allocation, keeps only the candidate byte, and resamples the complete population at the final control. Neither automated discovery nor a candidate count implies production monitoring.

Original user goals: reduce version dependency, no broker-specific API, keep valid PowerLanguage method as independent paper-test evidence; don't install a separate study on every live chart. Native source, performance, FX, strategy, orders, accepted stop coverage and prior exact profiles stay unchanged by the research.

Future approval requires real matching Windows chart controls, repeated independent counts/cells, empty/nonempty pages, confirmed Orders states, restart and separate processes, no stale/partial/duplicate readings, measured polling latency, previous-build regression test and separate user approval. Native getter trial may crash/hang; use only isolated paper MC.

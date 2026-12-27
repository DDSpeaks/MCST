# Native discovery 1.22.87 / V208

The 1.22.86 user report confirmed four complete native page reads against
the visible Tracker: Accounts 4, Open Positions 3, Recent Logs 10000,
Position History 2471. These are reported observations, not results from
1.22.87. Orders was not verified. Controlled Charting transitions are pending.

The mapped, exact-image paper route adds Orders page 4, using the existing
slot-60 getter and independently checked page/grid identity. It samples up
to 24 slots and requires that sample to succeed before the complete scan.
All slots within the verified capacity are read, including sparse late rows.
The full Orders deadline is 180 seconds and each page has a 3 MiB output
budget; failure or cancellation never marks a page complete. Coordinate
index 0 is not included; its semantics are not yet established. Raw
nonempty slot totals are still not independent record counts.

Bulk reading of exact code witnesses and complete coordinate index vectors
avoids repeated single-byte reads; equality gates are retained. The report
records per-page elapsed time. No real-world speedup has been measured.

After all five independent manual confirmations, a repeat-read candidate
report compares capacities, columns, coordinate witnesses, populated slots
and all raw cells. A changed value may simply be normal live data movement.
Even a stable result is evidence only, not an approved layout. Mapped
research cannot commit a profile. Unknown future images remain passive
discovery candidates. Previously approved exact profiles are retained.

Semantic Orders/stop coverage, runtime timing, restart/multiple-process
behavior and controlled Charting transitions still need native Windows
acceptance. Broker-independent log-based stop logic and production PL
strategy are unchanged. Only run a private native trial in truly isolated
paper MC with no live accounts or connections.

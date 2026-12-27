# 1.22.86 / Bridge V207 — supervised automated Tracker research
- Based on the checksum-verified 1.22.85 source archive and user's passive validation report (no actual getter trial recorded).
- One explicit, isolated paper-test queue for four pages' one-cell and one-row samples plus the first 24 Orders slots. A separate confirmation after manual sample review starts the four remaining full-table reads; existing UI chunk, timeout and output limits remain. Stop the queue on rejection, unexpected page/phase, disconnect or cancel.
- Require V207 for the new batch controls. Passive preflight stays read-only and unapproved/new images do not inherit native trial authorization.
- Before a mapped getter, require the live row provider method and its vtable to belong to the exact evidenced Tracker image. Check them again after the bounded read. No direct provider invocation.
- Passive diagnostic explicitly reports provider code/instance evidence and that zero range descriptors cannot mean zero real records.
- Include first and last populated slot index plus unconfirmed non-empty slot count markers. Read all validated column indices 1..n-1 in research (max 64), not just an old fixed count. Column zero and actual row semantics still unverified.
- No new production authorization, automatic profile write, trading action, broker API, strategy, reporting, FX, or PL telemetry decision logic changes. Retained existing controlled Charting research and existing approved older profiles.
- Separate accessibility helper now fails immediately if its specified PID cannot be verified, rather than prompting through multiple unusable captures. It never silently targets another MC. PowerShell runtime validation remains pending.

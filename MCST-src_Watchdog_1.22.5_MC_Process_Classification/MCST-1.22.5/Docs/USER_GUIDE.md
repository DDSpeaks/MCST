# MCST-Watchdog User Guide

## Reading truncated dashboard text

When a description in `SYSTEM STATUS`, `Latest Activity`, or `Latest Emails` ends with an
ellipsis, click the text to open a lightweight rounded detail bubble. The
complete text is wrapped inside the bubble and can be selected and copied.
Click elsewhere or press Esc to close it. Only truncated text is clickable.

## Purpose

The Dashboard is designed to answer one operational question quickly: **Is MultiCharts healthy?**

The overall status summarizes the subsystem rows. Green/OK represents a verified healthy state, warning indicates attention is required, critical means monitoring or a monitored condition has failed, and unknown means MCST does not have enough verified information to make a safe claim.

## Normal operation

1. Start MultiCharts and make sure the MCST Tracker Bridge host is running in each monitored MultiCharts instance.
2. Start `C:\MCExtras\MCST-Watchdog.exe`.
3. Confirm the expected status for MultiCharts Health, Bridge, Tracker Snapshot, AutoTrading, Broker, Recent Logs, Status Reports, Email, and Heartbeat.
4. Leave Watchdog running during trading operation.

The Dashboard has two normal history tabs. **Latest Activity** contains events
from the current Watchdog startup. **Latest Emails** contains completed sends
and failures from the same session; it does not read an inbox. Each history is
bounded to 1,000 newest entries. When the entries do not fit, a standard wide
vertical scrollbar appears at the right edge. Drag its thumb, click its arrows
or track, or use the mouse wheel while the pointer is over the history or its
tab. The scrollbar is hidden automatically when all entries fit.

AutoTrading counts are described to the user as **charts**. The source code may
still use the word `object` where it specifically refers to an internal C++
memory object rather than a user-visible chart.

## MultiCharts Health

The count separates recognized MC main-window instances from other detected MC
processes: for example, `4 instances + 1 other MC process`. All detected MC
executable PIDs remain monitored. Main-window, no-main-window and unresponsive-
window PIDs appear in the row's detail popup. The report also lists each PID's
window classification. A minimized or hidden recognized main window still counts.

`No main window; UI response not tested` is distinct from a main window that
fails its responsiveness probe. Three missing-window observations retain the
existing WARNING; three actual unresponsive-window observations retain CRITICAL.
The AutoTrading strategy count and learned compatibility profile are unchanged.


The first status row covers every running MultiCharts desktop process, including
an empty auxiliary instance. It shows the number of instances and summarizes UI
responsiveness, the visible processing queue, and combined MultiCharts CPU use.

- `OK` means the detected instances respond and no queue/resource threshold is
  currently exceeded.
- `WARNING` can indicate a recently terminated instance, a missing main window,
  a queue delayed for at least 3 seconds, CPU above 90% of one logical core for
  three samples, high resource-object counts, or low available system memory.
- `CRITICAL` can indicate no running MultiCharts process, repeated UI
  non-response, a queue delayed for at least 10 seconds, at least 1,000 queued
  items, queue growth across three samples, or a near-exhausted system/resource
  limit.

The `q / s` notation is MultiCharts' visible backlog: `q` is the queued item
count and `s` is the age/delay in seconds. A short transient is not treated as a
failure. Watchdog waits for repeated or threshold-crossing evidence and performs
these checks only during its normal refresh cycle.

The status report includes a per-process table with PID, state, CPU (100% means
one logical core), private memory, handle count, GDI/USER objects, queue depth,
and queue delay. If one instance disappears while others remain, MultiCharts
Health warns and AutoTrading is rescanned immediately. The existing minimum
active-strategy rule then makes loss of a trading instance critical, while loss
of an empty auxiliary instance remains a warning.

## Configuration

`MCST-Watchdog.ini` is stored beside the Watchdog executable.

MCST intentionally uses a **self-documenting INI** model. Missing known settings are written with safe built-in defaults, and invalid Boolean or bounded numeric values are normalized where appropriate. This allows the INI file itself to show the configuration keys known by the installed version.

User-specific addresses, account identifiers, usernames, passwords, and App Passwords are never invented. Generated sections such as `[DetectedMultiCharts]` are diagnostic output and should not be treated as user settings.

Use **Open Settings** on the Dashboard to open the INI file in the system's associated text editor. Use **Reload Settings** after manual configuration changes. Reload Settings refreshes the Windows INI profile view and starts a configuration-generation-safe refresh, so values such as the AutoTrading minimum take effect without restarting the Watchdog. A background result created before the reload is discarded rather than being allowed to restore old settings on the Dashboard.

## Email Password / App Password

The Email settings field is labelled **Password / App Password** because the required credential depends on the email provider.

- If the provider requires an application-specific password, use that App Password.
- Gmail normally uses a Google App Password for this SMTP authentication style.
- Other providers may use a normal SMTP password or another provider-specific credential.

Do not assume that the normal interactive account password is correct. MCST does not intentionally expose the configured credential in reports, alerts, or diagnostic logs.

## Email channels

Urgent alerts and routine reports can be sent to different addresses.

- AutoTrading, Broker, and Log Alert messages use the alert recipient.
- Status Reports and Heartbeats use the report recipient.

This allows the alert mailbox to use stronger notification rules without making every routine status message urgent.

## Broker Monitor

Broker state is derived from recognized MultiCharts Recent Logs events plus optional broker-authentication browser profiles.

A disconnect/reconnect event starts a grace period. A successful recovery during the grace period cancels the pending outage alert. If the grace period expires, the Broker state becomes critical and an alert can be sent. A later verified recovery can produce a recovery message.

A configured browser authentication/login page is considered stronger current evidence than an older successful connection log. This prevents stale historical log evidence from incorrectly clearing a current authentication condition.

Broker authentication profiles are configured using sections such as:

```ini
[BrokerAuth.Saxo]
enabled=true
name=Saxo
url_contains=developer.saxobank.com/login
title_contains=MultiCharts (OpenAPI Web App)|Saxo
title_only_contains=MultiCharts (OpenAPI Web App)
text_contains=login|account authentication
recovery_log_contains=saxo|saxo group
alert_after_seconds=10
```

Prefer stable URL terms over generic words when possible.

## Recent Logs alerts

The Log Alert Engine evaluates newly observed Recent Logs rows and can send alerts for configured keywords.

```ini
[LogAlerts]
enabled=true
email_enabled=true
notify_existing_on_startup=false
deduplication_minutes=60
fatal_keywords=fatal|unhandled exception|access violation|application crash
critical_keywords=status: rejected|order: rejected|invalid stop price|order failed|boxed positions are not permitted
warning_keywords=
ignore_keywords=simulated trades are not shown on historical data
```

Matching is case-insensitive and keywords are separated with `|`. The Log Alert Engine is separate from the Broker State Engine.

## Status Reports and Heartbeats

Status Reports use the same operational state as the Dashboard and include MultiCharts/Bridge identity, selected compatibility profiles, system resources, Watchdog process information, Accounts, Open Positions, and Recent Logs. Tracker rows use calculated column widths so values remain vertically aligned. Overall is the first aligned row inside System Status. System Status and Open Positions use the same protected 15-pixel monospaced one-line flow; long rows may continue to the right on a narrow display. Open Positions includes a derived per-row `Native Value`, but no Native Value total. Open P/L is totaled separately for every unambiguous currency, and complete positive/negative values are green/red including their currency and sign.

Every position stays on one line in this order: Symbol, Open P/L, Side, Qty, Average Price, Native Value, Account, Profile, and Last Update. Known-currency Open P/L totals and one current-month Realized P/L line per visible account appear below the details, with each amount in the same second column as the individual profit values. Position History rows for account numbers not visible in Accounts are excluded, and no aggregate monthly total across accounts is shown. Position History is not listed row by row.

The current-month Realized P/L remains available when there are no current open positions. If the bounded Position History capture reaches its 5,000-row safety limit, the total is withheld and shown as unavailable rather than presenting a potentially partial result.

Numeric Positions History dates support DMY, MDY, and YMD layouts. The default `[Tracker] date_order=auto` uses unambiguous rows and the Windows user locale. Set the value to `dmy`, `mdy`, or `ymd` only when an override is necessary. Invalid rows are excluded instead of guessed.

If a current Tracker table read fails after the bounded automatic retries, Watchdog keeps trying while preserving a complete earlier snapshot for context. Its Accounts, Open Positions, optional Position History, and Recent Logs may therefore remain visible as stale data. The Dashboard and Status Report show **STALE** data as Attention for `stale_critical_after_minutes` (10 minutes by default), then escalate it to **CRITICAL**. Reports distinguish the last Tracker attempt from the last complete snapshot. Bridge V182 retains the hint-first, allocation-neighborhood and bounded process-wide RTTI recovery sequence. Retry intervals increase after repeated failures to keep monitoring overhead low. Tracker and Recent Logs details identify the recovery stage and result. When a new MultiCharts build changes the Tracker structure, Developer Mode's Tracker Capture also writes a passive dynamic locator report for developer analysis.

When the dedicated `MultiCharts (OpenAPI Web App)` Saxo login window remains
open past the configured delay, Broker monitoring raises an authentication
alert. The browser scan is bounded and its diagnostics omit full OAuth URLs,
request identifiers, tokens, user IDs, and passwords.

Broker monitoring uses up to 200 current live Logs rows even though the Dashboard and Status Report show only the ten newest rows. This lets Watchdog find the newest Broker-specific connection state after startup even when later unrelated warnings have pushed that event outside the visible ten-row report window.

Heartbeat messages are routine proof-of-life messages and use the report recipient rather than the alert recipient.

## MultiCharts version and compatibility

Watchdog displays the human-readable MultiCharts version and records module fingerprints in the generated `[DetectedMultiCharts]` section.

The important distinction is:

- a product version tells you which MultiCharts release appears to be running;
- an exact module fingerprint determines whether MCST is authorized to use build-dependent internal values.

AutoTrading and Tracker compatibility are evaluated independently. A new MultiCharts build may therefore leave one subsystem verified while another becomes `UNKNOWN` or unreadable until its module profile is verified.

For Tracker compatibility, a new `ATOnPTracker.dll` build without a verified profile is deliberately blocked rather than read using guessed offsets. The Bridge creates a disabled candidate entry to support later Developer Mode research.

## Ordinary and Developer builds

The normal `Release|x64` package does not contain a Developer Tools tab or
research controls. Its highlighted `? Help` button contains only normal startup,
compatibility, updating, warning, safety and privacy guidance.

The maintainer can build `ReleaseDeveloper|x64`, which produces
`MCST-Watchdog-Developer.exe` and retains the controls described below.

> **Use Developer Tools only for controlled maintenance research.** These tools are generally
> needed only after MultiCharts has been updated, when the exact `Charting.dll`
> or `ATOnPTracker.dll` fingerprint has changed, or when a developer explicitly
> asks you to collect compatibility evidence. Do not use them as part of normal
> daily monitoring.

The Developer executable adds a third **Developer Tools** history-area tab.
Selecting it shows the compact research controls; returning to Activity or
Emails hides them. No Developer-mode checkbox is needed.

The Developer Tools tab contains the following controls.
The **Help** button opens a two-pane beginner guide. Choose a button name on
the left; the right pane then explains its goal, preparation, exact action,
success result, next step, failure handling, and safety boundary.
The same update/developer-request restriction appears at the top of the Help
window and on every individual button page.

- **AT Start** — starts a new controlled AutoTrading research session and records its baseline. Press this first while MultiCharts is stable and the expected active-strategy count is visible. Starting again replaces an unfinished session.
- **AT Capture** — appends the current AutoTrading state to the active session.
  On one chart, choose one strategy and change only that strategy's AutoTrading
  state from ON to OFF or OFF to ON. Do not change the strategy settings,
  chart, workspace, or number of MultiCharts instances. Wait for the state to
  settle and press Capture once. It may be repeated after another single,
  controlled AutoTrading state change.
- **AT Finish** — completes and analyzes the active AutoTrading session. Use it after Start and at least one useful Capture. The result is written to `C:\Temp\MCST-Watchdog\AutoTradingResearch.txt`.
- **Tracker Capture** — requests a passive, read-only Tracker research bundle from the Bridge and opens the research-output location. Use it when Accounts, Open Positions, Position History, or Recent Logs cannot be read after a MultiCharts update.
- **Position CCY** — performs the optional, read-only Position Currency research. Keep representative open positions visible. Normal Open P/L reporting does not require this action.
- **Open Compat** — opens `C:\MCExtras\MCST-Compatibility.ini`. Disabled candidate sections are evidence only; do not enable unverified values.
- **Reload Compat** — re-reads verified compatibility data, bypasses the AutoTrading cache, and requests a fresh Tracker snapshot. Replacing the Bridge DLL still requires restarting MultiCharts.
- **Help** — opens the selectable Developer Mode guide without starting any research operation.

These controls are intentionally smaller than normal production buttons and
are absent from the normal user build.

The normal AutoTrading sequence is therefore **AT Start → change only one
chart strategy's AutoTrading ON/OFF state → AT Capture** (repeat as needed)
**→ AT Finish**. The user makes the ON/OFF change in MultiCharts; the Watchdog
button only records it. Do not use the three AT buttons as production
AutoTrading controls; they only collect and analyze compatibility evidence.

### Tracker profile workflow

When a MultiCharts update changes `ATOnPTracker.dll`:

1. Watchdog/Bridge records the new fingerprint.
2. The Tracker reader remains safely unavailable if no verified profile matches.
3. A disabled `Candidate.ATOnPTracker-*` section is created automatically.
4. Use **Tracker Capture** and other Developer Mode research tools to discover the new build-dependent values.
5. Verify the values through controlled research.
6. Create or complete an enabled `Profile.*` section with the exact fingerprint and verified values.
7. Use **Reload Compat**.
8. Confirm that Tracker Snapshot, Accounts, Open Positions, and Recent Logs are readable and that the selected profile is reported.

Never enable unverified candidate values simply to remove an `UNKNOWN` state.

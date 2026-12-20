# MCST-Watchdog 1.22.46

Both report tabs now start at scroll position zero whenever reopened. Regular refreshes and relayouts of an already visible tab preserve the current reading position. Deferred Show all rows fitting resizes without jumping to the table.

Report layouts move children without intermediate repainting, then invalidate the entire panel and all children together. Sibling clipping prevents chart/control paints from extending into other controls. This addresses the stale chart labels and duplicated checkbox fragments observed over the Closed Trades table.

Unresolved Open Positions currency now points explicitly to P/L currency. For the verified USD account, click P/L currency..., enter USD, Save, and select the USD series if needed. No currency is guessed and old EUR history remains separate. Stop calculations still require matching stops and verified instrument terms.

Includes prior gray filter-label, printing, collapsible-header and USD reporting fixes. No strategy or Bridge changes. Portable tests cover report reopening, deferred fitting, scroll preservation and full-child redraw requests. Native Windows/MSVC compilation and live visual confirmation remain required.

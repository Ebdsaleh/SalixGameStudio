# CRI077i — Explicit project and personal Editor layouts

Base c94c2d0b validated native 9872/39363, focused Engine 237/909.
Latest manual Ghost OpenGL run 2026-12-06 21:32–21:33 exit 0;
SDL manual, visual Portal and resize/input checks still outstanding.
Owner requests project-specific layout and a default derived from
actual workspace. Prioritize this separate Editor-only batch before
draft saving. Existing tracked imgui.ini remains untouched.

View > Editor Layout: Save Editor Layout, Save as Default Layout,
Restore Saved Layout, Restore Default Layout. Session-pinned
descriptor sidecar <descriptor filename>.editor-layout; ignored by
Git by default. Personal default LOCALAPPDATA/SalixGameStudio/
EditorLayout.v1, created only by explicit save. On first Editor frame:
project > personal default > initial captured arrangement derived from
existing imgui.ini (World Tree 280/1920, Scrying Mirror 319/1920,
central Designer and Portal tabs). Camera diagnostics initially closed,
still available in View. Restore commands run before dockspace and
panels on next frame; save after submitting panels. No automatic file
write or descriptor/Realm changes. Shared ImGui INI behavior remains
unchanged; named Editor placements override it at entry.

Versioned bounded text layout, main dockspace split tree and named
seven panels' placement, visibility, normalized geometry, collapsed
state and dock-order hints. Read validates all records before applying,
no arbitrary ImGui INI ingestion or unbounded tree. Reconstruct with
the existing vendored ImGui DockBuilder API. Floating tab groups are
restored as individual windows; transient dialogs, table sort state,
active tab selection and multi-monitor exact positioning not promised.
Layout preferences explicitly replace only their own file via
same-parent private stage, checked write/reparse then Windows move.
No crash durability or hostile filesystem guarantee. Existing
temporary files never recursively deleted. Invalid saved layout is
not overwritten; explicit failed restore leaves current layout alone.
No new virtual interface, runtime changes, format/extension decisions,
timer changes or audit closure.

Four Editor cases: initial core docking, project save/restore and
authored state preservation, independent default and malformed restore,
fresh-context precedence and floating geometry. Preserve central leaf.
Expected Engine 8609, Editor 1243, Game 24 = 9876. Native build and
actual docking/close/reopen/default inheritance still pending.

## CRI077i1 — Native validation correction

At e752513e all four Debug builds succeeded. Two focused Editor runs
each selected 271 cases and passed 270 / 1665 assertions, with one
failed assertion and 972 intentionally filtered. Full Engine passed
8609/29434; full Editor passed 1242 of 1243 and 9271 of 9272
assertions. Game did not execute in the chained full command.
All three failures identify the same malformed-layout preservation
assertion: fixture written in text mode, read_text reads raw bytes.
Windows newline translation explains the visually identical strings.
Actual failed fixture bytes were not independently captured.
Correct test setup with explicit LF and CRLF binary writes, checked
close and exact readback before restore, then verify rejection,
visibility and byte preservation in both cases. No weakened check,
retry or production layout format/docking changes.
Use owned _wdupenv_s result with RAII free for LOCALAPPDATA lookup
instead of deprecated _wgetenv; retain absolute-path requirement.
Expected case counts unchanged; native acceptance still pending.
MSB8028 remains a separate build maintenance issue. Manual layout
reopening and outstanding Ghost checks remain unverified.

## Manual layout acceptance

Owner confirms project and personal layouts work as expected.
Three real OpenGL Editor captures show initial layout, project save,
project restore across restarts, default save and restore, exit 0.
Cross-project inheritance accepted on owner report. New Project
attempts exposed the placeholder launcher callback; addressed separately
in CRI077j. No fresh coverage or manual SDL gameplay claim.

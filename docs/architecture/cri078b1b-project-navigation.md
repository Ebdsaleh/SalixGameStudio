# CRI078b1b - Persistent project navigation

Owner accepted CRI078b1a at 97e6322c: 9958/41419, combined local
manual 5/5 (owner 3/5, remaining log-corroborated).
Use explicitly injected current Documents path; default manager is
memory-only. ProjectNavigation.yaml is separate from authored files.
Version 1, UTF-8, exact schema, 32 KiB bound; read once on construction.
A valid hint is advisory, not permission to load anything. Disabled
remember_last_directory prevents persistence but retains session memory.
Missing file remains missing until a validated Editor selection. Unknown,
malformed, unavailable, nonregular or directly reparse-backed files are
preserved; report and disable writes for session. No automatic migration.
A deliberate changed hint may reserialize comments; unchanged is no-op.
Exact-byte baseline check detects ordinary external changes/deletion/new
file, with same-volume exclusive staging, verified staged bytes,
no-replace initial publication, replacement on matching existing baseline,
readback. No atomic compare-and-swap or distributed sync-lock guarantee.
Failure retains session hint and disables further writes until restart;
late readback failure means publication occurred but verification failed.
No destructive cleanup, no CWD or native module trust changes.

Open Project uses valid remembered directory, then default Projects;
Editor retains current root fallback before default Projects. New Project
always starts at default Projects when configured; the collection root itself
is rejected as a project destination. Lazy creation on actual
browser action creates only app root and Projects below existing Documents;
no authored project creation, even if user cancels. Preferences created
only for validated Editor selection (including typed and successful New);
protected switching uses existing Launcher continuation. Runtime browsing
unchanged. Picker conversion remains existing narrow path contract;
lossy conversions fall back. Wide paths used for preference file itself;
actual non-ASCII project picker paths, offline/OneDrive and network I/O
need further validation. Direct cloud reparse-backed preferences may be
refused; redirected ancestry supported. No cache/layout/bootstrap migration.
13 new Engine tests (11 storage, 2 Launcher), plus stronger existing
Engine injection and native Editor switch tests. Expected full 9971
(8644 Engine,1303 Editor,24 Game), native pending.
Next CRI078b1c discoverability; console remains deferred. Stop on RED.

# CRI078b1c - Preferences discoverability

Parent b76f33b5: native regression 9971/41609, owner manual 8/9.
Missing-directory fallback automated green; real picker observation unconfirmed.
Shared desktop Preferences window from Launcher Preferences and Editor Edit >
Preferences, displaying resolved storage paths and current navigation policy.
Opening the window is read-only. Explicit checkbox changes use existing
guarded YAML publication. Off clears persisted directory, keeps session hint;
on saves a currently usable hint or empty string. Conflict or failed readback
leaves the session flag unchanged, blocks writes until restart, reports error;
a late readback failure cannot prove that no disk replacement occurred.
No implicit recovery, migration or reset. Existing comments may reserialize
only on deliberate successful change. Open Preferences Folder lazily creates
only the app-owned Preferences directory below existing Documents, then uses
the Windows wide shell open verb on that resolved directory. Shell acceptance
is not proof of Explorer visibility. No shell calls in successful automated
fixtures; actual folder opening needs manual validation. No CWD changes,
project/Realm writes, cache creation or layout migration. Console deferred.

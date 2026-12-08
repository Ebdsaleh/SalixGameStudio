# CRI078a2b — Remember the last Editor project browse directory

Accepted a2 at 626f184b: 9944/41186, manual 12/12.
Owner reports Open Project starts in the wrong folder after closing
and returning to the Launcher.

The Engine intentionally clears pending selection, loaded project
directory and global project root at committed return. Do not weaken
that isolation. DialogBox defaults to "."; Launcher never populated
the Open Project default path. Add an independent navigation hint
in the Engine-owned ProjectManager Pimpl, set only after a validated
Editor descriptor selection (including typed path and successful New
Project selection). This records a successful selection/preflight,
not proof that Editor startup later succeeded. No project activation,
runtime launch selection, CWD or descriptor writes are added.

The Open Project dialog receives the remembered existing absolute
directory during registration and immediately before each browse.
Missing/invalid remembered directories fall back to "."; cancellation,
invalid selection and runtime browsing do not replace the hint.
The hint survives closing a project and fresh Launcher instances
within the same application process, not a complete application
restart. Persistent per-user navigation preferences are a separate
future decision; no filesystem or registry persistence this batch.
New Project and Run Project dialog starting directories unchanged.
No virtual interface or public object layout change.

Two new Engine tests exercise actual Launcher button activation,
callback selection, typed path, recreated dialogs, active selection
cleanup equivalent to the committed return, cancel/rejection, missing
directory and independent manager lifetime. Mock GUI verifies actual
dialog config; real native directory browsing must be manually tested.
Expected 9946 cases (8622/1300/24), native pending.
Next: configuration dirty-state/close protection, then explicit
Save Workspace and optional auto restoration. No recovery expansion.

Native acceptance at 6ae8bce3: build exit 0; focused 2/35; broader
Engine 287/849 and Editor 12/319; full 9946/41221, all processes exit 0,
zero full failures/skips. Owner manual 7/7; application exit 0.

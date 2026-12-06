# CRI077j — New authored project creation

Base 179d9a5c accepted: 9876 cases / 39450 assertions, all green.
Owner confirms manual Editor layout acceptance. New Project attempts
in Sandbox selected a filename, but the placeholder callback requested
Editor without generating a descriptor or setting selection; both real
logs report Empty project descriptor path. Previous tests codified
that invalid transition.

Create a new YAML v1 .salixproj at the exact selected absolute path
in an existing empty dedicated project directory. Initial template
is explicitly Planar2D, 1280x720, 100 PPU, Fit, Main.yaml with one
orthographic Camera and mandatory Transform and BoxCollider, centered
on the initial bottom-left world framing. No user sprites or runtime
archive, no script DLL generated or loaded. Existing legacy development
ProjectManager generators untouched. Conservative ASCII project name
subset and reserved device rejection. No extension decision for
other authored Realms.

Reserve an exclusive private staging child, create Assets/{Realms,
Images,Audio,Models,Scripts}, checked binary writes, then existing
descriptor/editor preflight. Move Assets and descriptor with Windows
no-replace semantics, descriptor last as commit point. Attempt to
roll Assets back if descriptor publication fails. Clean only known
owned staged files/empty directories; never remove project root or
existing project. Cleanup failure reports retained data. Not a
multi-file atomic transaction, crash-durable or hostile-race defense.
No root/CWD/selection changes by creator. Launcher selects newly
created descriptor via existing Open Project preflight and requests
Editor only after success; rejection stays in Launcher with diagnostic.
No layout writes or default changes. Native script policy/readiness
findings remain open (descriptor specifies conventional named DLL).

Three new Engine cases and one Editor case; older placeholder callback
tests now require real project creation or reject empty requests,
not reduced assertions. Editor case passes generated starter through
strict detached construction and verified runtime publication. Expected
Engine 8612, Editor 1244, Game 24 = 9880. Native compile/run and
actual file-dialog create/reopen pending. Draft save CRI077h remains
separate. Manual SDL Ghost, Portal pixels, resize/input and source
hashes remain outstanding. No coverage or audit closure.

## Native and manual acceptance

At aacab4c4 all four native builds pass. Focus Engine 72/475 and
Editor 37/220. Full Engine first run one unidentified assertion
failure (8611/8612, 29514/29515); green rerun 8612/29515, Editor
1244/9297, Game 24/737 = 9880/39549. Intermittent issue open.
Owner confirms 7/7 manual creation/layout/reopen/duplicate checks.
Application log shows Main.yaml loaded, one entity and valid snapshot,
personal default layout restored, exit 0. Accepted for continuation.

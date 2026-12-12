# CRI078c4 - Explicit external Realm opening

The desktop host accepts --open-realm followed by one absolute authored
Realm path, or one positional Realm path. Use existing OpenGL GUI
Launcher configuration and working directory. No OS association installed.
The Launcher also accepts typed and browsed authored Realm paths via Open Project.

Resolve exactly one canonical Assets/Realms ancestor and one regular
root .salixproj, including nested Realm directories. Reject ambiguous
roots/descriptors, aliases, dot segments, outside paths and runtime
archives. Owner descriptor must still have a valid declared startup.
Preflight reads bounded exact selected bytes and validates authored shape,
not the complete graph. One-shot ProjectManager selection is separate
from runtime export and cleared on ordinary selections.

Editor restores the normal workspace first; explicit target then takes
precedence using strict open_bound and staged built-in preview. A failed
explicit activation leaves the usable startup/restored session and shows
rejection. No descriptor rewrite, native script load or registry changes.
Existing narrow path/working-directory constraints and overall Engine
readiness debt remain; no new general transaction guarantee.

Native build, regression and actual host invocation pending.

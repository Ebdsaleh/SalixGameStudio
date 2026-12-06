# CRI077g2 — Direct launch target selection

Base 449190c4, native build/focused/full green: 9865 cases/39225
assertions. Owner's actual OpenGL runtime Ghost centered/rotated over
blue, no red, clean exit. Log confirms Runtime Export, all PNGs
decoded and planar session acquired. Direct JSON selection rejected
because the Launcher treated every selection as a project descriptor.
The text field contained a filename only, so Enter opened a dialog.

Accept an absolute project descriptor or direct runtime Realm path
through the same selection routine for the Run button, Enter and file
dialog. Recognize existing YAML/JSON descriptors by content. For a
non-descriptor direct Realm target require canonical project
Assets/Realms placement, one unambiguous .salixproj in its immediate
project root, and the existing explicit export preflight. Do not
choose among multiple descriptors, follow descriptor aliases, search
ancestor trees, infer project names, or implicitly convert authored
data. An optional filename conflicting with the selected Realm is
rejected. Explicit descriptor plus filename remains supported.
No root or active Project mutation until the established GameState
path; pending selection updated only on successful preflight.

Launcher has full-path field, Browse to Run, optional export filename,
Open Project and Run Project. Enter runs a supplied path; without a
path opens the selection dialog. Open Project opens a typed authored
project descriptor (including JSON descriptor), not runtime Realm
reverse-conversion. Dialog includes .json; filter is not parser.
Failures remain in launcher with diagnostic. Remove per-call Camera
projection getter stdout print (1876 lines in owner's successful run).
No format, extension, rendering, native module trust or timer changes.

Five Engine regressions: dialog direct JSON, ambiguous/absent descriptor
and explicit override, malformed/outside/conflicting/relative target
rejection, typed Run, typed Open JSON descriptor. Earlier g1 wrong-file
case uses out-of-project-folder runtime envelope now that direct
in-project selection is supported. No test reductions. Expected full
Engine 8607, Editor 1239, Game 24, total 9870. GUI test uses real ImGui
button activation, not OS keyboard input: native Enter and dialog
selection, SDL runtime, corrected Editor preview, resize/input still
require manual retest. Missing project script DLL logged fatal but
continued; readiness/native trust and module lifetime findings open.
Existing runtime-envelope preflight is not a security or readiness
boundary. No fresh coverage.

# CRI074p2 — Scrying Mirror Camera preset selector

Base 531c3c2a; CRI074p native acceptance recorded. Add a one-shot
Camera preset dropdown in the existing YAML inspector, not a new
Camera type or saved setting. It changes the selected Camera's
projection and owning Entity's primary Transform local rotation.
All other authored properties, Camera selection and Editor navigation
remain untouched. Custom is a no-op. Parent rigs and child Entities
continue to inherit the owner's Transform normally. First/third-person
are orientation choices only; no follow script or automatic positioning.

Resolve both reflected writable properties before editing. Write the
enum through PropertyHandleYaml (named YAML value), then rotation, and
dispatch existing property events with the correct IDs and value types.
WorldTree preserves the named projection and updates snapshot state;
RealmDesigner applies the corresponding integer enum and vector to the
live preview. No new public virtual ABI, schema, or renderer change.
No deferred raw pointers or persistent UI preset selection. Existing
property events are queued as usual. The UI displays existing editable
properties below the selector. Missing reflected fields in valid maps
may be populated; missing owner/Camera/Transform or invalid selection
is rejected.

Six tests: authored and live changes via real WorldTree/RealmDesigner
event subscribers, snapshot round-trip, rejected requests, missing
Transform/live data mode, YAML export and RealmLoader reload, passive
GUI drawing. The YAML export fixture is not the Editor save command;
actual click-selection and manual save/reopen smoke still needed.
No new native pixel claim. No new line coverage run.

Developer CMD:

```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Editor && salix configure && build_debug.bat SalixEditor_tests && build\Debug\SalixEditor_tests.exe --test-suite=EditorCRI*_ScryingMirrorPanel,EditorCRI*_WorldTreePanel,EditorCRI*_RealmDesignerPanel,EditorCRI*_RealmSnapshot,EditorCRI*_ArchetypeInstantiator
```

Six new cases; selected total to be confirmed by native output.
No new Engine ABI or Game change; no full coverage rerun. Native gate
pending. After acceptance build launcher for actual Scrying Mirror
smoke, verify authored save/reopen and independent Camera behavior.
Then return to CRI074a. SGS-ARCH-003 remains in remediation.

## Native acceptance

ERIDU console and configure logs, 5 December 2026: fast-forward
531c3c2a..9f3afbd7 (HEAD test, origin/test), Editor scope, CMake
configure exit 0, ScryingMirrorPanel.cpp and EditorState.cpp compiled,
SalixEditor.dll linked, ScryingMirrorPanel.test.cpp compiled and
SalixEditor_tests.exe linked. Combined focused Editor regression:
423/423 cases, 2747/2747 assertions, zero failures, 736 intentionally
filtered, doctest SUCCESS. Together with CRI074p Engine acceptance
at 531c3c2a, 1273 selected cases and 6510 assertions passed across
separate revisions. All fourteen new cases accepted. No new coverage
measurement. MSB8028 not printed in this Editor build; not evidence
that the outstanding Engine build warning was resolved.

## Manual smoke gate (pending)

Build SalixGameStudio in Debug, then open the normal Editor using an
isolated disposable copy of an existing working project. Do not modify
the user's original authored content. Select a Camera on its own Entity
in World Tree; verify the Camera preset dropdown in Scrying Mirror.
Check Perspective, Side-scrolling, Isometric, Dimetric (2:1), Top-down;
verify local rotation in Transform, projection mode in Camera, position
and orthographic size preserved, and RealmPortal output for a correctly
positioned active Camera. An orientation preset is not auto-framing;
use an appropriate camera position for the target. Verify Editor
navigation remains independent, and manually tweak rotation/zoom after
preset application. Custom should not change anything. Save/reopen
only the disposable project if the existing Editor workflow supports it;
report any unavailable save operation as a limitation, not success.
Capture screenshot(s) and any actual defects. Stop rather than save
nonfinite transforms. No new interfaces, main/tag change or audit
closure. Return to CRI074a after smoke review.

## Owner visual smoke report

5 December 2026: owner verified eight of nine manual checks: dropdown
appears, Isometric applies projection/rotation, Dimetric and Top-down
apply expected angles, position/zoom preserved, manual edits work,
RealmPortal shows correctly positioned active Camera, RealmDesigner
navigation independent, Custom no-op. Owner supplied screenshots and
confirmed no save feature exists yet. Actual save/reopen is therefore
blocked, not failed or passed. Source review confirms EditorState File
menu has New/Open TODOs and Exit, no Realm save, and EditorRealmManager
has loading/snapshot but no save operation. Automated YAML export/reload
evidence remains valid but is not end-to-end saving. Track authored
persistence separately; no new save system in the renderer workstream.
Visual acceptance based on owner report, not an independent native run.
Proceed to CRI074a; no claim of Ghost Test or audit closure.

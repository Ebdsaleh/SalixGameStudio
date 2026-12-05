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

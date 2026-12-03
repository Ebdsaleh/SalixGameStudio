# CRI073c — Scoped live Realm camera binding

Base 4294ccf2; main remains fb4f6552. CRI073b accepted natively.
The runtime render chain is GameState -> ProjectManager -> Project ->
RealmManager -> Realm -> Entity -> RenderableElement. The manager did
not establish the authored camera before dispatching Realm rendering.
Engine initially gives OpenGL a DummyCamera; Editor has its own
navigation and game-preview selection paths. This batch is only the
runtime live-camera binding step.

Resolve the selected main-camera entity ID at the beginning of
RealmManager::render, once per pass, only for spatial renderers.
Check existence, purge state and concrete Camera Element. Borrow the
camera synchronously, restore the previous renderer camera on normal
return or exception unwinding. Do not cache the selected raw pointer
in the renderer between passes. Do not change Realm selection metadata
or Camera activation flags; selection by ID is authoritative for this
pass. Invisible camera entities may still provide their view.

Explicit unresolved selection skips spatial Realm drawing (updates
unaffected); this is a bounded provisional policy, not startup
readiness or a finalized fallback/error-reporting policy. The
camera-free and common renderer paths preserve previous dispatch
behavior. A proper camera-free centered/bottom-left policy and SDL
camera integration are still needed. Render callbacks must not
destroy participating realms or cameras during traversal; the caller
must provide a valid previous camera or null. This does not solve
pre-existing dangling pointers, arbitrary destructive reentrancy or
throwing renderer camera setters during unwinding.

Six tests with real Camera Elements and recording renderer doubles
verify binding, metadata-only selection, hidden camera, invalid/purged
selection, unchanged common/camera-free dispatch, exception restore,
Realm switch and shutdown. No renderer interfaces, shaders, Camera
projection or Transform behavior changed. No shared virtual ABI
change. These are orchestration tests, not actual pixel output.

## Discovered prerequisite

SerializationRegistrations.h currently registers Transform, Sprite2D,
ScriptElement, CppScript and BoxCollider, not Camera. Camera currently
has no camera-property serializer. The Cereal Realm persists the
main-camera entity ID but that alone cannot establish saved Camera
round-trip support. Next review Camera persistence and registration
with isolated files and legacy compatibility, then integrate the
validated PlanarPresentation mathematics and real authored camera
projection. Do not claim an Editor-authored playable camera yet.
Preserve existing OpenGL and Editor navigation, no global Z change.
No other audit remediation authorized by this rendering prerequisite.

## Validation (Developer CMD)

```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Engine && salix configure && build_debug.bat SalixEngine_tests && build\Debug\SalixEngine_tests.exe --test-suite=CRI073a,CRI073b,CRI073c,*RealmManager*,*RealmBatch*,Salix::ecs::Realm,Salix::ecs::RealmLifecycleRegression,Salix::ecs::RealmAdditional20261019,CRI068
```

```cmd
salix set-test Game && salix configure && build_debug.bat Game_tests && salix test nobuild
```

Six new cases, 14 expected Game cases. Engine count depends on existing
selected suites; no new coverage measurement. No ABI change, so no
mandatory all-consumer rebuild. Native validation pending. At a
substantial rendering integration gate rerun Editor and pixel tests.
SGS-ARCH-003 remains in remediation, others queued; ISDLRendererAccess
provisional. No merge/tag or authored-file modifications.

## Native acceptance

ERIDU console confirms fast-forward to 43a86d00 (HEAD test, origin/test)
and successful Engine and Game Debug builds. Focused Engine selection:
302/302 cases, 1606/1606 assertions, 8165 filtered, doctest SUCCESS.
Game CTest 14/14, zero failures, 0.35 seconds, exit 0. Separate configure
log exit 0. Combined 316 passing cases. MSB8028 remains. No fresh pixel
or coverage measurement. No other audit remediation.

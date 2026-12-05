# CRI077e5b — Private runtime Realm semantic reload

Base a14e6a1 accepted for continuation (9841/38528 full tests,
exact local build transcript unavailable). Keep the e5a staging-only
entry point unchanged and add a separate synchronous validation gate.
Re-use the same verified candidate and private staged file; load the
self-generated JSON with Realm::load_from_file, including normal
built-in initialize/on_load. No arbitrary runtime input or scripts.
Two local caches outlive their respective Realm owners; no candidate
escapes. An additive AssetManager constructor pins an existing
canonical absolute project root for its own lifetime. In this opt-in
mode, canonical existing regular files must be below Assets, including
on cache hits. Default construction retains existing global-root and
lexical cache semantics. No CWD or global-root mutation.

Compare runtime Realm name/path, entity and element order, stable IDs,
names, owner and parent links, child order and Transform caches,
independent visibility, signed local TRS, derived world matrices,
BoxCollider size, Camera settings and active selection, Sprite2D
properties, portable relative path, nonnull texture and decoded size.
Compare resolved camera and sprite geometry and prepared logical
quad corners/tint/flips including hidden sprites. Stable layer plus
traversal order follows from compared fields. Exact persisted scalar
equality and finite mixed 1e-6 tolerance for derived matrices/points.
Not a proof of authored editor metadata equivalence or texture-byte
identity, pixel parity, security against concurrent filesystem changes,
generic runtime plugin lifecycle or a durable transactional writer.

Reject mismatch or reload failure with diagnostic, zero byte count,
and stage cleanup. Neither staged archive nor live Realm is published.
The e5a cleanup limitations remain. No new format/virtual interface,
descriptor change, UI, project activation, or launch.

Two Engine root/cache tests, two Editor probe cases (rich hierarchy,
independent cache ownership, reload-only failure/dimension mismatch
and recovery), one native OpenGL decode/corrupt/recover case. Expected
Engine 8598, Editor 1228, Game 20. Native tests pending. No direct
malformed staged archive injection or exhaustive comparator mutation
tests yet. Next e5c publication requires explicit destination policy.

## Native acceptance — CRI077e5b

Two owner-native Windows Debug full regression captures give identical
Engine 8598/29247, Editor 1228/8833, Game 20/549, total 9846/38629;
zero failed/skipped. +5 cases and +101 assertions over e5a. Native
Ghost.bmp dual decode/corrupt/recover observed. Latest capture 8766
lines; no build or exact local revision header. Accepted for continuation
with provenance limitation. Owner reports an earlier intermittent Engine
failure no longer reproducible; ChronoTimer/SDLTimer tolerance is a
hypothesis only, no failed assertion captured. Defer timer reliability
review; no tolerance changes or fresh coverage claim.

# CRI077f2 — Explicit runtime export selection at launch

Base ec9326e7 accepted from complete owner-native validation transcript
(9856/38849). Launcher Run Project now accepts an optional filename
in Assets/Realms. Blank preserves the existing descriptor-start
workflow. Nonempty requests require explicit Planar2D, absolute
descriptor, conservative create-only filename subset, canonical
regular artifact at the exact expected path and existing runtime
JSON envelope. Selection does not activate a Project or change
global root. Errors do not request a transition. Cancel clears input.
The selection manager carries a one-use filename, cleared by normal
descriptor assignment or consumed by GameState at entry. At consumption
the runtime manager repeats the same preflight; no fallback to authored
or ordinary starting Realm on failed explicit selection. The temporary
runtime config contains only the selected artifact under the synthetic
name Runtime Export. No descriptor or authored file writes or schema
changes. Existing runtime reader, renderer session and Project lifecycle
are reused. No new virtual interface.

This is not a proof of artifact provenance or safe arbitrary archive
deserialization. Use trusted project and artifact only. The existing
CWD-derived script library loading, module lifetime, Engine transition
readiness gaps and global asset cache behaviour remain outside this
batch. No automatic launch from active Editor; return to launcher
through the existing application workflow. Launcher input is a single
filename, not a browse dialog or arbitrary nested path. Actual mouse
interaction and OpenGL export-to-launch integration still pending.
Two Engine launcher cases; two Game cases including SDL native pixels
and removed-artifact failure without fallback. The native test uses
a runtime-generated fixture, not the Editor publication API. Expected
Engine 8600, Editor 1238, Game 22 (9860 total). No fresh coverage.

## Native acceptance — CRI077f2

Owner-native ERIDU Windows Debug transcript 11175 lines, SHA-256
4bb82981dc438901484341b6679cf2526a85329cbe8b56befaf50d818a0eee95.
HEAD 016ef4b7 line 23; all four builds successful (59,92,111,130).
Focused Engine 293/927 (8307 filtered), Game 8/363 (14 filtered).
Full Engine 8600/29265, Editor 1238/9053, Game 22/610; total
9860/38928; zero failed/skipped. +4 cases/+79 assertions. MSB8028
remains. Accepted for continued development; no manual UI or coverage claim.

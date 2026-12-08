# CRI078a2 — Coordinated Save Project

Accepted 0c2e01bf: 9940/41058 native. File > Save Project is enabled
only for verified authoring workspace with captured descriptor. Snapshot
captured in same validated project selection read at entry, fixed path.
Reuse existing Save As form, targeted at unnamed stable document ID
(inactive included), collect all filenames before publishing. Cancel
clears collection without saving any files. Ordinary Realm commands
blocked while collecting, exit waits for form resolution. Existing
relative path and suffix validation reused; exact occupied/duplicate
names checked during collection, backend still checks aliases/races.
No invented names. Save All worker receives destination map and saves
all retained docs in opening order (unchanged sources checked, no
rewrite). Reuse existing report formatting; active export source updated
if first saved. Only if all Realm reports succeed call verified
descriptor writer on EditorContext::project_config; failures reported
as incomplete, prior successful Realm files remain saved. No automatic
runtime catalogue registration or starting Realm change. No workspace
or layout write, no preference change, no disaster recovery. No format
migration. Configuration edits currently available through model API,
not a new project settings UI. Config failure retains in-memory model;
project-config dirty/close guard and Save All-and-Exit coordination
must precede exposing new editable configuration controls. No live
rendering reconfiguration on descriptor save. Existing save/close
commands unchanged. Native UI validation required.

Four Editor cases cover actual menu, dirty active/inactive + config,
two unnamed destinations and cancellation, occupied path appearing
after collection and retry, external descriptor conflict. Existing
unused local C4189 removed. Expected 9944 (8620/1300/24). Native pending.

Native acceptance at 626f184b: build exit 0, focused Editor 4/128,
broader Editor 111/1307, descriptor 3/65; full Engine 8620/29671,
Editor 1300/10778, Game 24/737 = 9944/41186, all exit 0, no failures/skips.
Owner manual 12/12, native application exit 0. C4189 no longer emitted.

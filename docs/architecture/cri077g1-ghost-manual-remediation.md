# CRI077g1 — First manual Ghost remediation

Base f44e53f7: automated native cross-DLL SDL/GL passed, full green
rerun 9862/39055; first Engine run one unidentified failure, open.
Manual OpenGL Editor opened and native publication decoded all PNG
textures; duplicate output rejected. Screenshot instead shows a
clipped Ghost and visible red square. Launcher first selected runtime
JSON as descriptor, then descriptor with cleared filename; authored
YAML rejected after transition, leaving blank Game window.

Fix two evidenced boundaries. Forgiving authored preview reader
now imports entity/component visibility (missing or invalid retains
visible default, raw component data retained). Preview instantiator
links initial identity transforms before applying local authored
properties, then calls on_load after full graph/property population.
Public world-preserving reparent operation unchanged. Regression
compares strict detached conversion and actual forgiving preview
hierarchy/world matrices and independent visibility.

Launcher retains filename across dialog cancel/rejection, clears only
on accepted request; Enter in input opens same descriptor dialog.
Explain exact filename and .salixproj selection. Ordinary Run Project
now shares existing runtime-envelope preflight before requesting
transition, without Project activation or root change. Normal start
still requires runtime JSON, no implicit authored conversion. Updated
older launcher fixtures that used nonexistent descriptors to supply
minimal real runtime envelopes; explicit clear required in f2 test.
Two Engine cases and one Editor case added, expected 8602/1239/24
(9865 total). No production Game changes, new virtual interfaces,
format changes, timer changes or native script policy changes.
Actual Enter interaction, preview pixels and game launch require
ERIDU retest; runtime envelope validation is not proof of complete
Game readiness. Late failures after preflight, native DLL trust,
module lifetime and camera debug spam remain open.

# CRI077f3 — Editor publication to native Game rendering

Base 016ef4b7 accepted with complete native revision/build/focused/full
transcript, 9860 cases/38928 assertions. This batch is test-only plus
architecture records. Game_tests explicitly links SalixEditor in
addition to Game and SalixEngine; no production dependency between
Editor and Game. Existing Game tests unchanged.

Two native integration cases use the same disposable authored YAML
and real BMP, typed descriptor selection, exported Editor DLL
publish_planar_realm_for_conversion (the operation behind f1),
one-use selection via ProjectManager (f2), actual Game DLL factory,
on_enter/update/render/on_exit. No pre-created runtime archive.
Both SDL and OpenGL sample green interior and black Fit bar before
presentation. A child precedes its parent in authored order, uses
signed scale, and requires hierarchy to appear centered. A hidden
higher-layer black sprite overlaps the center. This is bounded pixel
evidence, not exhaustive transform or visibility equivalence.
Checks source, descriptor, texture and runtime artifact byte
preservation; root/CWD, PPU and SDL logical-size restoration;
one-use selection consumed; subsequent authored descriptor read.
Fixtures intentionally use a missing legacy native script DLL as in
c2/f2; this is not readiness or script lifecycle validation.

Native execution pending. Expected Engine 8600, Editor 1238, Game 24,
total 9862. Test executable now imports Editor: preserve coverage
scope attribution; don't treat these two cross-module cases as pure
Game unit tests or historical coverage equivalence.
Manual Editor menu and launcher interaction, actual user Ghost
import/edit/export/launch on both backends, OS resize/input and
exit/recovery remain separate. No source/descriptor format change,
no new production interfaces, no timer changes, no audit closure.

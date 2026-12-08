# CRI077h3d4c — Guarded Close Project

Base dbfe2da3 native green 9929/40801. File > Close Project uses
the verified workspace, actual Engine and live lease. No new state
replacement inside Editor update. Clean documents return without
prompt; dirty/unsaved/external-conflict documents use existing
Save All/Discard/Cancel modal with project-specific labels. Save All
retains partial successes; failed/unnamed documents remain open and
require explicit Save As. Cancellation retains every document.
Legacy/recovery workspace cannot use Close Project at this gate;
existing explicit Exit route remains. No implicit descriptor write.
Known active Editor file dialogs disable Close Project and block
consent. Retained affected documents now compared by ID and exact
authored edit stamp in addition to displayed list, for both exit and
project close. If stamp cannot be generated, fail closed; legacy
exit remains conservative without verified stamps. No disk race or
all-plugin dialog guarantee.

Close intent is separate from ordinary shutdown request until
authorization. If OS close arrives while reviewing Close Project,
the already active close decision takes precedence; cancel clears
both. On successful queue keep all Editor borrows and lease live
until Engine post-frame on_exit. If Engine declines, keep session
and show status. If Engine cancels after render, consume only
matching old lease flag; surviving Editor detects interrupted return
next frame and requires new consent. A later OS quit can signal the
lease normally. No automatic retry of discard. No new virtual
interface. Direct New/Open Project commands remain placeholders
for separate routing after native acceptance.

Tests: actual File menu and late same-document edit reauthorization,
multi-document partial Save All failure and cancel, uninitialized
Engine rejects clean close without detachment and ordinary quit still
works, active Editor dialog blocks close. Headless UI fixtures exercise
real lease and actual menu. One native OpenGL Engine/GUI integration
case creates two owned disposable authored projects, enters actual
Editor through Engine factory, exercises late-event abort and retry,
dirty discard, actual fresh Launcher presentation, then second
project entry and Save All and Close. Direct descriptor selection
in the test is not a native launcher mouse click; input/timing loop
and OS file dialog are not simulated. Native test fixture isolates
logs and disables ImGui INI writes. Expected +5 Editor cases and one
additional assertion in existing Engine test. Native manual clicks
still required. F2 remains deferred.

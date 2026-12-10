# CRI078b1d - Contextual application title
Owner requested the project and current Realm in the main native caption.
Parent cb1e504b: native full 9980/41733, manual 9/9.
Use the validated project config name (descriptor stem fallback) and active
workspace source filename including extension, or document name (unsaved).
Active authored dirty marker uses existing is_dirty, not an exit guard or
a statement about other documents. Refresh after committed frame operations
and initial workspace restoration. Active menu label reuses previous
completed frame dirty result; open menu still checks each document.
Without verified workspace, show Realm unavailable rather than imply a
successful load. Presentation only; restore configured base title on exit.
Nonvirtual IWindow method delegates inside Engine to SDLWindow; never
cast arbitrary opaque mock handles. SDL update only when caption differs.
No game/runtime, config, preference, layout, workspace or Realm format changes.
Two new Engine tests; existing native Editor switch case strengthened.
Expected total 9982 (8654 Engine,1304 Editor,24 Game), native pending.

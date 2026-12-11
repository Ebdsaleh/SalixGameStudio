# CRI078b4 - Project configuration transition protection
Open/New Project already require matching authored configuration. Apply
that same comparison to all exit and close paths after pending work and
before authorizing any Realm saves/discard or transition. A late config
change invalidates the transition even if the user chose Realm discard.
Cancel the request and display an actionable Save Project status so the
normal save path remains available. File menu reports configuration dirty
separately from the active Realm indicator. No implicit config discard,
no new config editor, and no new config file format. Save Project still
collects unnamed Realm destinations and handles partial saves/conflicts.
A clean modeled config is not proof the external descriptor is unchanged;
external bytes are not rewritten by close/exit. Invalid/conflicting dirty
config remains retained and blocked pending explicit resolution.
Three new cases in existing canonical EditorState.test.cpp. No production
backend/API or test architecture changes. Native validation pending.

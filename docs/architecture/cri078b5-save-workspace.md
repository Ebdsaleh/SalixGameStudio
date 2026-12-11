# CRI078b5 - Explicit Save Workspace
File > Save Workspace queues a one-shot request. Process after frame edits,
Realm saves and switches, before project transition authorization.
Use existing project-scoped V1 session writer; only saved source references
and active selection, never authored data or configuration/layout files.
Dirty named sources retain their last saved reference; unnamed and externally
changed/missing sources are omitted with warnings. A failed write is reported
without discarding live work. Existing automatic exit/close session behaviour
is unchanged; optional restoration is a separate checkpoint.
Three menu-driven canonical EditorState tests; expected full 10000 cases
(8654 Engine,1322 Editor,24 Game). Native validation pending.

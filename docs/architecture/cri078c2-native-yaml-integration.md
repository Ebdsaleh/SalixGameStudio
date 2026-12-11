# CRI078c2 - Native YAML Editor integration

Native .realmy/.rlmy paths use the V1 envelope and bounded exact-byte read.
Legacy authored files retain existing parser and save behavior, including
existing YAML .realm. No migration or binary implementation. New project
starter remains Main.yaml for compatibility; a descriptor may select a
native authored starting Realm below its own Assets/Realms.

Descriptor preflight checks native envelope and containment, not full graph.
Editor entry requires a strict native graph and existing allocation headroom before creating its context;
initial workspace binding compares captured bytes and model. Recovery
loader does not repair malformed native graphs. The manager retains prior
data on a rejected native direct load. Workspace stores native GUID in its
private record: identical path reactivates, another path with same GUID
rejects. Save retains identity, Save As creates a new OS GUID while retaining
session document ID. Native to plain Save As omits native metadata. Existing
clean no-op, conflict checks, stage/readback and publication rules remain.
New native draft uses the verified create-only workspace publisher.

File Open lists native YAML suffixes; Save As accepts both native aliases
and interchange. Runtime export reads native authored source but rejects
native YAML output suffixes; runtime selection rejects that suffix before
JSON loading. Runtime JSON serializer unchanged. Binary suffix creation
and external opening remain separate. No claim of hostile filesystem safety,
power-loss durability, parser-exhaustion immunity or full Engine readiness.
Native tests are prepared, not executed. Test branch only; no release.

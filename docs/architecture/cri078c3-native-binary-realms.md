# CRI078c3 - Native binary authored Realms
Wire V1: eight ASCII bytes SLXREALM, little-endian uint32 version 1,
36 ASCII canonical GUID bytes, then one ordered tree. Node type byte
0=null, 1=scalar, 2=sequence, 3=map; each carries LE uint32 tag length
and bytes. Scalars carry LE uint32 length and bytes; containers carry
LE uint32 child or pair count, then ordered nodes. No C++ ABI layout,
embedded YAML text, alias identity or comment/presentation metadata.
Bounds: 16 MiB, depth 64, one million nodes, checked lengths/counts,
no trailing bytes. Structural graph checks and same-tree readback reused.
No checksum/authentication or hostile parser/security guarantee.
New .realm/.rlm saves and drafts use binary; exact magic distinguishes
legacy authored YAML .realm and historical runtime JSON. Ordinary legacy
save remains YAML; native Save retains GUID, Save As generates fresh
GUID. Runtime export now reserves both native suffix families; existing
JSON runtime archives with historical binary suffix remain readable.
Editor startup, open, save, restoration and export share existing routes.
Starter remains plain Main.yaml. No automatic migration or association.
Native validation pending; external opening separate.

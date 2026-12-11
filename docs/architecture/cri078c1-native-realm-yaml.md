# CRI078c1 - Native Realm YAML foundation

Add an isolated shared Engine codec; no application file routes changed.
Filename intent is case-insensitive ASCII suffix classification, not content
detection. Native YAML .realmy/.rlmy, binary intent .realm/.rlm, plain
interchange .yaml/.yml; binary is not implemented.

Native V1 contains precisely SalixRealm (format_version: 1, document_guid:
canonical lowercase non-nil hyphenated 128-bit hexadecimal identity) and
Realm (RealmFileVersion: 1.0, Settings with name, Entities sequence).
The caller supplies identity. No ID allocation or persistence policy is
implemented. No change to Entity/Element IDs. Structural payload validation
does not replace strict authored graph or runtime validation. Ordered raw
mapping/sequence/scalar/null values and explicit YAML tags are checked on
emitted-byte reparse; comments, formatting, non-specific tags and alias
identity are not promised. Duplicate/non-scalar/empty mapping keys reject.
Input and emitted bytes limited to 16 MiB, payload depth to 64, traversal
to one million nodes including keys, aggregate scalar/tag bytes to 16 MiB.
These are application limits, not a parser security or memory guarantee.

Seven cases in canonical RealmFormat.test.cpp; existing tests unchanged.
No extension UI, legacy sniffing, save/draft/startup/export integration,
binary or external opening in this checkpoint. Native execution pending.

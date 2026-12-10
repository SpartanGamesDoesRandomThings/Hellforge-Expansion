# Native SHODAN parity — second increment

- Audited six complete catalog files (secondary 25, throwables 23, offensive 20, defensive 18, vehicles 11, illuminate 27). Added 102 exact resource/name-matched object search alias entries. The complete per-source comparison is in object-parity-batch-1.json. No inferred numeric offsets or new editing controls are installed.
- Implemented bounded native back/forward page history in the existing item search strip (when sufficiently wide), clearing it on catalog reindex, and preserving settings/presets. Added host regression assertions for bounds, forward-history truncation, reset and alias matching.
- Source: SHODAN Offline 4.6.0, archive SHA-256 3d269abc971ab43f2dc52c566f0b3f485941cb5969c4b73f0eb00f140c8508b3 for app/stat_editor.lua (CRLF). Provenance in mappings.json. No full functional parity or Windows build claimed.
- Remaining: complete split-catalog comparisons; typed-field parity; new supported local/offline functionality; user-facing names and notes; Windows and gameplay tests. Never label an unverified field as supported merely because its source label exists.

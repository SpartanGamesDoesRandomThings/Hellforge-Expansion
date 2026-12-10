0.7.0 — Crimson native F7 editor
New nine-workspace navigation, global item and stat search, independently scrollable stat sections, per-row controls, bounded sliders, interface scaling and contextual descriptions. Presets gain explicit duplicate, import, export and description controls. Native game-thread audio replaces the old bundled cues. Exact settings-menu parity awaits a listening test. A build-specific registry links catalog IDs to local artwork. See docs/CRIMSON-VERIFICATION.md and docs/CRIMSON-RESEARCH.md.

# 0.6.1 — Independent catalog and saves

| Implementation | Files and entry points |
| --- | --- |
| Packaged catalog primary and required for mapped rows, optional F8 icon and preset adapters | restore.inc prepareBrowser, stock.inc importStock, pictures.inc readPictures |
| Guard missing historical field keys on Apply and search, correct descriptor widths, include shared references in search | apply.inc applyValue and descriptor, search.inc matchesField, console.cpp, catalog.cpp |
| Preserve dropped and unknown fields on unrelated journal writes. Retry failed saves, stop repeating held writes and migrate known aliases on accepted edits | restore.inc, journal_merge.h, console.cpp applyPending, files.inc combinePages |
| Round-trip 32-bit numbers exactly through JSON and flush temporary files before rename | json.cpp MakeNumber, json_windows.cpp WriteAtomically |
| Own preset files, stage shared presets, make private copies, keep embedded extras and prevent external rename/remove | files.inc scanFiles, loadNamed, saveNamed, manageNamed |
| Distinguish saved intent, external observations and accepted edits. Adjust five menu cues separately | console.cpp draw and playHover |
| Support zero Expansion ammunition slots and bypass its selector while zero is active | files.inc combinePages, ammo.cpp ammo_config and ammo_tick |
| Produce a local Downloads ZIP with two redacted log members and the build and apply report | files.inc reportPanel, log_export.inc, log_bundle.h |
| Export loader-visible cleanup and release the binding view on unload | console.cpp hellforge_mod_unload, PE export table checked |

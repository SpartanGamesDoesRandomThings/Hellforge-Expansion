Current release 0.7.0 is documented in CRIMSON-VERIFICATION.md and CRIMSON-RESEARCH.md. The following notes describe the earlier baseline.

# Native editor architecture

HellForge builds the sources in src/ for its local Windows session. hfe.field-console registers the F7 screen and SDK callbacks. The manifest targets game 25480438 with a minimum SDK of 17. The optional BSL bridge and SDK 19 HUD are capability dependent.

## Catalog and identity

prepareBrowser loads the packaged catalog from the mod folder. importStock is an inherited internal name for the build-checked loader. Stock content registration supplies examples for compatible loaded weapons and stratagems. combinePages joins the authored pages, resolves names and records aliases. The optional F8 installation is consulted for its icon atlas, shared presets and read-only observations in Changed stats. The F8 prefix in persisted field keys is retained for format compatibility. Other identities use target and key, or component, record and byte offset. The pinned catalog snapshot was generated upstream and is maintained and shipped with Expansion. Its provenance and licensing remain in CREDITS.txt.

## State and application

Pending holds drafts across navigation. Apply calls applyValue with the active session role. Catalog records use the SDK live/stat/passive or copy interfaces. Extension controls feed native gameplay handlers. Planet and war writes go through their own backend. An accepted definition write has the timing reported by the SDK. It does not establish an active entity effect. Basic scalar readback compares the effective value with the request. Next-spawn, composite, special choice and handler-driven controls need individual tests. The base reported by HellForge may include other mods.

edits tracks accepted requests in this session. desired tracks persisted intent. remaining is a bounded restore queue. Unavailable records are eligible for later reads. Held, invalid and role-rejected entries leave the active retry queue and desired is preserved. Explicit drafts pause competing journal replay. A manual retry remains available through Apply. Changed stats labels external observations separately.

The v1 journal is build tagged and stored in the existing Expansion LocalAppData folder. The SDK sandbox governs copy-back. writeJournal locks the current path and merges changed keys into a freshly read document before replacement. Old aliases are coalesced on read and removed when the property is explicitly committed. Unknown data in an existing destination survives a save. A failed save leaves dirty keys available for retry. A wrong-build or damaged file blocks replacement. Locking covers cooperating processes sharing one actual file, not subsequent sandbox copy-back from different sessions.

## Presets and diagnostics

New presets live in the `presets` subdirectory of the same persistent Expansion data home as the field journal (the loader copies session LocalAppData back at clean exit). Downloads is only an explicit import/export target; older HFE-owned Downloads, legacy LocalAppData and installation settings libraries are copied once per source into the canonical library, without overwriting same-name files or deleting originals. Migration completion markers prevent renamed or removed files being restored on subsequent launches. Scan errors preserve the prior list and are shown on the page. The library is rescanned on tab entry and overlay reopening. Standard preset fields and inline hellforgeExpansion values travel together; existing companions remain readable. Rename and remove are limited to Expansion's folder. New copies no longer require a second write to a matching companion. When a field is held by another writer, its stale file value does not automatically enter a new preset.

Export logs ZIP resolves Windows Known Folder Downloads and reads the SDK's modloader.log and mod-hfe.field-console.log. It stores an allowlisted sequence of event terms for each log tail and a structured Expansion report. Missing or oversized logs get an explicit entry. Export local report is a separate, optional detailed JSON action under the SDK logs folder. No background network request is used.

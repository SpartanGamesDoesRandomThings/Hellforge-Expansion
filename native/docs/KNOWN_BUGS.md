Current release 0.7.0 is documented in CRIMSON-VERIFICATION.md and CRIMSON-RESEARCH.md. The following notes describe the earlier baseline.

# Open issues for 0.6.1

| Area | Evidence or remaining work |
| --- | --- |
| Higher-ranked writers | On the inspected loader, fields.c ModRank and fields_live.c PlaceLiveEdit rank the stock editor and Local Stats above ordinary code mods. A held scalar stays pending on readback mismatch. Persistent two-way last-writer synchronization needs a supported shared write interface or cooperation from both editors. Test cleanup and re-entry on the affected health profile. |
| Reset baseline | HF_LIVE_BASE uses the SDK's active base. A recorded 5000 → 5000 write establishes neither vanilla health nor a successful reset. Compound and row-copy resets need individual testing. |
| Runtime | No HellForge installation or playable Windows mission is present here. Live movement, ammunition fired, controller/BSL, camera collision, mission timer and faction/backend refresh remain unverified for this release. |
| Saves | Sandbox copy-back, account/profile isolation, simultaneous independent sandbox exits, legacy invalid files and shared presets renamed before embedded extras were introduced require Windows fixtures. Unreadable saved settings are preserved. |
| Catalog | Address-based aliases and mapped used-by lists are incomplete across views. Dynamic pages are derived from SDK registration at initialization. Unregistered or late-loaded equipment needs additional discovery. Names without reliable evidence retain IDs. |
| Ammo | Zero bypasses Expansion selection. It does not clear separately applied weapon-function or base-ammo edits. The inherited one-to-three alternate handler is a software limit. Host firing, higher counts and transition behavior remain open. |
| Diagnostics | Downloads access depends on the sandbox. ZIP contains redacted event terms, not verbatim logs. Open Logs Folder, per-field failure histories and expanded redaction with richer line context remain open. |
| Missions | Native operation cards, weather effects, true faction-inheritance rules, native D11 effects, timer restart and live owner updates still need engine evidence. |
| Presets | The header identifies the last applied preset. Per-preset dirty state, guided import/export, profile selector, and UI recovery from the removed-presets folder remain open. |

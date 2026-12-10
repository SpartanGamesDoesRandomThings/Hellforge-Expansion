# SHODAN Offline 4.6.0 — post-merge gap review

Pinned source: [SHODAN Stat Editor, 1072b9b8e8263508f700349fd1e209f51bc4275a](https://github.com/SHODAN-HORAI/SHODAN-Stat-Editor/tree/1072b9b8e8263508f700349fd1e209f51bc4275a), GPL-3.0. HFE baseline: 020b9181d266086b094966abeecedddc5ad599c5. This review uses the complete upstream tree inventory and README plus existing HFE parity reports and native navigation/preset source. It is not a full line-by-line audit of the 2.39 MB upstream offline editor or every typed game field.

| Source feature | HFE evidence / disposition |
| --- | --- |
| Object names, groups, categories, metadata | Earlier mapping batches, aliases, metadata and native route fallback; unresolved source objects remain in object-parity.json. |
| Projectile, explosion, damage and status record controls | 27 source-defined SDK field specs and Open record navigation; runtime availability and layout must be verified. No unsupported fields inferred. |
| Weapon options, reload, holster, suppression | Prior native weapon-options and reload increments; Windows and game checks pending. |
| Multi-vehicle section copying | Existing native Copy/Paste section; staged review and duplicate avoidance retained. |
| Search across tabs, multi-word matching, changed-only list | Existing global search, search aliases, and Changed stats screen; do not duplicate. |
| PageUp/PageDown, back/forward, reset, staged edits | Existing HFE navigation and Apply/Discard; no change. |
| Remember last tab and weapon | Previously only session-local item history; this increment persists exact unique catalog object ID in local screen.ini, restores the native route after catalog indexing, honors Remember last tuner. Legacy pages without catalog identity are not persisted. |
| Named full presets, import/export, per-weapon profiles | HFE has local library, import/export and bindings; exact five-slot behavior, replace semantics, text preset codes and cross-format compatibility require separate audit. |
| Tab hiding, localization, custom difficulty restore | Not established as equivalent; review before implementing. |
| Armor/passives, boosters, enemy/SEAF, faction/spawn settings, individual attachments, ammunition, stratagem and vehicle typed fields | Object inventory is not proof of field parity. Compare actual component/type/unit/resource identity and current SDK availability. Track unsupported and conflicting rows rather than adding stale offsets. |
| Offline desktop launcher, game-file modifications, integrity handling, updater | Different architecture; do not import. Use HFE's native local/offline SDK and established update policy. |

Verification: host assertions added for stable identity lookup, reordered pages, missing/duplicate IDs and invalid keys. Full host/Windows CI and in-game restart validation are pending. No stable release claim. No SHODAN source code copied in this increment.

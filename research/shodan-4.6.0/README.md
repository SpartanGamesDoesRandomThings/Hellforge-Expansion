# SHODAN Offline 4.6.0 feature parity — first increment

Source: [SHODAN Stat Editor Offline, exact source commit](https://github.com/SHODAN-HORAI/SHODAN-Stat-Editor/tree/1072b9b8e8263508f700349fd1e209f51bc4275a), supplied development ZIP, version 4.6.0. The attached stat_editor.lua's selected table counts were checked against the pinned upstream source. HFE baseline: 5d739c9efb045b4d512a3b5f0e0a955527cb547e (successful [native host tests](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/actions/runs/48657718728)).

## This increment

- Structured factual name, category, resource, enemy variant, body-part, animation and stratagem reference data in mappings.json; comparison.json records matches against the existing ammo index. This is not a complete game-data dump.
- Added exact-name category fallback in the existing native navigation for Primary, Secondary and Throwables only, used when the existing subtitle is empty. Existing categories, menus, settings, routes, and row mappings are not replaced. Source Sniper Rifle maps to HFE's existing Marksman Rifle group; source Other maps to HFE's Special. Unknown entries remain unclassified.
- This is a reference-data and classification increment, not functional parity. Numeric IDs, offsets, animation-resource relationships and missing objects are not automatically installed or applied. HFE catalog build 25480438 is not confirmed equivalent to the source's live game data.
- Source provenance: SHODAN and contributors; upstream GPL-3.0 license ([upstream LICENSE](https://github.com/SHODAN-HORAI/SHODAN-Stat-Editor/blob/1072b9b8e8263508f700349fd1e209f51bc4275a/LICENSE)). Existing HFE source and third-party notices remain unchanged. The generated group header is GPL-3.0-only. No upstream executable, libraries, launcher, UI, updater or game-file integrity handling imported.

## Remaining parity review (not implemented by this increment)

| Area | Work required |
|---|---|
| Weapons, ammunition and throwables | Compare stable resource IDs, individual typed field identities, units, defaults, attachment choices and record links against complete native catalogs; add only verified missing local/offline controls. |
| Stratagems and boosters | Review each call-in and booster, existing shared fields, presets, input codes and exposed local SDK support. |
| Armor and gear | Compare armor identity and passive data, stacking and attachment fields with HFE's existing worn-armor and gear workspaces. |
| Vehicles | Compare each vehicle, weapon mount, health zone and handling option; preserve HFE's organization and test local SDK availability. |
| Enemies and SEAF | Compare factions, variants, named body parts, mounted equipment, status and animation labels; validate missing local-only fields individually. |
| Mission and difficulty | Compare spawning/difficulty groups, enemy presets and shared record ownership; keep HFE's mission workspace and preset format. |
| Records | Review projectile, explosion, damage, status, aliases, descriptions and reference choices by verified identity, not numerical coincidence. |
| Usability | Review search, history, rename, localization, per-section copies, presets, resets, warnings and notes; keep HFE's existing native F7 architecture. |
| Offline application | Separate architecture: do not transplant SHODAN's desktop executable, installer, protected-data file operations, integrity handling, or automatic updater. Only authorized local/offline capabilities through supported interfaces; no online service or anti-cheat interference. |

Future increments must record each source feature as existing, mapped and tested, missing, conflicting, or unsupported; preserve existing HFE behavior and user settings. Run full host, Windows and packaging CI and owner gameplay tests before promotion. The current branch has not been compiled by this migration.

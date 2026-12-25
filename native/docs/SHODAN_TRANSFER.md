# External SHODAN preset transfer (experimental source only)

## Mapping regression check

The host navigation test checks unique saved IDs and resolves each of the 108 rules against at least one compatible weapon row. The bundled catalog covers 104. One-handed is generated during import. Stationary, spin-up and spin-down use simulated SDK probes in the fixture. Live availability still depends on the weapon, build and SDK. Per-weapon checks in the catalog suite also exercise negative cases and separate damage records.

Scope: authorized local/offline HFE sessions. No loader, online service, game data, or anti-cheat changes.

## 0.9.5 branch coverage

Transfer recognizes 108 weapon stat IDs, up from 40 on the testing base. The earlier first-pass counts below are historical. The 68 additions use existing HFE fields and the same preview, Stage, Apply and reset flow. A mapping is available only for a matching weapon and catalog field.

| Group | Additional saved IDs |
| --- | --- |
| Recoil and spread | recoil_dh, recoil_dv, recoil_ch, recoil_cv, spread_h, spread_v |
| Round feeds | rounds_capacity2 |
| Beam | beam_range, beam_ticks, beam_count, beam_stay |
| Arc | arc_range, arc_chain, arc_split, arc_rpm |
| Charge | charge_1, charge_2, charge_3, charge_limit, charge_explodes |
| Minimum charge and overcharge | mul_speed_min/max, mul_damage_min/max, mul_pen_min/max, mul_range_min/max |

The second batch adds 40 saved overrides across configs, full presets and weapon slots.

| Source prefix or ID | Fields | Count |
| --- | --- | --- |
| blast_ | Impact damage, durable damage, four penetration angles, demolition, stagger, push and three radii | 12 |
| expiry_ | Same fields for the expiry explosion only | 12 |
| blast_arc_ | Arc range, chain length, split and nine damage fields for the impact arc | 12 |
| heat_cool, heat_cool_overheated, windup, winddown | Normal and overheated cooling rates, charge gain and loss per second | 4 |

SHODAN stores positive rates for those four time controls. Conversion preserves the saved number. Entering displayed seconds in a raw config would give the wrong result. A missing expiry record never falls back to impact. Alternate charge-stage projectiles remain unsupported.

Each min/max pair represents two IDs. Transfer reads drift and climb independently because the saved values can differ. The combined recoil slider names are unsupported. Primary beam and arc records and both round feeds accept alternate catalog key names. Impact arcs and secondary projectiles remain separate. The existing shared-record conflict check still applies. Preview and review affected weapons before applying a converted preset.

## Upstream evidence
- [SHODAN live editor v2.5.0](https://github.com/SHODAN-HORAI/SHODAN-Stat-Editor/blob/1072b9b8e8263508f700349fd1e209f51bc4275a/src/stat_editor.lua): data_dir, config read/write, weapon and full presets.
- [SHODAN offline v4.6.0](https://github.com/SHODAN-HORAI/SHODAN-Stat-Editor/blob/1072b9b8e8263508f700349fd1e209f51bc4275a/src/stat_editor_offline.lua): data_dir, config, enemy presets, descriptions, rename and passive records.
- HFE's native catalog and existing SHODAN coverage CSVs: shared semantics do not imply identical IDs.

## Flow
Choose **Import from Downloads** in Presets, then **SHODAN (non-HFE)** to open the dedicated browser. Only then scan LOCALAPPDATA and Windows' known LocalAppData for SHODAN/StatEditor and CowboyBingus/Helldivers2/StatEditor. Detect config.txt, preset_01–50.txt, enemy_preset_01–50.txt (Enemy presets view) and weapon_presets.txt (Combined slots or Single weapons). Candidates are held in memory only, sorted by display name, and shown in a scrollable, paged list. Select one to see its original description (up to three visible lines), source, detected mapped stat groups, target count and compatibility counts. Confirm transfer creates a normal HFE preset and returns to the main preset page with that copy selected; Stage/Apply remains explicit. Cancel, Back or Escape discards only the transient browser state. No automatic prompts, persistent pending ledger, reject or delete-source operation. Existing imported copies are marked via their source fingerprint, and cannot be imported again while they are present; after deleting an HFE copy the unchanged external original can be transferred again. Refresh rereads files; confirm transfers the selected scan snapshot. Name collisions get numeric suffixes; invalid filename characters are normalized, with the original name kept in metadata. Original Shodan files are read-only throughout.

## Compatibility limits
First pass maps explicit direct numeric weapon fields (33 stat IDs) only when the entity hash, native target, semantic key, component, byte offset and HFE validation agree. Multiple conflicting values for a shared record are left unmapped. This is not a complete Shodan mapping: enemy difficulty, armor/transmog, attachments, alternative rounds, transformed fields and custom rename/description lines are preserved as raw source metadata rather than guessed. UI-only preferences are retained but not activated. Fully unsupported presets can be archived as native HFE entries with zero mapped values; normal staging reports no applicable entries. Import does not promise Shodan's exact reset semantics. The original data remains available. No source file is deleted or overwritten. No cloud upload of user preset contents. Shared preset imports and activation remain unchanged.

## Verification
Parser fixture covers CRLF/BOM, comments, both formats, cleared entries, empty weapon slots, numeric rejection, and deduplication. The exact committed parser header and test fixture were copied locally and their SHA-256 Git blob IDs matched the branch; `c++ -std=c++17 -Wall -Wextra -Werror -O1 shodan_transfer.cpp -o shodan-transfer && ./shodan-transfer` passed on Linux. A static audit of the bundled primary/secondary/support catalogs against 128 live-editor weapon entity hashes found 106 with at least one matching rule, 22 absent, and 1,644 candidate field matches across 33 rules before runtime validation. These are structural matches, not game-tested coverage. Full integration, Windows known-folder/sandbox behavior, simultaneous-session persistence and actual gameplay require testing. Before promoting, extend the mapping with verified identities and transforms for each additional category, add catalog/round-trip and Windows filesystem tests, and test open/scan, preview, confirm, cancellation, collisions, repeated scans, reimport after HFE deletion and large real preset libraries. The recovered feature is experimental and must not replace any current test/stable package.

The transfer browser previews mapped, unsupported and preference counts before acceptance. Known weapon hash/slot entries show the matching HFE target name when uniquely identifiable. A zero-match import is explicitly labeled archive-only.

## Public recovery (2026-12-10)
Reintegrated into the existing Presets panel without replacing clipboard codes, library migration, native search, or current mappings. The scanner uses explicit local files only; the existing preset-library migration/check runs before import, and failure blocks saving. No additional selectable-ammo work is included. Full current-branch compilation, mapping checks and gameplay validation are pending.

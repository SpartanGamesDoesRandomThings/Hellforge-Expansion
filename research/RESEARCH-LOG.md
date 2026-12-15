# Continuing research log

Append entries as research is performed. Keep dated findings even when an approach fails; mark superseded conclusions rather than erasing them. Do not treat the old source coverage as current verification without rechecking.

## 2026-12-10 — Knowledge base migration
- Historical technical findings, source assessments, feature inventories, owner requirements and prior implementation notes consolidated into the public research library. Earlier reports remain dated evidence.
- Upstream references include HellForge, HD2Runtime and SHODAN. The bundled Lua bridge header and existing optional Lua bridge are directly inspectable; runtime availability and version compatibility must still be confirmed for each proposed feature.
- Three large inventories split into ordered parts to accommodate transfer limits; preserve original bytes and provenance. Playtest evidence summarized without session and host identifiers.
- Follow-up: resolve outstanding runtime/asset dependencies, verify mappings and revisit the unresolved items in IMPROVEMENTS.md.

## New investigation template
### YYYY-MM-DD — Topic / feature / issue
- Objective and owner/community requirement:
- Existing research consulted (paths, previous incidents):
- Source URL, version/tag/commit, access date, license and provenance:
- Target game build, SDK/bridge version and relevant capabilities:
- Evidence and reproduction steps (sanitized):
- Confirmed findings and confidence; unresolved hypotheses:
- Alternatives tried, reasons they failed or were rejected:
- C/C++, Lua/LuaJIT, data-driven or other implementation options and chosen approach:
- Proposed improvement, risks and compatibility:
- Tests performed and exact results (source-only, full, Windows, gameplay):
- Next action / linked issue or change; status:

Never fabricate measurements or mark a test passed if it was skipped. Keep private identifiers and raw evidence outside public commits.

## 2026-12-10 — Historical recovery PR
Started branch-by-branch comparison and recovered the missing SHODAN text-preset transfer source and host fixture. See [archive recovery ledger](HISTORICAL-RECOVERY.md). Additional selectable ammunition is excluded. Current CI and runtime validation remain pending.

### 2026-12-10 — historical recovery, Studio source
Recovered isolated 0.7.9 Developer Studio source and companion licensing from the archival Studio branch; no runtime behavior, old DLL, player package or ammo changes. Reviewed archive develop path coverage and identified separate universal preset/importer and local CI work requiring reconciliation with current public main. Full compile and Studio compatibility pending. See HISTORICAL-RECOVERY.md.

## 2026-12-12 | Solo armor and component lookup | testing from 5eaab90

- Build 25480438, SDK 20. The supplied session ended with matching kit and applied Extra Padding. Earlier transitions included a disagreement. Across retained history, the per-armor attribute callback supplied explosion rows but did not report armor rating reads. A successful slot swap alone cannot establish a damage reduction.
- Checked Historical Archives develop (options, kit loading and field help), SDK functions and perk_data pins, and [SHODAN offline 1072b9b](https://github.com/SHODAN-HORAI/SHODAN-Stat-Editor/tree/1072b9b) for layout and label comparison only. No third-party implementation or private data imported. The kit rating calculation uses PassiveValue. Its callback receives a passive ID only, so a preview using the same ID can also reflect the bonus during solo play. Require a verified carrier and matching slot. Check kit_rating_reads on a fresh equip.
- Explosion and impact extras use the SDK pre-damage amount for kinds 4 and 5. Preserve lethal sentinels, other targets and original global effect priority. Skip duplicate attribute scaling. Compare scaled_damage_events and health loss for the same hit with the profile cleared, at 0.5x and at 1x. Status and push can survive cancellation.
- Added 13 attribute choices to both menus using verified key and operation pairs. Attribute lookup alone cannot establish spawn-time stat changes. The second Oxygenator modifier is labeled for sliding based on offline research. Sprint remains unverified. Arc status buildup is distinct from damage. No guesses for unknown keys, separate stat IDs, package-only effects or later builds.
- The old component resolver required exactly twice as many buckets as records. A validated variable layout now permits up to two unindexed records and requires unique placement. Water reads still require signed depths and finite time. Missing samples remain pending. Compare the timer at 30 seconds and after Reset in solo play.
- Host checks, catalog preservation, overlay replay and menu choice parity passed locally. Windows and live gameplay remain separate checks.

## 2026-12-12 | Owner-tested armor stacking follow-up, 63be202
Owner reports stacking works and verified that the former slide-speed picker changes sprint. Supersedes the previous slide label inference. The matching [HD2Runtime catalog](https://github.com/SkyeShade/HD2Runtime/blob/a8c53396eb345c9fd79dae36a6f8564e85b4173a/sdk/ArmorPassiveCatalog.json), the earlier HFE readback audit and the owner's test agree. Consulted metadata only. Preserved the archived picker ordering. Oxygenator has separate jog, sprint and slide records. Supply the slide record with its actual zero payload. Clearing the extra removes only the request. Exclude unknown state selectors, empty keys and package-only actions.

Both phases completed with 106,344 mappings each. Mission request checks gave 11 matches and three unavailable water reads. Retained per-kit history includes 544 kit rating reads at +30 and 64 at +0. These are function calls, not hit counts. The reported health losses suggest less damage at +30, but the session did not capture matched incoming damage or prove a formula. Extra Padding stock is +1 and its separately edited definition read +10. Do not infer linear scaling above stock. +40, +50, +75 and +100 are experimental. Compare against +0, +1 and +30 with identical armor, hit location and incoming damage while other effects stay constant.

Checked the original 36 picker mappings, source counts, slide presence and sprint independence, stacked native rows, local precedence, callback eligibility and damage scaling. Host checks use a mock SDK. New gameplay behavior still needs in-game testing. No raw session data committed.

## 2026-12-12 | Oxygenator controls and passive names | from 75ebecf
Build 25480438, SDK 20. The latest ship and mission audits completed with 106,461 mappings each and zero requested-value mismatches. Mission readings for the six slide settings and the three water fields were unavailable. A requested value or a zero-payload boost does not establish a working slide multiplier.

Reviewed the [HD2Runtime passive catalog](https://github.com/SkyeShade/HD2Runtime/blob/a8c53396eb345c9fd79dae36a6f8564e85b4173a/sdk/ArmorPassiveCatalog.json) and the bundled SDK and movement fields. Metadata comparison only. The Oxygenator flag remains presence-based. New independent scales use the existing solo movement writer for flat, uphill and downhill speed and duration. Direct terrain values win, then Overall slide multiplier, then local Oxygenator values, then the worn profile. Zero releases the corresponding scale. The exported armor profile now includes the selected scales and available active, template and baseline samples. Compare fresh slides on the same slope at 1x and 2x, then reset and change armor.

Name each group from the actual passive picker. Keep one effect per key and operation, including shared effects. Show the full name list on hover for long headings. The original package and existing native armor row are required to retime Integrated Explosives. Only IE-3 Martyr, IE-12 Righteous and IE-57 Hell-Bent qualify. No new package loads. No confirmed standalone revival control or identified use for the shared Peak Physique and Rock-Solid state. The source catalog marks several handling and reload bonuses as spawn-time stats. Their individual gameplay effects remain unverified.

Host suite, mock callback and restoration tests, overlay replay, preservation and picker checks passed. Verified name resolution for 116 kit menus. Windows compilation and live gameplay remain separate checks.

## 2026-12-12 — Stock armor classes and single-effect sharing

Matched 113 built-in kit codes to [HD2Runtime's armor catalog](https://github.com/SkyeShade/HD2Runtime/blob/a8c53396eb345c9fd79dae36a6f8564e85b4173a/sdk/ArmorPassiveCatalog.json). Cross-checked the remaining SS sets using [SS-15 Focal Point](https://helldivers.wiki.gg/wiki/SS-15_Focal_Point) and [Stationary Shroud](https://helldivers.wiki.gg/wiki/Stationary_Shroud). Preserve exact HFE kit names for lookup. All 116 catalog identities match the weight table (33 light, 53 medium, 30 heavy). Stock grouping keeps the list stable during weight changes.

The overlay owns the pending map, so no new runtime or script writer is needed. Dialog state is temporary until Stage selected. The host replay exercises the popup with simulated controls, including canceling a target with an existing edit. It does not verify live game behavior.

## 2026-12-12 — Default sharing and SHODAN offline comparison

Reviewed [SHODAN offline editor at 1072b9b](https://github.com/SHODAN-HORAI/SHODAN-Stat-Editor/blob/1072b9b8e8263508f700349fd1e209f51bc4275a/src/stat_editor_offline.lua#L26065-L26075). Its kit setter clears the per-armor override when restoring stock. HFE stages the existing individual Reset operation for each selected key. Determine Original before resolving the worn passive for display. A positive picker index can represent a numeric zero or the Oxygenator boost, so only the default index or an explicit reset should clear an effect. SHODAN also groups armor by original weight (lines 21109–21132).

[Stationary Shroud](https://github.com/SHODAN-HORAI/SHODAN-Stat-Editor/blob/1072b9b8e8263508f700349fd1e209f51bc4275a/src/stat_editor_offline.lua#L20230-L20257) is passive 42 in that editor. It groups three sway modifiers into one control when their operations match, with separate concealment while stationary and crouched or prone. HFE's definitions currently end at 41. No matching entries found in the checked HFE catalog or session export. Confirm the live modifier types, native values and grouping before enabling either tuner. No offline package writer or speculative modifier values were imported.

## 2026-12-12 — Numeric effect controls and automatic slide boost

HFE stores one-based choices in effects.inc. Index zero inherits equipment, and a positive index can request a real zero. Keep this distinction through stepping, typing, slider input and sharing. The comparison is the default extra amount or multiplier, not the total for the equipped armor. Use the existing 1.5 second baseline for the original package timer.

Both the local and per-kit readers derive the existing slide boost choice when either multiplier is positive. The saved manual boost can still stand alone. An automatic boost follows the multipliers, so its popup row directs the user to reset both. Read the exact target and effect key for Added, independently of native and global effects. Popup tests cover mixed copy and revert, cancellation and the automatic state.

## 2026-12-12 linear effect tuners

Reviewed testing 29121bf and the historical native selector. The sharing helper translated local keys into kit keys, and the callback table had only 20 slots per effect. Removed the sharing route and populated stable per-effect tables at initialization using the existing native SDK callback paths. Verified legacy mappings, linear steps, kit fallback after local reset, and armor-only sharing with host tests. The new limits are editor choices. Actual game limits remain unverified.

Extra armor had 10,016 saved slots for a 0 to 1,000 display range. The ordinary 10,000-unit slider guard hid that control. Use displayed bounds for visibility, position and dragging. Host coverage checks all 35 ranges and the original guard for ordinary fields.

## 2026-12-12 — DP-40 reload and armor readback

Owner session on build 25480438, SDK 20. All 187 events retained, 26 historical observations plus the current profile. DP-40 extra rating +1000 reached 211 kit reads. There was no paired HP evidence. Support reload 20x was accepted and persisted with zero entity lookups. No primary or sidearm reload edits in this capture. Limb health also had no reads. History includes five impacts with 20x incoming impact and ten at zero, so these are unsuitable for inferring a rating curve.

The build-specific perk_data.h reloadSpeed notes and SDK HfPassiveStat describe general and slot stats from the spawn kit. Historical options.cpp only starts automatic reloads. StartReload, WeaponReloadRecord, HfWeaponReload and StartAbility document a separate speed input. Test that route on the matching held solo item, without changing shared records, ammo or animation events. SDK callback matches and speeds are not elapsed time. No new game offsets. Native C++ keeps the existing SDK event and ABI path.

The community armor table (https://helldivers.wiki.gg/wiki/Damage_Falloff) covers normal ratings through 200. Do not extrapolate a formula to 50,000 or layer a second reduction over possible game mitigation. HP intervals use existing solo vitals samples. Test equal single hits with unchanged gear and all direct damage scalers reset. Host mocks passed for three slots, local precedence, reset, mismatches, speed forwarding and bounded HP samples.

## 2026-12-12 — Owner reload confirmation and armor plateau

[Evidence, upstream revision and proposed tests](ARMOR-CURVE-AND-RELOAD.md). Owner confirmed f427fa3 reload improvement. All nine tracked starts changed speed. Matched the HFE build fingerprint to HD2Runtime a8c53396, checked the DP-40 base and five requested values against its curve. This supersedes the earlier uncertainty about the curve above rating 200. A controlled in-game comparison is still outstanding. No raw user exports or upstream code copied.

## 2026-12-12 — Extended scaling and limb evidence

See [the implementation update](ARMOR-CURVE-AND-RELOAD.md#implementation-update--extended-scaling). Audited the existing SDK 20 damage and limb APIs and HD2Runtime a8c53396 passive definitions. Use the existing pre-damage path for the selected bonus only. The old explosion test inherited a +100 rating from a preceding assertion. Now exercise full protection explicitly and reset before the isolated blast test. Non-solo tests use the named SDK host constant because zero means solo. Check every tenth through +9, precedence, reset, excluded damage kinds, combined modifiers, retained samples and limb readback. Live results pending.

## 2026-12-13 — Testing integration

The owner confirmed the Extended Armor build and requested integration. [Retained observations](ARMOR-CURVE-AND-RELOAD.md#december-13-playtest) match the predicted pre-armor scaling. The 20× limb setting did not change reported maxima. Preserve the owner-tested runtime without speculative limb changes.


## Arcade branch • 2026-12-13

Checked testing e74f16d and the archived Helldriver implementation. The existing native overlay owns input, fixed steps and game-thread sound. Kept those paths to avoid a separate Lua runtime. Stream the nine owner-provided Wand MP3s via Windows WinMM instead of loading decoded songs into cue memory. File titles were absent. Host simulations verified rescue scoring, hazards, 60 gates and shuffle cycles. A shallow checkout initially lacked the UI reference. Fetching history restored the unchanged UI check. Windows playback and gameplay remain unverified.


### 2026-12-13 — opt-in diagnostics and release preparation
- Source review on testing 882bdaa: the prior detailed-research Off mode still polled status and wrote baseline reports; limb, hit and reload evidence ran outside that switch. The new shared preference starts Off for both profiles and gates these research paths independently of gameplay. Preserve live readback and edit verification; pause retains the last full report. Old per-profile settings are deliberately not treated as opt-in. Actual frame-time improvement and toggle transitions require a local gameplay test; CI is not gameplay evidence.

## 2026-12-13 — Current update in Settings
Main 011800088b82 still showed 0.9.3 with a four-line limit. Per owner request, retire History (3), keep Update (4) and all other IDs, and leave editor Back/Forward intact. Native Settings now pages through docs/RELEASE-0.9.4.md highlights using the existing wheel and buttons. No saved data migration. Revert this change to restore the old pages. Navigation tests cover destination identity, bounds and text budgets. Check all six sections and adjacent Credits and Session logs in game before promotion.

### 2026-12-13 — Continuous Update list
Owner revision supersedes the six-page design. Render one bullet per change with a fixed title and the existing draggable scrollbar. Check wheel bounds, headings and line lengths in navigation tests. Logo and title clicks enter the arcade. F10 is the cycle fallback when unbound by other actions and no user preference overrides it. FPV is partially working per player feedback. Removing the on-screen prerelease label does not alter release metadata.

## 2026-12-13 — Private HellForge co-op

Inspected HFE 9df531b, the bundled SDK 17 for 25480438, archived search results and [HellForge 4526d16](https://github.com/SkyeShade/HellForge/tree/4526d16) docs/modding/concepts.md, ModSync.cs, StatsShare.cs, channel.c and live.c. No upstream code imported. The stock backend shares editor files, while HFE uses its own journal and live writes. The native SDK host table supports late joins without rewriting Local Stats or adding a Lua bridge. Its 512-row limit and the loader's 16 KiB outgoing queue motivate bounded diffs. The loaded .synced path identifies a downloaded copy, not prior installation history. The old journal gate skipped every joiner even in own-stats mode. Production reconciliation passed mock SDK checks for role changes, reset, invalid data, retry and batching. UI preservation and overlay component checks passed. [Gameplay checks](../docs/COOP.md) remain open.

### 2026-12-14 — Faction batches, vehicle links and mission uses

Reviewed testing aab88b6, Historical Archives vehicle organization, bundled SDK 25480438, and SHODAN Offline 4.6.0 at 1072b9b8 (GPL-3.0-only weapon option integration). F7 owns staged edits, presets and SDK readback, so extend its native catalog and transaction code without a second Lua state or new dependencies. The SDK documents unlimited mission uses as UINT32_MAX. Only mapped unlimited fields translate zero. One-handed was already present. MOD.slot.row provides an experimental armory mapping. Require a catalog trait with the same resource, exact stride and typed original slot. MOD.slot.pickup_row needs a separate interaction layout, backpack exclusions and auto-drop handling. That layout is not verified in this SDK. No support slot writes.

Mocked catalog staging exercised all 1,672 faction difficulty weights, 452 group weights and 158 health rows. Cross-faction links are excluded. Uniform weighting may cancel through normalization. Mocked slot probes found 56 primary and 23 secondary candidates, with 33 existing support grip rows. Checked shared Maelstrom targets. GitHub snapshot fallback used after direct clone failed. Pinned UI comparison passed with hash-verified source inputs. Initial local atlas test lacked the logo in the partial checkout. Retrieved the original asset and repeated the atlas test successfully. Windows, overlay and gameplay require separate validation.

### 2026-12-14 — F7 placement and unavailable equipment

Owner screenshot and feedback on 8f1e772 supersede the footer layout. Existing replay exercised generic list and binary controls, so it missed this placement. Added a three-column fixture driven by the actual faction definitions and layout functions. An initial narrow fixture clipped help. Shared the production text wrapper and inspected the corrected 1080 and 1920 previews. The replay uses an illustrative backdrop and approximate text metrics. No user image was published.

Reviewed the archive navigation inventory, current HFE SDK 20, SHODAN Offline 4.6.0 at 1072b9b8 and SkyeShade/HellForge at 4526d162 (native/mod-loader/fields.c, sdk_fields.h, fields_live.c and lua_bridge.c, interface research only). The normal loader resolves reviewed native fields. LoadoutEntry lists traits, not the armory selector. The original mock returned a successful startup probe that the native loader could not provide. Register the catalog picker independently, then use the documented C exports of bridge 3 with build, readiness, resource, stride, holder, choice and readback checks. Keep the equipment byte on the native route when available. A second typed bridge read can recover a missing native read. Actual cause of the reported grip failure remains unconfirmed. No guessed pickup conversion. The loader lacks the separate interaction mapping needed by SHODAN for support pickups.

Mocked tests cover startup without live records, 56 primary and 23 secondary picker rows, 33 support grip rows, bridge unavailability, readback, invalid values and reset. Operator confirmation required for real armory listing, grip animation, shared records and gameplay.

## 2026-12-14 — Enemy spawn organization

Compared generated Rosters and Compositions with the two spawn catalogs by component, reference, offset and scalar type. All 177 legacy pages match one owner each across 1,947 controls. The 191 roster and 452 composition objects expose 8,713 distinct links. Grouping by faction, kind and title yields 336 selectable pages with separate row sections. Some alternate rosters have an explicit super_earth faction and 19 have no faction. The alternate table number alone cannot classify them.

The host checks cover missing records, ambiguous owners, faction counts, SEAF and unassigned batch isolation. The pane replay uses approximate fonts. Still check a legacy preset, next-mission selection and tab paging in game.

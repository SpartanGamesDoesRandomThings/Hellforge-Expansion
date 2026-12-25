# Continuing research log

## December 25, 2026 — Diagnostic snapshots and SDK readback

Offline build 25480438, SDK 20. Four wheel opens, 649 HUD frames drawn and three Stalwart selection messages. The export contained 78,222 rows including 152 unavailable. All 143 comparable requests and 153 comparable stock checks matched. Both sweeps were partial. The session journal continued by 768 rows after export. Enabled knockback means normal reactions.

The SDK logged 308 unsupported hit reaction reads and six each for drowning and danger. The bundled generated SDK maps Avatar. Skip only these three SDK 20 live queries and preserve independent values and references. No new offsets or dependencies. The historical archive search returned no matching hit reaction code. Upstream reference: [HellForge live reads](https://github.com/SkyeShade/HellForge/blob/main/docs/internals-live.md).

Peak capture tick was 273.8 ms with 70 ticks above 5 ms. The shared Win32 writer forced disk barriers under the editor lock. Diagnostics now use cached atomic replacement, which can lose the latest snapshot on power loss. No claim of measured speedup. Explicit export checks the checkpoint and report results, including paused failures. Host coverage exercises SDK selection and export decisions. Windows I/O tests exercise locked files and replacement. Gameplay and timing require another session.

## December 22, 2026 — Ammo display and diagnostics review

Owner screenshot and offline development report, build 25480438, SDK 20. The wheel opened 37 times with no unavailable HUD reads. Both initial AC-8 projectile mismatches were held, then matched on retry and released on reset. The incomplete ship and mission audits checked 59,014 rows with 54 unavailable and no reported stock or requested-value mismatches. No field addresses changed.

Sixteen capture ticks exceeded 5 ms, peaking at 954 ms. No stage timings existed. The static export previously constructed and wrote about 80 MB in one callback. Incremental collection now checks a 1 ms row budget, limits each tick to 256 iterations and one shard, then publishes the index after successful writes. Serialization and disk access can exceed that budget. Explicit export finishes outstanding work synchronously. Compare stage maxima in a fresh session.

Both UI baselines and the local host suite passed. Of 108 SHODAN Offline 4.6.0 transfer IDs, 104 resolved with stock rows. A first catalog-only check missed four runtime options. The minimal host header lacked HfField, so the final test uses the navigation fixture and simulated SDK availability for stationary and both spin times, plus generated grip. The expanded fixture passed. This checks compatibility, not in-game effects.

## December 20, 2026 — Explosion and heat configuration transfer

Compared SHODAN Offline 4.6.0 (GPL-3.0, 1072b9b) stat_editor_offline.lua lines 21304–21313, 21653–21721, 21976–22000, 25922–25926, 26392–26401 and 27633–27652 with HFE 25480438. Supersedes the pending rate investigation. The UI converts seconds to a rate before set_override, and config writes the override unchanged. Impact, expiry and impact arc have independent prefixes and catalog identities. Added 40 explicit mappings with no secondary shot inference.

Parser and real catalog host checks passed. A local preview harness needed the SDK header for HfField instead of the minimal test stub. With the SDK, catalog lookup and simulated staging bounds it retained zero damage, distinct blast/arc targets and raw rates, rejected a missing expiry and skipped conflicting values. Windows and actual gameplay remain unverified.

## December 20, 2026 — Offline weapon preset transfer

Compared SHODAN-HORAI/SHODAN-Stat-Editor 1072b9b (GPL-3.0, src/stat_editor_offline.lua, weapon_changes, charge multipliers and weapon row definitions) with HFE be56ea6 and SDK/catalog 25480438. The archive search for shodan_transfer returned no matches. No upstream code or private files imported. Native transfer already owns text conversion, so the new rules need no Lua dependency.

The 28 additions in native/docs/SHODAN_TRANSFER.md match saved part IDs to catalog keys, components, offsets and storage types. Beam counters use the positive overlap of unsigned source and signed target values. Arc Thrower charge times share offsets with speed multipliers on other weapons. The key check prevents that false match. Evidence is structural only.

Linux host suite passed. Recompiled and ran the final parser and catalog checks separately. UI preservation passed after fetching the missing baseline tree for the shallow checkout. An initial manual catalog test used a directory for the output ZIP and passed when rerun with a file path. Windows and offline game validation pending.

## December 17, 2026 — Sandbox storage and ship grip controls

Sandbox mode keeps converted and native presets in the launcher’s redirected LocalAppData. Exit normally for copy-back. The sandbox export button writes to game/HFE-Research-* in the current session. Other sessions retain the profile library and Desktop export.

Build 25480438 with SDK 20 reported five unavailable Stalwart requests. The loader plan and HellForge.Core/entity-profile.json omit component 233 even though sdk_fields.h describes it. Use the SDK EquipmentTypeRecord lookup with the same type ID as SHODAN Offline, verify the boolean and refuse known cross-weapon aliases. Verify a ship edit in both directions, reset, a later equip, and sandbox preset persistence after restart.

## December 17, 2026 — Apply freeze and folder diagnostics

Apply now advances past deferred zero weights and retained edits on every pass. A ship session froze with one edit pending. The checkpoint did not identify the draft. The regression test covers mixed, preset and queued grip passes. Preset creation and Desktop export now display filesystem codes without private paths. Confirm grip behavior with an equipped weapon and compare both error codes on the affected PC before attributing the failures to permissions.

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

## 2026-12-16 — One-handed choices and SHODAN settings

Compared testing f121301, the earlier rollback diff, archived tuner isolation notes, [SHODAN Offline 4.6.0](https://github.com/SHODAN-HORAI/SHODAN-Stat-Editor/blob/1072b9b8e8263508f700349fd1e209f51bc4275a/src/stat_editor_offline.lua) (GPL-3.0) and [HellForge 4526d16](https://github.com/SkyeShade/HellForge/tree/4526d162fef4bb54069143d30fb25aabfcf749be/native/mod-loader) SDK field definitions and live API behavior. No external code imported. Retained native F7 ownership and the solo restriction. The loader already reviews the one-byte equipment field at 196. No bridge dependency is needed. F7 replaced both buttons with an unavailable value when the read failed. Reset also required a valid read before releasing the override. An unavailable post-write read could appear accepted. Those are reproducible code paths. The underlying reason for an individual missing game record remains unknown.

The catalog test checks 56 primary, 25 secondary and 33 support placements. CQC-72 has an empty page and requires a matching SDK probe of the separate support entity. Seven more exact SHODAN import mappings use existing staging validation. The maximum mission uses field on 86 call-ins maps zero to the SDK unsigned unlimited value and back. Eight Eagle rearm fields remain outside this conversion.

Linux host suite, runtime manifest, preset round trips, simulated apply and lost readback, armor, shipped assets, and nine overlay replay combinations passed. Missing asset copies were retrieved before rerunning the unchanged suite. The local checkout lacked Git history. UI contract comparisons used GitHub baseline file reads and comparison metadata for b1314b6, with unchanged manifest and catalog data. No losses among 3,468 objects, 87,882 placements, 481 built-in identities and 56,381 help entries. Windows and real game checks remain open. Slot and pickup changes from the rolled-back work were left out because the native loader does not verify the required mappings.

## December 16, 2026 — Live rejection follow-up

A solo SDK 20 report on build 25480438 showed unavailable equipment reads and rejected difficulty-11 zeros after successful roster reads. The export did not include the loader reason. The earlier host tests validated readable fields and could not confirm live availability. Reviewed SkyeShade/HellForge native/mod-loader director.c, fields.c, fields_live.c and hellforge_modloader.c (interface research only). A final family weight or missing planet coverage can trigger the director's refusal. Do not assume every rejection is that guard. Match the loader reason to the same row. Order replacements first and keep rejected edits pending. No substitute weights.

The Lua field bridge shares the live accessor. Use the native SDK's exclusive component lookup when the field is unavailable, with the pinned HfEquipment layout, boolean validation, solo checks, readback and ownership-aware reset. Missing records wait for a later solo read. No shared record writes or changes to the loader. Host fixtures pass for unavailable, wrong layout, invalid data, mixed spawn orders, both grip values and reset. Real loader availability, animations and spawn choices remain playtest checks.

## December 20, 2026 — Interactive ammunition menu

On 0.9.5 base c42e938, the equipped preview and game-thread queue already handle physical slots, identity checks and donor loading. The old passive screen could receive pointer position only. See [HellForge overlay documentation](https://github.com/SkyeShade/HellForge/blob/main/docs/modding/overlay.md) and bundled SDK 17 HfScreen/HfInput declarations. Used the existing C++ SDK adapter with a separate modal screen, no external code, new mapping or Lua dependency. Archive search returned no ammoDisplay match. The hold remains a heuristic. See the adaptive ammo notes for input conflicts and playtest scope.

Linux host suite passed. Additional renderer, navigation and simulated binding-watcher checks covered mouse hit boxes, wheel accumulation, controller edges, delayed opening, release, Esc, stale owners, loss of focus and passive mode. The UI contract initially flagged the retired shortcut test invocation. Moving the header also failed the tracked source check. Preserved its model in place for tests only and ran the old and new checks independently. UI preservation passed. Windows and local gameplay remain unverified.

## December 21, 2026 — Native action discovery

Controller opening and mirror capture failed in the owner's run of the December 20 build. Removed the second binding and hold timer. Read-only build 25480438 evidence comes from HellForge dev 18de8c3, [Mod Bindings Menu](https://github.com/SkyeShade/HellForge/tree/18de8c3bf55fd2532237904aa46ec4266ed3a417/examples/mods/vanilla-plus-megapack/src/components/mod_bindings_menu) mbm.h, mbm_tab.c, mbm_maps.c, the InputState device field, and [HD2Runtime binding layout](https://github.com/SkyeShade/HD2Runtime/blob/a8c53396eb345c9fd79dae36a6f8564e85b4173a/domains/input_bindings.lua). No upstream implementation or assets copied. The bundled SDK exposes module_base, checked reads, and EngineText. Use only live records on the matching build with a validated header. Resolve exact action labels instead of assuming action numbers. The controller screen leaves the native controls active. Synthetic action lookup, ambiguity, rejected reads, neutral rearming, picker and column tests passed. Actual label availability, hold semantics and simultaneous vanilla changes need solo playtesting.

## December 21 — Wheel closes before vanilla

The owner observed a brief appearance while the game wheel stayed open. The solo export retained all three Stalwart choices but had no action trace. A one-frame open signal reproduces the symptom in the old lifetime logic. The new code samples the held control only after the game opens the wheel, using Windows XInput or WinMM joystick buttons for controllers. It keeps reading native directions after the opening pulse. No control identities are exported. Synthetic pulse, direction overlap, disconnect, timeout and native hold tests passed. Actual game signal duration and device availability remain unverified.

## December 21 — Follow the mission HUD instead of interpreting release

The owner saw a flash and a stuck vanilla wheel. The session recorded 20 opens, nine controller opens, 11 extended holds, no queued requests, and one native action frame on the final gesture. The counts do not identify individual devices for the extended holds. HellForge [overlay input](https://github.com/SkyeShade/HellForge/blob/4526d16/native/overlay/input.cpp) withholds keyboard and mouse messages during modal display. This could explain the missing release. Removed all modal and physical-button handling for ammunition.

Build 25480438 evidence from [Better HUD 0.1.9 game facts](https://github.com/BeelzebubSDS/better-hud-hellforge/blob/178729047abd8bf10b682b308b85a51f7242e5d5/source/game_facts_data.c) and [game reader](https://github.com/BeelzebubSDS/better-hud-hellforge/blob/178729047abd8bf10b682b308b85a51f7242e5d5/source/game.c) identifies the HUD manager global, built byte and inverted weapon-wheel visibility byte. No license for code reuse assumed. Independent implementation using numeric layout facts only, guarded by build, module size and successful reads. No third-party code or assets imported. [HD2Runtime weapon functions](https://github.com/SkyeShade/HD2Runtime/blob/a8c53396eb345c9fd79dae36a6f8564e85b4173a/scripts/research_weapon_functions.py) identifies 0 as unused and inputs 184/188 as left/right. Native magazine and programmable switches retain the existing cycle path. Unused sides follow evaluated directional action edges only. No quick-wheel action is used to open the column.

Production watcher with a mock HUD stayed visible for 2,000 frames with no input service and closed on the HUD transition. Verified Stalwart-style four-step cycle, held-direction deduplication, invalid HUD data, focus loss, native selector isolation and UI contract locally. Report fields in ammo_wheel distinguish unavailable/closed/open HUD samples, actual draws, selected route and free-side input reads. Windows gameplay still needs confirmation.

## December 22 — Controller playtest, column sizing and capture overhead

Owner confirmed controller operation on 5b5411c. The solo report showed no unavailable HUD samples, 75 opens and 57 queued requests for 57 detected free-side presses. The native ammo cycle is counted separately from free-side requests by design. The AC-8 reference shows the original column crossing the left factory choices. Reuse the already-read WeaponData function pair to reserve side clearance. The host fixture reproduces the old column edge and tests the wider anchor, both native ammo function types, normal placement, narrow displays, side changes, and recessed theme trim. No new input or memory mappings.

The session contained 2,469 audit batches with no frame timing evidence. Stutter attribution remains open. Removed redundant per-tick slot construction and repeated full field walks for help and Oxygenator checks. Batch the unchanged JSONL lines, flush at checkpoints and export, retain failed writes for retry and defer background capture while selecting ammo. A crash can lose unflushed batches. The report now counts writes, failures and slow capture ticks. Host checks passed for buffer ordering and retries, selector, column, HUD watcher, editor design and UI preservation. Measure gameplay before drawing conclusions.

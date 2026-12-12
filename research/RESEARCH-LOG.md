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

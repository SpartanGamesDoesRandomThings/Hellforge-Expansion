# Historical archive recovery — integration ledger

Goal: recover every missing, compatible feature and fix from the historical repository, while keeping public main as the source of truth. Exclude additional selectable ammunition, adaptive ammo-wheel continuation and any related experimental selection/slot expansion. Preserve already working stock ammo and SHODAN mapping behavior. Do not revert current native menus, clipboard presets or tests.

## First comparison
The archived develop snapshot contains 335 tracked blobs. Public main contains 475, including split data, SHODAN additions and historical evidence. Most archived develop native code is already represented; raw large catalogs are reconstructed from verified parts, not overwritten. The public code differs where newer SHODAN work superseded it. Do not blindly import old trees, private commit histories, credentials, raw session logs, stale DLLs, or unreviewed third-party source. Archive-dependent release/preservation automation stays disabled.

## Increment 1
- Recovered the missing external SHODAN text-preset parser, explicit transfer browser and regression fixture from the archived preset-transfer work branch. Integrated with current preset-library failure checks, current UI and clipboard code. Current validation pending; no stable promotion.
- Spot checks found the JSON compatibility implementation, ship-action trace header, tactical minimap header and settings-navigation header identical to corresponding historical branches; this is file-level evidence, not a claim that each branch has no other missing changes.

## Outstanding audit
- Review every historical branch tip and unique change against the current main and this PR, not just archived develop. Classify as already present, superseded, missing, needs integration/testing, or excluded.
- Prioritize visual/menu/FPV fixes, tuner navigation and controls, HUD/minimap, preset compatibility, Developer Studio, diagnostics, local CI tooling and remaining research/data. Preserve current behavior. Verify dependencies and licensing before each import.
- Do not import new selectable ammunition/alternate-ammo wheel features or their dependent UI/mappings. Do not remove existing verified stock ammunition behavior. Document ambiguous mixed changes and isolate unrelated fixes.
- Require full host and Windows CI for the combined result, and owner gameplay testing before stable promotion.

## Increment 2 — optional historical Studio source
- Recovered five original 0.7.9 Studio source units and their two accompanying license files as an isolated developer reference. The current native runtime and its Studio host bridge are unchanged. No old executable, DLL or install manifest is copied; 0.9.4 ABI/build compatibility remains to be validated. Keep the newer validated layout publisher.

## Archive audit findings
- Archived `develop`: 335 blobs, 480 on the initial recovery branch. The 14 archive paths absent from the recovery branch comprise nine hydrated large data files, a historical DLL, two obsolete workflows, an unreviewed patch and a historical session report. Hydrated catalogs/field help/references are reconstructed from tracked parts; the large C++ catalog is already split. Do not restore obsolete private workflows or raw session evidence.
- `work/shodan-preset-transfer`: first increment imported. `feature/universal-preset-compatibility`: separate importer overlaps the new transfer browser; evaluate additional format discovery and parser coverage, do not install two competing preset UIs or bring in its merged ammo-wheel changes.
- `feature/local-ci-runner`: four missing controller/installer/docs/test paths; original private-repo target, develop assumptions and repair automation require redesign for public main and explicit security review. Do not enable automatic writes or execute arbitrary PRs.
- Ship movement trace and research present; verify log export and UI against archived branch. HUD/minimap, December integration, mod library navigation, overlay replay and menu blur require exact per-feature comparison, not blanket branch merges. Native SDK/host patches require provenance and compatibility review.
- `feature/adaptive-ammo-wheel-continuation`, `feature/ammo-slot-control-layout`, and selectable-slot additions from `feature/standard-ammo-slots` are excluded. Review mixed branches only for unrelated independent fixes.

## Merge compile repair
The first main CI after recovery merge passed Linux host checks but failed Windows native compilation on a missing `validStageField` dependency. Shared non-mutating preset validation now backs both import preview and real staging, with host regression cases. No ammo changes or test bypass. Fresh main CI required.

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

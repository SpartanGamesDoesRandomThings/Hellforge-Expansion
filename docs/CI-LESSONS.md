# CI lessons and prevention log

Read before every coding change and update after each newly investigated failure. Historical examples below are distilled from verified development notes; they are not new test results on the public branch.

| Incident | Confirmed cause | Required prevention |
|---|---|---|
| Windows x64 build on ec19d61 | The changes-list formatter captured a structured binding from the results loop. Zig rejected the C++20 extension under C++17 with warnings treated as errors. | Resolve the effect before constructing the formatter and capture only its pointer. Verify the push workflow with the Windows compiler as well as the host tests. |
| Oxygenator help regression | Automatic activation instructions displaced the description of the longer slide. The player help assertion caught the omission. | Retain what the effect does alongside trigger and reset instructions. Run the unchanged help check. |
| Armor count headings | Moving the fallback inside the grouping helper removed the explicit Additional armor effects assignment checked by the UI contract. | Keep the fallback on the generated field and override it only for known group counts. Rerun the unchanged UI contract. |
| Windows asset JSON name comparison | Default Windows CP1252 decoding misread UTF-8 middle dots; JSON escape decoding then differed | Explicit UTF-8 for text/JSON reads; preserve equality and asset assertions; run Windows asset checks when data is available. |
| Native defensive workspace compile | A variable from a later include was referenced before declaration | Use the already-available page category; verify include order and compile the real native target. |
| Standard ammo slot compile | Misleading indentation under strict warnings | Use explicit loop braces and separate returns; keep warnings as errors. |
| Support workspace compile | An obsolete static wrapper had no production caller | Remove dead code only when verified; test the production routing path, not a redundant wrapper. |
| Source migration transport limit | Generated catalog exceeded connector upload capacity | Preserve exact concatenated contents; public catalog uses ordered includes. Verify all parts and avoid rewriting mappings solely to solve transport issues. |
| Public CI dependency gap | Runtime assets/catalog were not part of reviewed source migration | Keep original full tests intact; explicitly label source-only runs and fail full validation if prerequisites are absent. Never claim skipped checks passed. |

## New incident template

- Date, branch/commit, run/job/step (public-safe references only):
- Symptom and first causal error:
- Reproduction and evidence:
- Confirmed root cause (or unresolved hypothesis):
- Fix and alternatives rejected:
- Regression test or enforcement:
- Prevention rule:
- Rerun result, skipped checks, and remaining validation:

Keep sensitive logs and private run details in authorized private storage. A quota, checkout or infrastructure failure is not a passed test; a successful compile is not gameplay validation.

## Recovered runtime data and newer public CI findings

| Migration transport limit | Large direct blob upload failed | Store exact ordered data parts and verify original byte count and Git SHA-256 before restoring; never invent mappings. |
| Public CI dependency gap | Seven catalogs and field help were missing; tests require them | Reconstruct all dependencies before full tests; fail on hash mismatch. Generate fresh DLL without assuming a historical binary exists. |
| Private latest run | Windows and host jobs passed, packaging failed; logs unavailable | Do not claim full success; inspect first package error on next run. |

## 2026-12-10 SHODAN integration CI
Run [48673930410](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/actions/runs/48673930410), commit `2fe6de8098c3e8cee65a775ba61a5a16b94b479e`. Host navigation failed because the minimal SDK test stub lacked the real `HfField` descriptor used by the merged weapon-options header. Windows compile failed because the new navigation function used `fs` before its alias declaration and merged history navigation declared a second `searchWidth` in the same scope. Fixes: mirror the actual SDK descriptor in the host stub, explicitly qualify `std::filesystem::path`, and name the global-search width separately. Do not skip the existing tests; verify both native and host jobs on the next commit. No runtime/packaging success claimed.

Follow-up run [48674283265](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/actions/runs/48674283265), `bdcf5c49105250bab8212441a509ae0fe11b22ac`: host apply fixture already defined a different local HfField; adding a global SDK stub caused a redefinition in that independent translation unit. Keep the real-layout descriptor local to navigation.cpp and restore the shared host mock exactly. Verify both harnesses; no skipped tests. Windows job was cancelled when a newer commit arrived.

Run [48674746837](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/actions/runs/48674746837), `a9aaf01a188de33d514e3c03472ae6088df5c4f3`: compilation advanced to the navigation assertions. Existing regression test requires global field matching to exclude descriptive help (otherwise shared help mentioning another weapon floods search). Merged SHODAN search change included `field.help` in global matching. Restore the earlier scope; local field help search and explicit object source metadata/aliases remain searchable. Preserve the assertion and do not weaken checks.

The final pre-consolidation develop commit `b9c8a799bf6cef8a14feaa3e6e3afd5ecf836d6f` passed its public Native host tests workflow. The consolidated main commit requires its own validation.

## Historical recovery merge — missing shared preset validator
Public run [48681571586](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/actions/runs/48681571586), merge `277088c28e21164130dc13bd6c04f54b0e74f283`: Linux host tests passed; Windows native compile failed in `external_transfer.inc:143` because `validStageField` was not declared in the current runtime. The imported parser fixture did not compile the complete runtime translation unit. Extract the existing staging checks into a pure shared validator, declare its runtime wrapper before the external transfer include, and use it for both import preview and actual staging. Retain finite, range, integer and enumerated-choice checks; reject invalid indices and option spans. Added host regression cases for these boundaries. Prevention: trace imported helper dependencies against current include order and validate the actual Windows DLL, not just isolated parser fixtures. Fresh full CI and gameplay checks remain pending.

## Main migration — successful packaging but missing downloads
Run [48682305305](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/actions/runs/48682305305) passed the host, Windows (both diagnostic profiles), and package verification jobs. Both final artifact upload steps were skipped because their old develop-era conditions explicitly excluded `refs/heads/main`. The verified mod ZIP was generated on the runner but never retained as a downloadable artifact. Fix both upload conditions to accept trusted main pushes and manual main dispatches; retain successful prerequisite jobs, existing ZIP and PE checks, missing-file errors, seven-day retention and experimental-only designation. Add a workflow policy regression to `tools/test_ci_scope.py`. Prevent recurrence by checking actual artifact inventory as well as overall CI conclusion after changing branch or distribution policy. Fresh run artifact verification pending.

## 2026-12-11 — Run #25: stale split catalog manifest
[Native host tests #25](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/actions/runs/48784301274), commit `f899b21f950b4f695dc037c05d3d73d9a159de37`: both Linux and Windows failed at "Verify and restore exact runtime data" with `Recovered archive integrity check failed: native/src/catalog.inc`; compilation and host tests did not start. Run #24 passed. The intentional four Equipment Effects catalog rows changed part_01.inc, but the concatenated catalog byte count and Git SHA-256 in the recovered-data manifest were not refreshed. Reassembled the eight exact Git blobs in manifest order; the old part plus unchanged remaining parts reproduced the prior 4,275,849-byte hash, while the new parts produced 4,277,063 bytes and Git SHA-256 `4b7bf5140ae3b608594c4b8e35ff6d6a2a1b4a8bca576bc935699a002ae88093`. Update only the catalog manifest identity, retain verify_only and include order, all other data hashes, unchanged runtime code, and the existing fail-closed restoration check. Prevention: for intentional reviewed edits to any split catalog, recompute its ordered concatenated byte count and Git SHA-256 (hash the ASCII Git blob header plus exact bytes) in the same commit, run `python native/tools/restore-runtime-data.py` before compiling, and never refresh hashes automatically for unexplained changes. Existing integrity gate is the regression check; fresh main CI, packaging, and gameplay verification remain pending at commit time.

## 2026-12-11 — testing rollback and armor cleanup manifest mismatch
Run [48922397229](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/actions/runs/48922397229), commit `eadec8499f6910745ca12ee9512a39f184077dd7`: Linux and Windows both stopped at the exact runtime data integrity check for native/src/catalog.inc. PR #3 restored the original catalog parts but retained the later main manifest identity (4,277,063 bytes). Independently concatenating the eight exact Git blobs in order reproduced the original 2bb7380 manifest (4,275,849 bytes, Git SHA-256 db90e275cc12de8ef873fa6cdcdf85242415a5b6e1180efad4558212b502f364). Testing additionally changes parts 01 and 08 for the intentional armor cleanup: 4,272,341 bytes, Git SHA-256 ef164e3d072005726901056e3beb225e1d1f6b5fed29574976066de69274794d. Refresh only that manifest entry on testing, retain all other hashes, verify_only, exact include order and fail-closed verification. For rollback and stacked PRs, check the manifest against the final merged tree, not the source branch's latest metadata. Recompute and verify the concatenated catalog before pushing any intentional split catalog change, including a rollback. PR #3 itself needs its original catalog manifest identity if built independently. Fresh testing CI and gameplay validation pending.

## 2026-12-12 — experimental armor profile CI
Run [48988805057](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/actions/runs/48988805057), commit `67366d44bef356bc1638c3db88442d8626a07c46`: runtime-data integrity passed. Linux failed the new profile round-trip assertion because the fixture root was default Null; hfjson::Value::At creates object children but does not change the parent kind, so Write serialized null. Explicitly initialize the fixture root as Object and assert its parsed type; retain all original isolation/reset assertions and additionally exercise actual change_tuning/take_tuning snapshots. Windows failed options.cpp with expected closing brace for the anonymous namespace; restore the namespace boundary before the externally linked adapters, matching the previous baseline. Prevention: check JSON root type before serialization; inspect namespace boundaries when replacing blocks; compile the real target and preserve assertions. No existing global Equipment Effects settings, source catalog data or integrity checks changed in this fix. Fresh CI and in-game testing remain pending.

## 2026-12-12 — Preserve the Extra Padding comparison

[Run 49067283062](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/actions/runs/49067283062) on 13e69be stopped at tests/host/player_help.cpp:16 during host tests. The new scaling help omitted the reference passive even though the general UI contract passed. Restored the +1 comparison and retained the Extended threshold. Run the dedicated player-help test alongside the UI contract when changing effect descriptions. The unchanged player-help test passed locally.

[Corrected run 49067396523](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/actions/runs/49067396523) at 6d27964 passed the unchanged host suite, both Windows profiles and package verification. In-game validation pending.

## 2026-12-13 — Feature branch workflow checks

[Run 49088861743](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/actions/runs/49088861743) on 31380b3 failed the Linux CI policy step before the host suite. The workflow added the preset branch but the exact branch assertion still expected three entries. Reproduced with python3 tools/test_ci_scope.py. Keep the explicit allowlist and the full-validation and isolated artifact checks in sync whenever authorizing a temporary branch. All eight scope checks passed locally after adding the preset branch and its artifact assertions.

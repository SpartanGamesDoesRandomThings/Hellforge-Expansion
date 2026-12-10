# CI lessons and prevention log

Read before every coding change and update after each newly investigated failure. Historical examples below are distilled from verified development notes; they are not new test results on the public branch.

| Incident | Confirmed cause | Required prevention |
|---|---|---|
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

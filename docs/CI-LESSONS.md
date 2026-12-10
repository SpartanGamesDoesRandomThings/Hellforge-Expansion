# CI lessons and prevention log

Read before coding changes and update after investigating failures. Historical lessons are not new public test results.

| Incident | Confirmed cause | Prevention |
|---|---|---|
| Windows asset JSON name comparison | CP1252 decoding misread UTF-8 middle dots | Explicit UTF-8; preserve equality tests. |
| Native defensive workspace compile | Variable from later include referenced before declaration | Verify include order; compile real native target. |
| Standard ammo slot compile | Misleading indentation under strict warnings | Explicit braces and returns; warnings remain errors. |
| Support workspace compile | Obsolete static wrapper had no caller | Remove dead code only after confirming production routing. |
| Migration transport limit | Large direct blob upload failed | Store exact ordered data parts and verify original byte count and Git SHA-256 before restoring; never invent mappings. |
| Public CI dependency gap | Seven catalogs and field help were missing; tests require them | Reconstruct all dependencies before full tests; fail on hash mismatch. Generate fresh DLL without assuming a historical binary exists. |
| Private latest run | Windows and host jobs passed, packaging failed; logs unavailable | Do not claim full success; inspect first package error on next run. |

Record date, commit, job and step, first causal error, reproduction, confirmed cause, fix, prevention, rerun results and remaining checks. Keep private logs, credentials and personal identifiers out of public commits.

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

## 2026-12-10 SHODAN integration CI
Run [48673930410](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/actions/runs/48673930410), commit `2fe6de8098c3e8cee65a775ba61a5a16b94b479e`. Host navigation failed because the minimal SDK test stub lacked the real `HfField` descriptor used by the merged weapon-options header. Windows compile failed because the new navigation function used `fs` before its alias declaration and merged history navigation declared a second `searchWidth` in the same scope. Fixes: mirror the actual SDK descriptor in the host stub, explicitly qualify `std::filesystem::path`, and name the global-search width separately. Do not skip the existing tests; verify both native and host jobs on the next commit. No runtime/packaging success claimed.

Follow-up run [48674283265](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/actions/runs/48674283265), `bdcf5c49105250bab8212441a509ae0fe11b22ac`: host apply fixture already defined a different local HfField; adding a global SDK stub caused a redefinition in that independent translation unit. Keep the real-layout descriptor local to navigation.cpp and restore the shared host mock exactly. Verify both harnesses; no skipped tests. Windows job was cancelled when a newer commit arrived.

Run [48674746837](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/actions/runs/48674746837), `a9aaf01a188de33d514e3c03472ae6088df5c4f3`: compilation advanced to the navigation assertions. Existing regression test requires global field matching to exclude descriptive help (otherwise shared help mentioning another weapon floods search). Merged SHODAN search change included `field.help` in global matching. Restore the earlier scope; local field help search and explicit object source metadata/aliases remain searchable. Preserve the assertion and do not weaken checks.

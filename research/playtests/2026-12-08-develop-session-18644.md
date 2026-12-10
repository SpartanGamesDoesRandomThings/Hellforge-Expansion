# 2026-12-08 — owner development playtest, PID 18644

Status: owner-supplied runtime evidence, **not** stable approval. Owner identifies the tested package as the current development branch build. HFE reports version 0.9.3 and content hash `a4dd160e6bec92f6`; the archive does not include a verified HFE Git commit SHA. At logging time, develop HEAD was `bd45ef52d0c88630a835156384dc2721e122fd17a0efd80470f5a199849d8fd5` (#45); do not equate that HEAD to the tested binary without artifact provenance.

## Source archive register
| File | Bytes | SHA-256 |
| --- | ---: | --- |
| HellForge-Expansion-18644-8630937.zip | 72741326 | e6dda1ed3c916788d73b79002517bac07f243e517ae88a63f97bb76db4608924 |
| eeef8c7471ba40cf9cd7303f105183e7.zip | 4986730 | c9a7a3e7b8544f1a8dfdaca173dc5f2ca140b5a6526811485a7e5b0e430db3d9 |

The launcher archive embeds two byte-identical copies of the HFE archive (named export and hfe-session-latest.zip); SHA-256 confirms these are the same capture, not three playtests. The HFE ZIP CRC check passed. This record preserves selected diagnostic evidence and hashes, not the original archives or raw external logs. Raw logs may contain private information; retain originals locally. No binaries, profile information or account identifiers copied into this report.

## Runtime environment
Source: launcher session.log, result.json, expansion-report.json, session-manifest.json.
- 2026-12-08 06:43:19–07:26:06 local (UTC-05); observed game duration 2552.73 seconds; natural exit, game exit code 0x00000000, backend stopped, SDK originals restored. Local backend, solo states recorded by HFE.
- HFE 0.9.3; game build 25480438; HellForge launcher 0.5.0-beta (2436b97); engine 0.1.58.0; SDK 20; Windows 11 26H2; RTX 5080. Ten loaded mod entries including HFE and zz.local.stats. Mixed-mod session, not isolated vanilla.
- Development capture/research enabled. Manifest lists 10 available log tails, none truncated or omitted; enumeration complete. Recovery ZIP and manual export copies match. Periodic checkpoint entries present through event revision 152.
- 883 backend requests: 677 HTTP 200, 206 HTTP 501 unsupported requests (170 profile-summary, 31 store redemption, 2 leaderboard, 1 each MOTD/messages/achievements). Network census reported a file-sharing violation. These are launcher/backend observations, not attributed to HFE. No crash inferred; no claim all features passed.

## HFE event journal
Source: session-events.json (hfe.session.events.v2).
152 total events, zero dropped; 14 first-pre-edit identities. 35 tuner_apply accepted, 25 restore accepted (saved-value restore, not necessarily reset to stock), 15 tuner_readback matched, 14 pre_edit_readback observed, 17 setting requests, 23 editor events, 10 camera states, 8 solo game-state events, one each session start, content scan, stage reset, stage and export. No accepted=false events; acceptance alone is not effective gameplay verification. Final report: 53 applied values, 0 pending.

Selected SDK readbacks (first pre-edit -> requested -> observed):
| Seq | Field | Values |
| ---: | --- | --- |
| 13 | SG-20 Halt factory primary projectile | 183 -> 318 -> 318 |
| 73 | Helldiver Sprint | 5.5 -> 8.004883527755737 -> 8.004883766174316 |
| 99 | M-105 Stalwart Capacity | 250 -> 400 -> 400 |
| 105 | M-105 Stalwart extra stratagem | 0 -> 110 -> 110 |
| 116 | M-1000 Maxigun Stationary while firing | 1 -> 0 -> 0 |
| 119 | Move during reload | 0 -> 1 -> 1 |
| 130 | Stalwart direct-hit armor penetration | 2 -> 12 -> 12 |
| 133 | Stalwart extreme-angle armor penetration | 0 -> 10 -> 10 |
| 136,139 | Stalwart steep/shallow-angle armor penetration | 2 -> 12 -> 12 (each) |

SDK baseline on these matched readbacks reflects the external-mod/effective layer, not immutable factory stock. First-pre-edit effective values are session observations. Gameplay behavior and reset-to-stock remain separately unverified.

## Catalog export verification (#36)
Source: catalog-inventory.json, catalog/categories/*.json, expansion-report.json, launcher expansion-reports/session-8613046.json.
- Manual index v2: 29 categories, 44 shards, 103,819 exported page-row occurrences, zero omissions. Parsed all shards: sum of actual tuner arrays = 103,819; all shard row_count values match; exact member set matches index and all category totals reconcile. Helldiver category has 170 rows (102 configured-base known, 68 unknown).
- Overall configured-base known: 1,452; unknown: 102,367. 3,472 catalog objects; 3,709 pages; 10,370 unique expansion fields (automatic report); 780 mapped record groups; runtime catalog status 88,014 field entries. Different counting scopes; not interchangeable.
- Automatic report has summary-only inventory with omitted rows, distinct from manual full export. 20 registered content records, 2,201 experimental rows, no content scan overflow.
- Baseline schema exposes SDK effective baseline/source and first-pre-edit samples. Catalog completeness is verified for this export; not proof of all tuners or reset behavior.

## Follow-up and regression triage
- #31 FPV: three active camera states (seq 43,45,60), four Off, two Waiting for a solo avatar, one Waiting for an eligible on-foot camera pose. Final camera status Waiting for a solo avatar with FPV requested; camera body-follow toggled off/on near end. Transition recovery, body alignment, vehicle behavior and actual rendered output are not proven. Do not close solely on this evidence.
- #32 movement: sprint SDK readback above matched; ship-movement-trace.csv has 256 sprint trial samples. No confirmation of actual movement speed or all Helldiver stat UI values.
- #35 extended tuners: additional ammo, booster, war effects and custom planet edits recorded as accepted/requested; no corresponding effective gameplay verification established for each. Menu opaque/blur/logo setting requests recorded; visual appearance not verified by logs. Orbital cooldown request seq 78 is present, but no specifically named orbital cone test appears in event journal.
- #34 external Experimental Infusion: report again identifies hellforge-stats.json as external saved source; saved local stats 0.5, live 0.5, SDK game base approximately 0.9. Do not misattribute to HFE or reopen without contrary evidence.
- #33 live size and #37 TAC map: not independently verified by this capture. #2 stable promotion remains blocked pending owner gameplay confirmation. No production branch or release changes.

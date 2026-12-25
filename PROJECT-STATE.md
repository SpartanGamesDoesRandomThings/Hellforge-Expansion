# Project status — December 13, 2026

## December 25, 2026 — Diagnostic snapshots and SDK readback

Experimental ammo UI branch. Validate capture latency, pause and export on Windows with Diagnostics enabled. No changes to ammo input, gameplay writes or default collection.

## December 17, 2026 — Sandbox storage and ship grip controls

Sandbox mode keeps converted and native presets in the launcher’s redirected LocalAppData. Exit normally for copy-back. The sandbox export button writes to game/HFE-Research-* in the current session. Other sessions retain the profile library and Desktop export.

One-handed controls can resolve the weapon type on the ship without a held weapon. A missing record stays pending. Verify gameplay after equipping.

## December 17, 2026 — Apply freeze and folder diagnostics

Apply now advances past deferred zero weights and retained edits on every pass. A ship session froze with one edit pending. The checkpoint did not identify the draft. The regression test covers mixed, preset and queued grip passes. Preset creation and Desktop export now display filesystem codes without private paths. Confirm grip behavior with an equipped weapon and compare both error codes on the affected PC before attributing the failures to permissions.

## December 16, 2026 — Pending edits

The tuner branch retries missing grip records in solo play, checks equipment ownership and applies replacement spawn weights before zeroing other entries. Protected spawn requests remain pending. [Testing notes](native/docs/WEAPON-WORKSPACE.md).

## December 16, 2026 — Tuner branch

[One-handed mode and SHODAN imports](native/docs/WEAPON-WORKSPACE.md) covers staged grip choices, reset while unloaded, seven additional import mappings and unlimited mission uses for eligible call-ins. Windows and gameplay validation are pending.

## Testing baseline

[Experimental co-op support](docs/COOP.md) adds host table synchronization on testing. Two-machine verification is pending.

Merged effect-tuner-controls through 755acaa. The native files match the [owner-tested Windows candidate 6d27964](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/actions/runs/49067396523). The owner confirmed improved reload speed and Extended Extra Armor in solo play. Preserve the tested behavior and the separate Helldiver and kit settings. See [playtest evidence and limitations](research/ARMOR-CURVE-AND-RELOAD.md#december-13-playtest).

The Limb Health multiplier has no confirmed gameplay effect. The reported limb maxima stayed constant. Earlier pending verification notes below are historical. This integration targets testing only.

## December 12 linear effect controls

Follow-up to the original effect controls below. Both menus use linear amounts and retain legacy saved selections. Helldiver requests remain separate from kit profiles. Windows and solo verification pending.

## December 12 effect controls

The 35 numeric effect controls translate between real amounts and the existing saved choices. Slide boost is derived from either slide multiplier per armor or locally. Explicit standalone boosts remain supported. Verify the new controls and popup on Windows and in solo gameplay.

## December 12 armor sharing

The native editor stages one compatible effect at a time through the existing per-set keys. Sharing Original, Use equipment or a staged reset clears just the selected setting per recipient. Copying skips the source armor and package-only base passives. Armor headings group effects by passive count. Host checks cover selection across pages, cancellation, grouping and staging. Windows and owner gameplay verification remain pending.

## December 12 armor follow-up

The owner reports continued success on 75ebecf. The independently adjustable slide controls and package-specific timer are experimental. See the research log for outstanding gameplay checks.

## December 12 owner testing

Stacking confirmed by the owner on 63be202. The new slide toggle and bonuses above +30 await gameplay checks.

## December 12 testing candidate

Solo armor, swimming and tuner help changes are experimental. See the December 12 research log for validation steps. Stable remains unchanged.

The unified December 0.9.3 experimental candidate, branch inventory and owner testing guide are documented in [December integration](docs/DECEMBER-INTEGRATION.md).
Historical development originally took place in the private archive. The owner confirms 0.9.2 as the current stable native build, 0.9.3 remains untested, and 0.8.0 is the last tested standalone executable. The older native 0.7.x build is a visual reference, not a rollback target for current FPV or organization.

Recovered files (local copies; not yet committed in full):
- 0.9.2 and 0.9.3 player and development ZIPs; both include SDK 17 target build 25480438.
- 0.9.0 and 0.9.1 development ZIPs.
- Native 0.7.9 archive, including its source and visual assets.
- Separate Dev Studio 0.7.9 archive, including source. README targets runtime 0.7.9 and F7/F9 layout editing; exports expansion-dev-design-v4.txt. Owner reports it is not stable.
- Original and portable standalone 0.8.0 packages, each containing Expansion-project-source.zip; original security report.
- Master handover, research links and sources CSV; owner-provided Crimson Vision Expansion emblem.

Current priority: preserve the exact stable baseline, test 0.9.3, restore richer visual icons without regressing the newer structure or FPV, then validate Studio separately. No runtime changes are authorized by this repository setup.

## Source import
Original native 0.9.2 development snapshot imported under `native/`; original archives and reference source on `archive`, experimental Studio on `dev-studio`. Import does not perform in-game tests. Historical notes above describe pre-import state.

## Candidate branch
Historical candidate state: 0.9.3, untested. Stable player release remains 0.9.2. No promotion until owner validation.

## Offensive workspace candidate
20 offensive pages reorganized; 96 existing mapped explosion/payload fields surfaced. Cone-angle request awaits verified SDK mapping. See native/docs/OFFENSIVE-WORKSPACE.md. No stable promotion.

Offensive second pass: 1,471 total catalog rows (726 added since baseline), mapped stage grouping and page-wide offensive stat search. Previous host CI passed; new checks and owner gameplay pending.

## Defensive workspace candidate
18 defensive pages, 1156 total catalog rows (285 additional shared record placements), family navigation and page-wide stat search. Original mappings and preset identities retained. See native/docs/DEFENSIVE-WORKSPACE.md. Full CI and local gameplay validation pending; no stable promotion.

Grenadier follow-up: 1210 total defensive rows; 53 additional shared controls and 1 Battlement-specific SDK projectile selector. Prior defensive host tests passed, new validation pending.
- Helldiver workspace candidate: climbing, health/armor zones, movement, stamina and global passives reorganized; source-only change, Windows and in-game verification pending. See native/docs/HELLDIVER-WORKSPACE.md.

- Live Helldiver model-size candidate added to the feature branch; named SDK setter and root readback, solo-only, no physics resizing. Host/Windows/game validation tracked separately.

- Size-aware camera candidate: native chase submissions and FPV offsets adapt to measured root scale, normal-size reset restores native framing; Windows and gameplay validation pending.

- December 8: live blur temporarily removed at owner request; 32% live dimming is automatic whenever opaque background is off; the separate blur/dim toggle is removed. Host/Windows CI and gameplay verification pending; no stable promotion.

## Public baseline — December 10, 2026
The active development starting point is public Hellforge-Expansion `main`, with native manifest version 0.9.4 (experimental). The historical archive may contain later work; selectively import reviewed changes when required rather than mirroring it automatically. The latest archived successful candidate is a reference, not proof that this migrated branch builds. Restore missing generated data from verified parts before full tests; build a fresh DLL rather than importing the stale binary. Full public Windows/host/package CI is enabled for main pushes. New baseline CI and gameplay validation are pending. No stable promotion or release publication.


## Main consolidation (2026-12-10)
`main` is the only permanent active development branch. The former develop and SHODAN feature history, the staged migration history, and the public research library are retained. The pre-merge develop workflow passed; this merged tree requires fresh CI. No new stable release is authorized.


## Arcade branch • 2026-12-13

Arcade changes are experimental on arcade-extraction from testing e74f16d. Pending Windows gameplay and listening checks.

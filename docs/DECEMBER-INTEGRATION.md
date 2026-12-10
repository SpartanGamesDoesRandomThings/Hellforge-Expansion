# December 2026 integration candidate

Experimental native HFE 0.9.3 for Windows x64, HellForge SDK 17 and local game build 25480438. The private Actions artifact is identified by source commit. Its build report and SHA256SUMS apply to the inner player ZIP. Native 0.9.2 is the owner-approved public rollback. RC and stable promotion require owner gameplay sign-off.

## Audit and disposition

The initial repository contained 20 branch tips, 94 distinct reachable commits, 13 pull requests, seven issues and 18 prior Actions artifacts. Previous artifacts represent feature snapshots. Main and develop diverged after the 0.9.2 import. Main carried the backdrop and HUD scope work, while develop carried native 0.9.3, the weapon workspace and Stoker changes. Archive preserves historical source and player ZIPs. The separate Studio branch preserves the optional editor.

| Branch at audit | Head | PR | Disposition |
| --- | --- | --- | --- |
| `archive` | `3e361fc8a8a9` | — | Historical packages retained separately. |
| `dev-studio` | `adfa256f6271` | — | Independent experimental editor. |
| `develop` | `e5220caf009e` | — | Native development baseline. |
| `feature/defensive-stratagem-workspace` | `775405eb2af5` | — | Integrated through feature history and reconciled source. |
| `feature/fpv-camera-hardening` | `7adfe3bc7c57` | #11 | Integrated through feature history and reconciled source. |
| `feature/helldiver-workspace` | `2cab6d0d0eea` | #15 | Integrated through feature history and reconciled source. |
| `feature/hellpod-runner-retro` | `43bdd1d686fb` | #13 | Integrated through feature history and reconciled source. |
| `feature/hfe-dev-session-capture` | `7429d2fa2d18` | #20 | Integrated through feature history and reconciled source. |
| `feature/hfe-hud-state` | `898e1f271c06` | #10 | Integrated through feature history and reconciled source. |
| `feature/hfe-json-compatibility` | `9fef8121f1d1` | #18 | Integrated through feature history and reconciled source. |
| `feature/hfe-menu-backdrop` | `3e6a14eee379` | #9 | Integrated through feature history and reconciled source. |
| `feature/hfe-tactical-minimap` | `e990a9fcd0d6` | #12 | Integrated through feature history and reconciled source. |
| `feature/offensive-stratagem-workspace` | `641b5d61fb09` | #16 | Integrated through feature history and reconciled source. |
| `feature/restore-icons` | `dc6d4158809c` | — | Ancestral checkout fixes only. Artwork and mappings validated in the combined tree. |
| `feature/ship-movement-research` | `24119525a4cf` | #17 | Integrated through feature history and reconciled source. |
| `feature/standard-ammo-slots` | `336114fd596f` | — | Integrated through feature history and reconciled source. |
| `feature/support-equipment-modularity` | `e57e0c5f53f9` | #14 | Integrated through feature history and reconciled source. |
| `feature/tuner-isolation-and-organization` | `6e69bb3ca6df` | #7 | Integrated through feature history and reconciled source. |
| `feature/vehicle-stratagem-organization` | `aca4222d0785` | #19 | Integrated through feature history and reconciled source. |
| `main` | `7af44cf5afa6` | — | Main ancestry, including merged PRs 9 and 10, retained. |

## Reconciled implementations

- The shared capture journal records tolerant scalar readback and reset ownership decisions. Releasing HFE overrides preserves other writers. Unmapped mod identities remain available for later discovery. Session log inventory uses one bounded enumeration.
- Merged signed FPV offsets, heading retention, model scaling, view transitions and native chase framing. The combined camera fixture exercises vehicle fallback, dismount and model scale together. Saved negative offsets survive preference loading.
- Integrated weapon profiles, independent standard and support ammunition, indexed spray profiles, Stoker fuel, support and backpack sections, mapped offensive and defensive records, and vehicle mounts. Both map vehicle variants share navigation with vehicle call-ins.
- Helldiver climbing, armor zones, passive controls and live scale requests share the normal UI and search. The original red/black theme, emblem, F7 entry point and existing asset packs remain in the player package.
- The hidden arcade includes Hellpod Runner and Helldriver. JSON persistence checks cover Unicode, malformed input and locale changes. Developer layout export remains compatible with the independent Studio workflow.
- Both diagnostic profiles share checkpoint, recovery ZIP and manual export code. Development and stable profiles retain up to 8,192 and 2,048 events respectively. Per-file log tails are capped at 256 KiB with a combined 8 MiB budget. Raw tails require explicit local opt-in. Packaging validates system imports, checks each ZIP member, records its inventory and uses the same single-folder layout as the stable player ZIP.

## Verification and open work

Run `sh native/tests/run-host.sh`. The consolidated host suite passed locally, including 3,469 catalog objects, 87,884 source rows, 11 vehicle pages, 20 offensive and 18 defensive pages, 1,545 asset mappings and both diagnostic profiles. GitHub Actions compiles both Windows DLL profiles, runs the Win32 I/O fixture, repeats asset validation and packages the development DLL. Consult the run for the candidate SHA for the native Windows results. Agent host testing and cross-compilation do not exercise HellForge or the game.

Owner gameplay priorities, in order:

1. Back up presets. Install the inner ZIP using HellForge Mods > Add mods. Start a local session, open F7, change a harmless preference, restart, then test disable and rollback to the public 0.9.2 ZIP.
2. Export with default privacy settings. Compare the two timestamped ZIP hashes. Review recovery and checkpoint files after ordinary exit and interrupted sessions. Check frame times during detailed capture on ship and mission.
3. Compare visuals in supported render modes. Check menu backdrop, keyboard and controller focus, global search, icons and shuttering or clipping at different scales. Verify the native HUD state on close.
4. Verify FPV on ship, mission, mount and dismount. Test signed offsets, helmet clipping, size reset and camera handoff at normal and changed player scale.
5. Exercise an existing preset and one from a clean install. Apply/reset individual and shared tuners, including a second editor's higher-priority values. Check fired rounds, factory modes, support/backpack combinations, vehicle mounts and spawn-time changes.
6. Test audio, both arcade games and opt-in discovery. Native minimap presentation, ship sprint/dive unlocks and authoritative native HUD visibility still require verified loader support. Confirm artwork in game and preserve mapped fallbacks where dedicated art is unavailable. Studio live editing with this candidate requires its own compatibility test.

## Commit inventory

Audited reachable history, including historical and Studio commits identified by the branch table. The integration parents preserve the original GitHub history.
- `9fef8121f1d1` Enable pinned Windows native CI and UTF-8 asset validation
- `551d8ab7c680` Harden JSON persistence against malformed data and Windows locale differences
- `62fd0653eb5c` Expose Stoker underbarrel fuel capacity and document ammunition module contract
- `8641f3c11433` Organize weapon customization and add isolated HFE weapon profiles
- `44df84e4b8d7` Replace repository and optional menu logos with new HFE emblem
- `69b1d97b9ed0` Fix SHA-256 Git checkout using explicit object format and exact revision
- `80bee284cc7b` Fix CI checkout via advertised ref and verify exact event commit
- `e7afc3b42e56` Import untested native 0.9.3 candidate
- `8b3d125ff579` Import exact owner-tested native 0.9.2 source and branding
- `07e7de9bb7f0` Require Windows-first CI and development pipeline in agent instructions
- `82ebd0cad94b` Document Windows-first HFE CI and automated development build strategy
- `0116b91731d0` Define repository-first HFE Dev Studio and publishing architecture
- `027f77548455` Add HFE branding and host test infrastructure
- `5f0d07c2c97e` Add HFE branding and host test infrastructure
- `459be435a71c` Add HFE branding and host test infrastructure
- `c48517409184` Preserve historical HFE research and handover
- `7302fe761750` Preserve historical HFE research and handover
- `994e95b93e48` Document HFE development and preservation policy
- `0e124eeede62` Document HFE development and preservation policy
- `6d2043129f13` Document HFE development and preservation policy
- `84904ec162c8` Document HFE development and preservation policy
- `803a1967b826` Document HFE development and preservation policy
- `22ba642db6fb` Document stable native mod and last tested standalone milestone
- `0f7966a7629d` Initial commit
- `e5220caf009e` Enable pinned Windows native CI and UTF-8 asset validation
- `7af44cf5afa6` Enable pinned Windows native CI and UTF-8 asset validation
- `ff5cbc5fe768` Replace repository and optional menu logos with new HFE emblem
- `841ed7b3d871` Re-arm HUD capture after external visibility change
- `78ccfca94644` Document native HUD action and blur research; add pre-capture HUD frame gate tests
- `d6f919fcc430` Merge pull request #10 from SpartanGamesDoesRandomThings/feature/hfe-hud-state
- `898e1f271c06` Add native HUD state preservation contract and regression tests
- `e41bae398e32` Merge pull request #9 from SpartanGamesDoesRandomThings/feature/hfe-menu-backdrop
- `3e6a14eee379` Add SDK-backed menu blur with live and opaque modes; test backdrop fallbacks
- `2626f456c2bb` Record public distribution location and protect private development history
- `4d1acdfb1b95` Record owner decision to release only 0.9.2 and retain private archives
- `7beb8c029f09` Publish only original verified HFE 0.9.2 stable player package
- `a44ca5e0a838` Fix SHA-256 Git checkout using explicit object format and exact revision
- `949a9a2de685` Fix CI checkout via advertised ref and verify exact event commit
- `775405eb2af5` Fix defensive search scope using current page category
- `3845a4473f7d` Enable pinned Windows native CI and preserve branch asset regression checks
- `59ec709af99b` Map Grenadier Battlement to verified shared GL-21 records and its own projectile selector
- `7efd1a862813` Overhaul defensive stratagem workspace and surface explicitly mapped records
- `5022de9ff39a` Extend mapped offensive stratagem records and stage-specific navigation
- `ad91eacc36b2` Surface explicitly linked shared offensive explosion records
- `3fe104a5be9b` Organize offensive stratagems and expose mapped explosion records
- `e57e0c5f53f9` Merge main CI infrastructure into support equipment; retain incident documentation
- `41e8c4bc2666` Remove unused support group wrapper and test actual navigation routing
- `148f4c8ece49` Enable pinned Windows native CI and UTF-8 asset validation
- `b840815268fd` Add independent optional ammunition slots to indexed support weapons
- `ec9d1509b97e` Modularize support call-in and backpack presentation
- `3e361fc8a8a9` Preserve original HFE archives and historical source
- `adfa256f6271` Preserve experimental Dev Studio 0.7.9 independently
- `7adfe3bc7c57` Enable pinned Windows native CI and UTF-8 asset validation
- `213c28298f73` Harden experimental FPV offsets, mount transitions and body tracking
- `2cab6d0d0eea` Avoid Win32 near macro in camera position comparison and test the collision
- `16e38dabc5a1` Enable pinned Windows native CI and UTF-8 asset validation
- `e6207fc71e61` Verify resized camera after existing dismount blend completes
- `9f8bb57b572a` Guard size-aware camera against invalid scale and mounted fixture state
- `9bd838879cda` Adapt first and third person cameras to live Helldiver model scale
- `32d739e68db8` Test accepted model-scale requests and distinguish reset release from readback
- `a505bd3995c6` Refresh solo Helldiver model size after Apply and Reset
- `7864d2601b39` Organize Helldiver workspace and expose existing climbing controls
- `7429d2fa2d18` Preserve diagnostic ZIP compatibility and optimize recovery archive CRC
- `07ea6fd99f4a` Require dev and stable session diagnostics with mirrored recovery ZIPs
- `e9ded3e3da92` Wire real capture journal into mocked apply regression test
- `064bdae29600` Capture verified readbacks and throttle discovery diagnostics
- `b96943245425` Add opt-in HFE gameplay session capture and catalog diagnostics
- `6e69bb3ca6df` Merge develop into tuner isolation preserving stock, weapon workspace and test changes
- `e942b05c48c0` Fix Windows asset validation by explicitly decoding UTF-8 JSON
- `48defdfd2958` Add Windows x64 CI build, Win32 smoke test and experimental artifacts
- `c9c10ca9639b` Extend host fixture for distinct mod-authored default labels
- `be8f876bef35` Extend registered mod discovery and optional author metadata
- `264c4e4d7cb7` Add modular stat ownership diagnostics and non-destructive conflict UI
- `066f13e2e6d7` Keep startup reset message compatible with regression test
- `cba55002fa51` Isolate HFE tuner ownership and begin modular navigation cleanup
- `43bdd1d686fb` Fix Win32 near/far macro collisions in arcade rendering; regress in host test
- `85c0b49cf0af` Resolve arcade and weapon workspace conflicts; enable Windows CI
- `940b526463a3` Add Helldriver four-lane pixel arcade game
- `3a4f428975fb` Upgrade Hellpod Runner with original chiptune and retro arcade gameplay
- `aca4222d0785` Enable pinned Windows native CI and UTF-8 asset validation
- `315de5c11cf4` Organize all vehicle stratagem pages and preserve mount-specific mappings
- `24119525a4cf` Enable pinned Windows native CI and UTF-8 asset validation
- `f18b553345f9` Preserve labeled ship movement evidence in HFE diagnostic exports
- `84ad31301ac9` Investigate ship sprint/dive gates and add opt-in avatar action trace
- `336114fd596f` Fix standard ammo model lookup indentation under strict Windows compilation
- `585b2189460e` Enable pinned Windows native CI and preserve branch asset regression checks
- `649f230a1598` Fix standalone apply fixture and test spray profile validation
- `ea56750ed2f4` Map typed flame spray profiles and three optional standard weapon slots
- `7fd64db83335` Separate standard HFE ammo slots from factory weapon modes
- `641b5d61fb09` Enable pinned Windows native CI and preserve branch asset regression checks
- `e990a9fcd0d6` Enable pinned Windows native CI and UTF-8 asset validation
- `9aaeb2272ab6` Prototype passive tactical minimap setting, renderer and visibility tests
- `dc6d4158809c` Fix SHA-256 Git checkout using explicit object format and exact revision
- `fa72fca94a48` Fix CI checkout via advertised ref and verify exact event commit

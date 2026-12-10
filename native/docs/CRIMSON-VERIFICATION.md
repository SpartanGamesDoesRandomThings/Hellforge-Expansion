# HellForge Expansion 0.7.0 verification

## Executed

* Built all production C++ translation units into a Windows x64 DLL using HellForge's pinned Zig 0.17.0 and tagged SDK for game build 25480438. Used the launcher's C++17, Windows GNU x64, shared, O2, Wall, Werror and strip flags. PE inspection found hellforge_mod_init and hellforge_mod_unload. The launcher builds the source package at installation or launch.
* Ran tests/run-host.sh. Its production catalog reader loaded 3,469 objects and 86,819 source rows with F8 absent. The regression suite exercised scalar Apply and Reset, conflicts, a missing record, the session role, numeric round trips, journal merging and ZIP integrity.
* Ran production route selection on all 3,469 catalog objects and checked representative rifle, faction and vehicle destinations. Tested D2/D10/D11 numerical ordering. Verified all 1,545 registry object IDs, their categories and their asset or fallback keys. Checked faction membership throughout the snapshot.
* Exercised the production audio dispatch function with a simulated game world and engine responses. Checked hover, throttle, fallback, absent audio bank, cooldown reset on state transition and unavailable SDK. The fixture emits no audible sound.
* Exercised the production render/input coordinate adapter across 12 combinations of virtual width and user scale, checking that a click and its drawn target occupy the same physical coordinates.
* Executed the attached prototype's navigation and search handlers with a JavaScript DOM test adapter. Selected Weapons, searched for Eagle and opened Settings and Presets. Chromium was missing its executable payload, so this was a functional reference check without a rendered screenshot.
* Compared the original catalog, gameplay handler sources, data patches, preset codec and shipped gameplay inventory to 0.6.1. The UI reuses those bindings. Verified archive CRCs and the packaged source checksums.

## Implemented, awaiting live verification

F7 toggle, three workspace columns, item filters, section scrolling, search-result focus, slider dragging, numeric entry, toggles, choice popups, per-row Reset, right-click Reset, staged edits and Apply. Settings has scale, per-session tuner navigation memory, contextual help and audio auditions. Presets support description, named save, stage, duplicate, import, export, rename and removal. Native rendering, persistence across HellForge sandbox copy-back, install, uninstall and game effects need a Windows HellForge session. The real game was unavailable here.

## Partial coverage and open work

* Native events are mapped and dispatched, but a listening comparison to the stock settings menu is outstanding. Volume follows the game mix. A missing bank or source can produce silence. Preset or settings errors do not all have dedicated audio.
* Texture resolution requires a local HFIC cache. Without it, rows have names only. Local extraction using Prepare-Icons.ps1 requires the matching HellForge CLI and game data. Those and PowerShell were unavailable for an end-to-end extraction test.
* Standalone per-outfit artwork and new editable helmet, cape and warbond pages have no verified binding in this delivery. Unidentified technical records keep their IDs. Shared stat relationships and original effect timing remain as reported by the existing backend.
* Wheel scrolling, a draggable item scrollbar, a field scrollbar and clipped rows are implemented. Kinetic scrolling and live frame-time measurements are outstanding. The catalog is assembled once and its first-load latency still needs measurement.
* The tests cover scalar Apply and simulated audio and layout; they do not establish that each individual gameplay action, tab, dropdown or preset transaction has succeeded in game.

## Short in-game acceptance run

1. Import this ZIP through Mods → Add mods, accept Replace for hfe.field-console, enable Expansion and start with F8 disabled. Open and close F7 aboard the ship.
2. Open Weapons → Assault Rifle → AR-23 Liberator. Select a stat section, type a numeric value, drag a bounded slider and stage a second field. Cross to another workspace and check the pending count. Apply and Reset in a solo session. Confirm the gameplay effect and the SDK's feedback.
3. Search by display name, stat key, field reference and item ID. Select a result several screens down a section. Try a missing term and a field hidden behind the programmable-slot setting. Change the interface scale and check the hit targets at the edges.
4. Compare all seven audio previews aboard the ship and in a mission, mute Expansion, reopen F7 and compare with the game's settings menu. Record which bank and fallback the panel reports.
5. With a local cache present, compare a weapon, stratagem, faction enemy and technical record. Repeat without a cache. Create, duplicate, rename, export to Downloads, import under an unused name, load and remove a private preset. Check descriptions and values after restarting.

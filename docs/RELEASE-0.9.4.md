# HellForge Expansion 0.9.4 Release — December 13, 2026

A major update to the public 0.9.3 experimental release, with an expanded armor editor, a redesigned preset library, new arcade content, and opt-in research diagnostics. This release replaces the previous 0.9.4 ZIP. If you already installed it, download the updated ZIP and choose **Replace** in HellForge. Keep 0.9.2 for rollback.

## Changes since the first 0.9.4 download

- **Settings → Update** lists 84 changes in eight sections. Scroll with the mouse wheel or drag the scrollbar.
- Removed the separate History tab and kept Back and Forward navigation in the editor.
- Added instructions for opening the hidden arcade and cycling selectable ammo, plus notes about partially working first-person view.

## Install without extracting
Download **HellForge-Expansion-0.9.4.zip** from the release assets (not Source code or a GitHub Actions artifact). In HellForge, open Mods > Add mods and select that ZIP directly. Accept Replace if prompted, enable HFE, start a local session and press F7. Back up presets and keep your previous working ZIP.
Windows x64 · HellForge SDK 17 · supported local game build 25480438. Authorized local/offline sessions only.

## What's new compared with 0.9.3

### Performance and diagnostics
- Diagnostics defaults Off in both build profiles. Normal gameplay customization and live editor readback remain available; automatic research scans, journals/checkpoints and optional armor, limb and reload sampling are paused.
- Enable Diagnostics in Settings > Export logs for detailed local session evidence and mapping research. Export existing evidence to Desktop in one click, including while capture is paused. Bounded evidence and recovery capture support troubleshooting; no performance benchmark is claimed.

### Armor, gear and individual equipment effects
- Dedicated Armor Sets profiles compose compatible individual effects without replacing the original passive package. Keep global Helldiver Individual Equipment Effects separate; local requests take priority. Retired duplicate Helldiver armor controls.
- Group sets by original Light/Medium/Heavy weight and effects by passive count; base passive appears first. Shared effects have source names/help. Added local and per-kit choices, including reviewed movement and passive modifiers.
- 35 numeric effect controls use linear sliders, step buttons and typed amounts, preserving saved choices and showing stock only when changed. Flinch when hit and Leg injury immunity use Off/On.
- Share a single effect across selected armor sets, filter by name/weight or Added only, selectively revert/undo, stage and Apply. Share a default/reset to return each recipient to its own default without disturbing other settings. Built-in passives alone do not count as added effects.
- Oxygenator: independent sprint and slide controls, separate slide speed and duration up to 20×; changing either automatically adds slide boost, resetting both removes that automatic boost. Built-in passives remain intact; an Integrated Explosives delay picker is available for existing compatible armor.
- Extra Armor: native scaling through +2; beyond +2 each additional +1 adds ten percentage points of direct-hit protection on the native plateau. +8.5 reaches full protection for covered direct hits in solo play, not universal invulnerability. Slider ends at +8.5; typed/saved values up to +1,000 are accepted for compatibility.
- Reload speed now acts on the matching primary, sidearm or support reload in solo play; automatic reload remains a separate feature. Improved cancellation, reset and armor rating readback.
- Restored build-matched passive stock references (75), corrected labels and preserved pre-edit comparison values. Simplified knockback control and improved reaction status reporting; availability depends on verified runtime support.

### Preset library and sharing
- Persistent preset library, automatic numbering for blank names, descriptions, save/update, duplicate, remove, stage and apply. Windows Local AppData storage and migration of older settings; backups remain recommended.
- Per-row preset actions and key bindings; clearer opaque name/description fields, consolidated Import from Downloads, export to Downloads, and clipboard HFE1 share codes.
- Import and preview SHODAN Live/Offline presets without modifying source files. Distinguish full configurations, enemy presets, combined weapon slots and single-weapon slots. Only verified mappings are applied; archived unmatched data can be refreshed as mappings improve, while existing user edits take priority.
- Bind available keyboard, mouse or controller inputs; bind several presets to one input to cycle. Top-center confirmation banner shows shortcut and applied preset. Reserved/conflicting inputs are excluded. Held inputs do not repeatedly switch.
- Switching replaces tracked HFE overrides instead of stacking stale edits; absent settings reset, and an empty preset clears tracked overrides. Changed stats distinguishes HFE changes from external editor evidence; Reset all changes requires confirmation and leaves other editors' saved data intact.

### Interface and usability
- Illuminated outer corner brackets, unified glowing inner frame, subtle column outlines, edge-only selections, recessed selected faces and translucent binary controls.
- Helldivers-style adjustment chevrons, momentary buttons spring back, consistent Settings divider, stationary opaque search boxes and hidden global search on Presets only.
- Restored sticky tuner section banners with push-off scrolling, sticky collapsible item/stat groups, active trim, contextual help and shared-record warnings. Reduced redundant external provenance labels without hiding conflicts.
- Numeric displays round to three decimals; unchanged stock comparisons are hidden and HFE ammo defaults distinguished from factory stock.
- Live game view dims by 32% when opaque background is disabled; live blur is temporarily removed. Improved layout containment, navigation history, search scope and player-facing tuner descriptions.

### Catalogs, weapons and gameplay coverage
- Expanded resource-matched SHODAN 4.6 references, search aliases and linked-record navigation while preserving native menu organization and existing field identities.
- Additional source-defined controls and mappings for primary/support weapons, backpacks, mission objects, structures, Terminids and Automatons; vehicle section copying, reload animation references and holster controls. Visibility is not a guarantee of writable or live-supported fields.
- Improved movement evidence, configuration/readback reporting, model-scale recovery and Developer Studio layout validation. Studio remains a separate developer tool, not required by the player mod.

### Hidden arcade
- Click the HellForge logo or either word in the menu title to open the arcade.
- Helldriver now rewards rescuing SEAF-Chan and avoiding hazards; Runner has improved scenery and progressive difficulty.
- New Pelican Extraction flying minigame.
- Nine-track arcade radio with track selection, shuffle, ordered play and repeat; shuffle and 50% volume are the intended defaults.

## Controls and known issues

- First-person view (FPV) is partially working.
- F10 is the default shortcut for cycling selectable ammo. Change it in Settings → Controls → Ammunition shortcuts.
- Ammo selection and field of view still need in-game verification.
- Limb Health at 20× did not prevent limb damage. Extra Armor does not guarantee protection from damage over time, drowning or forced kills.

## Validation

The exact main build `1065010a469cd5fa40c9a7be770b46d746c81016` passed Linux host/asset tests, Windows x64 compilation, both DLL profile checks, Win32 I/O, Windows icon checks, Linux/Windows overlay replay, and player-package verification ([CI run](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/actions/runs/49113846056)). Earlier owner playtests confirmed armor effect stacking, extended direct-hit armor scaling and the reload timing fix; the final integrated build has not been independently gameplay-tested by CI. Mapping coverage, all preset/arcade features and performance gains still need in-game verification. See the [0.9.3 release](https://github.com/SpartanGamesDoesRandomThings/0/releases/tag/v0.9.3-experimental.1), [preset guide](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/blob/1065010a469cd5fa40c9a7be770b46d746c81016/docs/PRESET-LIBRARY.md), and [research notes](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/blob/1065010a469cd5fa40c9a7be770b46d746c81016/research/ARMOR-CURVE-AND-RELOAD.md).

Independent community project. Original credits and applicable notices retained. For authorized local/offline use only.

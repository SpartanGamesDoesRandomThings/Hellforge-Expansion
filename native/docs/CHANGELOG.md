## Development — Preset persistence (2026-12-09)

Store named presets with the persistent settings journal; recover old HFE-owned libraries without overwriting originals, refresh on reopening the overlay, and report scan/migration errors instead of silently showing an empty list. Explicit Downloads import/export remains supported. Regression coverage includes durable migration markers, collision handling and Windows Unicode file I/O; rename retains legacy extras and shortcut bindings. Owner restart/update testing remains pending.

## Development — distinguish additional ammo defaults from stock (2026-12-09)
Additional HFE ammunition slot capacity and donor settings are mod configuration, not vanilla weapon records. Label changed capacity as HFE default rather than Stock, suppress unchanged comparison labels, and retain genuine factory ammunition labels. No change to slot limits, saved values, reset defaults or ammunition selection. Regression assertions added; CI and in-game verification pending.

## Development — three-decimal tuner display (2026-12-09)
Round displayed numeric tuner values, stock comparisons, changed-stat summaries and ranges to at most three decimal places. Keep whole numbers compact and retain the existing precision of edits, saved data, comparisons and logs. Manual input remains unrestricted by display rounding. Host assertions added; CI and in-game verification pending.

## Development — hide unchanged stock comparisons (2026-12-09)
Numeric tuner rows now show only the current/adjusted number when it matches the known stock or mod default. Show the comparison label on the left when a readable live or staged value differs; hide it again when values match. Unknown defaults stay in diagnostic details, not redundant row prefixes. Observed movement baselines remain explicitly distinguished from stock. Preserve input, control geometry, Apply/Reset, presets, readback and ownership diagnostics. Host regression assertions added; CI and in-game verification pending.

## Development — follow active tuner section (2026-12-09)
Keep the highlighted Stat sections button visible as the continuous tuner pane moves between sections. Scroll the middle column only as far as needed, in either direction, and reopen a collapsed family when its active section changes into it. Preserve independent manual browsing, existing selection styling and tuner controls. Host regression coverage added; Windows CI and in-game verification pending.

## Development — spring-back adjustment controls (2026-12-09)
Numeric step buttons, camera/audio chevrons, list paging, Reset, Cycle, Preview and interface scale now use momentary recessed feedback instead of persistent click selection. Release removes the accent trim even when the pointer remains over the control. Real selection, keyboard focus, hit geometry, held-step timing and values remain unchanged. Host regression assertions added; CI and in-game verification pending.

## Development — directional tuner buttons (2026-12-09)
Replace numeric tuner `--`, `-`, `+`, `++` with `<<`, `<`, `>`, `>>` respectively. Camera distances, menu cue volumes and runner audio controls use single chevrons. Preserve control IDs, bounds, step sizes, hold-repeat, stock/adjusted values and Apply/Reset behavior. Label-only change with host assertions; Windows CI and in-game appearance pending.

## Development — outer menu corner trim (2026-12-09)
Increase only the outer menu corner brackets from 1 to 3 logical pixels in thickness and from 30 to 46 in arm length. Inner content frame, existing glow, fill and layout are unchanged. Update component replay and geometry checks; in-game verification pending.

## Development — search and binary-control appearance
Hide global search and its Clear action only on Presets; keep search on other pages. Force opaque black search fields, including choice filters, and match ordinary button face translucency for Yes/No and On/Off controls without changing selection logic. In-game verification pending.

## Development — live game background dimming (2026-12-08)
Temporarily removed live blur; always apply the 32% full-viewport dim tint when the live game background is active. Opaque mode and its preference are unchanged. Neither live nor frozen capture callbacks are requested. Remove the separate blur/dim toggle; ignore the old blur preference. In-game verification pending.

## Development — numeric tuner value order
Display the original/stock value on the left and the adjusted or typed value on the right, beside the step buttons. Presentation only; values, controls, reset and persistence are unchanged. In-game verification pending.

## Development — spray profile menu correction (pending validation)
The spray factory override and saved profile choices now share the normal channel selection section, with explicit labels and no misleading Use shortcut. New/reset counts are zero; existing saved counts and profile values remain intact. Saved choices do not change the native spray. No live selectable spray adapter is mapped; no stable release or gameplay verification claimed.

## Development — unified ammo selection and spray slot counts (2026-12-07)
Grouped main factory projectile selectors with existing HFE selectable ammunition controls. Added independent 0–3 selectable slots to every mapped spray profile recipient, including Stoker underbarrel; count zero leaves native reference visible, hidden choices are retained. No runtime firing changes or package promotion. Host regression coverage added; gameplay verification required.

## Development — stock weapon channel organization (2026-12-07)
Unified native and extended handling/ammunition sections for mapped main weapons and underbarrels, grouped factory payload sections without mixing added slots, and added candidate Stoker fuel capacity, starting/reserve/supply mappings. Shared feeds remain shared and preset identities unchanged. Catalog regression tests added; Windows CI and live game checks required. See STANDARD-AMMO.md.

## Development — Grenadier Battlement shared launcher mappings (2026-12-07)
Confirmed four shared GL-21 records through the deployed entity and exposed 53 shared controls plus a separate SDK-mapped Battlement projectile selector. Experimental, see DEFENSIVE-WORKSPACE.md.

## Development — defensive stratagem workspace (2026-12-07)
Reorganized all 18 defensive pages, exposed 285 explicitly mapped shared record placements, isolated 20 legacy recoil aliases, and added family/stat search and coverage checks. Experimental; see [DEFENSIVE-WORKSPACE.md](DEFENSIVE-WORKSPACE.md).

## Development — offensive record coverage (2026-12-07)
Added 630 mapped projectile, damage and status controls across 20 offensive pages; stage-specific organization and page-wide stat search. Cone angle still unmapped. Experimental; see OFFENSIVE-WORKSPACE.md.

## Development — offensive stratagem workspace (2026-12-07)
Reorganized 20 offensive pages and exposed 96 mapped shared record controls. Cone-angle mapping remains open; see [OFFENSIVE-WORKSPACE.md](OFFENSIVE-WORKSPACE.md). Experimental, pending CI and gameplay validation.
## Unreleased — size-aware camera
Scale first-person offsets and eligible third-person chase framing using measured local model size; normal scale restores native framing. Solo candidate, gameplay verification pending.

## Unreleased — Helldiver workspace
Group existing Helldiver tuners by function, surface climbing and vaulting, merge base and stacked global passives, and search across Helldiver sections. Presentation overhaul plus a solo live root-model size refresh candidate using named SDK methods after Apply/Reset; collision radius remains spawn-time. No stable promotion. See HELLDIVER-WORKSPACE.md.
# Experimental development — vehicle stratagem organization (2026-12-07)

- All nine bundled vehicle call-ins and both map variants: Mechs, Tanks, FRVs, Other vehicles; call-in, chassis, mobility, mount selection, mount-specific tuning and grouped armor zones. Class badges are fallbacks, not recovered artwork.
- Keep factory alternate ammunition under its actual mount; no extra HFE mounted-weapon ammunition slots or new flame-stream runtime behavior are claimed.
- Correct Maelstrom slot 4 ownership metadata without changing its shared factory weapon record, target, offset or preset identity. Explain shared Maelstrom and Gunner FRV mappings in contextual help.
- Add catalog-wide vehicle regression assertions. Windows compilation, host CI and authorized local gameplay verification are separate; this change is not a stable release.
# Unreleased — JSON persistence compatibility

- Accept UTF-8 BOMs in Windows-edited JSON; correctly decode Unicode surrogate pairs. Reject malformed numbers, escapes and unescaped control characters before changing the destination document.
- Parse and format numbers using the classic locale, reject non-finite numeric conversions and serialize non-finite generated values as null; avoid fixed-size number buffer truncation.
- Added host regressions in `tests/host/check.cpp`. Windows DLL and actual in-game import still require verification; no stable release promotion.
## Development — Super Destroyer movement investigation (2026-12-07)
Follow-up: label baseline/sprint/dive captures, preserve up to eight bounded captures across stop/restart, and include generated numeric observations in the normal HFE log export as `ship-movement-trace.csv`. Existing free-form log redaction is unchanged.
Added a separate HFE Ship movement panel and an opt-in, read-only, bounded trace of documented local avatar action/state fields on ship and mission. Sprint and dive unlocks remain unavailable pending verified action gates; no speed substitutions or forced actions. See [research](../../research/ship-movement.md). No in-game verification yet.
# Development — Helldriver arcade game

Added standalone overlay-only top-down four-lane game, original pixel sprites, faction scoring and streak multipliers, friendly avoidance rewards and damage, three-point hull, increasing threat, pause/reset and session high score. Both arcade titles share the existing tab and soundtrack; selection pauses the previous run. Host tests cover rewards, penalties, lane limits, wave safety, fixed stepping and reset. No changes to real game entities, saves or tuning. Windows and in-game verification pending.

# Development — Hellpod Runner retro upgrade

Original synthesized 150 BPM chiptune replaces legacy default WAV at runtime; existing asset remains for archive and rollback. Optional local runner-custom.wav; quieter defaults and fixed music headroom preserve existing volume choices. Added mines, drones, timed slide, pause/reset, immediate scoring, threat tiers, parallax arcade visuals, and deterministic host tests. No game-world changes. Windows playback and actual overlay testing remain pending.

## Development — ammo-slot UI layout

- Reserve a consistent action cell for programmable ammunition at zero, nonzero and reset values; the Use control remains disabled when unavailable. Numeric step and Reset controls use bounded, nonoverlapping cells and maintain spacing on narrow tuner columns. Host geometry regression added; in-game reproduction and verification pending.

# Development — Menu cleanup

- Temporarily removed Weapon profile from the weapon footer and disabled its screen; existing local profile files and normal gameplay presets are preserved.
- Removed the View mapped uses button and its separate screen. Stat help uses the reclaimed footer width; inline shared-record context and underlying stat behavior are unchanged.

0.7.0 — Crimson native F7 editor
New nine-workspace navigation, global item and stat search, independently scrollable stat sections, per-row controls, bounded sliders, interface scaling and contextual descriptions. Presets gain explicit duplicate, import, export and description controls. Native game-thread audio replaces the old bundled cues. Exact settings-menu parity awaits a listening test. A build-specific registry links catalog IDs to local artwork. See docs/CRIMSON-VERIFICATION.md and docs/CRIMSON-RESEARCH.md.

# 0.6.1 — Independent catalog and saves

| Implementation | Files and entry points |
| --- | --- |
| Packaged catalog primary and required for mapped rows, optional F8 icon and preset adapters | restore.inc prepareBrowser, stock.inc importStock, pictures.inc readPictures |
| Guard missing historical field keys on Apply and search, correct descriptor widths, include shared references in search | apply.inc applyValue and descriptor, search.inc matchesField, console.cpp, catalog.cpp |
| Preserve dropped and unknown fields on unrelated journal writes. Retry failed saves, stop repeating held writes and migrate known aliases on accepted edits | restore.inc, journal_merge.h, console.cpp applyPending, files.inc combinePages |
| Round-trip 32-bit numbers exactly through JSON and flush temporary files before rename | json.cpp MakeNumber, json_windows.cpp WriteAtomically |
| Own preset files, stage shared presets, make private copies, keep embedded extras and prevent external rename/remove | files.inc scanFiles, loadNamed, saveNamed, manageNamed |
| Distinguish saved intent, external observations and accepted edits. Adjust five menu cues separately | console.cpp draw and playHover |
| Support zero Expansion ammunition slots and bypass its selector while zero is active | files.inc combinePages, ammo.cpp ammo_config and ammo_tick |
| Produce a local Downloads ZIP with two redacted log members and the build and apply report | files.inc reportPanel, log_export.inc, log_bundle.h |
| Export loader-visible cleanup and release the binding view on unload | console.cpp hellforge_mod_unload, PE export table checked |

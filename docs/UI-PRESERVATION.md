# UI and functionality preservation
Owner direction, 2026-12-12. Applies to every agent, human contributor, refactor, fix, catalog import and feature addition. Pinned integration reference: b1314b604942e6b7248215d736eaf792807dd3ea. Older builds and Historical Archives are evidence, not a mandate to roll back improvements.

## Mandatory acceptance
Before editing, inspect actual UI and runtime paths, stable IDs, apply/reset/save behavior, neighboring controls, owner tests and prior research. Extend the existing correct section. Preserve functionality, assets, input, search, presets, readback, layout, diagnostics and the original global Individual Equipment Effects. Do not discard working features or arbitrarily move them to make implementation easier. Intentional removal, relocation, identity migration or baseline changes require explicit owner approval, rationale, migration, rollback and replacement tests.

## Placement guide
The live routing in native/src/navigation.inc and current section rules are authoritative. This is not a request to rearrange existing pages.
| Workspace | Belongs here |
|---|---|
| Helldiver | Health, stamina, movement, detection and existing player-specific controls |
| Weapons | Primary, secondary, throwables, melee, pickups; each weapon's damage, ammo, handling, projectile and related controls |
| Stratagems | Support weapons, backpack, offensive/defensive, mission support, beacons and vehicle call-ins |
| Armor & Gear | Armor sets, primary passive, additional armor-specific effects, weight, Extra armor passives, boosters |
| Vehicles | Actual vehicle stats and equipment, not call-in cards |
| Enemies | Factions, roster and composition |
| Mission & Planet | Difficulty, timer, planet and mission settings |
| Visuals | Camera/FPV and visual controls |
| Records | Shared projectile, explosion, damage and status records |
Settings and Presets remain separate. No duplicate setting owners or miscellaneous dumping grounds. Maintain existing section order, search, input, scroll and apply/discard/reset flow.

## Write for players
Every changed or added visible control must answer: what changes in gameplay; what higher/lower or On/Off means; what a useful value looks like; what reset/default does; when it applies; and which items share it where relevant. Use plain terms, exact units and verified examples. Avoid raw offsets, component names and record IDs as the first explanation. Retain meaningful technical context after the explanation. Explicitly state unknown/unverified behavior. Never claim that a requested value proves gameplay.
Examples: Extra stims +2 requests two additional stims; resupply or respawn may be required. Fire damage 0.5x requests half damage; 1x is neutral. Armor rating 1 native unit corresponds to +50 displayed armor in pinned research, but individual armor rating application is unverified. Reload raw 0 uses the weapon-specific default animation; use verified conversion, not a universal formula.
Historical Archives develop/native/docs/TUNER-ISOLATION.md documents the earlier organization and identity requirements. Its field-help.json starts with the same terse entries as current recovered data; wholesale copying is not a fix. Retain richer examples selectively, especially existing shodan_reload.h weapon-specific references, and audit applicability before restoring other historical text.

## Automated gate and manual review
Run python3 tools/check_ui_contract.py after restoring runtime data. CI compares the pinned commit with the current checkout: catalog objects/row identities and placements, built-in setting identities, top-level workspace order, nonempty help entries and example/direction markers, source/test files and existing test invocations. Additions and prose improvements are allowed. Missing baseline is an error. Do not change the pin to conceal a regression. Approved migrations require owner consent, a documented baseline update and equivalent tests. Keep the baseline reachable in Git history.
This gate is structural, not proof of visual quality, semantic correctness or gameplay. Review actual affected/adjacent pages, labels, hover help, long text, search, keyboard/controller input, scroll, edit/apply/discard/reset, saved profile reload and observed behavior. Run the existing host, Windows and overlay checks; review artifacts. Report gameplay separately. Testing is the development branch; main promotion requires separate explicit approval.

Existing navigation return rules must remain in order; selected dynamic armor/profile integration paths must remain present. Keep important conflict warnings visible before descriptive help, then show the practical explanation ahead of technical record metadata. These targeted checks supplement, not replace, actual UI and gameplay review.

## December 14 layout regression

The first faction implementation passed structural checks while drawing a second set of controls below the lists. The user identified this in a 2048 × 1152 gameplay capture. Treat the visible hierarchy as part of the contract. Left selects scope, middle selects a stat section, right edits the values. Old saved item orders must not bury faction scopes. Hover help and the selected field heading belong below the editor.

Run the host suite, then build tests/host/overlay_replay.cpp from native with the SDK include path. Review the generated *-faction.svg files alongside the existing scroll, collapse and fallback cases. These use production page definitions, pane positioning, control allocation and help wrapping with approximate text metrics. They do not run the entire game screen. On a real session verify the named groups are first, individual pages stay reachable, changing one multiplier leaves other rows alone, and the selected item survives returning from search. Check both a fresh loader and an already running session.

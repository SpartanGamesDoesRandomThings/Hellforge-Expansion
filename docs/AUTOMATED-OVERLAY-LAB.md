# Automated overlay lab (phase 1)

This test runs the production scale.inc, menu_backdrop.inc, pane.inc, studio_flow.inc and dev_design.inc in a standalone synthetic overlay host. The composition is a component fixture, NOT the complete console.cpp UI. No game DLL is loaded and no game process, official online service or anti-cheat is accessed. It does not change player code or packages.

## Run locally

From native/ on Linux:
```sh
c++ -std=c++17 -O1 -Isdk tests/host/overlay_replay.cpp -o /tmp/hfe-overlay-replay
/tmp/hfe-overlay-replay /tmp/hfe-overlay-previews
```
On Windows use the existing pinned Zig toolchain:
```powershell
zig c++ -std=c++17 -target x86_64-windows-gnu -O1 -Isdk tests/host/overlay_replay.cpp -o overlay-replay.exe
.\overlay-replay.exe "$env:TEMP\hfe-overlay-previews"
```

CI executes both builds using the existing host-tests workflow. Failed assertions return a nonzero exit code before experimental packaging. SVGs are actual recorded fixture draw calls, not screenshots of the game. They can be opened in a browser. Report JSON explicitly records the limited coverage. The background is synthetic, font metrics approximate and the blur callback is represented by dimming only. No pixel equivalence is claimed.

## Acceptance coverage

- Nine combinations: 1080, 1920 and 2560 logical viewport widths, 75%, 85%, 100% UI scales.
- Actual pointer transform and collapse: a click must hide the relevant rows.
- Actual scroll smoothing and reachability: the final item must become visible.
- Actual backdrop choice, opaque/live modes, absent callback fallback, and closing lifecycle.
- Draw geometry is finite and ordered, clip nesting balances, UI is not empty.
- 54 SVG previews for manual comparison; red/blue accent variation. No golden-image comparison yet.

## Next steps

1. Extract a testable seam around the actual console draw callback and use the real bundled catalog and design. Add a deterministic input clock and fixture-only filesystem. Do not simulate undocumented gameplay behavior as though verified.
2. Record production draw commands, text, icon identifiers, clips, stable control IDs, bounds and intended actions. Replay real navigation, search, keyboard, presets, scrolling, dropdowns, tuners and settings. Add independently specified acceptance expectations and approved visual baselines; require explicit review when a baseline changes.
3. Add local offline scenario fixtures for supported SDK contracts (ship, mission, transition, unavailable callbacks, missing data, error handling). Distinguish requested state, simulated readback and actual game behavior. No networked gameplay automation or anti-cheat work.
4. Add a feature coverage manifest with required tests for each feature and status: passed, failed, not covered, or owner gameplay validation required. Existing host tests remain required. Do not treat unimplemented tests as passed.
5. Owner runs the authorized real-game smoke checklist for renderer/font/icon fidelity, runtime integration, performance and gameplay behavior. Stable promotion still requires explicit owner approval.

Phase 1 is a component-level scaffold, not an end-to-end game emulator. CI results are the source of truth for compilation/test success.

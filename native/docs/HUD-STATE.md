# Native Toggle HUD research and state scope

Helldivers 2 provides a configurable Toggle HUD binding, normally unassigned. The third-party HUD Map Toggle mod describes reading the existing binding to temporarily show the HUD for the map (https://www.nexusmods.com/helldivers2/mods/18601). This is evidence of a related approach, not proof of a state reader, permission to copy its code, or proof of its correctness in all cases.

Reviewed HellForge SDK headers and UI/action implementation on 2026-12-07: no documented authoritative Toggle HUD getter/setter was identified. A binding's presence or a keypress cannot establish actual HUD visibility. No synthetic key events, config editing, hardcoded input IDs, or guessed addresses are introduced.

The independent `native/src/hud_scope.h` state controller and fake-backend tests implement the state contract without claiming actual runtime HUD support:
- Read the native master visibility state before acquiring a scope. Unknown means no change.
- If visible, request hidden and verify readback; if already hidden, make no write.
- Repeated opens do not overwrite the original snapshot. Restore the exact original visibility on close, not the inverse of the current state.
- Keep a pending snapshot on failed read/write and retry restoration through the future game-thread adapter.
- Never apply an old snapshot to a replaced native HUD owner; a changed session token invalidates it.
- The player binding and per-widget preferences are never modified.

Runtime integration remains blocked on a verified, supported native state reader/setter (or state reader plus native action invocation with readback), native owner identity, and ordering guarantee: the HUD must be hidden and a HUD-free frame rendered **before** HellForge takes its opening-frame backdrop. Close routes (F7, Escape, X, forced close, unload and session transitions) need game-thread cleanup. No runtime calls are made by this foundation. A host-owned scoped override is preferable if it preserves a user's underlying choice automatically. Tests use a fake adapter, not Helldivers 2.

## Research follow-up: native action and live blur

- [Photo Mode HUD binding passthrough](https://github.com/HWG90/DBF_PhotoMode/blob/main/docs/HUD-BINDING-PASSTHROUGH.md): identifies the native action as `Misc.ToggleHudVisibility` and describes account-specific `input_settings.config` discovery. The Windows implementation intentionally permits the player's key through rather than dispatching the action or claiming it knows the HUD state.
- [Photo Mode HUD lease](https://github.com/HWG90/DBF_PhotoMode/blob/main/freecam/steam_hud.lua): distinguishes native master toggle from individual gameplay widget visibility; the ship and mission can differ. The implementation checks its own executable build and UI hierarchy, and has a separate restoration path for a master state that can persist across scenes. This is evidence for architecture, not evidence that its binary addresses match HFE's game build 25480438. No external binary, offsets, code or input helper is imported.
- [Photo Mode native menu blur](https://github.com/HWG90/DBF_PhotoMode/blob/main/archive/research/docs/WINDOWS-MENU-HUD.md): reports in-game use of the game's `content/ui/shared/material/gui_blur` via Gui.bitmap, scoped to the panel rectangle. This is a potential live-blur alternative if a compatible supported in-game UI rendering layer is available. It is not the same rendering path as HFE's D3D overlay and cannot be assumed to work inside HfDraw.
- [HellForge overlay documentation](https://github.com/SkyeShade/HellForge/blob/main/docs/modding/overlay.md): the current backdrop is an opening-frame capture, with a dimming fallback. [Native UI documentation](https://github.com/SkyeShade/HellForge/blob/main/docs/modding/ui.md) documents menu lifecycle but not native HUD master visibility.
- [HUD Map Toggle](https://www.nexusmods.com/helldivers2/mods/18601) and [Beelzebub's Better HUD](https://www.nexusmods.com/helldivers2/mods/19363): useful leads; no verified current-build master state adapter established from their public descriptions.
- [War Journalist release notes](https://ayakamods.com/mods/war-journalist-helldivers-2-photo-mode.4948/updates): explicitly reports lack of automatic native HUD hiding on Windows. Do not infer portable support from the archived native adapter.

## Pre-capture coordinator (host-test-only until adapter exists)

`hud_menu_gate.h` coordinates the existing scope with a loader-provided presented-frame serial. It requests hiding before opening the overlay, and permits an opening-frame capture only after a subsequent confirmed HUD-free presentation. A runtime caller must use a serial incremented by the actual presentation path, not a game tick counter; the acknowledgement must identify the same native HUD owner and certify that the frame excludes the native gameplay HUD. A HUD owner token represents the lifetime of the native master toggle, not simply the mission number. If the HUD master persists from ship to mission, the token must persist too. A close cancels a pending open, and failed restores remain pending. A stale owner is not written through. Unknown capabilities allow the existing blur path without claiming HUD hiding.

The coordinator does not call game functions, register callbacks, or change HFE's runtime yet. Its tests simulate the protocol, not the actual game. The missing runtime contract is an authoritative master-state adapter plus a presented-frame acknowledgement; both should be provided through the supported loader. No changes to gameplay systems, binding settings or public releases.

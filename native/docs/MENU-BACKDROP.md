# HFE menu backdrop and native HUD integration

## Current implementation — dim only (2026-12-08)

Live background blur is temporarily disabled at owner request. HFE draws a full-viewport 32% translucent black rectangle before its scaled menu, keeping the current game visible and moving. Neither the legacy frozen snapshot nor the proposed live capture callback is invoked. There is no separate blur or dimming toggle. The existing Opaque background setting selects opaque versus live; whenever live is selected, the 32% tint is automatic. The obsolete blurBackdrop preference is ignored, not deleted, for rollback compatibility. No backdrop is drawn while closing. Mode transitions remain in loader diagnostics.

The append-only SDK declaration and historical [upstream patch](../../docs/upstream/hellforge-live-backdrop.patch) are retained for future research; no loader change is needed or shipped for dimming.

## Native HUD: outstanding

The SDK 17 overlay has no documented HUD visibility API or scene-only capture option. The captured game frame can include native HUD elements. SDK 19 `HF_UI_MENU` uses the game's Noesis menu system and may offer a future route, but its documented contract does not guarantee HUD hiding or compatibility with HFE's existing modal overlay input and capture ordering. Do not open a dummy native menu or write guessed UI state just to hide HUD.

A supported solution should hide only the native gameplay HUD before backdrop capture, preserve user and other mod visibility settings, and restore the previous state on F7, Escape, X, forced close, unload, focus/session changes, and errors. A loader-owned scoped visibility request and scene-only backdrop capture would be preferable. Verify the native settings menu behavior in the actual game and confirm the SDK/loader contract before implementing the HUD path.

## Validation

Host tests cover the 32% full-viewport tint on every open frame, neither capture callback being invoked, opaque precedence and closing modes, short ABI and missing callbacks. Overlay replay checks the tint at different viewport sizes and UI scales. In-game checks remain required: ship and mission, repeated F7/Escape/X, 75–100% UI scale, D3D11/D3D12, SDR/HDR, switching settings and Dev Studio. Ensure the moving scene and foreground remain crisp.

References:
- https://github.com/SkyeShade/HellForge/blob/main/docs/modding/overlay.md
- https://github.com/SkyeShade/HellForge/blob/main/docs/modding/ui.md

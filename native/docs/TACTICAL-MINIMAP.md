# HFE tactical minimap — draft feature, December 7, 2026

## Goal
Settings > HF Expansion > Tactical minimap > Yes / No (default No, saved independently of presets).
Show a passive copy of the native mission map in its normal bottom-right HUD area, using the native HUD layout if available. Never open or close the real map or change keybinds. Suppress the copy when the native map opens, HFE or another menu is open, native HUD is hidden, player is not active, mission ends, or source/state is uncertain. Only native-visible information, no extra enemy/loot scanning or network changes.

## Research
- [Always-On Map](https://www.nexusmods.com/helldivers2/mods/16680) demonstrates related behavior, including compatibility with map markers and an optional toggle. Its public description does not establish compatibility with the pinned HFE SDK or a reusable source license.
- [Objective Tracker](https://www.nexusmods.com/helldivers2/mods/16913?tab=logs) describes a map-open-only option. This shows prior art for conditional HUD visibility, not a supported map-state getter.
- [Sentry Status HUD](https://www.nexusmods.com/helldivers2/mods/16886) describes projection respecting map pan, zoom and HUD curvature. A future implementation should respect native layout and aspect rather than assuming fixed pixels.
- [HellForge overlay API](https://github.com/SkyeShade/HellForge/blob/main/docs/modding/overlay.md) supports passive non-modal screens, RGBA images and clipping. Its image API does not directly import a native game texture.
- [HellForge SDK functions](https://github.com/SkyeShade/HellForge/blob/main/native/mod-sdk/hellforge_functions.h) documents CreateMinimapTexture as a level-generation pass, not a supported map image exporter, and UpdateMapScreen as a call-only update with partly unreviewed arguments, not a native-map visibility getter. The HFE-pinned SDK has these declarations. Do not invoke either to force map behavior.
- [Native UI API](https://github.com/SkyeShade/HellForge/blob/main/docs/modding/ui.md) documents native mod screens but not a reusable native map widget or map-open getter.

## Implementation in this draft
`tactical_map.h` is an isolated render-thread helper with an authoritative-state and RGBA frame adapter contract. It validates dimensions, mission identity and freshness, preserves aspect, accepts a verified native layout rectangle or uses a lower-right fallback, caches image uploads by revision, and releases owned images on suppression. It draws no synthetic terrain or markers. Mock host tests cover these paths. Settings preference is persisted; the settings page explicitly reports unavailable native source. The renderer is not registered with the runtime yet.

## Runtime integration blocker
Need a supported loader adapter exposing (1) actual vanilla map-open state, not key edges; (2) current native map image/texture including only normal visible content; (3) native HUD/menu/player/mission state; (4) render-thread image cleanup and same-frame ordering. Prefer a native passive map presenter if exposed, otherwise a supported texture transfer. Do not ship a permanently open native map, read arbitrary graphics memory, guess offsets, or install another loader. The supported HellForge offline session is the target; no public/online release changes.

In-game acceptance: ship/drop/mission/death/reinforcement/extraction, map open/close with customized keyboard and controller bindings, native HUD toggle, HFE menu, settings persistence, resolution/UI scale/ultrawide, repeated map toggling, stale texture rejection, and no duplicate map, input capture or resource leak. Host tests are not in-game validation.

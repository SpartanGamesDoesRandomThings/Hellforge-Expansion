# Crimson interface research, 5 December 2026

The target is HellForge build 25480438. The attached prototype supplied the navigation hierarchy, layout and palette. Its demonstration records and external image URLs are excluded from the native catalog.

## Native rendering and assets

HellForge SDK 17 supplies draw, clipping, image creation and input callbacks. Its host coordinates are 1080 units high. Expansion transforms drawing and input together and draws twelve visible item, section and field rows independently. Search scans successive catalog pages under a frame budget and returns an item once when its name, alias or category matches. A stat hit opens its real section. The budget is checked between pages. A large individual page can exceed it.

The build-specific HUD map supplies weapon silhouettes, stratagem layers, booster images, armor-passive glyphs, faction emblems and difficulty badges. Registry entries join the catalog object ID through its declared sprite or exact name in the correct asset group. Each asset has the HFIC name and kind, and the underlying game sprite identifier. The registry stores 296 sprite references. Of 1,545 linked catalog objects, 262 have an individual sprite and 1,283 use a faction emblem. The latter include faction-specific spawn and composition records. These counts describe mappings, not the installed player's extracted images.

The renderer reads assets/game-icons.bin first, then a locally available HellForge editor cache. It uploads textures on demand and shares them by atlas kind and name. With neither cache, the editor opens with text and its own logo. A copy of the existing Expansion thumbnail supplies the header logo. No network client or third-party image archive is used.

* [HellForge overlay contract](https://github.com/SkyeShade/HellForge/blob/v0.5.0-beta/docs/modding/overlay.md)
* [Build-specific HUD sprite map](https://github.com/SkyeShade/HellForge/blob/v0.5.0-beta/mappings/hud-icons.json)
* [Local extraction and HFIC format](https://github.com/SkyeShade/HellForge/blob/v0.5.0-beta/src/HellForge.Core/GameData/EditorIcons.cs)
* [HellForge CLI editor-data command](https://github.com/SkyeShade/HellForge/blob/v0.5.0-beta/src/HellForge.Cli/Program.cs)

## Audio

HD2Runtime Editor uses symbolic names in hd2.sounds.play. HellForge's native implementation identifies the underlying Wwise events and generic fallbacks. Expansion resolves build-checked SDK globals on the game thread, reads the current world's default source and uses the SDK-mapped Wwise post entry. A zero playing ID permits one configured fallback. Unavailable mappings stay silent. Per-cue cooldown after a failed post avoids repeatedly probing an unloaded bank. The Settings audition panel displays the engine result. The game mix owns volume. The tested adapter provides no per-event gain parameter.

| Interaction | First game event | Fallback |
|---|---|---|
| Hover entry | ui_armory_item_hover_select | None |
| Select or reset a field | ui_generic_select | None |
| Open F7 | 1010367601, loadout slot select | ui_generic_popup_open |
| Close F7 | 230369812, picker close | ui_generic_popup_close |
| Main tab or subcategory navigation, open a picker | 1010367601 | ui_generic_select |
| Apply or save | 1787078535, stratagem picked | ui_generic_select |
| Discard or rejected numeric commit | 230369812 | ui_generic_back |

The SDK signature, event mapping and host-simulated outcomes were checked. Timing, loudness, bank availability and exact settings-menu correspondence still require a game session. Neither the mod nor its prototype includes extracted game audio.

* [HD2Runtime Editor cue names](https://github.com/SkyeShade/HD2Runtime-Editor/blob/main/src/editor/sounds.lua)
* [HD2Runtime selector event mapping](https://github.com/SkyeShade/HD2Runtime/blob/main/domains/stratagem_selector.lua)
* [HellForge native editor audio and mission fallbacks](https://github.com/SkyeShade/HellForge/blob/v0.5.0-beta/native/editor/sounds.cpp)

## Organization and naming

GitHub's latest SHODAN release resolved to v4.6.0. The offline editor organizes named ammunition, kit pieces, passive choices and enemy part records. Its source documents a later change to the numbering of statuses. Expansion retains its build-specific names and the existing mapping evidence. A SHODAN numeric record alone cannot establish an identity in this build. Existing mapped names remain searchable alongside their source IDs. Pages without a verified additional name retain their original labels. The historical control inventory in docs/evidence remains the detailed comparison.

ModBuilder documents extracting stratagem and booster icons locally. Companion's faction artwork and the stratagem SVG collection provide visual references. The Data API supplies wiki-derived item metadata and images, including armor and cosmetics. These sources use different naming and identifiers. No third-party artwork was bundled. The wiki icon index could not be independently opened during this review. Armor pieces, helmets, capes and warbonds need corresponding editable records and verified sprites before dedicated icon pages can be added.

* [SHODAN release](https://github.com/SHODAN-HORAI/SHODAN-Stat-Editor/releases/tag/v4.6.0)
* [Offline organization and record names](https://github.com/SHODAN-HORAI/SHODAN-Stat-Editor/blob/main/src/stat_editor_offline.lua)
* [ModBuilder local icons](https://github.com/SkyeShade/HD2Runtime-ModBuilder)
* [Companion faction references](https://github.com/helldivers-2/companion/tree/main/src/img/factions)
* [Stratagem SVG collection](https://github.com/nvigneux/Helldivers-2-Stratagems-icons-svg)
* [Helldivers Data API](https://github.com/DionathaGoulart/Helldivers-api)
* [Wiki icon index](https://helldivers.wiki.gg/wiki/Category:Helldivers_2_-_Icons)

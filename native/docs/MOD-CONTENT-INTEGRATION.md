# HFE custom mod integration — development
HFE is a local/offline editor and uses documented loader APIs. No mod files are changed, no unknown addresses are inferred, and no content is installed by HFE.

## Automatically detected
- SDK mods() enumerates code/stats mods in loader order then Lua registrations; the displayed index is not a stat priority guarantee.
- SDK content() enumerates registered weapons, stratagems, entities and settings records. Existing HFE mapping automatically builds weapon/stratagem pages using verified donor templates and mapped records. Duplicate kind/id entries are deduplicated; same-category display-name collisions are disambiguated without changing storage identity.
- Settings > Mod library shows registered content and active mod inventory, including unmapped items. Refresh updates inventory, not editable page pointers. Registered content that arrives after initial page import may need a restart. Existing presets retain missing mod identities.
- Custom weapons may have private records (own_all or own_components) or share their donor records. HFE cannot assume a reskin/backport has independent values. Shared rows remain explicitly shared; no new guessed mappings. A replacement patch can modify an existing vanilla item without registering a new one. Such changes belong on the existing item's page. This SDK exposes no independent armor registration enumeration, so new armor tuners are not invented. Standalone registered projectiles/entities/etc remain inventory-only unless covered by existing mapping.

## Optional author metadata
Place hfe-content.json in the registered mod folder. Example:
```json
{
  "schema": 1,
  "mod_id": "example.author",
  "game_build": "25480438",
  "items": {
    "example.author:custom_weapon": {
      "description": "Description supplied by the author.",
      "icon_rgba": "custom-weapon.rgba",
      "defaults": { "weapon.fire_rate": 600 }
    }
  }
}
```
Identity must be the exact SDK content name and defaults use the actual HFE mapped row keys (example key is illustrative). Only matching mod/build metadata is accepted. Default values apply to known private scalar rows within valid bounds; no arbitrary field addresses, no writes and no shared/donor default promotion. Author defaults are displayed separately from vanilla and are not used to force reset. HFE releases its own override on reset. Missing values remain unknown. The optional icon is a local 48x48 RGBA8 raw pixel file (9216 bytes), safe basename only, not a URL or nested path. If unavailable HFE tries the registered icon name in its existing atlas, then donor art and category badge. SDK description and weapon icon resources are not exposed by HfContent; author metadata bridges that limitation. No direct engine texture extraction implemented.

## Remaining
Windows native build and live tests; complete dynamic page lifecycle on SDK content change, automatic clean mod-default provenance beyond author declarations, exact current-loader rank, armor and backport mapping contracts, explicit shared-record warnings and cross-mod test fixtures. The inventory is bounded and cannot prove every installed file or patch. Stable 0.9.2 untouched.

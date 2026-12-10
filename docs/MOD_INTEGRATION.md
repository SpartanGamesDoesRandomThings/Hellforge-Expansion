# Automatic content integration (developer preview)

[Developer hub](DEVELOPERS.md) · [Stat compatibility](STAT_COMPATIBILITY.md)

**Status:** provisional schema 1 for a future HFE release. Not a feature of stable 0.9.2. All use is limited to authorized local/offline HellForge sessions.

## Start with normal HellForge registration

Follow the [official HellForge documentation and SDK](https://github.com/SkyeShade/HellForge). HFE is not a separate content loader and does not install your mod. The development implementation enumerates the loader's registered content and maps supported records to existing editor templates.

| Content | Development support |
| --- | --- |
| Registered arsenal weapons | Inherit donor category; map available private records and explicitly shared supported records |
| Registered stratagems | Inherit supported donor template and registered category |
| Projectiles, damage, explosions, beams, arcs | Inventory; editable where linked to an existing supported page |
| Other entities | Inventory; no arbitrary new editor page guarantee |
| Armor/backports | Backports with supported weapon/stratagem registrations may map; independent armor enumeration is not exposed in the reviewed SDK |
| Texture replacements | May affect existing equipment; a new editable item is not implied |

Use unique, stable SDK content names. Provide the title and designation through the loader where available. A copy with private components (see upstream documentation for `own_components` and `own_all`) can have independent tuners; a shared component can affect other items and cannot be assumed independent. HFE does not invent missing record mappings.

## Optional metadata

Place `hfe-content.json` directly in the folder reported by HellForge for your registered mod. This is read-only supplementary metadata; it does not register equipment, change records, install assets, or authorize new fields.

```json
{
  "schema": 1,
  "mod_id": "example.author",
  "game_build": "25480438",
  "items": {
    "example.author:custom_weapon": {
      "description": "Example author-provided weapon description."
    },
    "example.author:custom_stratagem": {
      "description": "Example author-provided call-in description.",
      "defaults": {
        "stratagem.cooldown": 60
      }
    }
  }
}
```

These are fictional identities and a fictional cooldown value. Replace them with exact SDK registration identities and actual author-defined values. The example build matches the reviewed HFE catalog, not a guarantee of compatibility with any later game build.

| Property | Meaning |
| --- | --- |
| `schema` | Number 1 |
| `mod_id` | Exact registering mod ID reported by HellForge |
| `game_build` | Exact game build ID as a string |
| `items` | Object keyed by exact SDK content name, not display title |
| `description` | Optional single-line UTF-8 text, up to 1024 bytes; control characters rejected |
| `icon_rgba` | Optional local icon basename, e.g. `my-weapon.rgba` |
| `defaults` | Optional object of numeric HFE mapped field keys and author-declared values |

The draft reader requires matching owner, build and content identity. Files up to 1 MiB are accepted. Defaults are accepted only for eligible existing private scalar mappings with valid ranges and types; unsupported, shared or unknown keys are ignored. Field keys must match the actual HFE mapping; a comprehensive public key registry is not available yet. Start with description-only metadata and ask through the compatibility tracker for confirmed keys. No memory addresses, arbitrary fields, scripts or executable payloads are accepted by this contract.

## Icons

Optional author art must be a regular file next to the metadata: exactly 48 × 48 pixels, raw RGBA8 (four bytes per pixel, 9,216 bytes), no image header. Use a basename of ASCII letters, digits, hyphens, underscores and dots ending in `.rgba`, 6–96 characters, no path separators, leading dot or consecutive dots. It must not be a symlink. For example, add `"icon_rgba": "my-weapon.rgba"` to your item and supply that file. Only distribute artwork you have permission to use.

If missing or invalid, HFE tries supported atlas art, donor art or a category badge. It does not yet extract arbitrary game textures or mod logos automatically.

## Local compatibility checklist

1. Confirm the mod and game build are supported by HellForge.
2. Register content with stable IDs and verify its normal behavior in a local session.
3. Supply optional metadata only for your own registered content.
4. When the preview becomes available, check **Settings > Mod library** for registration and mapping status.
5. Inspect the expected category, title, icon and stat labels. Report incorrect or unmapped fields.
6. Verify HFE edits affect only the intended records, and resetting releases the HFE layer without erasing your configuration. Check shared records and test with other editors installed.
7. Restart if content is registered after the initial editor import; inventory refresh does not rebuild editable pages yet.

Report the HFE version, HellForge version, game build, mod ID, exact registration identity, expected category and observed behavior through a maintainer-authorized channel. Redact personal information before sharing diagnostics.

[Download/copy the example metadata](../developer/examples/hfe-content.json) · [Machine-readable draft schema](../developer/hfe-content.schema.json).

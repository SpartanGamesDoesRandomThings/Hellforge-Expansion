# HellForge Expansion 0.9.4 — Experimental Build

> [!WARNING]
> The two supplied 0.9.4 experimental player ZIPs passed checksum and archive integrity verification. Public uploads are pending. Neither package is a stable release. The stable baseline remains [0.9.2](https://github.com/SpartanGamesDoesRandomThings/0/releases/tag/v0.9.2).

## Interface overhaul

Compared with the public 0.9.3 experimental build, this candidate integrates 25 additional development commits.

### Visual design
- Replaced continuous outer menu frames with illuminated corner brackets; outer brackets are thicker and longer.
- Editor columns now use subdued outlines and bright theme-colored selection trim.
- Selected tabs, equipment entries and tuner labels use edge-only highlights instead of full-face selection fills.
- Selected button and tuner faces recess slightly, moving the label and accent trim with the face while retaining their original clickable area.
- Added subtle UI-only glow to accent edges and selected binary indicator rails, without applying scene post-processing.
- Yes/No and On/Off controls use translucent, recessed faces with theme-colored selection rails.
- Search boxes remain stationary and opaque black for readability.
- The global search bar is hidden on the Presets page only.

### Navigation and tuner layout
- Restored non-collapsible tuner section banners.
- Tuner section headers stay visible while scrolling and are pushed away by the following section.
- Item and stat navigation have sticky, collapsible group headers.
- Sticky tuner headers display contextual section notes and catalog-sharing warnings.
- Removed the [EXT] label when it only indicates external provenance; ownership evidence remains in stat details and Mod conflicts. Actual conflicts and unattributed-difference warnings remain intact.

### Live game background
- Temporarily removed live background blur.
- When opaque background is disabled, the live game view is automatically dimmed by 32% across the viewport.
- No separate blur/dim toggle, capture callback or loader update is required for this change.

### Additional editor and diagnostics work
- Improved movement evidence and configuration/readback reporting; acceptance and actual gameplay outcomes are distinguished.
- Integrated model-scale recovery and Developer Studio layout validation.
- The bundled build also includes grouped Helldiver controls, searchable collapsed sections, shared diagnostic logs and recovery exports, integrated weapon profiles and ammunition slots, and refreshed arcade visuals. These are included features, not necessarily all new since the previous public experimental build.

## Testing and installation

Compatibility: Windows x64 · HellForge SDK 17 · game build 25480438. For authorized local/offline sessions only.

Both supplied build reports record passing host tests, Windows compilation, Windows I/O smoke tests, Windows icon regression, stable-profile compilation and asset validation. Both reports mark in-game testing as not run. Prior gameplay issues should not be assumed resolved without explicit confirmation. Submit reproducible issues only through authorized channels, with personal information removed.

Once the player ZIP is attached to a prerelease, install it through HellForge's Mods > Add mods menu without extracting it. Back up presets and retain the stable 0.9.2 package for rollback.

## Verified player packages (upload pending)

| Candidate | Build UTC | Size (bytes) | SHA-256 |
| --- | --- | ---: | --- |
| `HellForge-Expansion-0.9.4-experimental-ae13ffa26953.zip` | 2026-12-10 00:11:55 | 7,042,270 | `b9c685eb225d9f20908d6cd62d68c6c5d3697fd8e11b766806d7924bc2609ccd` |
| `HellForge-Expansion-0.9.4-experimental-25742e8f8993.zip` | 2026-12-09 23:23:02 | 7,039,851 | `5e298d661a4a9837080b9ac9d88243ad29397dd40be61a03d65e19b9f61c9b26` |

Both internal manifests report version 0.9.4. The first row is the newer candidate.

<div align="center">

<img src="branding/hfe-emblem.webp" alt="HellForge Expansion emblem" width="340">

# HellForge Expansion


Independent in-game customization for local/offline HellForge sessions.

[![Download HFE 0.9.4](https://img.shields.io/badge/DOWNLOAD-HFE_0.9.4-C62828?style=for-the-badge&logo=github)](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/releases/download/v0.9.4/HellForge-Expansion-0.9.4.zip)

[All builds](#build-version-list) · [Release notes](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/releases/tag/v0.9.4) · [Installation](docs/INSTALLATION.md) · [Features](docs/FEATURES.md) · [Developers](docs/DEVELOPERS.md) · [Community](docs/COMMUNITY.md) · [Support](SUPPORT.md)

</div>

---

## Build version list

Published player builds are listed in descending version order. 0.9.4 is the newest public prerelease; 0.9.2 remains the stable rollback build.

| Version | Channel | Availability | Player ZIP | Release notes |
| :--- | :--- | :--- | :--- | :--- |
| **0.9.4** | Public prerelease | Published | [Download ZIP](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/releases/download/v0.9.4/HellForge-Expansion-0.9.4.zip) | [Release notes](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/releases/tag/v0.9.4) |
| **0.9.3** | Experimental | Published | [Download ZIP](https://github.com/SpartanGamesDoesRandomThings/0/releases/download/v0.9.3-experimental.1/HellForge-Expansion-0.9.3-experimental-bd45ef52d0c8.zip) | [Release notes](https://github.com/SpartanGamesDoesRandomThings/0/releases/tag/v0.9.3-experimental.1) |
| **0.9.2** | Stable — rollback | Published | [Download ZIP](https://github.com/SpartanGamesDoesRandomThings/0/releases/download/v0.9.2/HellForge-Expansion-0.9.2.zip) | [Release notes](https://github.com/SpartanGamesDoesRandomThings/0/releases/tag/v0.9.2) |

**Latest stable: 0.9.2.** Windows x64 · HellForge SDK 17 · supported game build 25480438. The original owner-tested package (6.71 MB) is published unchanged; automated host tests passed. Not every in-game configuration has been tested.

**Newest public prerelease: 0.9.4.** Built from main commit `8055fa079dd7`; Linux and Windows CI, both DLL profiles and package validation passed. Includes opt-in diagnostics, expanded armor effects, preset library and shortcuts, interface improvements, new arcade content and expanded catalog mappings. [Full changes](docs/RELEASE-0.9.4.md). Download the player ZIP directly into HellForge without extracting it.

Experimental builds can contain bugs or incomplete features. Keep the stable ZIP and back up your presets before switching. Download the attached player ZIP, not GitHub's automatically generated source archives.

[All published releases](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/releases) · [Verify your download](docs/VERIFY_DOWNLOAD.md) · [Changelog](CHANGELOG.md)

The older published 0.9.2 and 0.9.3 downloads remain available in the former public repository; 0.9.4 is hosted here. [Existing releases](https://github.com/SpartanGamesDoesRandomThings/0/releases).

## What is HFE?

HFE provides a dedicated F7 interface for customization in authorized local/offline HellForge sessions. Active development targets the native HellForge mod loader. The retired standalone Windows application (0.8.0) is a historical milestone, not a current download. Stable and experimental builds are maintained separately.

| Area | Highlights |
| :--- | :--- |
| Equipment | Organized controls for supported equipment fields |
| Gameplay | Supported local gameplay customization |
| Interface | Global search, keyboard navigation, customizable appearance and audio |
| Presets | Import, export and restore configurations |
| Camera | Configurable on-foot first-person view |

[Explore features and limitations](docs/FEATURES.md)

## Quick start

1. Install a compatible version of [HellForge](https://github.com/SkyeShade/HellForge).
2. Download the HFE player ZIP from Releases.
3. In HellForge, open **Mods > Add mods** and select the ZIP without extracting it.
4. Enable HFE, start a local session and press **F7**.

[Full installation and controls guide](docs/INSTALLATION.md)

## Player resources

| Need help with… | Start here |
| :--- | :--- |
| Installing, updating or rolling back | [Installation](docs/INSTALLATION.md) |
| Download integrity | [Download verification](docs/VERIFY_DOWNLOAD.md) |
| A problem with HFE | [Troubleshooting](docs/TROUBLESHOOTING.md) |
| Common questions | [FAQ](docs/FAQ.md) |
| Reporting a problem | [Support policy](SUPPORT.md) |

## For mod developers

Building weapons, stratagems, backports or other HellForge content? HFE is developing automatic discovery and optional author-provided metadata to help compatible content appear in the editor without per-mod integration patches.

**Developer preview — not included in stable 0.9.2.** Read the public integration contract, example metadata and current limitations. Feedback is welcome before the format is finalized.

[Developer hub](docs/DEVELOPERS.md) · [Integration guide](docs/MOD_INTEGRATION.md) · [Metadata schema](developer/hfe-content.schema.json)

## Community and repository access

This repository is intended for public reading, research and official downloads. Official development, pull requests and issue submissions are reserved for authorized maintainers and collaborators. Public contributions are not solicited. For troubleshooting and authorized feedback guidance, see the [community guide](docs/COMMUNITY.md) and [support policy](SUPPORT.md).

## About this repository

This is the official public home for HellForge Expansion, including approved releases, player support, developer documentation and the transition to public development. Reviewed source will be published incrementally. Stable player packages and clearly labeled experimental prereleases are tracked here; the former public repository hosts existing downloads during the transition.

Please read the [source and research policy](SOURCE-POLICY.md) before reusing HFE material. Research and personal modifications are welcome; third-party licenses and existing grants remain in force. Official development and pull requests are reserved for authorized collaborators. Public issue submissions are not solicited; repository settings determine technical access. Only maintainers can approve official branch changes and releases.

HFE is an independent community project, inspired by [SHODAN Stat Editor](https://github.com/SHODAN-HORAI/SHODAN-Stat-Editor) and built for [HellForge](https://github.com/SkyeShade/HellForge). Thanks to their developers and the wider community. [Credits and acknowledgments](docs/CREDITS.md).

**Local/offline use only.** Not intended for official live game services. Not affiliated with or endorsed by HellForge, SHODAN, Arrowhead or Sony.

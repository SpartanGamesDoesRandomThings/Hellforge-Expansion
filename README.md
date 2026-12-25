<div align="center">

<img src="branding/hfe-emblem.webp" alt="HellForge Expansion emblem" width="340">

# HellForge Expansion


Independent in-game customization for local/offline HellForge sessions.

[![Download HFE 0.9.4](https://img.shields.io/badge/DOWNLOAD-HFE_0.9.4-C62828?style=for-the-badge&logo=github)](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/releases/download/v0.9.4/HellForge-Expansion-0.9.4.zip)

[![Download HFE 0.9.5 Experimental](https://img.shields.io/badge/EXPERIMENTAL-0.9.5-E58A21?style=for-the-badge&logo=github)](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/releases/download/v0.9.5-experimental/HellForge-Expansion-0.9.5-experimental-c0ed025d383f.zip)

[All builds](#build-version-list) · [Release notes](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/releases/tag/v0.9.4) · [Installation](docs/INSTALLATION.md) · [Features](docs/FEATURES.md) · [Developers](docs/DEVELOPERS.md) · [Community](docs/COMMUNITY.md) · [Support](SUPPORT.md)

</div>

---

## Build version list

The **0.9.5 Experimental** download now includes the native ammo wheel, expanded SHODAN imports and diagnostic fixes.

**0.9.4 remains the latest official release and recommended default.** [0.9.5 Experimental](#multiplayer--co-op-test-build) is an optional build for testing.

| Version | Channel | Availability | Player ZIP | Release notes |
| :--- | :--- | :--- | :--- | :--- |
| **0.9.4** | Release | Published | [Download ZIP](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/releases/download/v0.9.4/HellForge-Expansion-0.9.4.zip) | [Release notes](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/releases/tag/v0.9.4) |
| **0.9.5 Experimental** | Experimental | Published | [Download ZIP](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/releases/download/v0.9.5-experimental/HellForge-Expansion-0.9.5-experimental-c0ed025d383f.zip) | [Release notes](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/releases/tag/v0.9.5-experimental) |
| **0.9.3** | Experimental | Published | [Download ZIP](https://github.com/SpartanGamesDoesRandomThings/0/releases/download/v0.9.3-experimental.1/HellForge-Expansion-0.9.3-experimental-bd45ef52d0c8.zip) | [Release notes](https://github.com/SpartanGamesDoesRandomThings/0/releases/tag/v0.9.3-experimental.1) |
| **0.9.2** | Stable — rollback | Published | [Download ZIP](https://github.com/SpartanGamesDoesRandomThings/0/releases/download/v0.9.2/HellForge-Expansion-0.9.2.zip) | [Release notes](https://github.com/SpartanGamesDoesRandomThings/0/releases/tag/v0.9.2) |

## Multiplayer / Co-op test build

**0.9.5 Experimental — Windows x64 · December 25, 2026**

- In solo play, equip a weapon with extra rounds configured. Hold reload and use the weapon wheel to cycle through them.
- Import more SHODAN weapon, impact, expiry and heat settings.
- Diagnostics reduce disk flushing and warn when an export cannot refresh its snapshot.

This build retains the ship grip controls, sandbox storage fixes and experimental co-op support.

Intended for testing HFE in authorized HellForge co-op sessions, not official live game services. This candidate shares eligible HFE editor values through HellForge co-op and is intended to restore personal edits on leaving a session. Automated build and packaging checks passed; real-session multiplayer compatibility is still being evaluated. Back up presets before switching builds and use the same test build across participating clients.

[Download 0.9.5 Experimental](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/releases/download/v0.9.5-experimental/HellForge-Expansion-0.9.5-experimental-c0ed025d383f.zip) · [SHA-256](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/releases/download/v0.9.5-experimental/HellForge-Expansion-0.9.5-experimental-c0ed025d383f.zip.sha256) · [Build checks](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/actions/runs/51791638657) · [Source commit `c0ed025d383f`](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/commit/c0ed025d383f56f4518892edf7f2853ce868895c)

Select `HellForge-Expansion-0.9.5-experimental-c0ed025d383f.zip` directly in HellForge without extracting it. To return to the stable build, reinstall the official 0.9.4 ZIP above.

Player ZIP SHA-256: `e8c2907e4ea82eb95e43c9e5900d3a742c1520d09ecbe81bb74d949880909739`.

## 0.9.4 release changelog

Windows x64 · HellForge SDK 17 · Game build 25480438 · December 13, 2026

- **Settings → Update** now shows all 84 changes in one scrolling list. Use the mouse wheel or drag the scrollbar. The separate History tab is gone.
- **Interface** improvements keep section headings visible, make search boxes easier to read and show stock values only when they differ.
- **Presets** support keyboard, mouse and controller shortcuts, SHODAN imports and share codes. Switching presets clears leftover overrides.
- **Armor and gear** let you share individual effects between sets, tune sprint and slide separately and adjust Extra Armor beyond +2.
- **Fixes** improve reload timing, armor readouts, reset behavior and navigation.
- **Hidden arcade** opens when you click the HellForge logo or title. Rescue SEAF-Chan in Helldriver, try Pelican Extraction or pick from nine music tracks.
- **Diagnostics** starts off. Use Settings → Export logs to capture a session or export existing logs to Desktop.
- **Controls and limitations** — Hold reload in solo play. The column follows the vanilla weapon wheel. Cycle with the native ammo control or the free wheel direction shown beneath the column. Free-direction detection currently needs English action labels. First-person view is partially working. Ammo selection, field of view and Limb Health still have known limitations.

[Full changelog and known issues](docs/RELEASE-0.9.4.md) · [Source build `1065010a469c`](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/commit/1065010a469cd5fa40c9a7be770b46d746c81016) · [Build checks](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/actions/runs/49113846056)

If you already installed 0.9.4, download the updated player ZIP above. Back up your presets, select the ZIP directly in HellForge and choose **Replace** when prompted.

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

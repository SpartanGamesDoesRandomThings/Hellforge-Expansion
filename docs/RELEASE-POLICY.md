# Release policy
- main: owner-tested stable native baseline; 0.9.2 is the initial target.
- develop: 0.9.3 untested candidate, separate from stable.
- dev-studio: experimental independent developer tool (0.7.9 historical baseline).
- archive: historical source and release references, including 0.8.0 standalone and 0.7.x native visual reference.
- feature/*: focused development branches.
Branches may initially contain documentation only; verify source import before describing a branch as a complete build. Do not merge untested candidates into main. No public release or change to repository visibility without owner direction. Keep original archive hashes, license notices and credits. Studio stays out of normal player packages. Use authorized local/offline sessions only.

## Owner release decision — December 7, 2026
Only native HFE 0.9.2 is authorized for a stable release at this time. Use the original tested player ZIP, not a rebuild. All other versions, including native 0.9.3 and Dev Studio, remain unreleased until the owner explicitly approves. The standalone 0.8.0 application and its source remain private historical reference; do not publish them, or make the archive repository public. Any future collaboration or sharing of standalone work with the HellForge team requires a separate owner decision. If public distribution of HFE is later requested, use a separate clean distribution repository or other approved channel rather than exposing the current private development repository and its archive branch.

## Public distribution repository
The approved player-only v0.9.2 release is published at https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion-Public-Releases/releases/tag/v0.9.2. Keep public documentation, stable player packages and community issue reports there. Never mirror private development branches, archives, source snapshots or Studio into that repository automatically. Future releases require explicit approval and review of applicable licensing, notices and any corresponding-source obligations. Verify the exact player artifact checksum before publishing. Keep any future cross-repository publishing credentials scoped to the public distribution repository and stored in the private repository's secrets, never in mod files. The public homepage and issue tracker are separate from internal engineering work.

## Future diagnostic profiles
Every future development build must default to detailed session capture, every future stable build to refined baseline capture. Both log through HellForge, preserve a periodic recovery ZIP within the SDK session log directory, and mirror manual Downloads exports there. CI validates both compile profiles; no new stable release without owner gameplay approval. The already approved original 0.9.2 ZIP is unchanged. See [HFE session capture](HFE-SESSION-CAPTURE.md).

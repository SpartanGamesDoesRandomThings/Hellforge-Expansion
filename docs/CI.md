# Public CI

`main` is the release baseline; `testing` is the active development branch. The Native host tests workflow runs on trusted main pushes and manual dispatch, using the existing Linux/Windows checks and pinned toolchain. Runtime data is restored and verified before the full host suite. The `full_validation` manual option controls Windows compatibility and both DLL profiles; use full validation for candidates. The retained source-only runner is supplementary and is not a substitute for full validation.

Successful main pushes and manual main builds upload the verified experimental player ZIP, SHA-256 checksums and build report as `HFE-windows-experimental-*`, plus the matching source and player bundle as `HFE-development-source-*`. Download the player ZIP from the Actions run's Artifacts section (extract the outer artifact wrapper first). Artifacts are retained for seven days; no routine build automatically publishes or promotes stable releases. Historical preservation and stable-release workflows depended on archive-only refs and are preserved in commit history, not activated on main. No private raw session files or unreviewed third-party patches are promoted into the main tree. CI success is not in-game validation.

See [development pipeline](DEVELOPMENT_PIPELINE.md), [public baseline](PUBLIC-BASELINE.md), and [CI lessons](CI-LESSONS.md).


## Arcade branch • 2026-12-13

Trusted arcade-extraction pushes also run full validation and upload an isolated HFE-arcade-extraction-windows candidate. No release or promotion.

## Preset library branch • 2026-12-13

Pushes to `feature/preset-library` run the full host and Windows checks and upload an isolated HFE-preset-library-windows candidate for seven days. This does not publish a release.

## Public 0.9.4 release (owner-approved)
The initial 0.9.4 build used a one-time workflow that verified the exact successful main run `49101589480`, original SHA-256, ZIP structure and compiled DLL, then attached the inner player ZIP directly to [v0.9.4](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/releases/tag/v0.9.4). Publication run: [49109639064](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/actions/runs/49109639064). The one-time workflow is retired; future release publication requires explicit approval. No automatic stable promotion.

### December 13, 2026 — Full release

[Publication run 49114943707](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/actions/runs/49114943707) updated v0.9.4 to main commit `1065010a469cd5fa40c9a7be770b46d746c81016` from [validated build 49113846056](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/actions/runs/49113846056). It replaced the ZIP, checksums and build report at the existing URLs and verified the published bytes. The tag identifies the exact source build. Only documentation and release automation changed afterwards. The one-time publishing workflow has been removed.

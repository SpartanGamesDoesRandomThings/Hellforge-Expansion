# Public CI

`main` is the sole active development branch. The Native host tests workflow runs on trusted main pushes and manual dispatch, using the existing Linux/Windows checks and pinned toolchain. Runtime data is restored and verified before the full host suite. The `full_validation` manual option controls Windows compatibility and both DLL profiles; use full validation for candidates. The retained source-only runner is supplementary and is not a substitute for full validation.

Successful development builds may produce experimental CI artifacts; no workflow automatically publishes or promotes stable releases. Historical preservation and stable-release workflows depended on archive-only refs and are preserved in commit history, not activated on main. No private raw session files or unreviewed third-party patches are promoted into the main tree. CI success is not in-game validation.

See [development pipeline](DEVELOPMENT_PIPELINE.md), [public baseline](PUBLIC-BASELINE.md), and [CI lessons](CI-LESSONS.md).

# HFE development rules
- Current product is the independent native HellForge mod for authorized local/offline sessions. Do not reintroduce the standalone launcher or make the stock F8 editor a dependency. No official online service or anti-cheat interference.
- Owner-confirmed stable: native 0.9.2. Native 0.9.3 is untested; never label it stable until the owner tests it. Standalone 0.8.0 is the last tested executable milestone, historical only. Native 0.7.9 is a tested but imperfect visual reference.
- Preserve source, assets, licenses, credits, settings, and existing functionality. Prefer incremental changes on a development branch; document any feature removal and obtain owner approval for major architectural changes.
- Restore the richer 0.7.x icon presentation selectively, without replacing 0.9.x menu hierarchy, first-person view (FPV), search, or tuning functionality. Compare actual assets, mappings and render paths; do not infer that copying an icon pack is sufficient.
- HFE Dev Studio 0.7.9 is experimental, not a runtime dependency. Keep a separate package and opt-in developer workflow; never include Studio in normal player distribution. Do not assume 0.9.x compatibility. Preserve layout exports and test before claiming live editing is supported.
- Maintain red/black/white branding using owner-supplied emblem; preserve translucent menu, readable contrast and clean section hierarchy. Respect the original art and credits.
- Run existing host tests and asset validation before packaging. Report test commands/results and distinguish compile checks from actual in-game tests. No automated stable promotion.
- Use GitHub issues for regressions and milestones. Keep changelog and project status current; do not claim recovered files are uploaded until verified.

## Mandatory Windows-first CI and development policy
- Read [docs/DEVELOPMENT_PIPELINE.md](docs/DEVELOPMENT_PIPELINE.md) before implementing changes. Windows x64 is the deployment target; Linux agent checks are supplementary.
- Establish native Windows GitHub Actions builds and regression checks after source import. Automatically package successful development commits as experimental artifacts; stable promotion always requires owner gameplay approval.
- Record verified platform differences and bug prevention rules in the repository. Report Windows compilation, automated tests and in-game verification separately. Never assume a passing build means gameplay works.
- Use Shodan's automated build/update-channel approach as an infrastructure reference, not evidence of AI-authored commits. Keep Studio separate and preserve rollback points.

## Mandatory session diagnostics
- Every future HFE development build must include detailed local session diagnostics by default (`HFE_DEV_CAPTURE=1`); every future stable build must retain the refined baseline profile (`HFE_DEV_CAPTURE=0`). Never remove diagnostics to fix a build. Preserve SDK session logging, periodic crash-recovery ZIP and byte-identical manual session/Downloads exports. Keep collection bounded, local-only and raw external log content opt-in. See [docs/HFE-SESSION-CAPTURE.md](docs/HFE-SESSION-CAPTURE.md). Validate both profiles in CI and actual session retention in gameplay before stable promotion.

## Public development baseline (2026-12-10)
- `develop` in Hellforge-Expansion is the active starting baseline; the private Historical Archives repository is a reference for selective, reviewed future imports, not an automatic synchronization target. Do not overwrite public work merely because archives advance.
- Read docs/CI-LESSONS.md. Investigate the first causal failure, document the evidence and prevention, and rerun the unchanged tests; no repetitive blind retry or skipped-check claims.
- Evaluate LuaJIT, Lua, SDK interfaces and other relevant technologies alongside C++ when warranted. Preserve existing UI, mappings, settings and behavior; record research, provenance and alternatives. No official online service or anti-cheat interference.
- Run `python native/tools/restore-runtime-data.py` before builds. Recovered data chunks retain exact archived byte identities; regenerate manifest and parts together for intentional mapping changes. Do not commit stale DLLs or private logs/personal information. Standard hosted public CI runs on develop pushes; experimental artifacts only; stable promotion needs owner gameplay approval.

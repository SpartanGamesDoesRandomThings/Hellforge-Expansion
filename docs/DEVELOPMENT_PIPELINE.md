# HFE development pipeline and Windows compatibility standard

Status: approved development direction, 2026-12-07. The December integration workflow builds and checks both native diagnostic profiles on Windows x64 and packages the development profile. The Actions run for each commit records its results.

## Development model
- HFE targets Windows x64 and the native HellForge loader for authorized local/offline sessions only. Linux is an agent development host, not the deployment target. No online service or anti-cheat interference.
- Preserve native 0.9.2 as owner-confirmed stable; 0.9.3 remains untested. Recover useful 0.7.x features selectively. Keep Dev Studio separate from live HFE.
- Work in small reviewable changes on development/feature branches; protect main where supported. Use pull requests, preserve history and rollback points. Do not regenerate the entire mod for small changes.
- Agents must read AGENTS.md and this document before editing. Record architecture, dependencies, test commands and verified platform behavior in the repository rather than relying on chat history.

## Windows-first engineering
- Inspect actual source, loader SDK, compiler, target ABI, dependencies and packaging before choosing build commands. Pin toolchain/dependency versions. Use native Windows x64 compilation on GitHub Actions (windows-2025 or another explicitly supported runner); Linux checks are supplementary.
- Centralize platform-specific behavior where appropriate. Do not assume that POSIX behavior transfers to Win32. Check drive letters, separators, UNC paths, spaces, Unicode, working directories, case-insensitive file lookup, file locking, atomic replacement, permissions, CRLF/encoding, environment variables and shell quoting.
- Validate DLL architecture, exports, calling conventions, runtime dependencies and loader compatibility. Use Windows-specific APIs only through appropriate interfaces. Test input, graphics and lifecycle behavior using mocks where feasible; real game integration requires owner testing.
- Maintain a compatibility incident log: symptom, affected versions, reproduction, confirmed root cause, fix, regression test and future agent rule. Clearly distinguish hypotheses from verified findings.

## CI and automated development builds
1. Agent implements a scoped change, runs available local tests and commits to a development branch.
2. GitHub Actions triggers on pushes and pull requests; checks out source, installs pinned dependencies, compiles the Windows target, runs host/unit/integration tests and validates assets and package layout.
3. Failed checks block promotion. Agents with appropriate permissions inspect CI logs, correct the cause and rerun. Never conceal failures or claim unexecuted tests passed.
4. Successful trusted development commits produce downloadable versioned artifacts, with commit SHA, build date, changelog, checksum, test results and target compatibility. Retain prior artifacts for rollback subject to retention limits.
5. Owner downloads a candidate and tests actual authorized local gameplay. Stable release requires explicit owner approval and passing required checks.
- Add manual workflow dispatch for rebuilds. Use least-privilege workflow permissions, avoid exposing secrets to untrusted pull requests, and pin third-party actions. Do not auto-merge or auto-promote stable releases.
- Repository is private: review Actions quotas, artifact retention and costs before enabling frequent builds. GitHub-hosted Windows runners cannot substitute for a gaming PC or actual game testing.
- Codex may use GitHub CI results when authorized; automatic agent-driven fixes/commits are a separate opt-in integration, not an assumed capability.

## Regression gates
Implement tests as source becomes available: preset creation/deletion/rename/migration and no unexpected defaults; reset/default restoration; configuration persistence; duplicate identifiers; icon/asset references; search correctness; Dev Studio export/import round trips; package dependency/layout checks; preservation of existing features. Camera behavior, in-game rendering, loader integration and performance require appropriate runtime verification. Record each check as passed, failed, skipped or not implemented.

## Distribution channels
- Stable: owner-tested and approved native releases only.
- Experimental: automatically built successful development commits, clearly marked untested in-game unless verified.
- Dev Studio: separately packaged opt-in development tool, never a normal player dependency. Export versioned, validated configuration/layout changes to reviewable repository files; no automatic modification of stable code.
- Future optional updater: check GitHub for channel-specific versions; show changelog and provenance; require user approval to install; verify integrity and support rollback. Never silently replace stable with experimental.

## Reference and implementation milestones
Shodan Stat Editor is an infrastructure reference as well as a UI reference: https://github.com/SHODAN-HORAI/SHODAN-Stat-Editor/actions . Study its commit-triggered builds and release/update channels; do not assume its commits were AI-authored or copy code without checking licenses.
- [ ] Import and verify native source and dependencies.
- [ ] Establish reproducible Windows build commands and test fixtures.
- [ ] Add Windows CI workflow and artifact packaging.
- [ ] Require regression checks before promotion.
- [ ] Implement optional channel updates and separate Studio export workflow.
- [ ] Verify actual game behavior with owner and record results.

## Required diagnostic regression gate
Compile both `HFE_DEV_CAPTURE=1` (development) and `HFE_DEV_CAPTURE=0` (stable/refined). Experimental artifacts must use the development profile independently of `HFE_RELEASE_UI`. Validate local session checkpoints, bounded loader log snapshots, crash-recovery ZIP, byte-identical dual export and independent write failure handling. In-game HellForge retention and performance remain owner validation gates. See [session capture](HFE-SESSION-CAPTURE.md).

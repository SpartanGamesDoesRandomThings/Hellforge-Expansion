# HFE Dev Studio and repository-first development

Status: proposed architecture, not yet implemented. Owner-confirmed 0.9.2 remains stable; 0.9.3 is untested. Dev Studio 0.7.9 is experimental. All development is for authorized local/offline HellForge sessions.

## Existing foundation (verified in recovered archives)
- Open F7 then F9. The Studio 0.7.9 documentation describes arranging tabs, columns, item rows, sections and tuner rows; resizing relative widths; geometry and appearance editing; layer inspection; and undo/redo.
- Save writes `expansion-dev-design-v4.txt` to session settings and Downloads. Runtime reads `assets/expansion-design.txt`. The native 0.9.2 development archive includes the HFE_DESIGN_4 format, dev_design.inc and host tests. Compatibility in-game is unverified.
- Studio includes `tools/publish_layout.py`, which replaces the design asset in a runtime ZIP while preserving the compiled DLL. The runtime player package ships without Studio.

## Target architecture
1. Runtime: small stable C++ engine; typed registries for controls, assets, categories, supported actions and layouts. Keep stable semantic IDs independent of display text and tab placement. No arbitrary scripts or code execution in imported designs.
2. Studio: independent developer-only editor; extend the existing F9 interface rather than starting over. Component tree, property inspector, search, drag/drop, undo/redo, preview, compare, save/revert and validation.
3. Data-driven editable project files: theme tokens, tab/section order, item assignments, icon references and fallback, labels/help text, existing control types and bindings, safe display/default metadata, preset presentation and sound choices. Keep layout, per-user settings, and authored defaults distinct. Native behavior, SDK calls and new control/action implementations stay in reviewed source code.
4. Export: save a versioned design bundle with base commit, target runtime version, schema version, timestamp, changed stable IDs and diffs. Keep the original HFE_DESIGN_4 import/migration path; no lossy migration. Reject unknown action IDs, invalid ranges, missing assets, duplicate IDs and incompatible schema versions. Preserve original design backup.
5. Local publisher: separate desktop helper/CLI outside the game process using normal GitHub authentication (Git Credential Manager or GitHub CLI). Never embed a token or repository secret inside a mod/DLL/export. Show changed files and branch; require owner approval to publish. Commit to a studio-design/* branch and open a PR against develop. Never force push, overwrite existing unrelated edits, or publish directly to main. Detect stale base commits and offer a merge/diff; do not silently overwrite.
6. GitHub Actions: run validation and existing host tests for changes; on purely data/asset changes package a known compatible DLL and new validated assets, recording exact source commit, asset hashes and DLL hash. Native code changes require compilation and host tests with a pinned toolchain. Produce a downloadable candidate ZIP with changelog and checksum; no automatic stable promotion. Test a local candidate in HellForge before owner approval.
7. Coding agents read AGENTS.md, PROJECT-STATE.md, issue and current branch source. Edit targeted files, review diffs, commit, and inspect CI results. No need to reconstruct a project per conversation.

## Suggested milestones
- A: import exact 0.9.2/0.9.3/0.7.9 snapshots and verify host checks; retain original archives.
- B: verify Studio compatibility and lossless HFE_DESIGN_4 round trip; add stable ID registry and export validation.
- C: expand visual and structural editing, including restore of 0.7.x icon rendering while retaining 0.9.x layout and FPV.
- D: add editable metadata and typed existing-control bindings. Separate authored defaults from player saves; prevent arbitrary executable code or unsupported action wiring.
- E: implement local publisher and branch/PR workflow; CI data-only packages versus native builds. Add offline preview and rollback; no credentials in game.
- F: owner validates Studio and packaged candidates; promote tested releases only.

## Acceptance criteria
- Save/export/import is lossless and reversible. Layout-only change does not alter native DLL hash. Exported design can be reproduced by a Git commit and packaged on CI.
- Studio is optional and absent from player ZIP. Existing controls, search, organization, FPV and supported functionality are retained.
- Local publisher uses the user's explicit authenticated session; no secret in source, logs, or output. PR shows exact changes and validation results.
- Unsupported edits are rejected clearly, not silently ignored. Code changes are reviewed and built; no claims of runtime success without in-game testing.

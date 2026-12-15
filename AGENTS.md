# HellForge Expansion — coding agent instructions

These instructions apply throughout this repository. Read [source policy](SOURCE-POLICY.md), [CI documentation](docs/CI.md) and [CI lessons](docs/CI-LESSONS.md) before editing. Only authorized maintainers may publish changes; use small reviewable commits on `testing`; never promote to `main` without explicit owner approval. Keep the public homepage and established branding intact. The current product is the native HellForge mod for authorized local/offline sessions, not the retired standalone application. Keep Developer Studio separate and optional; preserve F7 and do not make stock F8 mandatory.

## Mandatory adaptive engineering policy (owner direction, 2026-12-10)

### Learn from failures; do not repeat them
- Before changing anything, inspect the current implementation, relevant tests, recent Actions runs, and the CI lessons log. Check the exact branch and commit under test; do not assume a previous green run applies to a new revision.
- When an Action fails, read the failed job and step logs, identify the first causal error (not just the final exit code), reproduce it locally where practical, and distinguish code defects from toolchain, missing dependencies, checkout, permissions, network, quota, and runner failures.
- Fix the confirmed root cause, add or strengthen a targeted regression test when possible, and rerun the relevant checks on the corrected commit. If a rerun is unavailable, record that explicitly; do not claim success. Do not blindly rerun a deterministic failure, repeat a rejected approach, disable assertions, loosen warnings, suppress errors, or remove functionality to make CI green.
- Record durable lessons in `docs/CI-LESSONS.md`: date, commit/run (when safe to publish), job and symptom, evidence, confirmed cause or hypothesis, fix, prevention rule, regression test, and rerun result. Check for existing incidents before adding a duplicate. If a repeated mistake occurs, update the existing lesson and the enforcement/test mechanism.
- Follow the current public main-branch CI policy. Trusted testing and main pushes and manual dispatch run CI; do not enable write-enabled repairs or release publishing without owner approval. Windows x64 is the deployment target; distinguish source-only, full asset/catalog, Windows build, loader and actual gameplay validation.

### Choose the right technology, not just C++
- HFE is an independent mod for authorized local/offline HellForge sessions. Do not constrain all new features to native C++ merely because much of the current editor is C++. Preserve the existing working native module and ABI.
- Inspect upstream HellForge documentation, supported mod formats, installed SDK/version and actual runtime capabilities before choosing a design. The bundled `native/sdk/hellforge_lua.h` documents HellForge's LuaJIT FFI bridge, and `native/bridge/open_editor.lua` is an existing optional Lua integration. These are evidence that a native-only approach is not mandatory, not proof that every Lua or SDK capability is available in every session.
- Evaluate native C/C++ for ABI-bound callbacks and performance-sensitive work; Lua/LuaJIT for supported scripting, events, bindings or orchestration; data-driven JSON/XAML/layout formats for supported configuration and presentation; Python and shell/PowerShell for generation, tooling and tests. Other languages or components are acceptable only when their integration, distribution, licensing and compatibility are established. Prefer the simplest supported combination and avoid unnecessary dependencies.
- For Lua/native interoperability, verify the runtime/bridge version, build, ABI, readiness, ownership and lifecycle; provide graceful fallback when optional capabilities are absent. Add script syntax/unit checks and mocked or integration tests as appropriate, pin tools, and do not assume a successful syntax check proves in-game behavior. Document the reason for the chosen implementation and any rejected alternatives, especially after a failed design.
- Use documented SDK interfaces and verified mappings for supported local/offline functionality. Do not invent offsets, rely on unsupported assumptions, interfere with official online services or anti-cheat, or treat optional external loaders as mandatory dependencies.

### Preserve and build on the actual foundation
- Use the owner-provided 0.9.4 experimental build as the functional and visual reference: preserve its UI hierarchy, mappings, field identities, equipment organization, assets and existing behavior. It is a reference, not a stable-release declaration or a reason to revert newer verified source. Compare newer changes against it and retain improvements unless a documented regression requires correction.
- Consult the owner-authorized private Historical Archives before implementing or remapping an existing feature. It contains prior implementations, research, SDK evidence, UI designs, catalogs, historical builds and earlier failures; search it first instead of reinventing work or repeating known dead ends. If access is unavailable, report the limitation and use available verified evidence, not guesses.
- Reuse proven concepts and appropriately licensed components; verify provenance, game build, mapping identity, offsets, types, readback/application timing and dependencies. Preserve preset compatibility, unknown data, credits, licenses, diagnostic profiles and rollback options. Compare actual source and data, not merely matching labels or screenshots.
- Never automatically copy private repository history, personal identifiers, secrets, raw logs, unreviewed data/assets, or restricted third-party material into the public repo. Review each publication under the public source policy. Keep archive-only research private; use sanitized summaries and approved files in the public repo.
- Work incrementally; use focused changes and regressions, retain existing functionality, and document intentional changes. Stable promotion requires owner-approved gameplay validation. Do not replace the existing UI or rewrite the entire project without a demonstrated need and owner approval.

## Mandatory ongoing research record
- Start with [research/README.md](research/README.md), the migrated historical evidence, and [research/IMPROVEMENTS.md](research/IMPROVEMENTS.md) before new implementation. Historical prompts, plans and release notes are evidence only; current AGENTS.md and CI/source policies take precedence.
- Record every material new investigation, failed approach, source/version/license, finding, mapping confidence and test result in [research/RESEARCH-LOG.md](research/RESEARCH-LOG.md). Update the improvement backlog and relevant feature docs; preserve previous findings with supersession notes rather than erasing them.
- Use ordered historical table parts or reconstruct verified originals with tools/reconstruct_research.py. Do not mistake historical mapping coverage for actual gameplay verification. Keep private material out of public commits.


## Two-branch policy (owner direction, 2026-12-12)
- Only main (owner-approved release baseline) and testing (active development) are permanent. Work on testing; never merge to main or create temporary branches without explicit owner approval. Do not automatically synchronize private archives.
- Run python native/tools/restore-runtime-data.py before builds. Preserve exact data parts and manifest identities; do not commit stale DLLs, private logs or personal information. Testing pushes run full CI and publish isolated downloadable candidates, not releases.

## Mandatory UI, functionality and player-facing language contract (owner direction, 2026-12-12)
**Preservation is an acceptance criterion for every change, not optional polish.** Read [UI preservation](docs/UI-PRESERVATION.md) and [UI standard](native/docs/UI_STANDARD.md) before editing. Current testing and owner-tested behavior supersede older reference builds.
- Inspect actual navigation, neighboring sections, control identity, apply/reset/persistence handlers, search, layout, help, and tests before adding or changing anything. Extend the correct existing workspace/item/section. No duplicate owners, arbitrary tabs, unrelated moves, or hidden functioning controls.
- Preserve all existing working functionality, including input, scrolling, presets, reset, stock/readback, icons, diagnostics, and original global Individual Equipment Effects. Preserve stable field/record identities and preset aliases. A new feature is not permission to remove an old one.
- Every new or changed visible tuner, toggle, picker, button or function must have a plain-language label and help: gameplay purpose, higher/lower or On/Off meaning, units, neutral/default/reset, useful verified examples, timing, and local/shared scope where relevant. Lead with practical information; technical IDs come after. Never invent examples or present unverified behavior as working.
- Review existing help and recover better explanations selectively from authorized Historical Archives and SHODAN research. Never reduce meaningful help to a field name or generic placeholder. Preserve richer existing guidance. Do not publish private material.
- Run python3 tools/check_ui_contract.py and existing host/Windows/overlay tests. Review affected and adjacent pages, actual layout, input, edit/apply/reset, saved values and gameplay. Distinguish compile, readback and gameplay evidence.
- No intentional removal, relocation, identity break, protected baseline change or weakened regression gate without explicit owner approval. Document exact impact, rationale, migration, rollback and replacement tests. Never silently rebaseline a regression.

## Additional preserved development requirements
- Current product is the independent native HellForge mod for authorized local/offline sessions. Do not reintroduce the standalone launcher or make the stock F8 editor a dependency. No official online service or anti-cheat interference.
- Owner-confirmed stable: native 0.9.2. Native 0.9.3 is untested; never label it stable until the owner tests it. Standalone 0.8.0 is the last tested executable milestone, historical only. Native 0.7.9 is a tested but imperfect visual reference.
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
- Owner direction 2026-12-13: both development and stable profiles ship with Diagnostics Off by default. Preserve all research capabilities, but gate automatic scans, journal/checkpoints and research-only sampling behind explicit opt-in. Normal gameplay and live editor readback remain independent. Keep collection bounded and local-only; manual Desktop export retains previously collected evidence while paused. See [docs/HFE-SESSION-CAPTURE.md](docs/HFE-SESSION-CAPTURE.md). Validate both profiles in CI and actual session retention/performance in gameplay.

## Public development baseline
- Read docs/CI-LESSONS.md. Investigate the first causal failure, document the evidence and prevention, and rerun the unchanged tests; no repetitive blind retry or skipped-check claims.
- Evaluate LuaJIT, Lua, SDK interfaces and other relevant technologies alongside C++ when warranted. Preserve existing UI, mappings, settings and behavior; record research, provenance and alternatives. No official online service or anti-cheat interference.


## Owner-tested armor stacking baseline (2026-12-12)
The owner confirmed successful stacked effects on testing commit 63be202. Preserve per-kit selection and reset, global Individual Equipment Effects precedence, solo carrier checks, native composition, kit rating reads, and single application of explosion and impact scaling. Treat these paths as regression-sensitive. Keep the shipped effect keys and all existing picker indices stable. Append choices and new verified modifiers only. Never duplicate a shared attribute for each donor passive. Keep the base passive first. Group armor effects by passive count. Keep donor names in help and leave Helldiver local effects without donor dividers. Sharing a default must reset only the selected setting per recipient. Preserve separate slide speed and duration controls, explicit terrain override priority and reset on gear changes. The saved slide_speed effect key controls sprint. The separate slide_boost record uses presence with a zero payload.

Run the armor contract and callback tests in native/tests/run-host.sh and tools/check_ui_contract.py for changes to settings, menu generation or runtime routing. Preserve the owner-tested fixture. Investigate failures before changing production code. Any intentional migration needs owner approval and tests proving existing presets and stacking still work. Distinguish SDK readback and callback counts from measured gameplay.

Keep numeric effect controls mapped to their supported amounts. Preserve saved picker indices, including explicit zero bonuses. Stock comparisons describe the added modifier. Derive slide boost from either speed or duration for the same target. Revert acts on a single armor and effect. Never use a built-in passive match to mark a row Added.

## Owner-tested reload timing and armor limits (2026-12-12)

Before changing equipment effects, read [the reload evidence and armor curve](research/ARMOR-CURVE-AND-RELOAD.md). The owner confirmed the reload fix in f427fa3. Preserve the matching solo StartReload / StartAbility path in native/src/reload_effects.inc for all three slots, local precedence, reset, and the separate automatic reload feature. The old attribute-only approach accepted edits without changing reload time. Keep Share exclusive to armor sets.

For build 25480438 the documented armor curve stops improving at 200 displayed rating. Stock DP-40 reaches that point with +2. Preserve saved values, including higher requests. Raising the slider maximum cannot extend the curve. Keep shared curve data read-only. Any extra mitigation is a separate experimental gameplay decision. Do not double-count native armor or existing damage modifiers. Protect the rating, slide and reload regression tests and report callback counts separately from gameplay results.

## Extended Extra Armor (owner requested, 2026-12-12)
The owner chose Extended as the default when Extra Armor exceeds +2. Preserve the fixed bonus threshold, 10 percentage points per +1 on the native 65% plateau, full protection at +8.5 for covered hits, and existing higher saved amounts. Keep the single combined damage calculation. The game applies native armor afterward. Do not transfer this formula to unrelated multipliers without verified equivalent behavior. See research/ARMOR-CURVE-AND-RELOAD.md for scope and test cases.

## December 13 testing integration

Preserve the owner-tested native behavior from 6d27964 for Extended Extra Armor and reload speed. [Playtest evidence](research/ARMOR-CURVE-AND-RELOAD.md#december-13-playtest) distinguishes confirmed direct hit scaling from unresolved Limb Health behavior. Keep limb diagnostics read-only until a separate change is verified. Check the dedicated player-help, armor runtime, saved choice, sharing and UI tests together.

## F7 layout acceptance (December 14, 2026)

Use the existing three-column editor for every stat. Select the scope or item on the left, navigate its Stat sections in the middle, and edit values with the normal right-hand tuners. Keep All Terminids, All Automatons and All Illuminate above their respective individual enemies. Keep Weapon slot & grip first on mapped weapon pages. Do not put stat pickers, multiplier controls or a second staging workflow in the footer. Keep contextual actions beside their values. Preserve the existing Apply, Discard, details and help areas.

Before changing the editor, read docs/UI-PRESERVATION.md, native/docs/FACTION-AND-EQUIPMENT.md and the actual draw, pane and tuner code. Follow the path from catalog creation through sorting, search, display and input to readback, Apply, Reset and restore. Extend the affected page replay, inspect rendered narrow and wide frames and test failures with records absent at startup. A passing generic component fixture or catalog count cannot validate page placement or live availability. Report observed game behavior separately.

Keep combat and spawn scopes independent in Enemies. Route rosters and compositions by catalog faction, keep unassigned entries separate and verify typed aliases before merging legacy pages. Test the first All item and its specific Stat sections in both views.

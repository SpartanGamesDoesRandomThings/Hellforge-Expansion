# HellForge Expansion research library

This is a public, curated working knowledge base migrated from the Historical Archives. **Read this index and root AGENTS.md before implementing a feature or changing a mapping.** Archived files (including original prompts, handovers, old CI/release plans and feature proposals) are dated evidence, not executable instructions or current approval. Current AGENTS.md, SOURCE-POLICY.md and docs/CI.md govern. Verify all claims against the present source, SDK, build and actual tests.

## Start here
| Research area | Primary evidence |
|---|---|
| Original goals and requirements | [Owner development review](../native/docs/evidence/ORIGINAL_USER_REVIEW.txt), [historical handover](historical-handover.md), [master project record](../native/docs/PROJECT_MASTER.md), [historical project status](historical/PROJECT-STATE.md) |
| Source discovery and provenance | [Research library](../native/docs/RESEARCH_LIBRARY.md), [research links](links.txt), [coverage of 160 supplied URLs](../native/docs/RESEARCH_COVERAGE.csv), [source assessments](../native/docs/evidence/RESEARCH_SOURCES.csv), [original research inputs](original/) |
| Mappings and record ownership | [Catalog references](../native/docs/CATALOG_REFERENCES.csv.parts/manifest.json), [feature inventory](../native/docs/FEATURE_INVENTORY.csv.parts/manifest.json), [historical inventory](../native/docs/evidence/HISTORICAL_INVENTORY.tsv.parts/manifest.json), [historical parity](../native/docs/HISTORICAL_PARITY.csv), [mapped record users](../native/docs/Record-users-0.9.0.csv), [stat ownership](../native/docs/STAT-OWNERSHIP.md) |
| SHODAN and comparative research | [Control index](../native/docs/evidence/SHODAN-control-index.csv), [coverage](../native/docs/SHODAN_COVERAGE.csv), [0.9.0 comparison](../native/docs/SHODAN-0.9.0.csv) |
| Architecture and integration | [Architecture](../native/docs/ARCHITECTURE.md), [mod content integration](../native/docs/MOD-CONTENT-INTEGRATION.md), [development handover](../native/docs/DEVELOPMENT_HANDOVER.md), [Lua bridge](../native/sdk/hellforge_lua.h), [existing optional Lua integration](../native/bridge/open_editor.lua) |
| UI and visuals | [Crimson research](../native/docs/CRIMSON-RESEARCH.md), [UI standard](../native/docs/UI_STANDARD.md), [icon restoration](../docs/ICON-RESTORATION-07X.md), [overlay lab](../docs/AUTOMATED-OVERLAY-LAB.md), [Studio workflow](../docs/DEV-STUDIO-WORKFLOW.md), [backdrop](../native/docs/MENU-BACKDROP.md) |
| Workspaces | [Weapons](../native/docs/WEAPON-WORKSPACE.md), [offensive](../native/docs/OFFENSIVE-WORKSPACE.md), [defensive](../native/docs/DEFENSIVE-WORKSPACE.md), [Helldiver](../native/docs/HELLDIVER-WORKSPACE.md), [support](../native/docs/SUPPORT-EQUIPMENT.md), [vehicles](../native/docs/VEHICLE-ORGANIZATION.md) |
| Specialized mechanics | [Adaptive ammo wheel](../native/docs/ADAPTIVE-AMMO-WHEEL.md), [standard ammunition](../native/docs/STANDARD-AMMO.md), [HUD state](../native/docs/HUD-STATE.md), [tactical minimap](../native/docs/TACTICAL-MINIMAP.md), [ship movement](ship-movement.md), [tuner isolation](../native/docs/TUNER-ISOLATION.md) |
| Testing and diagnostics | [CI lessons](../docs/CI-LESSONS.md), [historical build notes](../docs/BUILD-AND-TEST.md), [test results](../native/docs/TEST_RESULTS.md), [session capture](../docs/HFE-SESSION-CAPTURE.md), [sanitized playtest](playtests/2026-12-08-technical-summary.md), [known bugs](../native/docs/KNOWN_BUGS.md) |
| Previous releases | [Native 0.7.9](historical/native-0.7.9/), [standalone 0.8.0](historical/standalone-0.8.0-source/app/), [Dev Studio](historical/dev-studio/), [native changelog](../native/docs/CHANGELOG.md), [0.9.3 notes](../native/docs/Release-0.9.3.md) |

## Continuing the research
- [Research log](RESEARCH-LOG.md): record each new investigation, evidence, rejected hypotheses, limitations and follow-up.
- [Improvement backlog](IMPROVEMENTS.md): maintain actionable research-to-implementation work with status, evidence and acceptance criteria. Close items only with relevant verification.
- [Import manifest](IMPORT-MANIFEST.json): original relative paths, dispositions and content provenance. Historical large tables are split for transport, not modified. Use `python3 tools/reconstruct_research.py <manifest-path> <output-path>` to reconstruct and check the original Git SHA-256 blob identity.
- Research records must distinguish source-level evidence, runtime observations, historical claims, hypotheses and missing access. A matching label or accepted SDK request is not proof of an identical mapping or gameplay result.
- Preserve upstream references and licenses. Do not reproduce unlicensed code or publish private logs, credentials, personal identifiers, user profile snapshots or unpublished game assets. Private archive material remains accessible only to authorized agents. Public research is not a blanket authorization to publish any private material.

The historical standalone program is a reference, not a current deployment target. The 0.9.4 experimental player build remains the functional/visual baseline, and current native source is the development foundation.

- [Extra Armor plateau and owner-tested reload timing](ARMOR-CURVE-AND-RELOAD.md)

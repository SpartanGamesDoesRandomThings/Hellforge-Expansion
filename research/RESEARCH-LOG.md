# Continuing research log

Append entries as research is performed. Keep dated findings even when an approach fails; mark superseded conclusions rather than erasing them. Do not treat the old source coverage as current verification without rechecking.

## 2026-12-10 — Knowledge base migration
- Historical technical findings, source assessments, feature inventories, owner requirements and prior implementation notes consolidated into the public research library. Earlier reports remain dated evidence.
- Upstream references include HellForge, HD2Runtime and SHODAN. The bundled Lua bridge header and existing optional Lua bridge are directly inspectable; runtime availability and version compatibility must still be confirmed for each proposed feature.
- Three large inventories split into ordered parts to accommodate transfer limits; preserve original bytes and provenance. Playtest evidence summarized without session and host identifiers.
- Follow-up: resolve outstanding runtime/asset dependencies, verify mappings and revisit the unresolved items in IMPROVEMENTS.md.

## New investigation template
### YYYY-MM-DD — Topic / feature / issue
- Objective and owner/community requirement:
- Existing research consulted (paths, previous incidents):
- Source URL, version/tag/commit, access date, license and provenance:
- Target game build, SDK/bridge version and relevant capabilities:
- Evidence and reproduction steps (sanitized):
- Confirmed findings and confidence; unresolved hypotheses:
- Alternatives tried, reasons they failed or were rejected:
- C/C++, Lua/LuaJIT, data-driven or other implementation options and chosen approach:
- Proposed improvement, risks and compatibility:
- Tests performed and exact results (source-only, full, Windows, gameplay):
- Next action / linked issue or change; status:

Never fabricate measurements or mark a test passed if it was skipped. Keep private identifiers and raw evidence outside public commits.

## 2026-12-10 — Historical recovery PR
Started branch-by-branch comparison and recovered the missing SHODAN text-preset transfer source and host fixture. See [archive recovery ledger](HISTORICAL-RECOVERY.md). Additional selectable ammunition is excluded. Current CI and runtime validation remain pending.

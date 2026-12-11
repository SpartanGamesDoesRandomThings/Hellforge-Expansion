# Automatic session diagnostics

Settings > Session logs has one optional control: Detailed research mode. Basic reporting is always on. HFE writes local structured data under the active SDK logs_folder/hfe-capture/<session>/, with checkpoints approximately every 10 seconds, on game-state changes and at normal unload.

- session-events.json: bounded event journal with fixed statuses and known mapping identities; unknown or custom labels are omitted.
- expansion-report.json: game build, SDK, aggregate counts, current mapped edits and sampling progress.
- With research enabled: discovery.json contains registered stock resource IDs and types; catalog-inventory.json plus catalog/categories/*.json contains the static built-in mapping inventory, including offsets, storage types and declared stock values.
- research-values.jsonl contains batches of typed observed values, SDK baseline provenance and declared stock. Up to 24 eligible scalar reads per second, prioritizing passives and Helldiver controls. It is a read-only sweep, not a memory dump. Unavailable values are recorded explicitly. The sweep is limited to solo ship/mission sessions; a report is not proof of gameplay effects.

No manual export, Downloads copy, raw loader log tails, user comments, custom mod names, paths, player/account identifiers, input capture or upload is part of this diagnostic workflow. Existing raw HellForge logs are not modified or sanitized; HFE does not copy them. Existing prior exports are not deleted. Research mode controls future detailed collection; previously written local files remain. Session event retention is bounded; the JSONL file is incremental and the last line may be incomplete after a crash. No runtime test has been performed here.

![HellForge Expansion emblem](branding/crimson-vision-expansion-emblem.webp)

# Hellforge-Expansion

The unified December experimental candidate (now 0.9.4), branch inventory and owner testing guide are documented in [December integration](docs/DECEMBER-INTEGRATION.md).

HellForge Expansion is an independently maintained customization mod for authorized local HellForge sessions. Current development targets the native HellForge mod loader; the standalone Windows application is retired as an active development target.

## Version milestones

| Version | Distribution | Status |
| --- | --- | --- |
| 0.9.2 | Native mod | Current user-confirmed stable baseline |
| 0.9.4 | Native mod | Experimental candidate; in-game verification pending |
| 0.9.3 | Native mod | Previous experimental candidate; not stable |
| 0.8.0 | Standalone Windows x64 application | Last user-tested executable version; historical baseline |

Version numbering spans two distinct development approaches. Later standalone builds existed but are not designated tested baselines. Preserve 0.8.0 for historical reference and recovery of useful features; do not replace the native loader architecture with the retired launcher.

## Historical 0.8.0 archive

Recovered original and portable Windows x64 ZIPs both contain `Expansion-project-source.zip`. Their ZIP integrity and SHA-256 hashes were checked against the original December 4, 2026 security report.

- `HellForge-Expansion-0.8.0-Windows-x64.zip`: `ad30ea0ca5a244bf78a57cecdcb71f85c30846aa53177ad8c2e8777123c3be33`
- `HellForge-Expansion-0.8.0-Portable-Windows-x64.zip`: `8ce74abc38ceae56367cebbc427ef0a56c280868ebdf79cd6e1c139b3b3af080`
- `HellForge-Expansion-0.8.0-Malware-Check.txt`: historical scan and test report (not a guarantee of safety).

## Preservation plan

Keep stable and testing builds separate, retain the independent Dev Studio, and archive the standalone version and its source separately from current native mod development. Retain original licenses and credits. Original packages and historical source are preserved on the `archive` branch; native source is under `native/`, and Dev Studio is on its own branch.

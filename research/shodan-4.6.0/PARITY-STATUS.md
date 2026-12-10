# SHODAN parity status (object inventory)

Source: uploaded SHODAN Offline v4.6.0, commit 1072b9b8e8263508f700349fd1e209f51bc4275a. Reviewed 14 complete native catalogs, including reconstructed split files, and 1372 native object pages. See object-parity.json for every source weapon, enemy and stratagem row. A matching resource is evidence for reuse, not proof of equivalent individual tuners. Do not mark missing or conflicting objects implemented without verified runtime mapping.

This increment adds native vehicle section copy/paste, staging only unambiguous, readable, unshared numeric fields with the same section, label, component, type and unit. It never overwrites existing staged edits or applies automatically. Range failures and duplicates are skipped. It uses HFE's existing Apply/Discard and local diagnostic journal.

Remaining work: verify unresolved weapon/stratagem objects and enemy resource-only names, reconcile every individual typed field, armor and booster metadata, and supported offline controls. No game file integrity handling, installer or online service integration. Full feature parity and Windows/game tests are not complete.

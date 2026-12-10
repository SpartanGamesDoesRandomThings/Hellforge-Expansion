Current release 0.7.0 is documented in CRIMSON-VERIFICATION.md and CRIMSON-RESEARCH.md. The following notes describe the earlier baseline.

# Continue from 0.6.1

The release ZIP is the buildable native source checkpoint. PROJECT_MASTER.md is the design authority. Read ARCHITECTURE.md, CHANGELOG.md, TEST_RESULTS.md and KNOWN_BUGS.md before editing. Follow ROADMAP.md for the next Windows mission checks. Keep the package ID hfe.field-console. F7 owns the editor. F8 is optional.

## Inventory boundaries

HISTORICAL_PARITY.csv joins every one of the 3,427 historical per-object additions from the standalone 0.8.7 catalog to a distinct build-25480438 native component/record/offset or runtime target/key identity. All match in both 0.6.0 and 0.6.1. Historical unverified flags are copied directly. No new runtime-verified property is claimed.

FEATURE_INVENTORY.csv inventories the wider authored static native table: 10,381 non-planet identities across 10,411 object references. A total of 9,282 scoped planet rows are excluded from this counter. There are 2,210 identities for which every static row is labeled experimental and 8,171 others with no new runtime verification. This is a code inventory, not a count of independent new gameplay effects. Runtime availability changes by scene, mods and role. The generated timer and additional ammo rows are documented separately in CHANGELOG.md and are not used to raise the total.

CATALOG_REFERENCES.csv describes the bundled catalog's 86,819 row references across 3,469 objects. Shared records are visible on multiple pages. Do not add those references to the authored inventory. Source and historical counts measure different things.

## Historical checkpoints

The supplied 0.6.0 package supersedes 0.5.0 for this build. The static authored catalog is byte-identical in 0.5.0, 0.6.0 and 0.6.1. HISTORICAL_FILES.csv records a per-file hash comparison for all six native versions, the old project source and the separate planet/scan review. See evidence/ for the original review, historical inventory, implementation notes and parity research. Historical documentation describes old workflows and is not installation guidance.

* 0.1.0 provided the initial F7 browser. 0.2.0 incorporated more gameplay code. 0.3.0 added catalog interoperability and content mapping. 0.4.0 expanded data and help. 0.5.0 introduced the saved settings journal. 0.6.0 supplied bundled build data, row controls, sound, names and mission/timer work.
* Historical desktop weather, profile and backend functionality requires a native equivalent and local authority review. Never run the old installer to obtain feature parity. The original archive remains necessary for full old desktop source and historical art.
* Preserve the rollback point by importing the supplied 0.6.0 ZIP if required. An older release does not necessarily enumerate private presets created by 0.6.1. Keep a copy of the Expansion settings directory before downgrade testing.

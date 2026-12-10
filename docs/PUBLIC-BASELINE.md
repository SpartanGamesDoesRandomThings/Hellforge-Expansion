# Public development baseline

The public develop branch is the active 0.9.4 experimental starting point. Private Historical Archives is a reference, not a live upstream mirror. Future imports require review for privacy, provenance and licensing; preserve existing functionality and record changes.

## Full build
From repository root: `python native/tools/restore-runtime-data.py` (on Linux use python3). This reconstructs seven catalog JSON files, field help and the reference CSV, verifies archived Git SHA-256 blob identities and checks the ordered C++ catalog includes. The split files are tracked; hydrated data is ignored. Reconstructed files are not reduced or stubbed. The helper refuses mismatches. Intentional generated-data changes must update their parts and manifest together.

Linux: `sh native/tests/run-host.sh`. Windows: `python native/tools/build-local.py`. Public Actions uses standard hosted runners for develop pushes, full checks for workflow changes, and packages experimental artifacts only. The historical DLL is intentionally not tracked: compile it fresh. No automatic stable release. The existing optional Codex repair automation requires explicit HFE_ENABLE_CODEX_REPAIR opt-in.

Initial migrated baseline remains unverified until full CI and owner gameplay testing complete.

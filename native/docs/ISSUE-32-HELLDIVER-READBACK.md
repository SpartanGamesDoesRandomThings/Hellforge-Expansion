# Issue #32 — Helldiver stat and movement regression

Status: source candidate; Windows build and owner gameplay validation pending. Preserve 0.9.2 stable; do not promote or close #32.

The 0.9.3 SDK 20 log accepts requests but does not establish effective gameplay changes. Existing diagnostic branch validates native scalar type and component reads. This follow-up separates active private avatar observations from shared template and SDK stock evidence. A template match does not prove the active player changed. A private-record match still does not prove animation, movement or stamina behavior. Missing samples are not zero. Explicit requests log status transitions only; resets release HFE's SDK override without requiring a successful readback. No offsets, SDK ABI, camera behavior, catalog data or release assets changed.

## Controlled local/offline validation

1. Use HFE only, stock configuration; record exact SDK/build and compare with owner-confirmed 0.9.2 on matching game build. Confirm movement, stamina, health and armor rows individually; valid zero must be distinct from unavailable. Record stock provenance.
2. Test movement on the ship and in a solo mission. Capture stock, requested, template and active record values for sprint turn, flat slide duration/speed. Use identical input and measure actual distance/time or turn rate before/after. A template-only match is not a pass.
3. Reset each edit and repeat. Respawn, return to ship, and check missing/stale active observations. Ensure any new record is not treated as already verified.
4. Test health and armor separately with appropriate respawn semantics; native rows describe component data, not current health. Keep catalog coverage as separate issue #36.
5. Export session archive and inspect Helldiver movement readback status transitions and logs. Note that unavailable/template-only does not identify the SDK 20 root cause. Preserve existing diagnostics and report Windows CI separately from gameplay.

Host regression: native/tests/host/movement_readback.cpp (true zero, unavailable, template-only, mismatched private copy, active match and transition to unavailable). No raw diagnostic archive is published.

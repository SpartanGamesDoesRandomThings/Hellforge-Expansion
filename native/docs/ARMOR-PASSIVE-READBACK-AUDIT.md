# Armor passive and stock readback audit

Scope: HFE build 25480438, historical develop, and SHODAN Offline 4.6.0 source at 1072b9b8e8263508f700349fd1e209f51bc4275a. SHODAN's newer build data is not assumed compatible.

## Findings
- The shipped passive catalog has 32 entries and 75 numeric rows. None supplies a factory base. The offline source derives defaults from the actual data, not a universal hard-coded number. Zero can be a valid additive or damage multiplier value; never replace all zero values with 1.
- The pinned perk inventory identifies Oxygenator's movement and slide modifiers. SHODAN labels the second slide speed/duration, not sprint speed. The third modifier is unidentified and must not be exposed as a verified sprint setting.
- HFE's passive records use stable passive/slot identities. A modifier's value is offset 8; stat rows use the build-pinned stat identity. Independent observation checks the passive ID, row count, modifier key and operation (or stat ID). No new raw write path is introduced.
- A typed SDK read is required for new edits. If the independently validated current record disagrees, the UI can show the observation but stock is unknown and SDK writes are refused. Reset requests release only HFE's own layer.
- HitReactComponentData uses the source-confirmed 4836-byte stride. The historical resolver and strict keyed table checks can fail; the SDK-only template display is distinguished from active record observation. Empty buckets' unused payload is not a valid record index. Do not remove the record identity checks.
- Numeric rows now visibly distinguish stock, observed baseline, mod default and unknown stock, even while editing. Actual baseline and provenance remain independent of requested values.

## Remaining validation
- On an unmodified solo install, capture SDK/build, all 75 current and base reads, and compare to the matching stock game data before changing anything. Test actual factory zero versus unavailable, edit/reset/re-equip, Oxygenator walking/jogging/sprinting/sliding, and all knockback/stagger rows on ship and in mission.
- Compare modifier and weapon-stat rows with SHODAN and the pinned inventory. Several catalog omissions correspond to duplicate/hidden or unidentified modifiers; do not expose them as verified until behavior and SDK support are established. Do not import new-build-only IDs.
- Test stock label rendering for staged, typed, applied, reset, externally owned and unavailable values. Host/Windows CI cannot validate live gameplay or the launcher data.

## 2026-12-10 cross-reference follow-up
Supersedes the earlier Oxygenator label inference and range recommendation: Runtime identifies CD79A687 as jog and F6D67313 as sprint, both 1.1; 6938BD56 is the separate presence-based slide effect. Extra Padding uses native 1.0 for +50 displayed armor; retain upstream native range 0–10. Every existing passive row now has an independently matched factory base from HD2Runtime and upstream HellForge. Runtime confirms spawn-time stat rows are distinct from description modifiers. See the machine-readable crosswalk and provenance in research/passive-stock-25480438.json. Community hit reaction values are labelled reference, not independently build-fingerprint-confirmed live reads. No new write path or presence-only controls were introduced.

## Simplified player reaction control and baseline retention
Settings > HF Expansion > Gameplay > Knockback / ragdoll defaults to Yes (normal). No requests zero received impulse scaling and disables knockback/ragdoll and massive stagger through the existing validated local reaction handler; it does not zero trigger thresholds, change weapon damage, or cancel health damage. Re-enabling releases only HFE-owned changes. The old 11 controls are retired from active tuning and historical preset rows are ignored. Gameplay and record availability still require a solo test.
Numeric stock comparison now retains the first typed SDK factory baseline before edit, and keeps a separate effective reset base / pre-edit observation when factory provenance is missing. No external mod value is promoted to stock. This cache is session-local, rebuilt before saved overrides replay. Catalog factory values remain authoritative.

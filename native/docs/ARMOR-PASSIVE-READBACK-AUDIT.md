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

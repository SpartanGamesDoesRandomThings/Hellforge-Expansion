# Research-driven improvement backlog

## December 25, 2026 — Diagnostic snapshots and SDK readback

Repeat solo capture with the same HUD and equipment. Compare stage maxima and slow ticks per minute. Check SDK 20 unmapped warnings, paused export and recovery after a locked report. Measure JSONL append costs separately before considering asynchronous I/O.

## December 22, 2026 — Follow-up diagnostics

Compare capture_stage_max_ms with diagnostics enabled on ship and in mission. Check early export and post-scan export for complete category counts. Verify first-time browser setup and the readback sweep separately before attributing remaining stutter. Check the themed header at both vertical limits with a controller.

## December 20, 2026 — Explosion and heat configuration transfer

Rate serialization is confirmed by source. Check cooldown and wind-up readback with an edited Quasar capacity. Verify S-11 expiry, Crossbow impact and GL-52 arc changes separately in offline play. Status type imports still need ordered slot and valid choice checks.

## December 20, 2026 — 0.9.5 preset transfer checks

Test an offline slot with distinct recoil values, Trident pulses, Arc Thrower range, Purifier charge and Halt feeds. Check preview, shared-record conflicts, Stage, Apply, readback, reset and reloading an edited HFE copy. Verify saved cooling rates and heat wind-up units separately before extending time-based fields.

## December 17, 2026 — Sandbox storage and ship grip controls

Sandbox mode keeps converted and native presets in the launcher’s redirected LocalAppData. Exit normally for copy-back. The sandbox export button writes to game/HFE-Research-* in the current session. Other sessions retain the profile library and Desktop export.

Build 25480438 with SDK 20 reported five unavailable Stalwart requests. The loader plan and HellForge.Core/entity-profile.json omit component 233 even though sdk_fields.h describes it. Use the SDK EquipmentTypeRecord lookup with the same type ID as SHODAN Offline, verify the boolean and refuse known cross-weapon aliases. Verify a ship edit in both directions, reset, a later equip, and sandbox preset persistence after restart.

## December 17, 2026 — Apply freeze and folder diagnostics

Apply now advances past deferred zero weights and retained edits on every pass. A ship session froze with one edit pending. The checkpoint did not identify the draft. The regression test covers mixed, preset and queued grip passes. Preset creation and Desktop export now display filesystem codes without private paths. Confirm grip behavior with an equipped weapon and compare both error codes on the affected PC before attributing the failures to permissions.

These are starting points from historical evidence, not newly confirmed defects in the current build. Review current code and test status before implementation. Status definitions: research needed, evidence available, implementation candidate, verified by CI, owner-tested, blocked, superseded.

| Area | Current evidence / next investigation | Acceptance criteria |
|---|---|---|
| Supported LuaJIT/native hybrid | SDK Lua bridge header and optional binding script; inspect upstream APIs and supported runtime versions | Demonstrated capability check, safe fallback, script/ABI tests; owner local gameplay verification |
| Mapping provenance and shared fields | Catalog references, historical parity, record users and SHODAN coverage | Confirm exact target/type/ownership/timing; preserve identities; effective readback and independent gameplay checks |
| Adaptive ammo wheel | Historical design and native regression suite | Verify supported ammo and input/render integration, fallback, persistence and transitions; preserve existing tests |
| Preset persistence and reset | Architecture, stat ownership, historical owner review | No unrelated reset, preserve unknown data and existing presets; external layer ownership accurately reported |
| UI fidelity and responsiveness | 0.7.9 visual reference, Crimson design, icon restoration, overlay lab | Keep 0.9.4 navigation and art; measurable/observable smoothness and readable layout; no regression |
| FPV and movement | Historical playtest and ship movement research | Verify on-foot and vehicle transitions, body alignment, effective gameplay behavior; avoid unsupported assumptions |
| Remaining mechanic mappings | Weapon/support/vehicle workspaces, owner review and historical inventory | Verify SDK and current catalog evidence before exposing controls; no placeholder or invented mappings |
| Runtime dependency and CI completeness | Public CI and CI lessons | Review redistributable dependencies; full host, Windows and asset tests genuinely pass; do not label partial runs full |
| Diagnostics and catalog completeness | Session capture and sanitized playtest | Preserve development/stable diagnostic profiles; distinguish mapped rows, unique identities, observed values and factory defaults |
| Documentation and provenance | Research coverage and source policy | Update investigation log, source/version/license evidence, implementation status and test results for every new finding |

For each item, append a dated research log entry, add a focused regression test when possible, and update status only with evidence. Do not introduce an unnecessary rewrite or stable promotion.

### 2026-12-12 | Open gameplay validation
Compare kit rating reads, per-hit event counts, status buildup and elemental damage independently. Check spawn-cached reload, reserve and draw stats after respawn. Resolve unidentified modifiers only with build-specific evidence. Check water, suppression and reaction records in both ship and mission sessions.

### 2026-12-12 | Stacking follow-up
Sprint identity confirmed by the owner. Verify the new independent slide boost and armor values above +30. All three requested water fields lacked mission readback despite completion of the lookup scan. Keep pending separate from confirmed. The unnamed shared state on Peak Physique and Rock-Solid lacks a confirmed gameplay meaning. Integrated Explosives requires its own package.

### 2026-12-12 | Independent slide control checks
Use slide_records to distinguish active movement from template-only readings. Check speed separately from duration and check that a kit change restores the previous values. Confirm the stock 1.5-second Integrated Explosives delay and reset only on original compatible armor.

## 2026-12-12 — Armor sharing, awaiting owner testing

In solo play, share a bonus to one set in each class, cancel one before staging and Apply. Re-equip each recipient and the canceled set with the matching Helldiver override cleared. Confirm unrelated stacked bonuses survive, then reset one recipient and check the other.

## 2026-12-12 — Stationary Shroud, research needed

Check a stock SS armor capture against passive 42. Compare aiming sway as one linked choice and stationary concealment separately. Verify movement cancels concealment, all three sway values restore independently, and gear changes preserve the existing stack.

## 2026-12-12 — In-game verification pending

With terrain and overall slide overrides cleared, try speed only, duration only and both. Reset each in turn. Check another kit and a native Oxygenator set. Share a numeric value and revert one recipient while a second bonus is stacked. Verify Added only reflects extra effects after Apply and reopen.

## 2026-12-12 linear effect tuners

In solo play, check Off, On and Reset on both targets. Set a 1.17x kit effect, apply a different Helldiver value, then reset the Helldiver and re-equip the kit. Check share and revert between two kits, saved preset reload and slide multipliers above 4x.

## Solo retest — reload and health
Check the same magazine state and item at default and 2x for all three selections. Compare reload_session_totals with elapsed refill and ready-to-fire times. Compare single-hit armor_health_intervals with rating reset, +1 and +1000. Avoid simultaneous healing, shields, other damage changes or changes in hit location. Check limb health after a fresh spawn. Check the separate native stat paths for ammo capacity, sidearm handling and recoil before assuming they respond to entity modifiers.

## 2026-12-12 — Extra Armor beyond rating 200

[Research and acceptance criteria](ARMOR-CURVE-AND-RELOAD.md). Prioritize bounded per-setting health history and a kit-aware threshold explanation. Evaluate opt-in mitigation beyond the native plateau separately from the stock rating. Preserve the owner-tested reload baseline. Check ammo capacity, sidearm draw, sidearm recoil and limb health independently.

Extended scaling is now implemented experimentally. Verify the +2, +3, +8 and +8.5 boundaries on DP-40 and compare live limb samples before considering any separate limb changes. See [test scope](ARMOR-CURVE-AND-RELOAD.md#implementation-update--extended-scaling).

## 2026-12-13 — Follow-up after owner testing

Extended Armor and reload speed are owner-tested. Keep the [Limb Health investigation](ARMOR-CURVE-AND-RELOAD.md#december-13-playtest) open. Establish why negative HP samples can coexist with clear injury flags before inferring health pool or injury behavior.


## Arcade branch • 2026-12-13

Verify arcade radio transitions, mute, custom fallback and close on Windows, then playtest high-threat rescues and beacon clearance at multiple frame rates.

- Co-op testing candidate — verify both join paths and host sharing in [the two-machine checklist](../docs/COOP.md). Check loader precedence, late joins and settings after disconnect.

## December 16, 2026 — Grip and call-in playtest

Verify both grip choices before and after re-equipping a primary, secondary and support weapon. Test reset after switching loadouts, hip fire, and restore after restart. Check CQC-72 only if its equipment record loads. Compare zero and a positive mission limit on Orbital Laser before launch and confirm Eagle rearm counts stay independent. Armory slot movement and pickup conversion still need separate loader evidence.

### December 16 — Session follow-up

Check a queued grip on the ship, then after calling in support gear. Try a positive replacement and a zero together for the same spawn family and difficulty. Confirm protected rows stay unchanged. Compare detailed grip_result and spawn_guard events if a request stays pending.

## December 20, 2026 — Ammo picker validation

Check native reload release and controller input sharing on a configured solo weapon. Verify the passive fallback and remapped holds. Replace hold timing with a documented menu event if one becomes available.

## December 21 — Native weapon wheel

Confirm action detection and release with remapped keyboard, Xbox and PlayStation controls. Verify stable text IDs before extending beyond English. Check wheel direction conflicts, especially scope and light changes.

### Wheel release validation

Check ammo_wheel in the next solo export for button tracking, extended holds, duration and close reason. Compare with the vanilla wheel on a controller that Windows does not expose through XInput.

### Native HUD playtest

Compare HUD open frames, actual column draws and direction reads for Stalwart and Halt on both devices. Check normal reload release, scope, fire rate and the native ammo cycle. Obtain confirmed localized direction IDs before removing English name matching.

### December 22 — Validate spacing and frame pacing

Check AC-8 and Stalwart side by side at different game HUD scales. Compare capture_tick_max_ms and capture_ticks_over_5ms with stutter reports. These measure diagnostic work only. The HUD exposes visibility but exact panel width remains unverified.

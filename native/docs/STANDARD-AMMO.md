# Standard weapon ammunition: community request and future module contract

## December 21 — Native HUD visibility

This replaces earlier action-pulse, timer, button tracking and modal picker experiments. The passive column follows the game's wheel-closed flag on build 25480438. Equip a weapon with added rounds in solo play. Hold reload, then use the game's ammo control to cycle. With no stock selector, use Weapon Wheel Left or Right as indicated below the column. The Stalwart normally has Left free and Right reserved for fire rate. Selection takes effect while cycling, subject to package availability. Releasing reload only closes the vanilla menu.

The HUD read is independent of language. Resolving an unused side currently needs English control names. If both sides serve other functions, HFE leaves them alone. A failed HUD read hides the column. Settings > Interface still adjusts column position and scale. Verify both devices in gameplay.

## December 21, 2026 — Native weapon wheel action

Supersedes the December 20 mirror keys and timer. HFE now follows the game's evaluated Open Weapon Wheel action in solo missions with configured extras. Use the game's own controls to remap it. Settings > Controls shows detection status after equipping a compatible weapon. English control names are required for discovery in this experimental version. An unavailable action disables the column. The editor remains available.

Controller input uses a nonmodal screen. Wheel up/down can also change native weapon settings. Keyboard and mouse retain the click and scroll screen. Test both devices for native release and conflicting actions. The input action is distinct from confirmed HUD visibility and a toggle or pulse may end earlier than the menu.

## 0.9.5 experimental ammo picker, December 20

This branch supersedes the F10 and individual round shortcuts described below. Old shortcut preferences are ignored and left on disk. In a solo mission, equip a mapped projectile weapon with at least one valid extra. Hold the weapon menu (default R or controller X, 350 ms). Scroll, click a row, or tap D-pad up/down. Release to request the highlighted choice. Esc cancels. Native ammunition clears the HFE override. The factory modes still belong to the game. A pending donor must load before it fires.

Settings > Controls lets you mirror a remapped hold or turn off Interactive ammo menu for the passive column. The picker uses a timed hold, not verified native menu visibility. Its modal screen takes mouse and keyboard focus. Controller input can also reach the game. Check tap reload, native menu release, aim, fire mode, controller conflicts and focus loss in a local session before promotion. No Windows or gameplay result yet.

## Stoker underbarrel fuel

Shodan's stat_editor.lua identifies the Stoker SMG and its underbarrel as distinct entities and provides magazine size at component offset 136. Reference: https://github.com/SHODAN-HORAI/SHODAN-Stat-Editor/blob/main/src/stat_editor.lua (weapon list and magazine row constructor). The supplied screenshot shows base 50 and edited 100. The HFE mapping uses the separate underbarrel record, reads the live base instead of hardcoding it, and adopts the existing HFE Torcher's field type and conservative 2047 cap. Requires game validation.

## Required architecture (not yet implemented in full)

- For every applicable weapon, keep its primary native ammunition and all native alternate ammunition independently editable. Add zero to three separate optional HFE slots. Never subtract the factory modes from the added-slot allowance.
- One native mode + three HFE extras = four choices. Two factory modes + three extras = five choices. Test SG-20 Halt with both Flechette and Stun, then three independent HFE extras. The factory selector must remain usable with zero extras.
- Keep underbarrel attacks, fire-rate selectors and native ammunition selectors distinct; avoid replacing unrelated native functions.
- All modules (including future support weapons, field pickups, vehicles and stratagem weapons) must follow the same typed payload and slot contract, with independent reset and persistence.
- Continuous flame spray (Torcher, Crisper, Stoker underbarrel and FLAM-40) is not an ordinary projectile. Existing incendiary rounds are not continuous flame. A future typed firing adapter must establish compatibility before those donors are offered. Beam, arc, melee and throwables similarly require their own capabilities rather than a fictitious projectile ID.
- Validate factory selection, added slot counts, package readiness, weapon swapping, reset, and actual firing in authorized local solo sessions. No claim of completed selector or flame conversion in this commit.

## Standard selector implementation candidate

- Standard projectile guns use an independent F10 cycle: native ammunition (all factory modes remain available through the original controls), added round 1, 2, 3, then native. F10 yields to existing HFE key/preset conflicts. A slot may be empty; only configured, valid projectile IDs enter the cycle. Existing explicit slot counts and preset keys are retained; new standard defaults expose all three empty slots.
- The Arbitrator, One-Two and Stoker SMG are mapped from the catalog's primary projectile entity references. Underbarrel entities are not substituted for the parent gun. Halt has distinct Flechette and Stun catalog sections. Switching to HFE extras overrides projectile output until the cycle returns to native; native mode selection itself is not rewritten.
- Continuous flame is still a separate firing family: the current ProjectileFire/WeaponProjectileType hooks cannot establish a flame stream. Do not add fake projectile IDs or advertise incendiary bullets as a flamethrower. Torcher, Crisper, Stoker underbarrel and support FLAM-40 need a validated typed firing adapter and package lifecycle. Incendiary projectile donors already remain selectable. Melee, beams, arcs, and thrown payloads likewise need distinct adapters. Future support/vehicle/stratagem work must follow the native + three optional slots contract without overwriting native functions.
- Regression fixture covers no native binding, preserved native index, three extras, return to native, reset and entity isolation. Host/Windows CI and actual authorized solo gameplay are required; no runtime verification claimed.

## Typed spray profile mapping (standard weapons)

The imported SDK identifies player flame/gas weapons as SprayWeaponComponentData (component 315, 224 bytes); offset 200 is a DamageInfo reference, while offset 196 is a projectile reference documented as zero for player flamers. SDK 20's add_weapon spray_damage feature also requires a spray base. Neither is a general projectile-to-flame conversion API.

HFE now maps the existing Torcher (entity 0x4FB0F8C02F55C82B), Crisper (0x3F92BA65EF65CCA9) and separate Stoker underbarrel (0x992B6F65A5BAB53D) using catalog-validated handling/damage identities. Native spray profile references are editable in Flame stream / Programmable profiles (or Underbarrel flame stream / Programmable profiles). The donor list comes from catalog damage rows: FLAM-40 14, Torcher 15, Crisper/Stoker 16 (one shared profile), Sterilizer 28 (gas damage, not gas visuals). FLAM-40 and Sterilizer are donors only in this standard-module pass.

Each mapped spray has three optional independently saved HFE profile slots, initially empty. Use stages the slot's damage profile into the native reference; Apply submits the change via the normal SDK editor path. Re-equip or respawn if required. Reset the native reference to restore its original value; resetting a saved slot clears only that slot, not the currently applied reference. No F10 runtime cycling is claimed for spray weapons. A profile selects the existing DamageInfo row, not the donor's particle effect, fuel feed, sounds or attack mechanism. Shared DamageInfo tuning remains shared; profile reference edits are not authorized to edit a shared component. Only authorized local solo sessions are supported. Unknown/invalid IDs are rejected and unavailable mappings are logged, not fabricated.

Remaining: prove the SDK accepts the spray component field on the installed loader and verify actual firing/respawn in-game; implement a safe per-instance spray adapter for F10, then a separate cross-family firing adapter for true flames on projectile weapons. Do not add spray damage IDs to the projectile dropdown or reuse a numeric ID across payload types. Host tests validate catalog mappings, not game firing.

## Channel organization and fuel follow-up (2026-12-07)

- The December integration candidate previously split native underbarrel handling and extended weapon-component tuners into different sections. Native and extended rows now use the same Handling / Main weapon or Handling / Underbarrel section, with legacy ownership resolved through the current page's mapped entity records. Ammunition uses the matching feed section; shared factory feeds are explicitly labeled Shared feed rather than duplicated per ammunition choice. Native main projectile selection references and optional HFE selection controls now share Ammunition / Main selection; projectile flight/damage stats retain their factory round families. Spray profiles retain their typed sections.
- Catalog coverage includes Stoker, Arbitrator and One-Two underbarrels, Halt, Autocannon, Recoilless Rifle and Airburst Rocket Launcher factory alternatives. Other mapped weapon pages follow the same classifier. W.A.S.P. and other candidates lacking mapped alternate payload definitions are not given invented flight/damage records. Ordinary burst/fire modes and cosmetic underbarrel attachments are not treated as alternate ammunition.
- Shodan's magazine constructor (stat_editor.lua lines 2387–2405) uses four magazine offsets for entities that actually have a magazine component. Added the three missing Stoker fuel magazine fields alongside its previously mapped capacity, using HFE's Torcher schema, the Stoker underbarrel resource established by its handling row, and conservative HFE bounds. All are unverified in game. No donor defaults or preset aliases are copied, no primary SMG field is modified, and repeated catalog import is idempotent. Live reads must succeed and the owner should verify fuel capacity, starting/reserve/supply behavior and reset separately; unsupported live reads must not be described as working.
- Regression fixtures check both native and legacy ownership, shared feeds, factory alternate swap placement, contiguous section families, independent identities and repeated fuel import. No DLL or stable package is committed as part of this scoped change. Actual Windows build and authorized local gameplay validation remain required.

## Selection section and independent spray slot counts (follow-up)

- All mapped main projectile and factory alternate selection references share Ammunition / Main selection with existing HFE added-slot controls. Underbarrel projectile selection references are scoped to Ammunition / Underbarrel selection; flight/damage, attachment customization and factory feed stats remain separate.
- Every existing typed spray recipient has an independent Selectable ammo slots tuner (0–3, default/reset 3) saved under its own target and `extended.spray.slots` key. Pending or applied counts update visible saved profile rows. Lowering the count hides rather than deletes existing profile choices; zero retains the native spray reference and count. No projectile conversion or new attachment cycling adapter is introduced. The two mapped projectile underbarrels without optional profiles are not given nonfunctional extras.
- Existing native/legacy field identities and preset values are unchanged. Host fixtures cover section grouping, channel isolation and each count from zero to three. Live UI and application still require gameplay testing.

## PR #61 revised HFE extension
Supersedes the earlier plan to put each factory mode in HFE. Keep the complete vanilla weapon-function menu, with HFE's Native ammunition (override off) and up to three configured extras in a separate arc. The existing F10 path and explicit editor selection now use one independent game-thread selector for indexed projectile recipients. HFE no longer advances extras from rate/fire-mode events or invokes native function presses. An observed native programmable ammo change clears the override and pending donor. No claim of detecting every native mode family or same-mode press. All cross-family and underbarrel adapters remain separate. The native-menu-attached wheel still needs supported visibility/bounds/release and input data; the Interface equipped preview has explicit apply for testing the selector.

# Tuner isolation and organization — first development pass

Scope: authorized local/offline HFE. Based on the 0.9.3 development branch; no stable release changes.

## Value ownership
- Stock: only the shipped, game-build-matched catalog's explicit base field or an HFE-owned built-in tuning default. No fallback to a current game read, external editor file, saved preset or the SDK's active base. Unknown values are displayed as unknown. Catalog provenance still needs auditing and missing stock values need a verified clean extraction.
- Live: current SDK observation; the SDK base is separately labeled because it may be supplied by another mod. Mod-added records cannot inherit a donor's stock value when their address is remapped.
- HFE requested values: pending, accepted, and HFE journal values. Save and bulk reset use only HFE-owned entries. External stats remain diagnostic; do not write their files or use HF_LIVE_BASE to force a reset. Reset releases HFE's own override, so another writer can still control the effective value. Compound resets need additional per-type tests.
- Preset browsing is HFE-local. Import a foreign preset deliberately via Downloads; never silently discover or delete shared presets. Existing legacy HFE presets outside the HFE preset home can be copied/imported manually. Structured encoding uses own values or catalog defaults, not live reads; unknown components use the HFE extra representation.

## Navigation
Reference: [SHODAN Stat Editor README](https://github.com/SHODAN-HORAI/SHODAN-Stat-Editor/blob/1072b9b8e8263508f700349fd1e209f51bc4275a/README.md) and [legacy in-game source](https://github.com/SHODAN-HORAI/SHODAN-Stat-Editor/blob/1072b9b8e8263508f700349fd1e209f51bc4275a/src/stat_editor.lua), identified by its README as the retained in-game implementation through v2.5.0. Reference its labels and section concept; do not copy code. Offline panel source is src/stat_editor_offline.lua. Full offline panel and exact historical release still need a deeper comparison.

Target structure (incremental, not all implemented):
- Helldiver: Health (limbs), Stamina, Movement, Damage reactions, Detection.
- Weapons: Primary (assault rifles, marksman rifles, SMGs, shotguns, energy, explosive, special), Secondary, Throwables, Melee, Field pickups.
- Stratagems: Support Weapons (backpack-fed, expendable, melee, other), Backpacks, Offensive, Defensive, Vehicle call-ins, Mission support, Beacons. Call-in controls stay here.
- Armor & Gear: Armor sets, Extra armor passives, Boosters. Armor-set passive links remain valid; global stack move and per-set organization still pending.
- Vehicles: Mechs, Tanks, FRVs, Other vehicles. Distinguish vehicle stat records from call-in cards, which stay under Stratagems.
- Enemies: Terminids, Automatons, Illuminate, then spawn compositions/rosters and other entities. Deduplicate only with stable identity/address evidence.
- Mission & Planet: difficulty, mission, timer, planets, demolition templates.
- Visuals: camera/FPV; Records: status, projectile, explosion and damage tables.

Weapon sections reference Shodan's Damage, Projectile, Explosion, Arc, Burning/Gas, Ammo, Handling, Spray, Lock-on, Melee, Heat, Loadout and Projectile swap labels. HFE should keep programmable ammunition separated by actual round and shared records explicitly annotated. Preserve stable storage IDs, dev layout keys, preset aliases and all existing fields. Future passes should reconcile name aliases and UI layout migration before broad renames.

## Checks
Host tests updated for external-held resets, catalog-original independence and routing. Windows compile, live rendering, catalog completeness, shared alias reset, external-mod conflict tests and gameplay checks must be verified before release. Icon restoration remains on its own branch. No issue is closed on the strength of this initial source pass.

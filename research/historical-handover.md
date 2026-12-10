<!-- Historical December 5 handover; current AGENTS.md and PROJECT-STATE.md take precedence. -->

# HELLFORGE EXPANSION — MASTER DEVELOPMENT HANDOVER
## December 5, 2026 | Authoritative continuation instructions for a new GPT Astra conversation

You are taking over an existing software project, not starting a new one. I am the developer of HellForge Expansion. Continue actual development using the attached handover archive, existing code and research. The name remains **HellForge Expansion**. The F7 interface can be described as its field editor, but do not rename the product or make the original F8 editor its primary focus.

## 1. Non-negotiable current direction (overrides older documents)

HellForge Expansion is an independently maintained in-game gameplay customization/editor mod for the local HellForge environment, distributed as a ZIP installed via HellForge's native mod loader. HellForge is the platform and SDK, not the owner of our editor's feature architecture. The standalone Windows app was successful and contains valuable working code and artwork, but its installer, launcher, desktop updater, scheduled tasks and F8 replacement workflow are retired. Recover the useful features into the native mod. Do not revive the app, replace the stock editor DLL, patch its menu, require F8 to be installed or enabled, or require merging into upstream HellForge. Keep our own release cadence and identity. No official live-game modification, anti-cheat interference, official account entitlement changes or online-service dependencies. Any experimental gameplay work is restricted to authorized local HellForge sessions; respect host authority and compatible session permissions.

F7 is our independent editor; F8 is optional interoperability. When both are enabled, synchronize genuinely shared properties and compatible presets via supported interfaces when available, without making Expansion subordinate to F8. Last explicitly accepted change should win for the shared value; stale files or cached F8 overrides must not silently undo an Expansion change. Separate persistent desired values, active runtime values and pending UI edits. F7 applies live where supported; F8 retains its native apply behavior. F7 should neither inject its own UI into F8 nor require F8 to implement features. F8 off / absent: Expansion has full independent coverage. F7 off: stock behavior remains intact. Preserve user's settings; do not delete or silently rewrite other mods' data. If synchronization cannot safely be achieved for a field, document that limitation, not a fake sync. Resolve old conflicting overrides with user-visible, reversible migration. Interoperability is a compatibility layer, not the main architecture.

## 2. First action: read the complete handover

Extract the supplied archive safely; inventory and inspect actual source and manifests. Read MASTER_PROMPT.md, RESEARCH_LINKS.txt, RESEARCH_SOURCES.csv, evidence/0.5.0 review notes, the original complete user review and older research documents. The latest available native baseline is HellForge-Expansion-Field-Editor-0.5.0.zip, manifest ID hfe.field-console, SDK 17, game build 25480438. Confirm the actual installed SDK/build rather than hardcoding assumptions about latest releases. Preserve package ID and update behavior unless a migration is necessary. Compare all native versions and 0.8.7 historical source (not a new executable installer). Read historical inventory, source-coverage and SHODAN-control-index. Older documents are evidence of wanted features, not authority over the current architecture. Specifically discard historical instructions to prioritize stock F8, replace its DLL, keep F8 enabled, or return to a standalone installer. Use original notes for details that may not be enumerated here. If a newer user-supplied build exists, inspect it and prefer the most recent demonstrably working baseline.

## 3. What is actually known about the recovered build

The 0.5.0 README and manifest say F7 opens a native browser and supports keyboard/mouse/controller bindings, optional Bingus bindings bridge, staged edits, installation-scoped journal in expansion-settings/field-editor-v1.json, per-session ammo memory, pin/cycle held ammo, presets, search, Changed stats and on-demand discovery. The journal restores available records at ship/mission readiness and retries unavailable records. It skips joining clients. Its stated target is build 25480438 and SDK 17+. Source catalog claims 3,427 distinct per-object additions from 0.8.7; 2,209 restored entries were previously unverified and marked experimental. These are catalog entries, not verified working features. Preserve >3,000 genuine additions where possible and report verified/experimental/unavailable counts separately; never pad the count with duplicate views, planet repetitions or fake tuners.

The README currently instructs users to keep F8 enabled and reads its installed catalog. This is a concrete architectural problem. Build an independent catalog, generated from legitimately available game definitions/SDK and research, ship the necessary mappings under the proper license, and dynamically discover loaded records without depending on an enabled stock editor. F8-specific discovery can be an optional adapter only. 0.5.0 review notes explicitly leave stock independence, F8 active synchronization, arbitrary ammo slots, custom records, native weather, operation-card editing, difficulty 11, faction inheritance and live planet colors unresolved. First-person/actual shot behavior and Windows mission testing are unverified. The latest prior conversation reported a numeric input buffer clearing on click, reset taking an existing edited HellForge value as default, and named catalog data not being displayed by the browser. Treat these as investigative leads until reproduced against the code. A prior log recorded health 5000 before and after a write; it does not establish the vanilla default or original writer.

## 4. Priority sequence and execution standard

P0: establish working baseline, build/test, inventory, fix actual Apply/reset/persistence failures, remove F8 dependency, synchronize safely if F8 present. P1: complete usable F7 UI, presets, native integration and live application. P2: restore historical feature parity and verify all catalog fields. P3: expand gameplay features from research and mod compatibility. P4: research/diagnostics, release validation and distribution. These are ordered milestones within the same project, not excuses to stop after planning. Perform substantive implementation in the current run, use tools to inspect/edit/build/test, preserve a working checkpoint at each milestone. Never say a change is done based on a button, string, static compile, prior claims or source lookup alone. If execution limits prevent full completion, ship the best working checkpoint, document exact outstanding work and next concrete task. No unnecessary rewrites, arbitrary feature caps, filler, repeated plans or empty progress reports. No inflated claims.

## 5. Core application and persistence

Investigate old v0.8.0 health edits persisting after uninstall and changes reverting after Apply. Distinguish original game defaults, active mod defaults, prior persisted overrides, current runtime, pending edits and preset values. Reset should restore the chosen correct baseline (or release an override explicitly); don't read a contaminated edited value as vanilla. Make pending values yellow, applied changes distinct crimson or other clear theme accent, defaults normal, unavailable visibly disabled with reasons. Ensure per-field plus/minus/default/reset and right-click reset work; numeric editing must retain visible text and permit partial input. Apply commits actual accepted values, Discard clears pending only, failed writes must remain visible with diagnostics. Changes from different pages must persist correctly. Save accepted edits atomically; prevent rollback from stale stores and retry only genuinely unavailable records. Preserve existing configuration and preset formats via migrations/backups. Respect per-profile/build boundaries. Never claim runtime success based solely on a UI value or JSON write.

Real-time application is a signature Expansion feature. Where feasible supported by the local SDK, changes to an active player, weapon, vehicle or other record take effect immediately on Apply, without dying, respawn, reopening menus, mission reset, ship return or relaunch. Investigate historical SHODAN and prior Expansion implementations to distinguish cached definitions and active instances. Support live reversion as well. If truly unavailable, describe when it takes effect and why. Do not force continuous overrides that fight other mods, recreate entities unnecessarily, or alter F8's own apply semantics.

## 6. F7 interface — independent complete editor

Crimson and black industrial HellForge aesthetic, clean readable text, existing branding/thumbnail and update titles. Top-level headings, subheadings, horizontal dividers, groups such as Damage, Handling, Ammunition, Cooldown, Deployment, Special mechanics; no SHODAN brand in UI. Organize a single coherent category tree, not separate duplicated F8-imported lists. Include global search and category/subcategory search by names, descriptions, IDs and used-by references; clickable results; smooth mouse-wheel scrolling plus draggable visible scrollbars. Keep navigation/item/property panels stable. Proper searchable inline dropdowns anchored to controls, close on selection/click outside/Escape, no entire-page selection or back-button loops. Replace text [x]/[ ] with polished ON/OFF switches. Numeric controls next to each tuner, stable input focus. Per-property useful hover information. Use in-game icons when permitted or create original consistent icons; include main menu, Expansion-only features and custom content, not just stock rows. Add a Changed Stats page with all modified/pending entries, current/default/pending values, direct edit/reset, search and category links. Apply/Discard only for gameplay tuning; settings and preset management shouldn't require global apply for administrative actions. Active preset displayed persistently. Keep F7 configurable; ensure F8 only filtered appropriately while F7 open, independent bindings otherwise, avoid input capture glitches.

Settings: persistent left navigation, content on right, keybinds and audio at top; general, appearance, research, diagnostics, dependencies, compatibility, updates, history, credits. Keep release names/titles. Clean duplicated credits and remove repetitive 'Source: HellForge Editor' labels from rows; preserve required attribution/licensing in dedicated credits. Sounds: terminal interaction opening sound, quiet short hover tick only on entry, distinct click, distinct Apply/Discard sounds, optionally toggle/close/reset/error sounds. Use permitted local audio or original alternatives, separate volume settings and mute, no hover/click overlap, no continuous hover replay. No unnecessary blur or performance overhead.

## 7. Presets

No artificial five slots; start empty or show actual existing compatible presets. Dynamic creation, auto-name Preset 1/2/etc if unnamed, save current applied configuration, load/stage/apply, duplicate, rename, delete/recoverable remove, import/export/share, update existing. Never show .json extensions in UI. Active vs selected vs modified vs pending clearly separate. Preserve unknown fields and Expansion extras when interoperating with F8; atomic writes, migration and safe naming; avoid overwriting original on duplication. Reuse compatible existing native preset files when safe but never require F8 enabled. Test >5 presets, restart, update, legacy migration, mod removal and restoration. Read 0.5.0 companion preset logic and fix loss on external renames. Make selected ammunition configurations survive save/load, menu reopen, mission transitions, and restarts where supported.

## 8. Catalog organization and feature coverage

Full SHODAN Offline parity plus historical runtime features, prior Expansion 0.8.x controls, existing F7 controls and all compatible research-derived systems. Independently research all links. Organize by actual item: primary, secondary, melee, support, grenades/throwables, backpacks, sentries/emplacements, orbitals, Eagles, other stratagems, armor/passives, boosters, vehicles/exosuits, Helldiver, enemies/AI, ammo/projectiles, status effects, planets/missions/environment/difficulty. Create appropriate new categories when needed. Dedupe by canonical property identity, not display name; same shared property may be referenced on multiple relevant pages without duplicate independent overrides. Expose all shared projectile settings on all weapons using them (e.g. Stalwart and shared AR-23 projectile), with named references and clear propagation. Allow per-weapon isolation when supported. Transfer/copy compatible FRV armor sets and sentry/vehicle presets where applicable. Do not add nonfunctional controls. Item-specific special mechanics belong to that item's category.

Dedicated HellForge Expansion category for general systems: first-person toggle and camera, general stratagem ball landing/attachment, optional local content availability, accessibility/autofire/reload, automatic driving/following, single-person bunkers, general interactions and other cross-item features. Item-specific controls stay in their own sections. Optional gameplay systems disabled by default for new users. First person should switch immediately on/off and restore the camera; investigate pose, FOV, aim, collision, weapon visibility, diving, seats and death. Do not mistake head-node resolution for confirmed first-person rendering. Research local hidden/cut/legacy/backported content availability and existing local profile unlock workflows; optional individual/group toggles, no forced sandbox profile switch, preserve existing profile progress; no official entitlements. Restore third-person reticle options for supported guns that lack them. Thermite, Urchin and other compatible grenades: optional expanded sticky attachment on valid surfaces, with verified contact mechanics, bounce/fuse behavior where supported. General sticky stratagem balls in Expansion; don't confuse navmesh landing flags with guaranteed sticky behavior.

Helldiver: all native and research-supported base stats; movement, stamina, health, traversal, swimming/water/drowning, suppression, dive, vault, slide duration and speed independently on flat/uphill/downhill terrain, slope and stamina; no Oxygenator prerequisite. Separate ragdoll, recovery, pushback/knockback, stagger, flinch, impact effects and resistances without requiring Rock Solid. Armor: intrinsic passive selector, stack compatible passives, independent effects and numeric strengths, restore defaults, prevent double counting. Recover previous individual passive slots and descriptions. Vehicles: handling, speed/acceleration/braking, traction, durability, weapon stats; auto driving/following in local environment where supported. Boosters: individual effect editing and stacking where valid. Weapons: all supported damage, durable damage, penetration, handling, recoil, reload, heat, spin, charge, ammo, effects, fire modes and equipment-specific controls. Stratagems/sentries/orbitals/Eagles: charges, cooldown, deployment, targeting, ammo, rotations, attack patterns, durability and other researched values. Enemy AI, health, resistances, attacks, spawn compositions, faction choices and optional friendly AI controls; faction-wide All Terminids/Automatons/Illuminate pages synchronized with individuals; bulk scaling against original values and global banish/disable enemy groups with clear exceptions for scripted mission spawns. Restore extra stratagem slots, expendable carrying, booster behavior, support systems and any prior features supported by legitimate local APIs.

Selectable ammo: editable base ammo plus configurable number of additional modes (zero and dynamically expandable to verified limits). Each mode selects named ammo/projectile and assignment to available left/right weapon function; multiple modes on same function cycle through their configured types and base. Preserve original functions unless explicitly reassigned, allow existing/free slots where supported, show active ammo name in-game, restore to zero and native behavior. Keep selection across held weapon/loadout transitions, distinguish native selector changes from intentional cycling where possible; pin/cycle is fallback not a substitute for requested native interaction. Support compatible custom/backported weapons and avoid accidental edits to shared definitions. Verify actual fired projectile, not just display name. Do not arbitrarily cap to two or six if engine supports more; document real limits.

## 9. Names, descriptions and dynamic discovery

Restore named damage types (regression); projectiles, ammunition, status effects, enemy attacks, armor effects, damage/explosion types and numbered IDs should use verified names and reverse-reference used-by lists including weapons/equipment/vehicles/sentries/enemies and mods. Preserve IDs, distinguish verified/inferred/unidentified, search names and hashes. Use existing 0.5.0 catalog and 0.8.7 inventory rather than regenerate blind. Every tuner needs useful description: actual effect, units, default source, direction, zero/sentinel behavior, safe range, shared scope, live/reload requirements, caveats. Do not fabricate descriptions. Expand missing mappings and verify. Auto-discover loaded content from compatible mods/SDK and categorize it normally; small mod identifier and provenance tooltip; support backported warbonds and custom weapons, armor, stratagems, vehicles, enemies, ammo and other registered resources. Preserve unresolved preset entries when mods absent; handle reactivation. Do not rely on fixed vanilla lists.

## 10. Missions, planets, difficulty and weather

One unified difficulty category, 1–10 plus HellForge 11 and supported registered difficulties. Restore All Planets, individual planet views, faction/biome filters, global/faction/individual inheritance (individual > faction > global, clear override vs explicit off), mixed-value display, per-enemy group suppression/surge and faction front rules. Clarify or rename confusing All Fields. Preserve existing war backend behavior and profile data; don't reintroduce desktop tasks. Use local war-table ownership to color circular planet icons dynamically: Automaton red, Terminid yellow, Illuminate purple, unoccupied blue, unknown/contested labeled separately. Text labels as well as color. Mission modifiers: actual native operation-card modifiers, atmospheric spores, map obscuration, call-in delays, cooldown penalties and weather/visibility conditions; don't conflate with custom spawn rules. Support global and scoped modifiers, named descriptions; research native unsupported cases honestly. Weather controls: fog, smoke, particles, clouds, heat haze, day/night, visibility, bloom/motion blur where supported, biome effects; revert to original settings. Mission timer optional toggle, pause/resume, reset and remaining/total duration where supported, on ship or active mission, live where possible; verify extraction and completion interactions. Recover historical flying patrol weights and extra stratagem/booster/cooldown war effects. No official service dependency.

## 11. BSL and interoperability

Determine actual dependency requirements and integrate HellForge-compatible Bingus Shared Loader and supported Mod Settings/Bindings interfaces where appropriate. User already has the HellForge variant; native version should detect correct installation/version, avoid duplicate or wrong live-game BSL, not override disabled choices, register Expansion in settings where supported. If dependency missing, use supported native dependency management, trusted compatible packages and explicit permission; do not execute arbitrary downloads. Provide independent fallback where technically possible. Keep native game/mod loader SDK, other mods and optional F8 separate. No unnecessary bundled loaders, no upstream replacement, no automatic online telemetry. Research compatibility with all content mods and load/unload behavior.

## 12. Research and diagnostics

Use every distinct URL appended below and all entries in RESEARCH_SOURCES.csv, including historical or broken mods, actual code, releases, forks, docs, author repos and referenced projects. Revalidate accessibility, licenses, target build, actual implementation, evidence, applicability and integration status. Distinguish public page description from inspected source and runtime proof; do not discard valuable old research simply because live game EAC broke compatibility. Never attempt to circumvent EAC or run live-game modifications. Research via supported local APIs and permitted offline resources. Track new links; extend ledger. SHODAN is a reference, not the boundary of the project. Preserve open-source notices and do not assume public download permits redistribution. Inspect sources statically before running anything; no untrusted mod executables. Use prior research indexes rather than repeating research without progress.

Advanced Research Mode optional and off by default: on-demand read-only SDK discovery scans, registered definitions/IDs/references, missing mappings/descriptions, custom mod identifiers, dependency/version information, conflicts and application errors. View and clear results; export reports with no automatic upload. Make logs easy to reach and provide Open Logs Folder, Export Logs, Export Research Report, view recent errors and clear with confirmation. **Export Logs must create ONE ZIP in the user's Downloads folder, containing both Expansion's logs and the current HellForge session log**, plus relevant version/build, config/apply failures and optional research details, with secrets and unnecessary personal data redacted. Show path/result, graceful handling if log unavailable. Do not bundle unrelated logs or credentials. Research must be efficient; event-driven or on-demand, not continuous costly scans.

## 13. Development source of truth and verification

Create and maintain PROJECT_MASTER.md (this direction), ARCHITECTURE.md (actual verified implementation), FEATURE_INVENTORY.md or CSV (stable canonical ID, category, origin, support status, test evidence), KNOWN_BUGS.md, UI_STANDARD.md, RESEARCH_LIBRARY.md, RESEARCH_COVERAGE.csv, CHANGELOG.md, TEST_RESULTS.md, ROADMAP.md, DEVELOPMENT_HANDOVER.md. Update them with each release. Audit previous source code and historical features, including those omitted from this summary. Test native build and static checks, field lookup/mapping, duplicate categories, numeric input, apply/reset and persistence across sessions, F8 off/on/absent, preset lifecycle, BSL detection, category discovery, ammo actual shots, camera, movement and other runtime behavior, weather/mission/planet/difficulty, logs, disabled mod and clean removal. Test old health override migration and default restoration in particular. Test local runtime only where environment supports it. Label runtime verified vs statically validated vs needs user test vs experimental/blocked; never label all 3,427 as working. Include actual changed files/functions, commands/tests and results, known limitations, before/after feature count excluding duplicates, release hash and precise Windows runtime checklist. Don't invent tests or say scanner flags are false positives without evidence. Prefer transparent reproducible source build and supported native packaging, no obfuscation or evasion.

## 14. Release deliverables

Produce a ready-to-import native HellForge Expansion ZIP, with correct manifest, version, branding thumbnail, source, required license notices, changelog with title, test report and updated documentation/research ledger. Existing native package uses Mod Tools to build source; follow actual supported workflow. Preserve mod ID and replacement/migration behavior. No standalone installer, no desktop EXE, no patched F8 DLL. Install/enable/disable/update/remove through HellForge. Preserve settings/presets and no unrelated modifications. Old 0.8.x application/gameplay companion is historical, avoid double handlers. Where old app had useful gameplay behavior, migrate it into supported native runtime rather than asking users to run the app. Provide clear instructions on what to test and exactly which release to use. Maintain a stable checkpoint and complete source so a new conversation can continue without relying on chat history. Do the work, not just a proposal.

## 15. Attached evidence precedence

This master prompt supersedes every conflicting historical instruction. Original comprehensive user review retains detailed feature requirements (including smooth scroll and combined logs). The older master prompt retains all research and gameplay requirements, not obsolete standalone/F8 integration requirements. Historical code and release notes are evidence, not proof that every advertised feature works. Actual latest code and tests determine implementation status. Research links are candidates requiring verification, not promises of functionality. Use the archive's manifest of contents; additional files supplied by me may supersede this snapshot.

---
# Consolidated research URLs
All distinct recovered URLs follow; also supplied as RESEARCH_LINKS.txt. The research CSV preserves previous evidence and licensing findings; validate these independently.


https://github.com/SkyeShade/HellForge
https://github.com/SHODAN-HORAI/SHODAN-Stat-Editor
https://github.com/SkyeShade/HD2Runtime
https://github.com/SkyeShade/HD2Runtime-Editor
https://github.com/SkyeShade/HD2Runtime-ModBuilder
https://github.com/KEGstudios/byog
https://github.com/Hung1510/Super-Earth-Armory-Forge
https://github.com/luka189/hd2-modding-notes
https://github.com/IveConqueredAllTheChippy/hd2suite
https://github.com/CowboyBingus/BingusSharedLoader
https://github.com/CowboyBingus/BingusSharedRuntime
https://github.com/CowboyBingus/BingusNativeBridge
https://github.com/CowboyBingus/ModOptionsMenu
https://github.com/CowboyBingus/ModBindingsMenu
https://github.com/CowboyBingus/VanillaPlusMegapack
https://github.com/CowboyBingus/BingusDevelopmentHarness
https://github.com/Th3chef/Chef-Shared-Loader
https://github.com/pat-pat-patrick/boot-mod-loader
https://github.com/MrChengl11/hd2-lua-mod-skill
https://www.nexusmods.com/helldivers2/mods/18527
https://ayakamods.com/mods/bingus-shared-loader.3861/
https://ayakamods.com/mods/yobaloader.6288/
https://github.com/CowboyBingus/ConsistentVaulting
https://github.com/Th3chef/Smarter-SEAF
https://github.com/Th3chef/Treasure-Map
https://github.com/xypwn/filediver
https://github.com/shalzuth/HelldiversData
https://github.com/HW12Dev/Stingray-Explorer
https://github.com/Zekfad/helldivers
https://github.com/Zekfad/hd-tool
https://github.com/Boxofbiscuits97/HD2-Modding-Wiki
https://github.com/Boxofbiscuits97/HD2SDK-CommunityEdition
https://github.com/gasssag/HD2SDK-CommunityEdition
https://github.com/Veznan77/HD2SDK-CommunityEdition
https://github.com/RaidingForPants/hd2-repatcher
https://github.com/Luxio-AI/HD2-Model-Migrator
https://github.com/ProstoSed/hd2vc
https://helldivers.io
https://helldivers.wiki.gg
https://boxofbiscuits97.github.io/HD2-Modding-Wiki/
https://github.com/Avaleine/echelon
https://github.com/pat-pat-patrick/hd2qd-hellforge/releases
https://github.com/pat-pat-patrick/hd2qd-repatch
https://www.nexusmods.com/helldivers2/mods/16613
https://www.nexusmods.com/helldivers2/mods/16151
https://rsnl.gg/
https://rsnl.gg/downloads
https://github.com/SkyeShade/HellForge/releases
https://github.com/SkyeShade/HellForge/blob/main/CHANGELOG.md
https://github.com/SkyeShade/HellForge/blob/main/docs/README.md
https://github.com/SkyeShade/HellForge/blob/main/docs/modding/README.md
https://github.com/SkyeShade/HellForge/blob/main/docs/modding/content.md
https://github.com/SkyeShade/HellForge/blob/main/docs/modding/stats-mods.md
https://github.com/SkyeShade/HellForge/blob/main/docs/modding/live.md
https://github.com/SkyeShade/HellForge/blob/main/docs/mods.md
https://github.com/SkyeShade/HellForge/blob/main/docs/roadmap.md
https://github.com/SkyeShade/HellForge/blob/main/docs/external-launchers.md
https://www.nexusmods.com/helldivers2/mods/18819
https://github.com/SkyeShade/HD2Runtime/releases
https://github.com/SkyeShade/HD2Runtime/blob/master/README.md
https://github.com/SkyeShade/HD2Runtime/blob/master/starter/README.md
https://github.com/SkyeShade/HD2Runtime-Editor/blob/main/README.md
https://github.com/CowboyBingus/BingusSharedLoader/blob/main/docs/THIRD_PARTY_REFERENCE.md
https://ayakamods.com/mods/hd2runtime.4260/updates
https://ayakamods.com/mods/shodan-stat-editor.4679/
https://ayakamods.com/mods/shodan-stat-editor-broken-since-11-11.4679/updates
https://ayakamods.com/mods/shodan-stat-editor-add-on.5593/
https://github.com/SHODAN-HORAI/SHODAN-Stat-Editor/releases/tag/v4.1.0
https://github.com/SHODAN-HORAI/SHODAN-Stat-Editor/blob/main/README.md
https://ayakamods.com/mods/byog.4604/
https://ayakamods.com/mods/hd2-save-game-editor.6016/
https://mods.rpghq.org/helldivers-2/416361/discussion
https://mods.rpghq.org/helldivers-2/415023
https://ayakamods.com/mods/moddiver-laboratory.5591/
https://ayakamods.com/mods/hellsliders-sliding-mod.4349/
https://ayakamods.com/mods/modular-armor-passives.4350/
https://www.nexusmods.com/helldivers2/mods/17855
https://ayakamods.com/mods/codesters-anti-ragdoll.5604/
https://www.nexusmods.com/helldivers2/mods/18608
https://ayakamods.com/mods/faster-ragdoll-recovery.4686/
https://www.nexusmods.com/helldivers2/mods/19135
https://ayakamods.com/mods/super-earth-armory-forge.4359/
https://ayakamods.com/mods/armor-workbench-offline-editor-for-solo-multiplayer-lobbies-english-chinese.5561/
https://www.nexusmods.com/helldivers2/mods/19032
https://ayakamods.com/mods/helldivers-ammunition-reworked.4756/
https://ayakamods.com/mods/total-arsenal-overhaul-compatible-with-hell-forge.4892/
https://ayakamods.com/mods/maxigun-reimagined-deprecated.4372/
https://ayakamods.com/mods/maxigun-reimagined-deprecated.4372/updates
https://ayakamods.com/mods/shoxxs-stratagem-replacements.5029/
https://ayakamods.com/mods/more-stratagem-slots.6067/
https://www.nexusmods.com/helldivers2/mods/18540
https://ayakamods.com/mods/smoke-mines-hellforge.6301/
https://ayakamods.com/mods/portals-hellforge.6289/
https://ayakamods.com/mods/democratic-mind-control-replacing-g-23.6256/
https://ayakamods.com/mods/expendable-carry.5092/
https://ayakamods.com/mods/p-s-o-personal-ship-support.4779/
https://ayakamods.com/mods/booster-buster.4647/
https://ayakamods.com/mods/borken-hd2-auto-reload.4084/
https://ayakamods.com/mods/full-auto-assist-accessibility-autofire.4847/
https://ayakamods.com/mods/auto-tactical-reload-external-%E8%87%AA%E5%8A%A8%E6%88%98%E6%9C%AF%E6%8D%A2%E5%BC%B9-%E5%A4%96%E7%BD%AE%E7%89%88.5721/
https://ayakamods.com/mods/gameplay-reforged.4278/
https://www.nexusmods.com/helldivers2/mods/17768
https://ayakamods.com/mods/little-enemy-kontrol.5573/
https://www.nexusmods.com/helldivers2/mods/18609
https://www.nexusmods.com/helldivers2/mods/18616
https://www.nexusmods.com/helldivers2/mods/18685
https://ayakamods.com/mods/threat-level.5965/
https://ayakamods.com/mods/%E6%B3%B0%E6%8B%89%E5%9B%B4%E5%9F%8E%EF%BC%9A%E5%85%A8%E6%95%8C%E9%99%8D%E4%B8%B4-siege-of-super-terra.6244/
https://ayakamods.com/mods/pick-your-bots-bugs-squids.4645/
https://ayakamods.com/mods/enemy-spawn-multiplier.4576/
https://ayakamods.com/mods/hell-driver-os.4716/
https://ayakamods.com/mods/shodan-first-person.5937/
https://ayakamods.com/mods/clear-sight.5904/
https://ayakamods.com/mods/clear-visibility.5668/
https://ayakamods.com/mods/nomofomo-hidden-content-unlocker-mod.5543/
https://ayakamods.com/mods/cut-content-mod-unlocker.4978/
https://ayakamods.com/mods/solo-buddy-bunkers.4804/
https://www.nexusmods.com/helldivers2/mods/19306
https://www.nexusmods.com/helldivers2/mods/19289
https://ayakamods.com/mods/veterancy-system-wip-hellforge.5924/
https://www.nexusmods.com/helldivers2/mods/18617
https://www.nexusmods.com/helldivers2/mods/19195
https://www.nexusmods.com/helldivers2/mods/18828
https://ayakamods.com/mods/galactic-war-director.6287/
https://www.nexusmods.com/helldivers2/mods/18606
https://www.nexusmods.com/helldivers2/mods/18596
https://ayakamods.com/mods/dbf-reforged-automated-stratagem-system-ass.4296/
https://www.nexusmods.com/helldivers2/mods/18552
https://www.nexusmods.com/helldivers2/mods/18605
https://www.nexusmods.com/helldivers2/mods/18600
https://www.nexusmods.com/helldivers2/mods/19110
https://www.nexusmods.com/helldivers2/mods/19102
https://www.reddit.com/r/HelldiversUnfiltered/comments/1wxmivy/been_making_hd2_mods_for_a_while_figured_id_share/
https://www.reddit.com/r/HelldiversUnfiltered/comments/1xchmkp/maxigun_reimagined_eac_update_in_progress/
https://www.reddit.com/r/HelldiversUnfiltered/comments/1wro5ey/maxigun_reimagined_stun_push_force_dev_update/
https://www.reddit.com/r/HelldiversUnfiltered/comments/1xjqfxv/biomes_if_arrowhead_still_cared/
https://www.reddit.com/r/HelldiversUnfiltered/comments/1x17qu1/hd2repatcher/
https://helldivers.wiki.gg/wiki/Broken_Mods
https://github.com/SkyeShade
https://github.com/CowboyBingus
https://ayakamods.com/?game_id=546
https://www.nexusmods.com/helldivers2/mods/newrecently?page=1
https://www.nexusmods.com/helldivers2/mods/newrecently?page=2
https://www.nexusmods.com/helldivers2/mods/newrecently?page=4
https://www.nexusmods.com/helldivers2/mods/newrecently?page=6
https://www.nexusmods.com/helldivers2/mods/toprecent
https://www.nexusmods.com/helldivers2/mods/motm
https://github.com/topics/stingray-engine
https://github.com/topics/helldiver
https://github.com/topics/game-files
https://github.com/HadePasianax/hd2-explosives-library
https://github.com/pat-pat-patrick/hd2-mod-cli
https://hf-mod.com/Mods/Details/17
https://github.com/CowboyBingus/BingusSharedLoader/releases/tag/v20
https://github.com/pat-pat-patrick/hd2qd-hellforge
https://github.com/SHODAN-HORAI/SHODAN-First-Person
https://github.com/Th3chef/Solo-Buddy-Bunkers
https://github.com/Darctor/Helldivers2_RawData
https://www.nexusmods.com/helldivers2/mods/17827
https://www.nexusmods.com/helldivers2/mods/19283

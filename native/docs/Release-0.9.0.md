# HellForge Expansion 0.9.0

## Baseline and research

The 0.7.9 native package and the supplied v4 design were the starting point. The design matched the bundled copy by SHA-256. The two session archives reported the camera off. The smaller Expansion report recorded two pending edits and ten held restore attempts, including sprint, Orbital Napalm Barrage, the Stalwart and the Maxigun. These observations apply to the prior build.

Research-links.txt retains the earlier reference list. RESEARCH_COVERAGE.csv carries its original access results. Repositories-0.9.0.csv lists all 42 unique repository roots in that list and the first-person reference, counting each repository once. The three GitHub topic pages stay in Research-links.txt. The repository pass retrieved 41 README files and reviewed the remaining repository landing page.

The HellForge SDK documents separate next-read, next-spawn and next-mission return values. The Stat Editor Offline uses game-data installation. Its weapon-centered navigation, keyboard controls and shared-field warnings transfer to an in-game editor independently of that installation model. SHODAN-0.9.0.csv revisits all 239 archived control entries against the current Stat Editor source blob a6433d493f39632b438b2f25ba8551b093d5a580. The nine base damage fields were matched by table and offset. A matching source label alone does not establish an equivalent HFE runtime write.

SHODAN First Person 2.2.1 uses Chef Shared Loader and has separate on-foot, FRV, tank and mech states. Its published source identifies the Helldiver resource and head node and uses seat and animation evidence for individual vehicles. HFE uses its own HellForge SDK callbacks and the existing solo gameplay path. It yields for attached avatar bodies and distant game views. A live game is required to identify any seats that do not attach the avatar in this way.

Primary references

- https://github.com/SkyeShade/HellForge
- https://github.com/SkyeShade/HellForge/tree/main/native/mod-sdk
- https://github.com/SHODAN-HORAI/SHODAN-Stat-Editor
- https://github.com/SHODAN-HORAI/SHODAN-Stat-Editor/blob/main/src/stat_editor_offline.lua
- https://github.com/SHODAN-HORAI/SHODAN-First-Person
- https://github.com/SHODAN-HORAI/SHODAN-First-Person/blob/main/first_person.lua

## Mapping and navigation

The bundled catalog has 3,469 objects and 86,819 source rows. Rows include alternate views of the same field. Record-users-0.9.0.csv contains 2,270 distinct record/user pairs across 769 records. Of these, 445 have multiple named users. Table and numeric ID distinguish the 186 projectile, 149 explosion, 407 damage, 14 status, seven beam and six arc records with identified uses. These are catalog relationships. The game session can add registered weapons with a readable shared projectile. Unidentified references retain their IDs.

Settings is divided into Controls, Interface, Sounds, HF Expansion and existing history, credits, updates and export entries. One global rule replaces the 71 beacon selections. First person, its shortcut and eye offset are immediate preferences. The expanded Helldiver sections separate movement, detection, damage reactions, armor and passive bonuses. Scrolling caches each pane's layout until data, search results, ordering or collapsed groups change. Short displays now scale by height as well as width.

## Apply and diagnostics

Apply schedules a refresh of supported gameplay handlers on the next game update. The SDK controls when an underlying record is used. The bundled rows have 40,038 next-read, 36,615 spawn/equip, 8,916 mission and 1,250 startup timing labels. These are source rows, not independently verified effects. A held journal restore is retried with a delay and repeated identical conflict messages are suppressed. The Apply history uses stable field identities. Exported diagnostics include the camera status, requested global modes and mapped record count.

## Build and verification

Run sh tests/run-host.sh with C++17 and Python 3. Build the shipping DLL with Zig 0.15.2 using sh tools/build-release.sh. ZIG can point to a specific compiler executable. The build uses HFE_RELEASE_UI, Windows x64, bundled SDK 20 headers and game build 25480438. The manifest retains the original mod identity and minimum loader SDK. Optional API availability is checked at runtime.

Verification-0.9.0.txt records the host suite output. The camera fixture exercises the production camera decision and position calculation with simulated game state. It checks generation reuse, on-foot eye alignment, a mounted parent, dismount and immediate disable. The native roster, camera event delivery, collision, ADS, mesh clipping, seat detection, audio playback and interaction with other mods require the Windows game. The complete SHODAN inventory has open mappings. Historical documentation describes previous releases.

## Windows acceptance cases

1. Upgrade over 0.7.9. Check F7, your design, presets and shortcut. Compare a saved local weapon exception before changing the ammo master.
2. Select a free first-person key. With F7 closed, toggle twice on the ship and in a solo mission. Check crouch, dive, aim, reinforcement and quick toggles. Board and exit an FRV as driver and passenger, a tank and a mech. Record the in-menu camera state for each.
3. Toggle beacon landing, God mode and global ammo. Test the next eligible throw, incoming hit and shot. Set one local ammo exception and verify it after reopening F7.
4. Inspect a shared projectile on two weapon pages, apply a flight value and check the next shot on both. Compare a mapped spawn-time field separately.
5. Export a report after a held restore. Check the field identity, current value, subsequent acceptance and save across clean exit.

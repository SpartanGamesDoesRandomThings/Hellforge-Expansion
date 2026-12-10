# HellForge Expansion 0.9.1

Targets HellForge game build 25480438 and continues the 0.9.0 player package. The Windows x64 DLL and catalog are included in both packages.

## Changes verified outside the game

The native release compiler checks the complete mod. The host suite checks reset ownership, shadowed writes, ammunition cycling on each eligible side, catalog routes, camera selection from a simulated world, mount and dismount decisions, and packaged image coverage. See Verification-0.9.1.txt for observed test results. The shipped equipment atlas covers 94 call-ins and 32 armor passives. Standard Issue uses an original neutral badge. Equipment-art.tsv lists individual sources.

The supplied session log recorded missing UnitNumCameras and UnitLocalPose mappings even though the Helldiver head resolved. The camera now checks their documented Unit table entries, finds a camera at the last rendered position and can submit its eye pose during a game update. A mounted body yields to the game camera. A shortcut transition is logged separately from changes made in Settings.

The Changed stats screenshot identified Experimental Infusion / Incoming damage scale. Reset now releases HFE's own scalar override and clears its journal entry on acceptance, even if the effective stat differs from the catalog base. A rejected numeric edit no longer retries by copying the previous effective value into a new HFE override.

## In-game verification still needed

The game, ship, live HUD and multiplayer host were unavailable for testing. Check FPV on the ship and on foot, during ADS, on vehicle entry and exit and after reinforcement. The camera runs in solo play. Verify the live timer, equipment audio, newly added rounds and resetting Experimental Infusion with the same mod order. Existing engine records may still require re-equipping a weapon or spawning an entity.

## Research

Repositories-0.9.0.csv, Research-links.txt and SHODAN-0.9.0.csv retain the earlier project research and outstanding mappings. Camera selection follows the active-world-camera test documented in SkyeShade/HellForge native/mod-loader/terminal_camera.c. This is a native HFE implementation. The SHODAN First Person comparison is available at https://ayakamods.com/mods/shodan-first-person.5937/ . Equipment artwork comes from the Helldivers Wiki through https://github.com/DionathaGoulart/Helldivers-api; the comparison set was https://github.com/nvigneux/Helldivers-2-Stratagems-icons-svg .

The AC-8 sections use APHET and Flak, the GR-8 uses HEAT and High explosive, and the SG-20 uses Flechette and Stun. Section membership follows the primary and alternate records in the bundled catalog. A weapon-function slot without a mapped secondary projectile record stays under Programmable ammunition. The mode names are cross-checked against https://helldivers.wiki.gg/wiki/AC-8_Autocannon , https://helldivers.wiki.gg/wiki/1.001.104 and https://helldivers.wiki.gg/wiki/SG-20_Halt .

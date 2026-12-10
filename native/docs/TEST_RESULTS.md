Current release 0.7.0 is documented in CRIMSON-VERIFICATION.md and CRIMSON-RESEARCH.md. The following notes describe the earlier baseline.

# Verification for 0.6.1

## Executed on the development host

* Ran sh tests/run-host.sh using the production catalog parser, JSON codec, journal merge, tuning state, scalar Apply path and ZIP encoder. Host adapters provide file reads and an SDK field with controllable priority. The catalog was loaded without any F8 files, resolving 3,469 objects and 86,819 rows. Field parent pointers were checked.
* Tested scalar Apply, SDK-base Reset, held scalar rejection and held Reset, missing record, joiner refusal, historical keyless rows, 16/64-bit descriptor widths and a base/current summary. The simulated record moved from 100 to 5000 and back to 100. A separate held 5000 did not accept the request for 7500. These numbers are test fixtures.
* Checked initialization, changed-key merge, field removal, concurrent unrelated metadata already present on disk, unknown field types, foreign-build rejection and exact 4294967295 round-trip. Tested explicit zero versus remove in the tuning store. The pure merge test does not simulate Windows file locks or sandbox copy-back.
* Independently opened the ZIP writer's test output with Python zipfile, checked all entry CRCs and verified its JSON contents.
* Compiled Windows x64 native code against the tagged HellForge SDK. The pinned Zig compiler was downloaded from the SDK tools.json URL and verified by SHA-256. Built using ModKit.Flags with C++17, x86_64-windows-gnu, shared, O2, Wall, Werror, Wno-unused-parameter and strip. Confirmed the named exports hellforge_mod_init and hellforge_mod_unload using MinGW objdump. The tested DLL SHA-256 was 37bd80cae8d7af130011ab7cb52d3b725c98f0e2671641f90af5571ba0e12693. HellForge builds its own DLL on import or launch.
* Compared all 3,427 historical additions by identity. Cross-build source table check and complete archive CRC validation are part of release packaging.

## Windows local validation still required

1. Import the ZIP via Mods > Add mods, replace the old ID, enable Expansion and leave F8 absent. Open F7. Search by key, decimal ID, known hex ID and used-by name. Try a legacy keyless field and a long number.
2. From a copied local profile with an old health edit, record displayed current and base, including base source. Apply a new value, observe actual damage/health behavior, then reset and observe again. Repeat with F8 enabled and with a conflicting Local Stats entry. Record which editor holds the value. A saved file or the number shown by F7 alone is insufficient.
3. Change run speed in a solo mission. Record whether speed changes while moving, on re-equip, at respawn, or on next mission. Apply on multiple pages, discard an unrelated draft and cleanly exit. Confirm actual values and private presets on restart.
4. Create six presets. Duplicate a shared file with unknown keys, rename the private copy and remove it. Confirm the shared original, embedded values, external extras and unrelated files. Test a missing content mod and re-enable it. Test a blocked settings directory, Retry save and a wrong-build journal.
5. Set zero, one, two and three alternate modes. Fire each configured projectile before/after a weapon swap and on another mission. Verify zero restores the weapon's selector behavior independently of any edited weapon definitions. Exercise local HellForge BSL bindings, master mute and each per-cue volume.
6. Export logs with both source files, then with a missing source. Locate the actual Downloads ZIP, confirm both log entries and their redactions. Run the camera, planet and mission-timer checks from the original review. Disable the mod with the screen open and verify F8 and ordinary input recover.

The game, launcher import UI, BSL, redirected Downloads and real profile were unavailable here. A Wine smoke-test process aborted during Wine startup before running project code. No playable session or live gameplay measurement occurred.

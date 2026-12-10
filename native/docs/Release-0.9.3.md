# HellForge Expansion 0.9.3

## Experimental Infusion

The submitted Local Stats log recorded 3f666666 → 3f000000 for the shared incoming damage multiplier at launch. These float values are approximately 0.9 and exactly 0.5. The loader plan identifies zz.local.stats as the writer. Neither file identifies the application that originally saved this entry. The catalog marks the gameplay effect unverified.

In Changed Stats, reset Experimental Infusion › Incoming damage scale and apply once. HFE requests the base from the loader. An accepted startup reset also clears the saved HFE override and requests removal of the matching Local Stats field, even if this frame still reports the old value. An unsuccessful journal write reports a failure. Exit the game normally to let HellForge commit sandbox changes. The next launch is the check for persistence. The exported experimental_infusion object separates the live record from saved HFE and Local Stats values when available. The game-base label refers to the base value only.

## First-person camera

Settings > HF Expansion > Camera offers eye height from −20 to +50 cm in addition to the existing forward offset. Both apply during play. Height follows the world vertical even when looking up or down. Existing preferences start at zero extra height. Body turning is opt-in. It rotates an upright solo Helldiver toward camera yaw and skips tilted poses, mounted bodies and nearly vertical views. The game controls the player's movement and animation. Armor clipping and the direction of running under input still need in-game evaluation.

FRVs, tanks, exosuits and GATER have independent, opt-in settings. The camera checks the attached seat or vehicle, resolves its resource and follows the seated diver’s head when the active rig takes world-relative coordinates. Unidentified and parent-relative rigs retain the game view. Each model and seat requires in-game confirmation. This build does not change vehicle cockpit materials or hide armor meshes.

## Ship movement

The bundled SDK exposes movement tuning, including sprint speed and dodge cost. The surveyed headers and public references did not establish a supported way to initiate sprint or dive inside the Super Destroyer. Those switches are deferred.

## References

- [HellForge native Local Stats persistence](https://github.com/SkyeShade/HellForge/blob/HEAD/native/editor/local_stats.cpp)
- [HellForge journal copy-back](https://github.com/SkyeShade/HellForge/blob/HEAD/src/HellForge.Core/SandboxStats.cs)
- [SHODAN First Person camera and vehicle identifiers](https://github.com/SHODAN-HORAI/SHODAN-First-Person/blob/HEAD/first_person.lua)
- [SHODAN first-person mesh and cockpit features](https://www.nexusmods.com/helldivers2/mods/18635)
- Bundled SDK and catalog for build 25480438. Earlier project references remain in Repositories-0.9.0.csv and Research-links.txt.

## Verification

Compiled the Windows x64 DLL and exercised the host suite. The startup fixture holds the current value at 0.5 while accepting a reset to the saved base, and checks that a refused release preserves the entry. Camera fixtures cover held poses, vertical offsets, rear turns, mount class filtering and dismount. See Verification-0.9.3.txt. No Windows game session was available for this build.

## FPV follow-up candidate (development only)

The back/forward control now accepts -20 to +60 cm; horizontal clearance follows camera yaw independently of the vertical adjustment. At an exactly vertical view the last valid horizontal heading is retained. Body-turning remains opt-in and upright/on-foot only; when the root changes, the head is resampled before the tick submits its camera pose. This is a clipping mitigation, not helmet-mesh hiding. Native animation and movement may still override root yaw. No mesh visibility is changed, and helmet interiors and cockpit materials may remain visible.

All vehicles (experimental) overrides the individual FRV, tank, exosuit and GATER toggles without overwriting them. It additionally tries validated unknown attachment chains during missions only; unidentified ship links and any parent-relative camera remain native. Unknown mission attachments are not proven to be vehicles, so the master may also select a non-vehicle mount. Vehicle-specific seat transforms and cockpit visibility are not implemented. Default is off. Stable 0.9.2 is unchanged.

Regression fixtures cover independent signed offsets, steep/vertical pitch, non-finite inputs, all-vehicles priority, unknown mission vs ship attachments, cycles and parent-relative camera fallback on dismount. These fixtures are not gameplay verification. Test actual armor, backward walking, sprint/ADS, terminal interactions, vehicle seats, reinforcement and toggling before promotion.

Research: [SHODAN First Person](https://ayakamods.com/mods/shodan-first-person.5937/) documents individual vehicle/emplacement modes and mesh hiding; [Helldiver POV](https://www.nexusmods.com/helldivers2/mods/18420) documents separate seat offsets and native camera fallback; [True First Person preview](https://www.nexusmods.com/helldivers2/mods/19283) describes native first-person rig and head/body visibility. Those approaches are not imported into HFE; a reversible, local-only helmet visibility path needs further SDK mapping and live validation.

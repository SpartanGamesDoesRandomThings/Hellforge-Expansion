# Super Destroyer sprint and dive — investigation (2026-12-07)

Scope: native HFE, authorized local/offline solo sessions, game build 25480438 and the bundled SDK. No online or anti-cheat changes. Existing movement tuning is preserved.

## Evidence
- [Community request: sprint aboard the Super Destroyer](https://www.reddit.com/r/helldivers2/comments/1twsdnl/being_able_to_sprint_while_inside_of_super/).
- [Community request: sprint, dive and ragdoll aboard the ship](https://www.reddit.com/r/Helldivers/comments/1b745ih/).
- [Reports of directional and binding-dependent ship sprint behavior](https://www.reddit.com/r/Helldivers/comments/1azx54d/): anecdotal, not evidence of a native unlock.
- [Impatient Diver changelog](https://www.nexusmods.com/helldivers2/mods/16624?tab=description): v7 offered a ship-only walk/jog speed boost; v9 removed it when its newer runtime lost access. This is not evidence of the sprint action or dive being enabled, and its newer game version is not HFE's pinned target.
- [HellForge SDK modding documentation](https://github.com/SkyeShade/HellForge/blob/main/docs/modding/README.md) and [HD2Runtime action API](https://github.com/SkyeShade/HD2Runtime/blob/master/sdk/docs/event-scripting.md). Public docs do not establish ship sprint/dive gates or IDs for our build. HFE must not add an HD2Runtime or external Lua loader dependency.
- Bundled `native/sdk/hellforge_globals.h` documents local avatar action context and two state flag words. `hellforge_functions.h` documents AvatarUpdate and TryStartAction; the latter's documented checked use is Supply Pack self-use, not sprint/dive. `hellforge_components.h` documents sprint speed and dodge stamina cost, not an action permission. `native/src/movement.cpp` refreshes stats rather than unlocking actions.

## What this change delivers
HFE > HF Expansion > Ship movement has explicit unavailable statuses for true sprint/dive and a separate Yes/No diagnostic switch. The switch is off at launch, not part of presets, and cleared by global revert. When enabled, game-thread observation is limited to the sole local avatar in ship or mission. A bounded log records changes in running action and state flags; it does not write data, alter controls, invoke actions, or interpret unidentified bits. The mission observation is needed as a positive control. Logs are capped at 256 transitions per activation.

## Local gameplay evidence needed
Use a clean offline solo session, normal movement bindings and vanilla movement stats. Enable the trace, close the menu, and record an idle baseline, walk/jog, sprint (press/hold and release), dive (all four directions), recovery, and idle. Repeat the same steps in an ordinary mission. Export HFE logs. Do separate trace runs if necessary to isolate each input; switch off/on between captures. Record whether the visible animation and input succeeded. The trace is sampled on the game thread; a short-lived action may be missed and flags may change for unrelated reasons. No single flag difference proves a permission gate.

## Implementation criteria for real unlocks
- Identify and validate the native ship-specific permission checks separately for sprint and dive on the pinned build; do not guess offsets, flags, ability IDs, or bypass unrelated action restrictions.
- Use the normal input/animation/physics path and preserve control remapping and hold/toggle modes. Do not substitute faster jogging for sprint, or a velocity impulse for dive.
- Expose two independent Yes/No settings defaulting to No, with explicit unavailable status if the resolver cannot validate the build. Apply only to the local solo avatar while on the ship; restore owned changes on disable, reset, avatar change, transitions and unload.
- Verify standing/crouched/prone, recovery, menus, terminals, hellpod entry, return to ship, first-person/third-person, and unchanged mission movement. Check disabled/reset behavior and input remapping. Require owner gameplay verification before promotion.

## Validation status
The host test covers trace deduplication, action/flag/phase/avatar change, gap, invalid entity, cap and rearm. Windows compilation and actual game behavior are not established by this document. No unlock is claimed.

## Follow-up: actionable capture and export
The original log exporter strips numeric payloads from free-form log lines, so the original trace would lose the action IDs and flags during export. The dedicated generated CSV fixes this without relaxing log redaction. It contains capture number, fixed trial label, relative milliseconds, numeric game phase, running action, and two fixed-width flag words; no entity IDs, paths, player names, input bindings, or raw log text. Eight captures of up to 256 transitions each are retained in memory until the game exits, including after trace is switched off. Starting a new capture rearms the cap even without an intervening game tick. Trial labels describe the intended test, not a confirmed native action.

For each of ship and mission: choose Idle / walk, Sprint, or Dive, click Start new capture, close HFE, perform the selected action and reopen HFE. Stop tracing after each test or start a fresh labeled capture. Export the ZIP before closing the game; attach `ship-movement-trace.csv`. The SDK phase codes are 3 (ship) and 4 (mission). A successful export is not evidence that either permission check has been found.

Additional upstream review: [current HellForge SDK](https://github.com/SkyeShade/HellForge/tree/main/native/mod-sdk), [HD2Runtime Editor](https://github.com/SkyeShade/HD2Runtime-Editor), and [SHODAN First Person](https://github.com/SHODAN-HORAI/SHODAN-First-Person). The editor documents the ship's private avatar settings; the first-person mod observes movement animations/poses rather than enabling the native ship action permissions. No verified sprint or dive permission resolver for this build was found. No code from those projects was copied.

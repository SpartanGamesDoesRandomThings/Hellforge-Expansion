# Changelog

## 0.9.5 — December 25, 2026 (experimental)

Select extra rounds with the native weapon wheel in solo missions. SHODAN imports support additional weapon, impact, expiry and heat settings. Diagnostics use fewer forced disk flushes and report failed snapshots before export.

## December 25, 2026 — Diagnostic snapshots and SDK readback

Diagnostics skip unsupported SDK 20 movement reads and replace snapshots without forcing a disk flush. Export reports a failed refresh before copying files. Preset writes retain their durability guarantees.

## December 17, 2026 — Sandbox storage and ship grip controls

Sandbox mode keeps converted and native presets in the launcher’s redirected LocalAppData. Exit normally for copy-back. The sandbox export button writes to game/HFE-Research-* in the current session. Other sessions retain the profile library and Desktop export.

One-handed controls can resolve the weapon type on the ship without a held weapon. A missing record stays pending. Verify gameplay after equipping.

## December 17, 2026 — Apply freeze and folder diagnostics

Apply now advances past deferred zero weights and retained edits on every pass. A ship session froze with one edit pending. The checkpoint did not identify the draft. The regression test covers mixed, preset and queued grip passes. Preset creation and Desktop export now display filesystem codes without private paths. Confirm grip behavior with an equipped weapon and compare both error codes on the affected PC before attributing the failures to permissions.

## December 16, 2026 — Pending edits

The tuner branch retries missing grip records in solo play, checks equipment ownership and applies replacement spawn weights before zeroing other entries. Protected spawn requests remain pending. [Testing notes](native/docs/WEAPON-WORKSPACE.md).

## December 16, 2026 — Tuner branch

[One-handed mode and SHODAN imports](native/docs/WEAPON-WORKSPACE.md) covers staged grip choices, reset while unloaded, seven additional import mappings and unlimited mission uses for eligible call-ins. Windows and gameplay validation are pending.

## Testing — Private co-op

[Host sharing for eligible HFE editor values](docs/COOP.md) and personal restore in own-stats lobbies. Multiplayer gameplay validation is pending.

## 0.9.4 — Release — December 13, 2026

This replaces the earlier 0.9.4 download with [main build `1065010a469c`](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/commit/1065010a469cd5fa40c9a7be770b46d746c81016). If you installed the earlier ZIP, download it again and choose **Replace** in HellForge.

- **Settings → Update** now shows all 84 changes in one scrolling list. Use the mouse wheel or drag the scrollbar. The separate History tab is gone.
- **Interface** improvements keep section headings visible, make search boxes easier to read and show stock values only when they differ.
- **Presets** support keyboard, mouse and controller shortcuts, SHODAN imports and share codes. Switching presets clears leftover overrides.
- **Armor and gear** let you share individual effects between sets, tune sprint and slide separately and adjust Extra Armor beyond +2.
- **Fixes** improve reload timing, armor readouts, reset behavior and navigation.
- **Hidden arcade** opens when you click the HellForge logo or title. Rescue SEAF-Chan in Helldriver, try Pelican Extraction or pick from nine music tracks.
- **Diagnostics** starts off. Use Settings → Export logs to capture a session or export existing logs to Desktop.
- **Controls and limitations** — F10 cycles selectable ammo by default. First-person view is partially working. Ammo selection, field of view and Limb Health still have known limitations.
- [Full release notes and limitations](docs/RELEASE-0.9.4.md) · [GitHub release](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/releases/tag/v0.9.4) · [Player ZIP](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/releases/download/v0.9.4/HellForge-Expansion-0.9.4.zip).
- Earlier 0.9.4 experimental candidate entries below are historical. Stable rollback remains 0.9.2.

## Earlier development notes

### Diagnostics performance default (2026-12-13)
- Diagnostics now defaults Off in both build profiles. Enable it in Settings > Export logs to collect the full local research reports; disabling pauses automatic scans, checkpoints and optional armor/limb/reload sampling without disabling gameplay. Previous evidence remains exportable to Desktop.

### Testing — December 13, 2026

- **Armor Sets and Individual Equipment Effects** now use linear sliders, steps and typed amounts for 35 numeric effects. Existing presets keep their meanings. Flinch when hit and Leg injury immunity use Off and On. Reset clears either selection.
- **Share effect** stays within Armor Sets. Helldiver requests retain priority without writing to kit profiles. Slide speed and duration now accept up to 20× and retain automatic boost and reset behavior.
- **Reload speed** now scales the matching primary, sidearm or support reload in solo missions. Automatic reload triggers are unchanged.
- **Extra Armor** uses normal scaling through +2. Each additional +1 adds 10 percentage points of protection on the native armor plateau. Existing presets at +8.5 or above now block covered direct hits. The slider ends at +8.5, while typed and saved values up to +1,000 remain supported. Damage over time, drowning and forced kills remain possible.
- **Research exports** now record reload timing inputs, armor damage intervals, sample evictions and six limb readings. Limb Health remains under investigation. The owner observed limb damage at 20×.

### Testing — Effect controls and selective revert

- Slide speed or duration above zero automatically adds Oxygenator slide boost. Reset both to remove the automatic boost. Built-in passives remain intact.
- Numeric armor and Helldiver effects have sliders, step buttons and direct entry. Typed values snap to the nearest supported amount. The stock comparison appears only for changed amounts.
- In Share effect, choose Added only to find sets with an extra effect. Revert clears that setting on one armor. Undo cancels the revert. Stage changes and Apply to commit.

### Testing — Restore an effect across armor sets

- Open **Share effect** on Original, Use equipment or a reset tuner. Select recipients, choose **Stage resets**, then **Apply**. Each armor returns to its own default for that setting.
- Share popup controls stay inside the frame even with custom tuner sizes. Armor tuners use five groups by passive count. Source names remain in help.

### Testing — Share effect

- Choose **Share effect** beside Reset to copy one passive or effect value. Filter by name or class, select any matching sets, and use **Cancel** on a row to remove it. **Cancel all** or Escape closes the popup without changing earlier drafts.
- **Stage selected** replaces just that setting on selected sets. Review and use **Apply** to save. Global Helldiver choices still take priority.
- Armor sets and the picker now have Light, Medium and Heavy sections based on original weight. Temporary class changes keep their place.

### Testing — Oxygenator and armor menu

- Separated Oxygenator slide speed and duration. Moved the base passive to the top and named shared effects by their source passives. Added a delay picker for existing Integrated Explosives armor.

### Testing — armor stacking follow-up

- Corrected the sprint label and added the separate Oxygenator slide boost. Extended the additional armor picker to +100 and grouped armor effects by passive count. Existing choices keep their saved meanings.

### Testing — December 12, 2026

- Added 13 local and per-armor choices, corrected pending swap cancellation and original package reset, and separated kit rating from regular attribute reads.
- Added variable component layout checks, pending movement inputs and more specific help for shared tuner families.

## 0.9.4 — experimental candidates — December 9–10, 2026
- Two verified player packages; newest build `ae13ffa26953`, previous build `25742e8f8993`.
- Automated build checks passed according to the supplied reports; in-game testing not run in those reports.
- These candidates were superseded by the release above. See [experimental notes](docs/EXPERIMENTAL-0.9.4.md).

## 0.9.2 — first public stable release — December 7, 2026
- Improved on-foot first-person camera tracking.
- Improved delayed extra-round selection and reset readback.
- Organized equipment and support call-in coverage, with difficulty and faction icons.
- Owner-tested baseline; automated host tests passed. Actual game modes and combinations still have limitations.

The original tested ZIP is available unchanged on the [v0.9.2 release page](https://github.com/SpartanGamesDoesRandomThings/0/releases/tag/v0.9.2).


## Arcade branch • 2026-12-13

Hidden arcade candidate — Helldriver now rewards SEAF-Chan rescues. Runner has new scenery and difficulty progression. Added Pelican Extraction and nine-track arcade radio.

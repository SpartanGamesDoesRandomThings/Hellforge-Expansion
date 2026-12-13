# Changelog

## Experimental — Extended Extra Armor

Extra Armor now extends direct hit protection above +2 in solo play. Existing values of +8.5 or more block covered hits. Reset or reduce older high presets for normal damage. Added read-only limb health observations.

## Experimental effect tuners

Armor Sets and Individual Equipment Effects now use linear controls and higher limits. Flinch when hit and Leg injury immunity use Off and On. Reset clears either selection. Sharing is available only between armor sets.

## Testing — Effect controls and selective revert

- Slide speed or duration above zero automatically adds Oxygenator slide boost. Reset both to remove the automatic boost. Built-in passives remain intact.
- Numeric armor and Helldiver effects have sliders, step buttons and direct entry. Typed values snap to the nearest supported amount. The stock comparison appears only for changed amounts.
- In Share effect, choose Added only to find sets with an extra effect. Revert clears that setting on one armor. Undo cancels the revert. Stage changes and Apply to commit.

## Testing — Restore an effect across armor sets

- Open **Share effect** on Original, Use equipment or a reset tuner. Select recipients, choose **Stage resets**, then **Apply**. Each armor returns to its own default for that setting.
- Share popup controls stay inside the frame even with custom tuner sizes. Armor tuners use five groups by passive count. Source names remain in help.

## Testing — Share effect

- Choose **Share effect** beside Reset to copy one passive or effect value. Filter by name or class, select any matching sets, and use **Cancel** on a row to remove it. **Cancel all** or Escape closes the popup without changing earlier drafts.
- **Stage selected** replaces just that setting on selected sets. Review and use **Apply** to save. Global Helldiver choices still take priority.
- Armor sets and the picker now have Light, Medium and Heavy sections based on original weight. Temporary class changes keep their place.

## Testing — Oxygenator and armor menu

- Separated Oxygenator slide speed and duration. Moved the base passive to the top and named shared effects by their source passives. Added a delay picker for existing Integrated Explosives armor.

## Testing — armor stacking follow-up

- Corrected the sprint label and added the separate Oxygenator slide boost. Extended the additional armor picker to +100 and grouped armor effects by passive count. Existing choices keep their saved meanings.

## Testing — December 12, 2026

- Added 13 local and per-armor choices, corrected pending swap cancellation and original package reset, and separated kit rating from regular attribute reads.
- Added variable component layout checks, pending movement inputs and more specific help for shared tuner families.

## 0.9.4 — experimental candidates — December 9–10, 2026
- Two verified player packages; newest build `ae13ffa26953`, previous build `25742e8f8993`.
- Automated build checks passed according to the supplied reports; in-game testing not run in those reports.
- Public asset uploads pending. See [experimental notes](docs/EXPERIMENTAL-0.9.4.md).

## 0.9.2 — first public stable release — December 7, 2026
- Improved on-foot first-person camera tracking.
- Improved delayed extra-round selection and reset readback.
- Organized equipment and support call-in coverage, with difficulty and faction icons.
- Owner-tested baseline; automated host tests passed. Actual game modes and combinations still have limitations.

Only approved stable versions are listed here. The original tested ZIP is available unchanged on the [v0.9.2 release page](https://github.com/SpartanGamesDoesRandomThings/0/releases/tag/v0.9.2).

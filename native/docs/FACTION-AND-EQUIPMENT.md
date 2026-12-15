# F7 batch editing on testing

## Enemies

Open **Enemies** and choose **Terminids**, **Automatons** or **Illuminate**. The first item in each list is **All Terminids**, **All Automatons** or **All Illuminate**. Clear the item search if it is filtering the list. The middle column jumps to **Attack damage** or **Health & movement**. Edit the multiplier on the right with the normal number input, slider or arrow buttons.

For example, set Health to 1.5 and Movement speed to 0.8, then Apply. This requests 50% more main health and 20% lower movement speeds. Apply computes each value from stock and saves the individual edits. The multiplier tools return to 1×. Discard clears pending changes. Reset on a multiplier followed by Apply clears saved overrides for that stat across the faction, including individual exceptions. Save a preset first to preserve exceptions.

Individual pending edits take priority. Standard and durable damage override the combined damage setting when staged together. Integer results round to the nearest whole number. Unsupported values, missing originals and known cross-faction links are skipped. Item search does not narrow the operation.

## Spawn tuning

Under **Enemies**, choose **Terminid Spawns**, **Automaton Spawns**, **Illuminate Spawns** or **SEAF Spawns**. Choose the first **All** entry to change weights across that tab. Combat multipliers stay on the original faction tabs. Clear the search to see the full list.

- **Unit rosters** contains per-unit difficulty weights from D1 through D11. Select a unit below All to edit individual difficulties.
- **Group compositions** scales group selection weights. Open a patrol, reinforcement, guard or other group in the left list for its individual settings. SEAF has only rosters in this build.
- **Other Spawns** keeps the 19 rosters without a confirmed faction separate. **All Unassigned Spawns** affects those rosters alone.

Matching unit names share a page. The middle column distinguishes independent rows and families. Search by the original row ID to find a variant.

Weight changes affect the next mission. Scaling every relative weight equally may leave probabilities unchanged. Group size, spawn caps and patrol intervals are separate. Health and speed may require new spawns. Damage pages sharing a record can change together. The batch stages one edit per link. Values follow ordinary editor persistence and applicable host rules.

## Vehicles

Choose Copy beside a compatible value or use Copy section. In the matching tuner, To Mechs, To Tanks or To FRVs stages matching values on the other mechs, tanks or FRVs of the source class. Paste section and Paste all retain their existing scopes. Floating-point values and integer health are supported. Shared mounts show linked targets in help. Edit the original record once. The clipboard excludes shared targets, selectors, ambiguous destinations and pending destination edits. Pasting is a one-time copy.

## Weapons and stratagems

- In solo, open **Weapons → Primary or Secondary → weapon name → Weapon slot & grip**. Select **Weapon slot (armory)** in the right column. The page stays under its original category. Apply, reopen the armory and re-equip. Reset returns the factory slot. The picker requires a matching live 32-byte record, type, original category and known value. Support pickup conversion is unavailable.
- In **Weapon slot & grip**, set **One-handed** to Yes or No. For support gear open **Stratagems → Support Weapons → weapon name**. A missing record or incompatible loader displays a reason in the detail area. Re-equip or respawn. Some hip-fire animations require both hands. Reset restores the original grip.
- On call-ins offering unlimited mission uses, including Orbital Laser, enter 0 and Apply before launch. A positive count limits uses. Reset releases the override. Cooldown and rearming remain independent.

## Verification

Test on a new local mission. Compare a saved preset before and after restoring settings. Check all three factions, two difficulties, a shared attack, both Maelstrom pods, an ordinary weapon and a support weapon. Check the fourth Orbital Laser use after cooldown. Automated catalog and mock checks cannot verify gameplay.

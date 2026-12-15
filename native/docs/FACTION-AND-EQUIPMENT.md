# F7 batch editing on testing

## Enemies

Open a Terminid, Automaton or Illuminate page. The footer names the whole faction. Click the stat name to cycle through roster weights (D1–D11), group selection weights, both attack damage types, standard damage, durable damage, health and movement speed. The search box does not narrow this operation.

Use + or − in steps of 0.1×. Click the faction or number to return the selector to 1×. Stage computes each value from its own original, so 1.5× followed by 2× uses twice the original after the first edit is applied. Integer stats round to the nearest whole number. Zero weights stay zero. Out-of-range results, unavailable originals, pending edits and known cross-faction records are skipped. Check the counts, review the changes and Apply. Discard clears the entire pending list. Reset stages removal of saved overrides for the selected stat, including individual edits in that scope. Save a preset first to keep exceptions.

Weight changes affect the next mission. Scaling every relative weight equally may leave probabilities unchanged. Group size, spawn caps and patrol intervals are separate. Health and speed may require new spawns. Damage pages sharing a record can change together. The batch stages one edit per link. Values follow ordinary editor persistence and applicable host rules.

## Vehicles

Select a row and Copy stat, or use Copy section. Paste to class stages matching values on the other mechs, tanks or FRVs of the source class. Paste section and Paste all retain their existing scopes. Floating-point values and integer health are supported. Shared mounts show linked targets in help. Edit the original record once. The clipboard excludes shared targets, selectors, ambiguous destinations and pending destination edits. Pasting is a one-time copy.

## Weapons and stratagems

- In solo, search for Armory slot under Loadout on eligible primary and secondary weapons. Apply, reopen the armory and re-equip. Reset returns the factory slot. The picker requires a matching live 32-byte record, type, original category and known value. Support pickup conversion is unavailable.
- Search One-handed in Handling on the weapon or support call-in. Re-equip or respawn. Some hip-fire animations require both hands. Reset restores the original grip.
- On call-ins offering unlimited mission uses, including Orbital Laser, enter 0 and Apply before launch. A positive count limits uses. Reset releases the override. Cooldown and rearming remain independent.

## Verification

Test on a new local mission. Compare a saved preset before and after restoring settings. Check all three factions, two difficulties, a shared attack, both Maelstrom pods, an ordinary weapon and a support weapon. Check the fourth Orbital Laser use after cooldown. Automated catalog and mock checks cannot verify gameplay.

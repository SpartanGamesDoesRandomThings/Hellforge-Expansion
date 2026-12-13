# Extra Armor and reload speed on build 25480438

## What the owner verified

The owner reported a substantial reload improvement in [f427fa3](https://github.com/SpartanGamesDoesRandomThings/Hellforge-Expansion/commit/f427fa330dca6dbf5d76b5f404203f59e873439e). The earlier DP-40 session accepted 20× support reload with zero recorded attribute reads. In the follow-up, all nine tracked starts matched and changed speed. The table shows the last input and request for each slot.

| Selection | Matched / requested | Native speed | Speed passed to the game |
| --- | ---: | ---: | ---: |
| Primary | 4 / 4 | 1.00 | 20.00 |
| Sidearm | 2 / 2 | 1.607 | 32.143 |
| Support | 3 / 3 | 1.10 | 22.00 |

These are speed inputs. Refill and ready-to-fire times were not measured. Preserve the existing speed multiplier, held item and resource checks, ability matching, solo mission scope, one adjustment per start and Helldiver override precedence. Reset must restore the kit setting. Keep automatic reload triggers independent. Recheck with native timing, 2× and 20× on each slot before changing the upper range.

Ammo capacity, sidearm draw and sidearm recoil have separate passive stat rows (12, 16 and 17). Limb health had zero recorded lookups in the earlier session. These are candidates for targeted checks. No failure was established for those four settings. A zero count may mean the relevant event never happened.

## Why the rating keeps climbing

The [HFE stock reference](passive-stock-25480438.json) matches the executable fingerprint prefix F5FEE03DCFDB used in the upstream [armor data](https://github.com/SkyeShade/HD2Runtime/blob/a8c53396eb345c9fd79dae36a6f8564e85b4173a/domains/armor_stats.lua). SkyeShade's [armor research](https://github.com/SkyeShade/HD2Runtime/blob/a8c53396eb345c9fd79dae36a6f8564e85b4173a/docs/armor-stats.md#where-the-numbers-come-from) and [curve evaluator](https://github.com/SkyeShade/HD2Runtime/blob/a8c53396eb345c9fd79dae36a6f8564e85b4173a/runtime/armor_stats.lua#L117-L127) distinguish two calculations. The display uses 50 + 50 × internal armor. The native damage factor interpolates between points, then remains 0.65 at internal armor 3 and higher. This is a plateau in the output. Removing a clamp on the input alone would still return the final point.

| Stock DP-40 extra | Internal armor | Display | Expected armor factor |
| ---: | ---: | ---: | ---: |
| 0 | 1 | 100 | 1.00 |
| +1 | 2 | 150 | 0.75 |
| +2 | 3 | 200 | 0.65 |
| +4 | 5 | 300 | 0.65 |
| +1,000 | 1,001 | 50,100 | 0.65 |

The factor is one part of damage calculation. Hit location, damage kind, active effects and rounding also matter. The [community damage table](https://helldivers.wiki.gg/wiki/Damage_Falloff) corroborates the ordinary 100, 150 and 200 points. Thresholds depend on the kit's actual starting value, including native padding. Do not hard-code +2 for every armor.

The owner noticed little difference between +2 and maximum. The second capture retained 50 default and 14 +2 health intervals, none at maximum. Fifty of the 64 intervals began at 1 HP. The earlier capture had 211 kit rating reads at maximum. Neither read counts nor these intervals establish a controlled comparison. The table above is a build-matched prediction. Recheck the fingerprint after updates.

## How HFE could extend protection

1. Keep the stock behavior and saved indices by default. Explain the threshold in the existing Extra Armor help. A higher tuner cap or a second native bonus will not change the final curve point. Upstream marks shared class and damage curve data read-only.
2. For protection tied to Extra Armor, an opt-in solo extension could use the existing HfDamagePreEvent handler in [options.cpp](../native/src/options.cpp). Resolve the effective kit value including native bonuses and the winning HFE request once. If identity or base value is uncertain, leave damage unchanged. Avoid using the last armory read as proof of the current hit's armor.
3. Apply only the incremental factor above 200. For example, a design target of 0.52 at rating 250 would require 0.52 / 0.65 = 0.80 before native armor, assuming the hit follows this curve. Applying 0.52 twice or reapplying the native 0.65 would overprotect. This example is a proposed balance choice, not a measured game rule. Start with verified hit categories. Do not assume that every damage kind passes through the same curve.
4. If reliable total armor is unavailable, a separate incoming damage multiplier with 1× neutral is simpler. Label it independently. Keep canceled hits, forced kills, god mode and nonlocal targets untouched. Compose existing explosion and impact adjustments once, avoid a second rounding step and keep all saved settings backward compatible.

## Verification plan

Retain bounded samples per kit, setting and damage kind so repeated ticks cannot crowd out earlier comparisons. Record sample drops and distinguish actual HP lost from incoming amounts. Compare single, nonlethal hits from the same source to the same body region on DP-40 at default, +1, +2, +4 and maximum. Start with full HP, no healing, shields, direct mitigation modifiers or survival triggers. Keep boosters constant. Separate any interval with several hits, a life change or 1 HP. Verify a padded kit, armor swaps, global reset, unsupported hits and non-solo pass-through. Re-run the armor callback and sharing tests, UI contract, host suite and both Windows profiles for runtime changes.

No native curve edits or new damage scaling were made in this investigation.

## Implementation update — Extended scaling

The owner selected a fixed Extra Armor threshold of +2 for both kit and Helldiver requests. This supersedes the proposed total-rating threshold and optional mode above. Native armor stays untouched. The effective winning bonus is resolved with the same solo kit and passive checks used by the rating callback. The extension uses the requested bonus directly so a change in armor weight cannot activate it on an unmodified kit.

Above +2, HFE multiplies incoming direct damage by max(0, 65 − 10 × (bonus − 2)) / 65. The game still applies its own armor afterward. On the 0.65 plateau, +3 gives 55% damage received, +8 gives 5%, and +8.5 gives zero. These are expected factors before other modifiers and rounding. On light armor, the native curve can still change between +2 and +3. Positive fractions round to whole damage with a minimum of one until the multiplier reaches zero. Explosion and impact modifiers combine before one rounding step. Projectile, ricochet, beam, explosion, impact and ability hits qualify. Status ticks, flat damage, drowning, bleed-out, unknown categories and forced kills pass through. Other effects of a canceled hit can still occur.

The [build-matched passive catalog](https://github.com/SkyeShade/HD2Runtime/blob/a8c53396eb345c9fd79dae36a6f8564e85b4173a/sdk/ArmorPassiveCatalog.json) describes Servo-Assisted limb health as a direct 1.5× multiplier. No shared rating curve or verified equivalent plateau was found. Compare limb_health_samples at stock, 1.5×, 2× and 20× across fresh spawns and matched hits. A static maximum alone cannot rule out a change in injury thresholds. No inferred limb scaling or changes to spawn stats were made.

## December 13 playtest

The owner confirmed Extended Extra Armor in the DP-40 solo test on the native source from 6d27964. These retained samples show what HFE submitted before the game applied native armor. They do not measure final HP loss.

| Extra Armor | Incoming | After HFE | Kind |
| --- | ---: | ---: | --- |
| +3.9 | 113 | 80 | Explosion |
| +5.9 | 113 | 45 | Explosion |
| +8.5 | 32 | 0 | Ability |
| +8.5 | 47 | 0 | Explosion |
| +8.5 | 19 | 0 | Projectile |

The export retained 64 limb snapshots, comprising 16 default, two at 2× and 46 at 20×. Maximums remained 85 head, 60 chest, 35 per arm and 45 per leg. The main HP maximum stayed at 125 in the health intervals. The kit recorded no Limb Health modifier lookups. Some limb HP readings were negative while injury flags remained clear. Regeneration settings also changed during the session. The two sample streams are independent. Do not pair them by array index or diagnose a shared armor cap from these results.

Preserve these observations separately from the working reload and armor changes. Verify injury thresholds and the timing of modifier reads in a future isolated test with stock regeneration and fresh spawns. No raw exports are committed.

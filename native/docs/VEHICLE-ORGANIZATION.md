# Vehicle stratagem organization

Scope: build 25480438, authorized local/offline HFE only. Existing source catalog: 11 vehicle pages, 2,472 rows, nine call-ins. All are retained.

| Class | Catalog pages |
| --- | --- |
| Mechs | EXO-45 Patriot, EXO-49 Emancipator, EXO-51 Lumberer, EXO-55 Breakthrough |
| Tanks | TD-110 Maelstrom, TD-220 Bastion MK XVI |
| FRVs | M-102 Gunner, M-103 Supply, M-104 Incinerator, FRV (Super Earth variant) |
| Other | GATER Oil Rig |

The last two map variants have no call-in mapping; do not invent one. Vehicle call-ins remain in Stratagems. Body controls are grouped separately from mount controls. Each existing mount keeps its own ammunition, handling, fire, projectile/damage, and armor fields as applicable. Armor zones are grouped by mobility, cabin/access, external systems and hull/panels; each row retains the original zone name. Actual per-item art is preferred; fallback badges distinguish the vehicle class. Existing saved field identities and live record addresses are unchanged. Dev Studio layout exports that refer to renamed section titles may need updating; stored stat presets are unaffected by these display names.

Mapping caveats:
- Maelstrom slot 3 and slot 4 share a factory missile pod resource and tuning records. The catalog loader corrects the erroneous slot-4 ownership metadata; the actual mount selection offsets remain 72 and 96 respectively. Do not fabricate distinct damage/weapon records. 
- Gunner and the Super Earth FRV have shared factory gun resource references. Retain both pages and expose the sharing.
- Maelstrom driver gun and Bastion cannon already have mapped factory alternate projectile selectors. Keep them mount-specific.
- Lumberer left gun and Incinerator FRV gun have mapped damage, handling and fuel/capacity rows rather than a normal projectile swap. Do not present a fabricated projectile for a flame stream.
- Future HFE selectable-ammo work must preserve all factory modes, with up to three additional optional modes per independently addressable weapon. Mounted weapons require independently verified runtime support and flame streams require a distinct typed mapping. This commit does not implement that runtime expansion, per-vehicle FPV, new SDK fields or unverified weapon records.

Validation: `sh native/tests/run-host.sh` (CI from feature branch); navigation regression checks all bundled vehicle rows, stable key uniqueness, mount ownership, family counts, health, motion, armor zones, and factory alternate grouping. Windows DLL build and in-game tests remain required; do not promote automatically.

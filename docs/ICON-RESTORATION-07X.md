# 0.7.x item icon restoration — isolated development
Base: December integration candidate eac9fe986b04748de6e85f02e706ec0b9a4a07a43e74cd8a567a8567ad6958e2; incorporates the isolated prior icon restoration commit. Do not merge or publish until the current test candidate has been tested and the owner approves.

* The 0.7.9 archive and candidate have identical faction, enemy, booster and registry blob IDs. The 0.7.9 game-icons.bin was an optional locally extracted cache, not an archived shipped asset.
* The 0.9.x renderer prioritized kind-10 weapon portraits over original item sprites. The new presentation module prioritizes exact game kind-0/1 sprites, then shipped kind-11 monochrome masks. No stratagem assets, gameplay records, tuners, metadata, DLL or release files were modified.
* 60 masks reproduce the original 0.7.9 HUD paths; 46 use the alpha channel of the existing item render as a recognizable 2D fallback. Those 46 are not claimed to be original game sprite artwork. The local game sprite cache overrides them when present.
* Faction tabs and fallback rows share explicit faction-name mapping and render the existing pinned 0.7.9 emblems without theme tint. Bundled emblems load after the optional game cache so it cannot shadow them.
* Rebuild: `python3 native/tools/generate-legacy-item-icons.py`. Verify: `python3 native/tests/legacy_icons.py` and `sh native/tests/run-host.sh`. Before integration, compare in-game before/after screenshots, including with and without game-icons.bin; check stratagems unchanged, item icons and faction badges.
* Existing test build intentionally untouched. This new feature branch uses existing CI; no stable promotion.
* Follow-up: atlas parsing is transactional, rejects truncated/duplicate entries, ignores transparent sprites and falls back to the stock cache on invalid local data. Exact-ID presentation mappings stay available across build changes without altering gameplay compatibility checks. Enemy, melee and mission rows use labeled fallback badges if art is missing. The host suite now includes parser regression tests. Real before/after screenshots and owner confirmation remain required.

* Cache layering follow-up: load the stock game cache before the local cache, preserving stock-only entries and visible stock icons when local entries are transparent. A valid local icon retains precedence; a malformed local atlas is ignored transactionally. The host fixture covers partial, corrupt, missing, and identical-path caches.

## Items with alpha-derived fallback (original local sprite preferred)
- AR-11 Arbitrator
- ARC-12 Blitzer
- CQC-19 Stun Lance
- CQC-2 Saber
- CQC-30 Stun Baton
- CQC-42 Machete
- CQC-5 Combat Hatchet
- CQC-72 Entrenchment Tool
- CQC-73 Entrenchment Tool
- DBS-2 Double Freedom
- FLAM-66 Torcher
- G-10 Incendiary
- G-109 Urchin
- G-12 High Explosive
- G-123 Thermite
- G-13 Incendiary Impact
- G-142 Pyrotech
- G-16 Impact
- G-23 Stun
- G-3 Smoke
- G-31 Arc
- G-4 Gas
- G-48 Giga Grenade
- G-50 Seeker
- G-6 Frag
- G-60 Anti-Tank Seeker
- G-7 Pineapple
- G-8 Immolation
- G-89 Smokescreen
- G/40-K Melta Mine
- G/SH-39 Shield
- GL-15 Evictor
- K-2 Throwing Knife
- LAS-12 Sai
- LAS-13 Trident
- LAS-22 Shear
- LAS-5 Scythe
- LAS-7 Dagger
- P-34 Breacher
- P-72 Crisper
- R/40-K Hot-Shot Marksman Rifle
- SG-88 Break-Action Shotgun
- SG-97 Sweeper
- SMG/FLAM-34 Stoker
- TED-63 Dynamite
- TM-1 Lure Mine

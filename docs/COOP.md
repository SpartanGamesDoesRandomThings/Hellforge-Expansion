# Co-op on testing

Use a private HellForge lobby and the same testing build. HFE is a shared gameplay mod. If a friend lacks it, HellForge must load the matching copy through Mod Sync or a manual installation. Review the mod and its source before accepting any download. A machine running no HFE code cannot read the HFE table.

| Joining player | Everyone plays with my editor changes off | On |
| --- | --- | --- |
| Matching HFE installed independently | Keeps personal HFE edits | Follows host |
| HFE loaded from HellForge's .synced folder | Follows host | Follows host |

The running copy determines the rule. A manual installation counts as independent. A downloaded replacement for an older local build counts as synced. Enable the option under Mods → Mod Sync → When I host to enforce the host's edits for both groups. HellForge manages its own editor separately.

Apply edits in F7. HFE shares up to 512 accepted numeric live or stat fields in saved identity order, 64 changes per 1.5-second pass on the ship or in a mission. Normal equip, respawn and mission timing still applies. Other mods or Local Stats can take priority. Host-only actions, solo handlers, spray profiles, compound choices, 64-bit references and personal preferences stay outside the table. HFE never sends preset files. A joining player following the host cannot apply pending edits until leaving host control. HFE releases borrowed values and queues saved personal values for normal restore.

## Two-machine checks still needed

1. Save different values for the same supported numeric field on two machines. With sharing off, join from an independent copy. Check both live values and the corresponding gameplay effect.
2. Repeat with a Mod Sync copy. Join late, change and reset the host value, then leave. Check the local journal and preset contents remain unchanged.
3. Enable host sharing and repeat with both kinds of joiner. Check that an unmatched personal edit is suspended, Apply is blocked, and both personal edits return on leaving.
4. Repeat across a mission transition and a respawn. Check stock editor conflicts separately. Check solo reload and armor behavior again after leaving.

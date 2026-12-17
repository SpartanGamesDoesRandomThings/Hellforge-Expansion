# Weapon workspace (development)

Scope: Primaries, secondaries, throwables. Uses the existing build-25480438 catalog and field identities, not a second gameplay database. No edits to multiplayer progression, account inventory, or game-save files.

- Item groups use catalog subtitles, prioritized by weapon class; unknown future groups sort after known ones. Item search accepts class, name, and stable catalog ID. Existing Dev Studio ordering overrides remain in place.
- Attachment fields use an Attachments family, armory traits use Armory presentation, and combat status type/strength fields share a Status effects family while retaining payload context. These are existing SDK mappings; availability and shared-record semantics remain unchanged. Status reference labels and notes are shown when present.
- Weapon profile is temporarily disabled in the active menu. The previous implementation opened from the weapon page footer. The local title, description, manual 0–25 tracking level and review status persist separately in weapon-profiles-v1.json under HFE settings. They are HFE notes, not game XP, unlocks, armory localization, or equipped attachments. Save is explicit; Back discards unsaved edits. Clear draft + Save clears the displayed values. The profile is keyed by catalog ID (legacy category/name fallback), and writes merge under a lock to preserve unrelated entries. A malformed or newer file is preserved. Presets and Reset tuners do not modify profiles.
- The separate View mapped uses button and screen are removed; inline record-use context remains in the stat help text. Existing attachment stat rows affect shared attachment definitions; do not promise weapon-specific copies. No new runtime field offsets or attachment registration are introduced.

- Left/right reload-menu weapon-function assignments and the legacy side-alignment selector are retired from the active tuner registry (including imported aliases). Historical built-in catalog rows remain as source data only. Old preset/journal identities cannot resolve to editable fields; unrelated saved data is preserved. Factory projectile selectors, native alternate projectile bindings and HFE additional ammunition remain available.

## References and gaps

- SHODAN-HORAI/SHODAN-Stat-Editor, main tree 1072b9b8e8263508f700349fd1e209f51bc4275a, README.md: https://github.com/SHODAN-HORAI/SHODAN-Stat-Editor/blob/main/README.md — attachment categories, shared attachment effects, name/description editing in offline editor. Reference only; no GPL implementation copied.
- Arrowhead official customization help: https://arrowhead.zendesk.com/hc/en-us/articles/20085880128796-How-do-I-access-weapon-customisation — player level 10 prerequisite, armory customization.
- https://helldivers.wiki.gg/wiki/Attachments — weapon-level progression and weapon-specific choices. 25 is a manual HFE tracking scale, not an enforced game cap.
- native/sdk/hellforge_customization.h: add_attachment registers a new item for mod-added weapons; add_pattern registers a new pattern. Neither is a setter for equipped vanilla attachments. The inspected SDK has no documented setter for existing weapon XP or existing localization. These remain unimplemented, along with new attachment models/patterns. The source catalog already contains 56 primary, 25 secondary and 23 throwable objects; future additions remain data-driven.

## Validation

Host test covers profile encoding, unknown metadata, isolation, invalid version and catalog coverage, plus class and payload grouping. Run native/tests/run-host.sh. Windows/game validation still required: verify both removed footer controls are absent, stat help uses the full width, attachment section shared changes/reset, status type/strength pairing, global/local search, Dev Studio layout and preset independence. No claim of live game testing or release stability.

## One-handed mode and SHODAN imports

In F7, select a primary or secondary under Weapons, or a support weapon under Stratagems → Support Weapons. Find **One-handed** in Handling or use search. Select Yes for one hand or No for two. Neither button lights up when the current value is unknown and no choice is staged. You can stage either choice before loading the record. Select Apply in solo play on the ship or in a mission. The next equip or spawn uses a confirmed change. A failed readback leaves the edit pending. Reset releases HFE's override. Hip-fire animations can break on weapons designed for two hands.

SHODAN import also recognizes one-handed mode, sway, ergonomics, lock-on range, stationary firing, wind-up and wind-down. Preview the import before applying. The exact weapon and target field must exist. Unmatched values remain unmapped.

For a call-in with a mission limit of 1–100, set 0 for unlimited uses. Apply before launch. This leaves cooldowns and Eagle charges per rearm alone. Reset restores the underlying limit.

### If Apply leaves a pending choice

HFE checks the equipment field, the exclusive component and then the SDK EquipmentTypeRecord lookup by weapon resource. The type lookup works independently of the held item. A missing record leaves the choice in Pending. Discard cancels the queued choice. A queued edit is not saved until confirmed. If the loader never provides the record, export a fresh detailed session report after equipping it.

For spawn weights, stage an eligible alternative at a positive weight and the unwanted row at zero together. Apply processes positive weights first. HellForge can reject the last eligible spawn in a family for a planet to prevent a crash. A protected row stays pending at the requested value and the game keeps its previous weight. Change the selection or discard the pending edits. A low positive weight is still eligible.

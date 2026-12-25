HellForge Expansion 0.9.5 — December experimental development candidate
F7 field editor for the local HellForge game build 25480438

Install
Extract the outer GitHub Actions artifact once. Check SHA256SUMS.txt against the inner experimental player ZIP. Use that inner ZIP in HellForge. Back up your presets and the owner-tested 0.9.2 player ZIP before replacement.
In HellForge, choose Mods > Add mods and select the player ZIP. Accept Replace for hfe.field-console and enable HellForge Expansion. Start a session and press F7. The original F8 editor is optional. Keep a copy of your previous ZIP for rollback. The separate Developer Studio still uses F9.

Extra ammunition
In solo play, equip a weapon with extra rounds configured. Hold reload and cycle with the native ammo control or the indicated free direction. Release reload to close the wheel.

Find a field
Choose a workspace, an equipment family, an item and a section. Click a divider to collapse or expand it. Ctrl+F opens global search. Combine an item name with a field, such as "Liberator velocity". Arrow keys move the focus outline and Enter selects a control. Page Up and Page Down move between items in the current list. Right-click a field to stage a reset. Use Apply to submit staged edits. Yellow means pending.

Shared ammunition and effects
On a mapped field, the detail panel shows the record table, numeric ID and an example user. Select View mapped uses for the full list. A projectile picker changes which round an attack selects. Editing that round’s flight or damage record can affect other users of the record. The list combines catalog evidence and supported registered mod content at editor initialization. It does not track every weapon fired in a session.

Settings
Controls configures the editor and first-person shortcuts. First-person starts unbound. Assign a free keyboard key, close F7 and press the key in game. F8, F9, Esc, the editor shortcut and assigned preset shortcuts are reserved.
Interface controls scale, theme, help, navigation memory and background.
Hover starts muted. Sounds provides source assignment, audition and mute for seven actions. WAV cues have individual volume in 10% increments. Native events use the game's mix. Runner music, jump and impact each have their own volume.
HF Expansion contains God mode, global infinite ammo, unrestricted beacon landing, first-person view with eye position, and the host mission timer. Settings take effect automatically. Gameplay options target solo play. Open Reload assistance in HF Expansion to set separate automatic reload thresholds for primary and secondary weapons.
Changing the global ammo choice clears existing weapon exceptions, as in 0.7.9. Apply a local infinite-ammo choice on a weapon to override the new default. Choosing the already selected global value leaves exceptions in place.
The global beacon option requests relaxed landing checks across 71 mapped call-ins. No restores the existing game rules for records controlled by Expansion. The old per-stratagem overrides are retired. The previous global relaxed preference is used when migrating. Other mods can hold records.

First-person status
The camera follows the solo Helldiver's head on supported on-foot camera updates. Open Settings > HF Expansion > Camera to adjust height and forward position in centimetres. Turn body with camera rotates the upright solo avatar toward the horizontal view direction. Vehicle first-person can be enabled independently for FRVs, tanks, exosuits and GATER. Unknown mounts and unconfirmed camera rigs use the game view. The status in HF Expansion and the exported report distinguish a requested view from an applied camera pose. Vehicle transitions and different camera modes still need mission verification.

Apply and saved work
An accepted edit requests a refresh of the supported live handlers. Resetting a boot-time field removes the accepted saved override immediately. Its live value may persist until the next game launch. Some records are read only when a weapon is equipped, an entity spawns, a mission loads or the game starts. The SDK reports when it accepts a write. A mismatch between the request and observed value keeps an explicit edit pending. Settings > Export logs > Diagnostics / research is Off by default. Turn it On to record field identities, recent Apply or restore history and mapping evidence; turn Off to pause collection. Existing reports can still be exported to Desktop.
Presets keep their existing format. Import or export via the Presets menu. Your Crimson v4 design is bundled.

Hidden arcade
Click either word in the title. Choose a tab or press 1–4. Switching tabs pauses a run. P resumes or pauses, R resets and Space starts or retries. Scores last for this session only. Arcade rewards have no effect on your loadout.
1 Hellpod Runner — Jump with Space or Up. Slide under drones with Down or S. Every five clears raises the threat. Approaches speed up and obstacle patterns shift.
2 Helldriver — Use A/D or Left/Right to meet blue SEAF-Chan markers at the line. Each rescue earns 100 points times your multiplier. Every fifth consecutive rescue increases the multiplier up to 5x. A miss breaks your streak. Anything else costs one of three hull points and breaks your streak. Waves get faster and more crowded.
3 Pelican Extraction — Tap Space or Up to boost through the beacon gaps. Coast to descend. Avoid the ceiling and ground. The route gets faster and narrower.
4 Playlist — Select any song to play it across the arcade. Shuffle starts by default. In order follows the list. Repeat one loops a track. Next song skips it. Settings > Sounds controls music (50% initially), jump/reward (50%) and impact (45%). Saved volumes take priority. Menu sounds mutes all three. If Windows cannot play the MP3s, a local assets/runner-custom.wav (16-bit PCM mono/stereo, up to 4 MB) or the original synthesized loop takes over.

Remove or roll back
End the local session. Disable HFE in the HellForge Mods manager. To restore the owner-tested release, select Mods > Add mods, choose the original 0.9.2 player ZIP, accept Replace, and enable it. Retain saved preferences and presets for recovery.

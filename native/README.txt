HellForge Expansion 0.9.4 — December experimental development candidate
F7 field editor for the local HellForge game build 25480438

Install
Extract the outer GitHub Actions artifact once. Check SHA256SUMS.txt against the inner experimental player ZIP. Use that inner ZIP in HellForge. Back up your presets and the owner-tested 0.9.2 player ZIP before replacement.
In HellForge, choose Mods > Add mods and select the player ZIP. Accept Replace for hfe.field-console and enable HellForge Expansion. Start a session and press F7. The original F8 editor is optional. Keep a copy of your previous ZIP for rollback. The separate Developer Studio still uses F9.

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
An accepted edit requests a refresh of the supported live handlers. Resetting a boot-time field removes the accepted saved override immediately. Its live value may persist until the next game launch. Some records are read only when a weapon is equipped, an entity spawns, a mission loads or the game starts. The SDK reports when it accepts a write. A mismatch between the request and observed value keeps an explicit edit pending. Settings > Export logs includes field identities and the recent Apply or restore history.
Presets keep their existing format. Import or export via the Presets menu. Your Crimson v4 design is bundled. Clicking the title opens the HFE arcade. Click either game or press 1/2 to switch; active runs pause when switching. Hellpod Runner: Space/Up to jump, Down/S to slide under drones, P to pause, R to reset. Threat rises every five cleared hazards. The best score is retained for the current mod session. The original HFE chiptune is synthesized locally; for a personal music replacement, place a valid 16-bit mono/stereo PCM WAV (data chunk up to 4 MB) named runner-custom.wav in assets and reload the mod. Settings > Sounds controls music, jump and impact; Menu sounds is the master mute. New defaults are 35%, 50%, 45%; existing preferences are retained, and music has a fixed 55% output ceiling.

The private Actions download contains the player ZIP, SHA256SUMS.txt and build-report.json. Matching source, SDK headers, tests and research are in the development repository at the commit named in build-report.json.

Helldriver: a four-lane top-down endless driving game. Space starts/redeploys, Left/Right or A/D moves one lane, P pauses/resumes, R resets. Ram Terminids (+100), Automatons (+150) and Illuminate (+200); consecutive enemy hits earn up to 5x. Avoid SEAF (+25 for safe passage, -100 and one hull for friendly hits) and debris (one hull). Three hull points per run; damage resets the combo. Wave speed and variety increase with threat, with at least one open lane per wave. The best score is session-only. Both arcade games share the quiet soundtrack and existing audio preferences. No rewards modify the actual game.

Remove or roll back
End the local session. Disable HFE in the HellForge Mods manager. To restore the owner-tested release, select Mods > Add mods, choose the original 0.9.2 player ZIP, accept Replace, and enable it. Retain saved preferences and presets for recovery.

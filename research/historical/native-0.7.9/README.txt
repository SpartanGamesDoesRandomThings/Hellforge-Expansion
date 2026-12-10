HellForge Expansion 0.7.9 — Crimson native editor
Local HellForge game build 25480438, SDK 17 or newer

Between sessions, open HellForge > Mods > Add mods, choose this ZIP and accept Replace for hfe.field-console. Enable HellForge Expansion. The ZIP includes the Windows DLL for build 25480438. Press F7. Enable the separate Developer Studio mod to edit with F9. See DEV-DESIGN.txt for arranging the interface and exporting a portable layout. The original F8 editor is optional. Disable the old standalone companion if it is still installed to avoid duplicate gameplay handlers.

Apply submits staged changes and journals accepted fields. Basic scalar fields show their observed current value and SDK base. Reset uses the SDK's base, which can reflect another mod. A held scalar reports the observed value and remains pending. Yellow is pending and crimson is applied. A failed journal write can be retried using Apply. Actual effect timing depends on the field and active game instance.

New presets are saved in Downloads/HellForge Expansion/Presets. Older private and shared presets are also listed. Shared presets can be staged or saved as a private copy. A new preset contains its Expansion values in the same file. The launcher controls clean-exit sandbox copy-back. Keep the prior ZIP for rollback.

Settings includes native sound auditions, a master sound switch, interface scale, contextual help, navigation preferences and the existing log export. Native playback uses the game's volume mix.

Icons are loaded offline. Expansion first checks assets/game-icons.bin, then an existing HellForge editor atlas if available. If neither exists, the editor still works. To generate an independent cache, run tools/Prepare-Icons.ps1 from the unpacked or installed mod with -HellForgeCli pointing to the matching HellForge CLI executable and -GameData pointing to the game's data directory. Restart the session after generating the cache.

Presets → Export to Downloads copies the selected preset to the Windows Downloads folder. To import, put a .hd2rpreset.json there, enter its base name in Presets, then select Import from Downloads. Import and export use unused destination names. Stage a preset and Apply to activate its changes.

Disable or remove the mod in HellForge's Mods page. Version 0.7.9 targets the same mod ID and profile format as 0.6.1. Start with docs/CRIMSON-VERIFICATION.md for current results and live-test limitations.

0.7.9 controls
Weapons > Primary contains the weapon families. Mission & Planet > Planets groups the global, faction and individual rules. Vehicle call-ins are under Stratagems only.
Programmable ammunition > Ammo control > Extend left or right adds rounds after an existing cycling selector on compatible weapons in solo play. Keep the weapon's existing side binding. Set Selectable ammo slots to 1–3, then fill the added projectile pickers and Apply. The regular programmable-binding mode still uses its original first alternate. Native fire mode/rate/ammo, the Stoker's firing ability and other native controls have their own data. The added rounds use the existing projectile override, so availability depends on the equipped weapon's firing path.
The Use button selects a valid alternate on the matching held weapon in solo play. Native wheel refresh depends on the game.
The temporary ammo indication uses the Expansion in-game overlay (SDK 19+) and features an icon when mapped. The game's native wheel layout stays stock. Game background in Settings switches between a clean F7 canvas and the translucent overlay.

0.7.9 controls
The Game background switch controls backdrop opacity. F7 leaves the game HUD alone.
Sound assignments maps each action to a native cue, Mute, or a sample. Samples use 10% volume steps. Native cues offer mute or the game's mix. Additional PCM16 mono/stereo .wav files in assets/sounds are loaded on the next launch.
Click either title word or the enabled logo to open Hellpod Runner. Space starts a run, jumps and restarts after impact. Back returns to the editor.
Numeric controls use small and tenfold steps. Hold to repeat. Reset stages a return to the base value. Input focus has a caret and outline. Edits remain staged until Apply.
God mode in Settings cancels solo player damage. The health tuner edits the spawn template and Expansion reports live current and maximum HP. Infinite ammo sets a default for supported projectile weapons. Apply an individual weapon override to make an exception. Reset the override to inherit the default.
Session research captures registered content and edit information when you save a session report. It is a snapshot, not a continuous combat recording.
For Armed Resupply Pods, use the native loadout slot for that booster and select the other booster as its companion. As a companion its gun model can be missing.

0.7.9: Changing the infinite-ammo master clears prior weapon exceptions. Afterwards you can override individual weapons. Preset reset asks for confirmation and reports any values the SDK declines. Shortcut capture lists F1–F24 keys without a detected conflict. Private bindings that another mod does not publish may be missed.

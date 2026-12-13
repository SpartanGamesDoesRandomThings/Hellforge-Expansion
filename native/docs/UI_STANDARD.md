Current release 0.7.0 is documented in CRIMSON-VERIFICATION.md and CRIMSON-RESEARCH.md. The following notes describe the earlier baseline.

# F7 interface

Keep Settings and Presets in the upper left, editor workspaces in the next row and field controls adjacent to their values. Keep partial numeric input visible. Use yellow for staged values and crimson for accepted values. Identify externally observed files and saved intent independently of active gameplay. Display actual names and applicable shared references with stable IDs available in search. Use exact integer formatting for numeric editing.

Settings exposes a master sound switch and independent volume controls for Hover, Click, Open, Apply and Discard. A step is 25 percent of the bundled cue amplitude, up to 200 percent. Zero silences that cue. Keep playback asynchronous and volume-scaled buffers immutable while in use. Verify audibility, timing and clipping on the player's audio device.

## Owner direction (2026-12-12)
The current testing UI is the reference. Follow [UI preservation](../../docs/UI-PRESERVATION.md). Lead with useful player-facing explanations and verified directional examples; technical details are secondary. Do not move or remove functioning controls to accommodate new work.

# HFE session capture

Owner direction (2026-12-13): Settings → Export logs → Diagnostics / research defaults to **Off** in both development and stable builds. Off pauses the HFE research journal, background discovery, mapping sweeps, catalog snapshots, periodic reports and research-only armor/limb/reload evidence. Normal gameplay handlers, edit validation, presets, ordinary loader/status messages and live editor readback remain available. On explicitly enables local research collection and may affect performance. The preference is saved across launches using a new shared key; legacy profile defaults are not migrated as opt-in.

## Session storage and export

- When enabled, local JSON checkpoints are written on changes, game-state transitions and unload. Discovery runs every 30 seconds in solo ship/mission; mapping sweeps use bounded batches. Session folder: `hfe-capture/<process-tick>/` beneath the SDK session logs directory.
- Turning Off saves a final checkpoint and full report, then stops automatic capture. Already collected data is retained. Turning On again resumes the same session's collection; off-period damage intervals are discarded rather than attributed to a research sample.
- Export logs to Desktop copies collected structured reports and category shards. When paused, it copies the last saved evidence without performing a new scan or report; if no capture exists, enable Diagnostics first. No automatic Desktop writes or uploads.
- Current implementation does not automatically write recovery ZIPs or collect raw loader log tails. Ordinary SDK logging remains independent. Explicit movement-action tracing also requires Diagnostics On and its own Start capture action.
- Build profiles retain their journal capacities (development 8,192 events, stable 2,048). Observations are not proof of gameplay effects or factory stock. No raw process dumps, input capture, account identifiers or raw external logs in research exports.

## Validation

Both profiles must pass host/Windows CI. Test in local gameplay with the toggle Off, On and Off again; verify that the research files stop changing when paused, gameplay features and readback remain functional, and Desktop export preserves the collected reports. Actual FPS and frame-time effects require in-game measurements.

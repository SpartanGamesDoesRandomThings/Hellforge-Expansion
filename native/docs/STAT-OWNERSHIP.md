# HFE stat ownership and conflict diagnostics

Scope: authorized local/offline play, modular stat ownership only. No release promotion.

## Intended contract
Priority: explicit HFE override > external mod layer > immutable build-matched stock. HFE must not touch fields the user has not edited or alter another mod's saved settings. Reset means release HFE's layer, not force vanilla. On a supported loader, the currently effective underlying layer resumes, even if another mod has changed since HFE applied. Do not cache a snapshot of a live external value and call it stock or restore it over a newer external setting.

Current SDK 17 set_live/set_stat does not offer a general per-field priority argument. HFE uses existing supported loader calls and verifies readback. The inspected loader historically ranked the stock editor and Local Stats above ordinary code mods (KNOWN_BUGS.md). Mod-list order may affect ordinary mod ordering; exact scalar ranking for the installed loader must be verified separately. Hook/event priority is not field priority. Do not claim guaranteed HFE precedence, change another mod's rank or files, use competing writes, or bypass loader arbitration. Request an official owner-scoped priority and release contract from HellForge if necessary.

## Evidence layers
- Stock: prefer independently verified, build-matched catalog data; for ordinary scalar records without a catalog base, use the SDK 17 reported base only on a successful read with a null base-mod pointer (the SDK defines this as the game's own base, excluding Local Stats and live edits). Never substitute the current/live number, a preset or an external mod's base. Mod-created records without catalog stock keep their separate author-default label. Unknown remains correct when no trusted source is available.
- SDK base: explicitly identified as a loader base; mod ID refers to this base, not necessarily the live writer.
- External saved entry: read-only HellForge mod-stats.json / Local Stats / session changes.json evidence, not proof of the currently active value.
- HFE: staged or accepted/saved request, separately from live readback.
- Live: SDK observed value; matching a request does not prove exclusive ownership. Mismatch may mean loader priority, delayed application, or another writer.

## Implementation
stat_ownership.h is a pure evidence classifier with host tests; stat_ownership.inc adapts the existing HFE state without owning writes. Scalar tuners show [EXT] for known external evidence, [!] for mismatched HFE requests, [?] for unattributed differences. Hover help explains sources and reset behavior. Settings > Mod conflicts displays known candidates (external saved records, HFE requests, previously inspected differences), not an exhaustive scan. Refresh rebuilds the candidate list; displayed rows read live. Compound/choice/planetary/special tuners remain outside this first classifier.

Existing log export includes up to 256 recognized mod-log basenames, up to 32 additional allowlisted event-term summaries, and external source filenames. Logs may be stale, multiple mods can share a record, and names alone cannot prove a writer or rank. No raw log bodies or account IDs added. Future: verify structured loader events and correlate exact stable field identities, timestamps and ranked writers where documented; do not infer from arbitrary names or numbers.

## Validation
Host cases: stock missing, external base differs, pending, blocked, readback match, later drift, reset release state, external file evidence, float32 normalization. Windows build and real-game render, multi-mod tests, loader placement/rank verification and restoration of the live underlying value after changes remain required. This module is diagnostic and requests overrides through the supported SDK; it does not establish higher loader rank.

## 0.9.3 integration regression — stock values shown as unknown (2026-12-07)
The ownership display required explicit numeric catalog bases, but the primary catalog contains only four among 6,172 stat entries and Helldiver contains none among 68. SDK 17 documents HfLiveValue.base and its mod provenance in hellforge_mod.h. Restore the display using that documented game base as a fallback, sharing the existing row readback rather than reading the current value or generating defaults. Catalog values retain precedence. No changes to writes, reset ownership, presets, or external files. Host coverage exercises missing catalog bases, changed live values, true zero, failed read, external base, non-finite base, synthetic choices and mod-created records. Windows CI and owner gameplay verification are separate.

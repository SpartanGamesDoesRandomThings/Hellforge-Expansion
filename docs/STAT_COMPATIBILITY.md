# Stat ownership and compatibility (developer preview)

[Developer hub](DEVELOPERS.md) · [Integration guide](MOD_INTEGRATION.md)

This is a design contract for future HFE releases, not a claim about stable 0.9.2.

HFE intends explicit user overrides to take precedence for edited fields only, leaving the underlying mod configurations unchanged. Reset removes HFE's own override and allows the loader's underlying layer to resume. The current documented SDK does not provide a general scalar priority argument; effective priority depends on loader arbitration and mod ordering. HFE cannot guarantee that it wins a conflict. A matching readback confirms a value, not exclusive ownership.

| Source | Meaning |
| --- | --- |
| Stock | Independently verified build-matched game data, or unknown |
| Mod default | Author-declared default for a supported custom item, not vanilla |
| SDK base | Loader-reported underlying value; may belong to a mod |
| External saved entry | Evidence of a saved change; may not be effective live |
| HFE request | Staged or accepted HFE override |
| Live | Observed effective record value |

Author-declared defaults are never used to force a reset over another mod's changes. Logs may help diagnose registration and conflicts, but they are not authoritative stock data or proof of a particular field writer.

The development UI identifies known external evidence and mismatched requests and includes a read-only conflict view. This first pass is limited to supported scalar fields. Compound fields, exact loader rank, multi-mod release behavior and Windows runtime tests remain outstanding.

When reporting conflicts, provide versions, the affected registered item and field, expected behavior, observed live value and relevant loader order. Do not post unredacted logs. See the [support policy](../SUPPORT.md).

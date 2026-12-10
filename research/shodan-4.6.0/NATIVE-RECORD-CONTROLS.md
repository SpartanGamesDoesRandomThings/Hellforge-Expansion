# Native SHODAN record controls

27 source-defined field specifications are integrated in the native record-page importer. The importer runs only after the HFE runtime/catalog build check and only for existing record pages. It fills missing SDK-exposed addresses, preserves current controls, registers native entry/link/setting indices and adds the proper section. Existing selector availability and shared-record behavior are retained. Native runtime reports the number of fields actually added; 27 is a specification count, not a guaranteed new-control count. A native Open record footer button navigates to known linked record pages while preserving staged edits.

Unsupported current SDK fields (e.g. SHODAN's projectile flags, blast angle/proximity/delay, calibre, explosion cone/shrapnel selector) are not silently substituted with unknown old offsets. Full parity, compile, and gameplay validation are pending.

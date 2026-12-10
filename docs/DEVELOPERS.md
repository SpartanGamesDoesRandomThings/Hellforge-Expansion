# HFE developer hub

[Home](../README.md) · [Community](COMMUNITY.md) · [HellForge upstream](https://github.com/SkyeShade/HellForge)

HFE is an independent editor for authorized local/offline HellForge sessions. This hub shares practical compatibility guidance and examples with other mod authors while the main implementation is maintained separately.

> **Development preview:** The proposed metadata reader and content inventory have passed automated host tests in development. The Windows build and in-game multi-mod compatibility are not yet verified. Stable HFE 0.9.2 does not include this new metadata contract. Schema version 1 is provisional until announced in a release.

| Resource | Purpose |
| --- | --- |
| [Integration guide](MOD_INTEGRATION.md) | How registered equipment becomes discoverable, and what the loader needs to expose |
| [Metadata schema](../developer/hfe-content.schema.json) | Machine-readable draft contract |
| [Example metadata](../developer/examples/hfe-content.json) | Copyable sample; replace the example identity and values with your own |
| [Stat compatibility](STAT_COMPATIBILITY.md) | Non-destructive overrides, original values, load-order limitations |
| [Support policy](../SUPPORT.md) | Guidance for authorized compatibility reports |

## Design principles

- Use documented HellForge registrations and stable identities, not guessed record addresses.
- Keep source mods and their saved settings intact. Shared records may affect more than one item.
- Distinguish original game values, author-declared defaults, external values and HFE requests.
- Clearly identify unsupported and unmapped content; no promise of universal compatibility.
- Publish useful integration contracts, examples and test guidance separately from stable binaries.

Authorized reports may cover including cases where equipment has a custom icon, shares a donor's records, or registers after the editor initially loads. No private repository access is necessary. Do not include credentials, private files or raw unreviewed logs in any public submission.

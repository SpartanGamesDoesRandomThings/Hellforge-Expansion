# Verify your HFE download

[Home](../README.md) · [Installation](INSTALLATION.md) · [Support](../SUPPORT.md)

## Stable 0.9.2

Download the named player ZIP and checksum file from the [v0.9.2 release](https://github.com/SpartanGamesDoesRandomThings/0/releases/tag/v0.9.2).

| File | Expected size |
| --- | ---: |
| HellForge-Expansion-0.9.2.zip | 6,709,668 bytes |

The expected SHA-256 digest for the player ZIP, as recorded in the release asset metadata, is:

```text
018d83b3bb2d8eb292bd5436ae773cf3cfc47d41a7008aa5a82d8eefe1550df9
```

Open PowerShell in the folder containing the downloaded ZIP:

```powershell
Get-FileHash -Algorithm SHA256 -LiteralPath ".\HellForge-Expansion-0.9.2.zip"
```

Compare the resulting hash with the value above (case does not matter). If it differs, do not install the file. Download it again directly from the official HFE public release page. If the mismatch persists, notify a maintainer through an authorized channel.

A matching checksum verifies that the file matches the recorded release digest; it does not by itself prove that software is safe or compatible with every environment. Do not disable security protections to install software.

## Experimental 0.9.4

The two verified candidate hashes and file sizes are listed in [0.9.4 experimental notes](EXPERIMENTAL-0.9.4.md). Public uploads are pending. Verify the exact downloaded filename against its corresponding checksum.

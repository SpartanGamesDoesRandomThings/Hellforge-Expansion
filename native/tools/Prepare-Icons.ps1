# Generate the optional local sprite cache using the matching HellForge CLI.
param([Parameter(Mandatory)][string]$HellForgeCli, [Parameter(Mandatory)][string]$GameData)
$ErrorActionPreference = 'Stop'
$work = Join-Path ([IO.Path]::GetTempPath()) ([guid]::NewGuid().ToString())
$assets = Join-Path $PSScriptRoot '../assets'
try {
    & $HellForgeCli editor-data --game $GameData --out $work
    if ($LASTEXITCODE -ne 0) { throw "HellForge editor-data failed ($LASTEXITCODE)." }
    $source = Join-Path $work 'game-icons.bin'
    $bytes = [IO.File]::ReadAllBytes($source)
    if ($bytes.Length -lt 12 -or [Text.Encoding]::ASCII.GetString($bytes,0,4) -ne 'HFIC' -or [BitConverter]::ToUInt32($bytes,8) -eq 0) { throw 'No usable game icons were extracted.' }
    Copy-Item -LiteralPath $source -Destination (Join-Path $assets 'game-icons.bin') -Force
} finally {
    if (Test-Path -LiteralPath $work) { Remove-Item -LiteralPath $work -Recurse -Force }
}

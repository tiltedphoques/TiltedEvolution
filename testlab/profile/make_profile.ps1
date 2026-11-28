<#
.SYNOPSIS
Creates an isolated Skyrim SE + Skyrim Everbound test profile outside the repository
and without touching %USERPROFILE%\Documents\My Games or the real Saves folder.

.DESCRIPTION
- Copies client binaries + UI into <ProfileDir>\bin (isolating logs/ and UI/).
- Creates <ProfileDir>\game with a Data\ directory junction to the Steam install
  and copies root executables/DLLs (optionally omitting skse64_*.dll with -DisableSkse).
- Creates isolated Skyrim.ini / SkyrimPrefs.ini / Saves\ inside <ProfileDir>\game
  (with bUseMyGamesDirectory=0) and <ProfileDir>\docs\My Games\Skyrim Special Edition.
- Never modifies %USERPROFILE%\Documents\My Games or F:\SteamLibrary.
#>
[CmdletBinding()]
param(
    [string]$ProfileDir = "D:\tmp\everbound-qa\profile-test",
    [string]$GameSource = "F:\SteamLibrary\steamapps\common\Skyrim Special Edition",
    [string]$BinSource = "D:\projetos\skyrimeverbound\distrib-latest\bin",
    [switch]$DisableSkse,
    [int]$Width = 1280,
    [int]$Height = 720,
    [string]$AutoLoadSave = ""
)

$ErrorActionPreference = "Stop"

# Safety guard: refuse to target real Documents\My Games or the git repo
$realMyGames = Join-Path ([Environment]::GetFolderPath("MyDocuments")) "My Games"
$resolvedTarget = [System.IO.Path]::GetFullPath($ProfileDir)
if ($resolvedTarget.StartsWith($realMyGames, [System.StringComparison]::OrdinalIgnoreCase)) {
    throw "Refused: ProfileDir must not be inside real Documents\My Games ($realMyGames)"
}
if ($resolvedTarget.StartsWith("D:\projetos\skyrimeverbound", [System.StringComparison]::OrdinalIgnoreCase)) {
    throw "Refused: ProfileDir must be outside the git repository"
}
if (-not (Test-Path (Join-Path $GameSource "SkyrimSE.exe"))) {
    throw "SkyrimSE.exe not found at GameSource: $GameSource"
}
if (-not (Test-Path (Join-Path $BinSource "SkyrimTogether.exe"))) {
    throw "SkyrimTogether.exe not found at BinSource: $BinSource"
}

$binDir = Join-Path $resolvedTarget "bin"
$gameDir = Join-Path $resolvedTarget "game"
$docsDir = Join-Path $resolvedTarget "docs\My Games\Skyrim Special Edition"

New-Item -ItemType Directory -Force -Path $binDir, (Join-Path $binDir "logs"), $gameDir, (Join-Path $gameDir "Saves"), $docsDir, (Join-Path $docsDir "Saves") | Out-Null

# 1. Copy Everbound client binaries + UI
Copy-Item -Path (Join-Path $BinSource "*") -Destination $binDir -Recurse -Force

# 2. Junction Data\ (avoids duplicating >15 GB of BSA/ESM files)
$dataLink = Join-Path $gameDir "Data"
$dataTarget = Join-Path $GameSource "Data"
if (-not (Test-Path $dataLink)) {
    New-Item -ItemType Junction -Path $dataLink -Target $dataTarget | Out-Null
}

# 3. Copy root game files (excluding old dumps/logs; optionally excluding SKSE)
$excludePatterns = @("*.dmp", "*.log")
Get-ChildItem -Path $GameSource -File | ForEach-Object {
    $name = $_.Name
    if ($name -like "*.dmp" -or $name -like "*.log") { return }
    if ($DisableSkse -and $name -like "skse64_*") { return }
    Copy-Item -Path $_.FullName -Destination (Join-Path $gameDir $name) -Force
}

# 4. Write minimal isolated INIs (both in game\ for bUseMyGamesDirectory=0 and in docs\ template)
$consoleLine = ""
if ($AutoLoadSave) {
    $consoleLine = "sStartingConsoleCommand=load $AutoLoadSave"
}

$skyrimIni = @"
[General]
sLanguage=ENGLISH
bUseMyGamesDirectory=0
sLocalSavePath=Saves\
sTestFile1=Dawnguard.esm
sTestFile2=HearthFires.esm
sTestFile3=Dragonborn.esm
$consoleLine
"@

$skyrimPrefsIni = @"
[Display]
bFull Screen=0
bBorderless=0
iSize W=$Width
iSize H=$Height
[General]
bAlwaysActive=1
"@

Set-Content -Path (Join-Path $gameDir "Skyrim.ini") -Value $skyrimIni -Encoding ASCII
Set-Content -Path (Join-Path $gameDir "SkyrimPrefs.ini") -Value $skyrimPrefsIni -Encoding ASCII
Set-Content -Path (Join-Path $docsDir "Skyrim.ini") -Value $skyrimIni -Encoding ASCII
Set-Content -Path (Join-Path $docsDir "SkyrimPrefs.ini") -Value $skyrimPrefsIni -Encoding ASCII

# 5. Summary output
Write-Output "Profile created: $resolvedTarget"
Write-Output "  BinDir  : $binDir (UI=$($null -ne (Get-Item (Join-Path $binDir 'UI\index.html') -EA SilentlyContinue)))"
Write-Output "  GameDir : $gameDir (Data junction -> $dataTarget)"
Write-Output "  SKSE    : $(if ($DisableSkse) { 'DISABLED' } else { 'ENABLED (copied from GameSource)' })"
Write-Output "  Launch  : `"$binDir\SkyrimTogether.exe`" --exePath `"$gameDir\SkyrimSE.exe`""

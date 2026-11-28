<#
.SYNOPSIS
  Runs the Skyrim-independent unit test executables from an already built tree.

.DESCRIPTION
  Does not build anything. Run `xmake build` first (see docs-everbound/EVB-002-build-baseline.md).

  Required tests must pass. Known-fail tests are expected to fail for the listed reason; they are
  still run and reported so a change of state is never hidden:
    - a known-fail test that FAILS   -> "KNOWN-FAIL <reason>", does not affect the exit code
    - a known-fail test that PASSES  -> "STATE-CHANGE", exit code 2 (update the list below)
    - a known-fail test that is missing -> "MISSING", exit code 1
  Test executables found in the build dir but not listed here are run as required ("UNLISTED").

  Exit codes: 0 = everything as expected, 1 = a required test failed/missing/unlisted failure,
              2 = a known-fail test now passes (and nothing else is wrong).

.PARAMETER BuildDir
  Directory with the test executables. Default: <repo>\build\windows\x64\releasedbg.

.PARAMETER LogDir
  Where per-test logs are written. Default: <BuildDir>\test-logs. In CI pass a path outside the build
  dir so the logs are not swept into the release packages.

.PARAMETER TimeoutSeconds
  Per-test timeout. A timeout counts as a failure.

.EXAMPLE
  powershell -File Tools\Scripts\run-unit-tests.ps1
#>
[CmdletBinding()]
param(
    [string]$BuildDir,
    [int]$TimeoutSeconds = 300,
    [string]$LogDir
)

$ErrorActionPreference = 'Stop'

if (-not $BuildDir) {
    $scriptDir = if ($PSScriptRoot) { $PSScriptRoot } else { Split-Path -Parent $MyInvocation.MyCommand.Path }
    $BuildDir = Join-Path $scriptDir '..\..\build\windows\x64\releasedbg'
}

# Tests that must pass.
$Required = @('TPTests', 'Console_Tests', 'Resources_Tests')

# Tests that are known to fail. Keep the reasons accurate; remove an entry when the test is fixed.
$KnownFail = [ordered]@{
    'ESLoader_Tests'     = 'needs a Skyrim "Data\" dir plus loadorder.txt next to the binary (Code/components/es_loader/ESLoaderTest.cpp:6-7); not available in CI or on a clean checkout'
    'TiltedReverse_Tests' = 'Libraries/TiltedReverse/Code/tests/src/reverse.cpp loads DLL.dll/DLL_r.dll, which is not built, and calls GetProcAddress without a null check (SIGSEGV)'
}

$BuildDir = (Resolve-Path -LiteralPath $BuildDir -ErrorAction Stop).Path
if (-not $LogDir) { $LogDir = Join-Path $BuildDir 'test-logs' }
New-Item -ItemType Directory -Force -Path $LogDir | Out-Null

function Invoke-TestExe([string]$Name) {
    $exe = Join-Path $BuildDir "$Name.exe"
    if (-not (Test-Path -LiteralPath $exe)) { return [pscustomobject]@{ Name = $Name; Status = 'MISSING'; ExitCode = $null; Seconds = 0; Tail = "not found: $exe" } }

    $psi = New-Object System.Diagnostics.ProcessStartInfo
    $psi.FileName = $exe
    $psi.WorkingDirectory = $BuildDir      # ESLoader_Tests looks for Data\ next to the binary
    $psi.UseShellExecute = $false
    $psi.RedirectStandardOutput = $true
    $psi.RedirectStandardError = $true
    $p = New-Object System.Diagnostics.Process
    $p.StartInfo = $psi
    $sw = [System.Diagnostics.Stopwatch]::StartNew()
    [void]$p.Start()
    # Read both streams asynchronously (no PowerShell event handlers: they run on foreign threads).
    $outTask = $p.StandardOutput.ReadToEndAsync()
    $errTask = $p.StandardError.ReadToEndAsync()
    if (-not $p.WaitForExit($TimeoutSeconds * 1000)) {
        try { $p.Kill() } catch {}
        $sw.Stop()
        return [pscustomobject]@{ Name = $Name; Status = 'TIMEOUT'; ExitCode = $null; Seconds = [math]::Round($sw.Elapsed.TotalSeconds, 1); Tail = "timeout after ${TimeoutSeconds}s" }
    }
    $p.WaitForExit()
    $sw.Stop()
    $text = $outTask.Result + $errTask.Result
    Set-Content -LiteralPath (Join-Path $LogDir "$Name.log") -Value $text -Encoding utf8
    $lines = @($text -split "`r?`n" | Where-Object { $_.Trim() })
    $tail = ($lines | Select-Object -Last 3) -join ' | '
    $status = if ($p.ExitCode -eq 0) { 'PASS' } else { 'FAIL' }
    return [pscustomobject]@{ Name = $Name; Status = $status; ExitCode = $p.ExitCode; Seconds = [math]::Round($sw.Elapsed.TotalSeconds, 1); Tail = $tail }
}

# Discover test executables so a new test cannot silently go unrun.
$known = @($Required) + @($KnownFail.Keys)
$found = @(Get-ChildItem -LiteralPath $BuildDir -Filter '*Tests.exe' -File | ForEach-Object { $_.BaseName })
$unlisted = @($found | Where-Object { $known -notcontains $_ })

Write-Host "Build dir: $BuildDir"
Write-Host "Logs:      $LogDir"
Write-Host ''

$failed = $false; $stateChange = $false
foreach ($name in $Required) {
    $r = Invoke-TestExe $name
    if ($r.Status -eq 'PASS') { Write-Host ("PASS        {0} (exit {1}, {2}s) {3}" -f $r.Name, $r.ExitCode, $r.Seconds, $r.Tail) }
    else { Write-Host ("FAIL        {0} [{1}] (exit {2}, {3}s) {4}" -f $r.Name, $r.Status, $r.ExitCode, $r.Seconds, $r.Tail); $failed = $true }
}
foreach ($name in $unlisted) {
    $r = Invoke-TestExe $name
    if ($r.Status -eq 'PASS') { Write-Host ("UNLISTED    {0} passed (exit {1}, {2}s) - add it to `$Required in this script" -f $r.Name, $r.ExitCode, $r.Seconds) }
    else { Write-Host ("UNLISTED    {0} FAILED [{1}] (exit {2}, {3}s) {4}" -f $r.Name, $r.Status, $r.ExitCode, $r.Seconds, $r.Tail); $failed = $true }
}
foreach ($name in $KnownFail.Keys) {
    $r = Invoke-TestExe $name
    switch ($r.Status) {
        'FAIL'    { Write-Host ("KNOWN-FAIL  {0} (exit {1}, {2}s) {3}`n            reason: {4}" -f $r.Name, $r.ExitCode, $r.Seconds, $r.Tail, $KnownFail[$name]) }
        'PASS'    { Write-Host ("STATE-CHANGE {0} now PASSES (exit 0, {1}s): remove it from `$KnownFail and add it to `$Required" -f $r.Name, $r.Seconds); $stateChange = $true }
        default   { Write-Host ("{0,-11} {1} {2}" -f $r.Status, $r.Name, $r.Tail); $failed = $true }
    }
}

Write-Host ''
if ($failed) { Write-Host 'RESULT: FAIL (a required/unlisted test failed or a test is missing)'; exit 1 }
if ($stateChange) { Write-Host 'RESULT: STATE-CHANGE (a known-fail test now passes; update the known-fail list)'; exit 2 }
Write-Host 'RESULT: OK (required tests passed; known failures unchanged)'
exit 0

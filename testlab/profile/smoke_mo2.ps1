<#
Starts staged Everbound clients through a portable MO2 profile and observes startup.
Profile redirection must already have been checked with a neutral process.
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Mo2Root,
    [Parameter(Mandatory)][string]$QaRoot,
    [Parameter(Mandatory)][string]$Profile,
    [Parameter(Mandatory)][string]$VerifiedBackup,
    [ValidatePattern('^bin(?:-[A-Za-z0-9]+)*$')][string]$BinDirectory = 'bin',
    [switch]$EquipmentPilot,
    [ValidateRange(1,2)][int]$ClientCount = 1,
    [ValidateRange(1024,65534)][int]$CefDebugPortBase,
    [ValidateRange(5,3600)][int]$ObserveSeconds = 35
)

$ErrorActionPreference = 'Stop'
$portable = (Resolve-Path -LiteralPath $Mo2Root).Path
$qa = (Resolve-Path -LiteralPath $QaRoot).Path
$bin = Join-Path $qa $BinDirectory
$launcher = Join-Path $bin 'SkyrimTogether.exe'
$game = Join-Path $qa 'game'
$skyrim = Join-Path $game 'SkyrimSE.exe'
$profileDir = Join-Path (Join-Path $portable 'profiles') $Profile
$mo2 = Join-Path $portable 'ModOrganizer.exe'
$docs = Join-Path ([Environment]::GetFolderPath('MyDocuments')) 'My Games\Skyrim Special Edition'
$python = Join-Path $PSScriptRoot '..\.venv\Scripts\python.exe'
$guard = Join-Path $PSScriptRoot '..\scripts\saves_guard.py'

foreach ($file in @($launcher, $skyrim, $mo2, (Join-Path $portable 'portable.txt'),
                    (Join-Path $profileDir 'settings.ini'))) {
    if (-not (Test-Path -LiteralPath $file -PathType Leaf)) { throw "Missing QA file: $file" }
}
foreach ($directory in @($qa, $game, (Join-Path $game 'Data'), $bin)) {
    if ((Get-Item -LiteralPath $directory).Attributes -band [IO.FileAttributes]::ReparsePoint) {
        throw "QA directories must be local copies: $directory"
    }
}
$settings = Get-Content -LiteralPath (Join-Path $profileDir 'settings.ini') -Raw
if ($settings -notmatch '(?m)^LocalSaves=true\s*$' -or $settings -notmatch '(?m)^LocalSettings=true\s*$') {
    throw 'The selected profile must enable local saves and local INIs.'
}
if (Get-Process SkyrimTogether,SkyrimSE,ModOrganizer -ErrorAction SilentlyContinue) {
    throw 'Close other Skyrim and MO2 processes before starting this observed run.'
}

function Verify-Backup {
    & $python $guard --game-documents $docs verify --backup $VerifiedBackup
    if ($LASTEXITCODE -ne 0) { throw "Personal Skyrim files differ from the verified backup." }
}

function Get-QaClient {
    Get-Process SkyrimTogether -ErrorAction SilentlyContinue |
        Where-Object { $_.Path -eq $launcher }
}

if (-not ('EverboundQaWindow' -as [type])) {
    Add-Type -TypeDefinition @"
using System;
using System.Runtime.InteropServices;
public static class EverboundQaWindow {
    [DllImport("user32.dll", CharSet = CharSet.Unicode)]
    private static extern int GetClassName(IntPtr window, System.Text.StringBuilder name, int capacity);
    private delegate bool WindowCallback(IntPtr window, IntPtr state);
    [DllImport("user32.dll")]
    private static extern bool EnumWindows(WindowCallback callback, IntPtr state);
    [DllImport("user32.dll")]
    private static extern bool IsWindowVisible(IntPtr window);
    [DllImport("user32.dll")]
    private static extern uint GetWindowThreadProcessId(IntPtr window, out int processId);
    [DllImport("user32.dll")]
    private static extern bool PostMessage(IntPtr window, uint message, IntPtr wParam, IntPtr lParam);

    public static IntPtr Find(int owner) {
        IntPtr found = IntPtr.Zero;
        EnumWindows((window, state) => {
            int processId;
            GetWindowThreadProcessId(window, out processId);
            if (processId != owner || !IsWindowVisible(window)) return true;
            var name = new System.Text.StringBuilder(64);
            GetClassName(window, name, name.Capacity);
            if (name.ToString() != "Skyrim Together") return true;
            found = window;
            return false;
        }, IntPtr.Zero);
        return found;
    }

    public static bool Close(int owner) {
        IntPtr window = Find(owner);
        const uint closeMessage = 0x0010;
        return window != IntPtr.Zero && PostMessage(window, closeMessage, IntPtr.Zero, IntPtr.Zero);
    }
}
"@
}

$registryPath = 'Software\TiltedPhoques\TiltedEvolution\Skyrim Special Edition'
$expected = @{ TitlePath = $game; TitleExe = $skyrim }
$before = @{}
$key = [Microsoft.Win32.Registry]::CurrentUser.OpenSubKey($registryPath)
if ($null -ne $key) {
    try {
        foreach ($name in $expected.Keys) {
            if ($key.GetValueNames() -contains $name) {
                $before[$name] = @($key.GetValue($name), $key.GetValueKind($name))
            }
        }
    }
    finally { $key.Dispose() }
}

Verify-Backup
$start = [Diagnostics.ProcessStartInfo]::new($mo2)
$start.WorkingDirectory = $portable
$start.UseShellExecute = $false
$start.CreateNoWindow = $true
$start.Environment['TP_CLIENT_LOG_LEVEL'] = 'debug'
if ($EquipmentPilot) {
    $start.Environment['TP_ENGINEBRIDGE_EQUIPMENT'] = '1'
} else {
    [void]$start.Environment.Remove('TP_ENGINEBRIDGE_EQUIPMENT')
}
$gameArguments = '--exePath "' + $skyrim + '"'
foreach ($arg in @('--profile', $Profile, 'run', '--cwd', $bin, '--arguments', $gameArguments, $launcher)) {
    $start.ArgumentList.Add($arg)
}
$argumentsIndex = $start.ArgumentList.IndexOf($gameArguments)
function Set-ClientDebugPort([int]$offset) {
    if ($CefDebugPortBase) {
        $port = $CefDebugPortBase + $offset
        $start.ArgumentList[$argumentsIndex] = $gameArguments + " --remote-debugging-address=127.0.0.1 --remote-debugging-port=$port"
    }
}
Set-ClientDebugPort 0
$started = Get-Date
$seen = [Collections.Generic.HashSet[int]]::new()
$windows = [Collections.Generic.HashSet[int]]::new()
$parents = [Collections.Generic.List[Diagnostics.Process]]::new()
$simultaneousWindows = 0
try {
    $parents.Add([Diagnostics.Process]::Start($start))
    Write-Output "QA organizer pid=$($parents[0].Id)"
    $until = $started.AddSeconds($ObserveSeconds)
    while ((Get-Date) -lt $until) {
        $clients = @(Get-QaClient)
        $visible = @($clients | Where-Object { [EverboundQaWindow]::Find($_.Id) -ne [IntPtr]::Zero })
        foreach ($client in $clients) { [void]$seen.Add($client.Id) }
        foreach ($client in $visible) { [void]$windows.Add($client.Id) }
        $simultaneousWindows = [Math]::Max($simultaneousWindows, $visible.Count)
        if ($visible.Count -gt 0 -and $parents.Count -lt $ClientCount) {
            # Forward another launch through the current organizer, sharing the same disposable profile.
            Set-ClientDebugPort $parents.Count
            $parents.Add([Diagnostics.Process]::Start($start))
            Write-Output "QA additional launch pid=$($parents[-1].Id)"
        }
        if ($clients.Count -eq 0 -and $parents[0].HasExited) { break }
        Start-Sleep -Milliseconds 250
    }
    Write-Output "clients_observed=$($seen.Count) game_windows_observed=$($windows.Count) simultaneous_windows=$simultaneousWindows"
}
finally {
    foreach ($client in @(Get-QaClient)) {
        if ([EverboundQaWindow]::Close($client.Id) -and $client.WaitForExit(8000)) { continue }
        if (-not $client.HasExited) { Write-Output "forced_stop pid=$($client.Id)"; Stop-Process -Id $client.Id }
    }
    foreach ($parent in $parents) {
        if (-not $parent.HasExited -and -not $parent.WaitForExit(5000)) {
            Stop-Process -Id $parent.Id
        }
    }
    $key = [Microsoft.Win32.Registry]::CurrentUser.OpenSubKey($registryPath, $true)
    if ($null -ne $key) {
        try {
            foreach ($name in $expected.Keys) {
                if ($key.GetValue($name) -ne $expected[$name]) { continue }
                if ($before.ContainsKey($name)) {
                    $key.SetValue($name, $before[$name][0], $before[$name][1])
                } else {
                    $key.DeleteValue($name, $false)
                }
            }
        }
        finally { $key.Dispose() }
    }
    Verify-Backup
}

$artifacts = Get-ChildItem -LiteralPath $bin,$game -Recurse -File -ErrorAction SilentlyContinue |
    Where-Object { $_.LastWriteTime -ge $started -and $_.Extension -in '.log','.dmp' }
$artifacts | Select-Object Name,Length
if ($simultaneousWindows -lt $ClientCount) { exit 1 }

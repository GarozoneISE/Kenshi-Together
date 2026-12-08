# Kenshi Together (co-op mod, built on Shared Wastelands) - updater and launcher.
#
# Each run: finds Kenshi, compares the published mod (manifest.json on the dist branch of the GitHub repo) with the copy in
# <Kenshi>\mods\Shared Wastelands, downloads only the files that changed, checks each one's SHA-256, then starts Kenshi through
# Steam. A failure (no internet, GitHub down, a bad download) changes NOTHING on disk: the game starts with the copy already
# installed. The mod's own logs and the world's save files in the mod folder are never touched.
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File SW-Update.ps1            update, then start Kenshi
#   powershell -NoProfile -ExecutionPolicy Bypass -File SW-Update.ps1 -NoLaunch  update only
param([switch]$NoLaunch, [string]$KenshiDir = "", [string]$Source = "")

$ErrorActionPreference = 'Stop'
$Repo     = 'GarozoneISE/Kenshi-Together'
$Branch   = 'dist'
$RawBase  = $(if ($Source) { $Source.TrimEnd('/') } else { "https://raw.githubusercontent.com/$Repo/$Branch" })
$ModName  = 'Shared Wastelands'
$Here     = Split-Path -Parent $MyInvocation.MyCommand.Path
$LogFile  = Join-Path $Here 'SW-Update.log'
$CfgFile  = Join-Path $Here 'SW-Update.cfg'
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12

function Say([string]$m) {
    $line = (Get-Date -Format 'yyyy-MM-dd HH:mm:ss') + '  ' + $m
    Write-Host $m
    Add-Content -Path $LogFile -Value $line -Encoding UTF8
}

function Find-Kenshi {
    if ($KenshiDir -and (Test-Path (Join-Path $KenshiDir 'kenshi_x64.exe'))) { return $KenshiDir }
    if (Test-Path $CfgFile) {
        $saved = (Get-Content $CfgFile -Raw).Trim()
        if ($saved -and (Test-Path (Join-Path $saved 'kenshi_x64.exe'))) { return $saved }
    }
    $roots = @()
    try { $roots += (Get-ItemProperty 'HKCU:\Software\Valve\Steam' -ErrorAction Stop).SteamPath } catch {}
    try { $roots += (Get-ItemProperty 'HKLM:\SOFTWARE\WOW6432Node\Valve\Steam' -ErrorAction Stop).InstallPath } catch {}
    $libs = @()
    foreach ($r in $roots) {
        if (-not $r) { continue }
        $libs += $r
        $vdf = Join-Path $r 'steamapps\libraryfolders.vdf'
        if (Test-Path $vdf) {
            foreach ($m in [regex]::Matches((Get-Content $vdf -Raw), '"path"\s+"([^"]+)"')) { $libs += ($m.Groups[1].Value -replace '\\\\', '\') }
        }
    }
    foreach ($l in ($libs | Select-Object -Unique)) {
        $k = Join-Path $l 'steamapps\common\Kenshi'
        if (Test-Path (Join-Path $k 'kenshi_x64.exe')) { return $k }
    }
    return $null
}

function Get-Sha256([string]$path) {
    $sha = [Security.Cryptography.SHA256]::Create()
    $fs = [IO.File]::OpenRead($path)
    try { return ([BitConverter]::ToString($sha.ComputeHash($fs)) -replace '-', '').ToLower() } finally { $fs.Close() }
}

function Start-Kenshi {
    if ($NoLaunch) { return }
    Say 'Starting Kenshi through Steam...'
    Start-Process 'steam://rungameid/233860'
}

try {
    Say '--- Kenshi Together updater ---'
    $kenshi = Find-Kenshi
    if (-not $kenshi) {
        Say 'Kenshi was not found. Run this script once with -KenshiDir "<your Kenshi folder>".'
        Read-Host 'Press Enter to close'
        exit 1
    }
    Set-Content -Path $CfgFile -Value $kenshi -Encoding UTF8
    $modDir = Join-Path $kenshi "mods\$ModName"
    Say "Kenshi: $kenshi"

    # which copy ran last time? The mod writes its log beside the DLL that started. If the Workshop copy's log is the newer
    # one, the game started the OLD Workshop version instead of this one: the fix is to unsubscribe from the Workshop item.
    $wsDir = Join-Path (Split-Path -Parent (Split-Path -Parent $kenshi)) 'workshop\content\233860\3812821104'
    $wsLog = Join-Path $wsDir 'shared_wastelands_log.txt'
    $myLog = Join-Path $modDir 'shared_wastelands_log.txt'
    if ((Test-Path $wsLog) -and (Test-Path $modDir)) {
        $wsTime = (Get-Item $wsLog).LastWriteTime
        if (-not (Test-Path $myLog) -or (Get-Item $myLog).LastWriteTime -lt $wsTime) {
            if ((Test-Path $myLog) -or ($wsTime -gt (Get-Item $modDir).CreationTime)) {
                Say '!!! WARNING: last time the game ran the OLD Steam Workshop copy of Shared Wastelands, not this one.'
                Say '!!! Unsubscribe from the Shared Wastelands item on the Steam Workshop, then start again.'
                Start-Sleep -Seconds 6
            }
        }
    }

    if (Get-Process -Name 'kenshi_x64' -ErrorAction SilentlyContinue) {
        Say 'Kenshi is running: the mod cannot be updated now. Close the game and run this again.'
        Read-Host 'Press Enter to close'
        exit 1
    }

    $wc = New-Object Net.WebClient
    $wc.Headers.Add('User-Agent', 'SW-Update')
    $stamp = [DateTimeOffset]::UtcNow.ToUnixTimeSeconds()
    try {
        $remote = $wc.DownloadString("$RawBase/manifest.json?t=$stamp") | ConvertFrom-Json
    } catch {
        Say "Could not reach the update server ($($_.Exception.Message)). The game starts with the installed copy."
        Start-Kenshi; exit 0
    }

    $localManifest = Join-Path $modDir 'manifest.json'
    $localVersion = ''
    if (Test-Path $localManifest) { try { $localVersion = (Get-Content $localManifest -Raw | ConvertFrom-Json).version } catch {} }
    Say "Installed: $(if ($localVersion) { $localVersion } else { 'none' })   Published: $($remote.version)"

    # every changed file is downloaded and checked in a staging folder first; only a complete, verified set is copied in
    $stage = Join-Path $env:TEMP ("sw-update-" + $stamp)
    New-Item -ItemType Directory -Force -Path $stage | Out-Null
    $todo = @()
    foreach ($f in $remote.files) {
        $dest = Join-Path $modDir $f.path
        if ((Test-Path $dest) -and ((Get-Sha256 $dest) -eq $f.sha256)) { continue }
        $todo += $f
    }
    if ($todo.Count -eq 0) {
        Say 'The mod is up to date.'
    } else {
        Say "$($todo.Count) file(s) to update."
        foreach ($f in $todo) {
            $tmp = Join-Path $stage ($f.path -replace '[\\/]', '__')
            $url = "$RawBase/mod/" + (($f.path -split '[\\/]' | ForEach-Object { [Uri]::EscapeDataString($_) }) -join '/')
            Say "  downloading $($f.path) ($([math]::Round($f.size / 1MB, 1)) MB)"
            $wc.DownloadFile("$url`?t=$stamp", $tmp)
            $got = Get-Sha256 $tmp
            if ($got -ne $f.sha256) { throw "the download of $($f.path) is damaged (checksum differs) - nothing was changed" }
        }
        New-Item -ItemType Directory -Force -Path $modDir | Out-Null
        foreach ($f in $todo) {
            $tmp = Join-Path $stage ($f.path -replace '[\\/]', '__')
            $dest = Join-Path $modDir $f.path
            New-Item -ItemType Directory -Force -Path (Split-Path -Parent $dest) | Out-Null
            Copy-Item -Path $tmp -Destination $dest -Force
        }
        Set-Content -Path $localManifest -Value ($remote | ConvertTo-Json -Depth 5) -Encoding UTF8
        Say "Updated to $($remote.version)."
        if ($remote.notes) { Say "What changed: $($remote.notes)" }
    }
    Remove-Item -Recurse -Force $stage -ErrorAction SilentlyContinue
    Start-Kenshi
    exit 0
} catch {
    Say "UPDATE FAILED: $($_.Exception.Message)"
    Say 'Nothing was changed. The game starts with the installed copy.'
    Start-Kenshi
    Start-Sleep -Seconds 8
    exit 1
}

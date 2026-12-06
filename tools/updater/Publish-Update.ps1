# Kenshi Together - publish a new version for the auto-updater.
#
# Gathers the mod files (the base files from the installed copy + the freshly built DLL and world server), writes
# manifest.json (version + SHA-256 of every file) and pushes it all to the "dist" branch of the GitHub repo, as ONE commit
# that replaces the previous one (the branch never grows). The friend's updater picks it up at his next launch.
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools\updater\Publish-Update.ps1 -Notes "fix chest dup"
param(
    [string]$Notes = "",
    [string]$BaseDir = "",          # where the base mod files come from (default: the local install, else the Workshop copy)
    [switch]$DryRun                 # build the dist folder and manifest, do not push
)
$ErrorActionPreference = 'Stop'
$RepoUrl  = 'https://github.com/GarozoneISE/Kenshi-Together.git'
$Src      = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$DistRepo = Join-Path (Split-Path -Parent $Src) 'sw-dist'
$Kenshi   = 'C:\Program Files (x86)\Steam\steamapps\common\Kenshi'
$Workshop = 'C:\Program Files (x86)\Steam\steamapps\workshop\content\233860\3812821104'

if (-not $BaseDir) {
    $local = Join-Path $Kenshi 'mods\Shared Wastelands'
    $BaseDir = $(if (Test-Path (Join-Path $local 'Shared Wastelands.mod')) { $local } else { $Workshop })
}
$dll = Join-Path $Src 'src\coop-plugin\SharedWastelands.dll'
$srv = Join-Path $Src 'src\coop-store\SharedWastelandsServer.exe'
foreach ($p in @($dll, $srv)) { if (-not (Test-Path $p)) { throw "missing build output: $p (build first)" } }

$ver = (Select-String -Path (Join-Path $Src 'src\common\modversion.h') -Pattern 'kName\s*=\s*"([^"]+)"').Matches[0].Groups[1].Value
$commit = (git -C $Src rev-parse --short HEAD 2>$null)
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$version = "$ver-gz.$stamp"

# --- the dist working copy: a plain folder with its own git, branch dist
if (-not (Test-Path (Join-Path $DistRepo '.git'))) {
    New-Item -ItemType Directory -Force -Path $DistRepo | Out-Null
    git -C $DistRepo init -q
    git -C $DistRepo config user.name 'GaroZone'
    git -C $DistRepo config user.email 'GaroZoneISE@users.noreply.github.com'
    git -C $DistRepo config core.autocrlf false
    git -C $DistRepo remote add origin $RepoUrl
}
$modOut = Join-Path $DistRepo 'mod'
if (Test-Path $modOut) { Remove-Item -Recurse -Force $modOut }
New-Item -ItemType Directory -Force -Path $modOut | Out-Null

# base files: everything except the mod's own logs and the updater's own files
$skip = '^(shared_wastelands_log.*|manifest\.json|SW-Update\..*)$'
Get-ChildItem -Path $BaseDir -Recurse -File | Where-Object { $_.Name -notmatch $skip } | ForEach-Object {
    $rel = $_.FullName.Substring($BaseDir.Length).TrimStart('\')
    $to = Join-Path $modOut $rel
    New-Item -ItemType Directory -Force -Path (Split-Path -Parent $to) | Out-Null
    Copy-Item $_.FullName $to
}
Copy-Item $dll (Join-Path $modOut 'SharedWastelands.dll') -Force
Copy-Item $srv (Join-Path $modOut 'SharedWastelandsServer.exe') -Force
Copy-Item (Join-Path $PSScriptRoot 'SW-Update.ps1') (Join-Path $DistRepo 'SW-Update.ps1') -Force

# manifest
$files = @()
Get-ChildItem -Path $modOut -Recurse -File | Sort-Object FullName | ForEach-Object {
    $files += [ordered]@{
        path   = $_.FullName.Substring($modOut.Length).TrimStart('\') -replace '\\', '/'
        size   = $_.Length
        sha256 = (Get-FileHash -Algorithm SHA256 $_.FullName).Hash.ToLower()
    }
}
$manifest = [ordered]@{ version = $version; source = "$commit"; notes = $Notes; files = $files }
$json = $manifest | ConvertTo-Json -Depth 5
[IO.File]::WriteAllText((Join-Path $DistRepo 'manifest.json'), $json, (New-Object Text.UTF8Encoding($false)))
Write-Host "Version $version : $($files.Count) files"

if ($DryRun) { Write-Host "Dry run: nothing pushed. Folder: $DistRepo"; exit 0 }

# one fresh orphan commit, force-pushed: the dist branch always holds exactly the current release
# (Windows PowerShell 5.1 turns git's normal stderr chatter into errors under 'Stop': exit codes are checked instead)
$ErrorActionPreference = 'Continue'
git -C $DistRepo checkout -q --orphan "tmp-$stamp"
git -C $DistRepo add -A
git -C $DistRepo commit -q -m "Release $version" -m $(if ($Notes) { $Notes } else { 'no notes' })
if ($LASTEXITCODE -ne 0) { throw 'commit failed' }
if (git -C $DistRepo branch --list dist) { git -C $DistRepo branch -D dist | Out-Null }
git -C $DistRepo branch -m dist
git -C $DistRepo branch --list 'tmp-*' | ForEach-Object { git -C $DistRepo branch -D $_.Trim() | Out-Null }
git -C $DistRepo push -f origin dist
if ($LASTEXITCODE -ne 0) { throw 'push failed' }
git -C $DistRepo gc -q --prune=now 2>$null
Write-Host "Published $version."

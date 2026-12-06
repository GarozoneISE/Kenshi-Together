@echo off
rem Shared Wastelands (GaroZone build) - one-time setup for a player.
rem Puts the updater in %LOCALAPPDATA%\SharedWastelands, makes a desktop shortcut "Kenshi Coop",
rem then runs it once (downloads the mod into Kenshi\mods\Shared Wastelands and starts the game).
rem Afterwards: always start the game with the "Kenshi Coop" shortcut - it updates the mod first.
setlocal
set "D=%LOCALAPPDATA%\SharedWastelands"
set "RAW=https://raw.githubusercontent.com/GaroZoneISE/Shared-Wastelands/dist"
if not exist "%D%" mkdir "%D%"

> "%D%\Kenshi-Coop.cmd" (
  echo @echo off
  echo rem refreshes the updater itself, then runs it ^(keeps the cached copy when offline^)
  echo powershell -NoProfile -ExecutionPolicy Bypass -Command "[Net.ServicePointManager]::SecurityProtocol='Tls12'; try { (New-Object Net.WebClient).DownloadFile('%RAW%/SW-Update.ps1?t='+[DateTime]::UtcNow.Ticks, '%D%\SW-Update.new'); Move-Item -Force '%D%\SW-Update.new' '%D%\SW-Update.ps1' } catch {}"
  echo powershell -NoProfile -ExecutionPolicy Bypass -File "%D%\SW-Update.ps1"
)

powershell -NoProfile -ExecutionPolicy Bypass -Command "$s=(New-Object -ComObject WScript.Shell).CreateShortcut([Environment]::GetFolderPath('Desktop')+'\Kenshi Coop.lnk'); $s.TargetPath='%D%\Kenshi-Coop.cmd'; $s.WorkingDirectory='%D%'; $k=Get-ItemProperty 'HKCU:\Software\Valve\Steam' -ErrorAction SilentlyContinue; if($k){$e=Join-Path $k.SteamPath 'steamapps\common\Kenshi\kenshi_x64.exe'; if(Test-Path $e){$s.IconLocation=$e}}; $s.Save()"

echo.
echo Raccourci "Kenshi Coop" cree sur le bureau. Premier lancement...
call "%D%\Kenshi-Coop.cmd"

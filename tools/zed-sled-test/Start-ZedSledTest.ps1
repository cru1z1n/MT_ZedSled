<#
.SYNOPSIS
Runs the Zed Sled on a separate loopback DayZDiag session and equips the test rider in Santa gear.
.EXAMPLE
./Start-ZedSledTest.ps1 -Mode Server -Port 37960
.EXAMPLE
./Start-ZedSledTest.ps1 -Mode Client -Port 37960
.EXAMPLE
./Start-ZedSledTest.ps1 -Mode Smoke
.EXAMPLE
./Start-ZedSledTest.ps1 -Mode ConnectedSmoke -Port 37980
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory)][ValidateSet('Smoke', 'DriveSmoke', 'ConnectedSmoke', 'RearTowSmoke', 'CaptureSmoke', 'ConstructionSmoke', 'Server', 'Client')][string]$Mode,
    [string]$Mod = "$PSScriptRoot\..\..\outputs\MT_ZedSled\steadier-push\@MT_ZedSled",
    [string]$Game = 'D:\games\steamapps\common\DayZ',
    [string]$Trolley = 'P:\AMTMods\outputs\MT_ShoppingTrolley\frame-polish\@MT_ShoppingTrolley',
    [ValidateRange(1024, 65529)][int]$Port = 37920,
    [switch]$WithCOT
)

$ErrorActionPreference = 'Stop'
$Mod = (Resolve-Path -LiteralPath $Mod).Path
$Game = (Resolve-Path -LiteralPath $Game).Path
$Trolley = (Resolve-Path -LiteralPath $Trolley).Path
$diagnostic = 'DayZDiag_x64.exe'
$requiredFiles = @(
    "$Game\$diagnostic",
    "$Mod\Addons\MT_ZedSled.pbo",
    "$Trolley\Addons\MT_ShoppingTrolley.pbo",
    "$Trolley\Addons\MT_ShoppingTrolley_AnimGraph.pbo",
    "$Trolley\Addons\MT_ShoppingTrolley_InfectedGraph.pbo"
)
foreach ($required in $requiredFiles) {
    if (!(Test-Path -LiteralPath $required -PathType Leaf)) { throw "Missing $required" }
}

$lab = Join-Path $env:LOCALAPPDATA 'MTZedSled-Diag'
$queryPort = $Port + 3
$statePath = Join-Path $lab "session-$Port.json"
$commonArguments = @('-noSplash', '-noPause', '-silentMode', '-noCrashDialog', '-dologs')

function Initialize-Engine([string]$Destination) {
    New-Item -ItemType Directory -Path $Destination -Force | Out-Null
    foreach ($file in @($diagnostic, 'dayz.gproj', 'DayZSetting.xml', 'steam_appid.txt', 'steam_api64.dll', 'amd_ags_x64.dll')) {
        $source = Join-Path $Game $file
        if (Test-Path -LiteralPath $source -PathType Leaf) {
            Copy-Item -LiteralPath $source -Destination $Destination
        }
    }
    $steamRuntime = Join-Path (Split-Path $Game -Parent) 'DayZServer'
    foreach ($file in @('steamclient64.dll', 'tier0_s64.dll', 'vstdlib_s64.dll')) {
        $source = Join-Path $steamRuntime $file
        if (Test-Path -LiteralPath $source -PathType Leaf) {
            Copy-Item -LiteralPath $source -Destination $Destination
        }
    }
    foreach ($folder in @('addons', 'bliss', 'dta', 'MainMenu.Enoch', 'nasdara', 'sakhal', 'SCClient', 'video')) {
        $source = Join-Path $Game $folder
        $target = Join-Path $Destination $folder
        if ((Test-Path -LiteralPath $source -PathType Container) -and !(Test-Path -LiteralPath $target)) {
            New-Item -ItemType Junction -Path $target -Target $source | Out-Null
        }
    }
}

if ($Mode -eq 'Client') {
    if (!(Test-Path -LiteralPath $statePath)) { throw 'Start the Zed Sled test server first.' }
    $session = Get-Content -LiteralPath $statePath -Raw | ConvertFrom-Json
    $modMismatch = $PSBoundParameters.ContainsKey('Mod') -and $session.Mod -ne $Mod
    $trolleyMismatch = $PSBoundParameters.ContainsKey('Trolley') -and $session.Trolley -ne $Trolley
    if ($modMismatch -or $trolleyMismatch) { throw 'Client and server mod paths must match.' }
    $socket = Get-NetUDPEndpoint -LocalAddress 127.0.0.1 -LocalPort $Port -ErrorAction SilentlyContinue | Where-Object OwningProcess -eq $session.Pid
    if (!$socket) { throw 'The Zed Sled test server is still starting or has stopped.' }
    $client = Join-Path $session.Root 'client'
    $clientExe = Join-Path $client $diagnostic
    $running = Get-Process -Name 'DayZDiag_x64' -ErrorAction SilentlyContinue | Where-Object Path -eq $clientExe
    if ($running) {
        $running | Select-Object Id, ProcessName
        return
    }
    Initialize-Engine $client
    $clientProfiles = Join-Path $session.Root 'client-profile'
    New-Item -ItemType Directory -Path $clientProfiles -Force | Out-Null
    $clientMod = $session.StagedMod
    if (!$clientMod) { $clientMod = $session.Mod }
    $modules = @($session.Trolley, $clientMod)
    if ($session.AdminMods) { $modules = @($session.AdminMods) + $modules }
    $clientArguments = @("`"-mod=$($modules -join ';')`"", "`"-profiles=$clientProfiles`"", '-name=Mark', "-connect=127.0.0.1:${Port}:${queryPort}", '-window', '-x=960', '-y=640', '-noPauseGame', '-limitFPS=60') + $commonArguments
    Start-Process -FilePath $clientExe -WorkingDirectory $client -ArgumentList $clientArguments -WindowStyle Normal -PassThru | Select-Object Id, ProcessName
    $tileHelper = Join-Path $env:TEMP 'MTShoppingTrolley-CrashManual\tile-games.py'
    $python = Get-Command python -ErrorAction SilentlyContinue
    if ($python -and (Test-Path -LiteralPath $tileHelper)) {
        Start-Process -FilePath $python.Source -ArgumentList @("`"$tileHelper`"", '--session') -WindowStyle Hidden
    }
    return
}

$occupied = Get-NetUDPEndpoint -LocalPort $Port, ($Port + 2), $queryPort, ($Port + 6) -ErrorAction SilentlyContinue
if ($occupied) { throw "A DayZ test port at or near $Port is already in use." }

$timestamp = Get-Date -Format 'yyyyMMdd-HHmmss-fff'
$run = Join-Path $lab "$Mode-$timestamp"
$server = Join-Path $run 'server'
$serverProfiles = Join-Path $run 'server-profile'
Initialize-Engine $server
New-Item -ItemType Directory -Path $serverProfiles -Force | Out-Null
$adminMods = @()
if ($WithCOT) {
    $workshop = Join-Path (Split-Path (Split-Path $Game -Parent) -Parent) 'workshop\content\221100'
    $adminMods = @((Join-Path $workshop '1559212036'), (Join-Path $workshop '1564026768'))
    foreach ($dependency in $adminMods) {
        if (!(Test-Path -LiteralPath "$dependency\addons" -PathType Container)) {
            throw "Missing the installed Community Framework or Community Online Tools at $dependency"
        }
    }
    $ownerProfiles = Join-Path $env:LOCALAPPDATA 'MTShoppingTrolley-COT\profiles\PermissionsFramework\Players'
    $admins = @(Get-ChildItem -LiteralPath $ownerProfiles -Filter '*.json' -File |
        Where-Object { $_.BaseName -match '^\d{17}$' -and ((Get-Content -LiteralPath $_.FullName -Raw | ConvertFrom-Json).Roles -contains 'admin') })
    if ($admins.Count -ne 1) { throw 'Could not resolve the single owner account from the local COT playtest.' }
    $destination = Join-Path $serverProfiles 'PermissionsFramework\Players'
    New-Item -ItemType Directory -Path $destination -Force | Out-Null
    @{Roles=@('everyone','admin');NameRestrictions=@{}} | ConvertTo-Json |
        Set-Content -LiteralPath (Join-Path $destination $admins[0].Name) -Encoding ascii
}
$stagedMod = Join-Path $run '@MT_ZedSled'
Copy-Item -LiteralPath $Mod -Destination $stagedMod -Recurse

$missionName = 'ZedSledLab.ChernarusPlus'
$mission = Join-Path $server "mpmissions\$missionName"
$vanillaMission = Join-Path $Game 'mpmissions\dayzOffline.chernarusplus'
New-Item -ItemType Directory -Path $mission -Force | Out-Null
Get-ChildItem -LiteralPath $vanillaMission | Where-Object Name -NotLike 'storage*' |
    Copy-Item -Destination $mission -Recurse
$init = Get-Content -LiteralPath "$PSScriptRoot\init.c" -Raw
if ($Mode -eq 'CaptureSmoke') {
    $init = Get-Content -LiteralPath "$PSScriptRoot\capture_smoke.c" -Raw
}
if ($Mode -eq 'ConstructionSmoke') {
    $init = Get-Content -LiteralPath "$PSScriptRoot\construction_smoke.c" -Raw
    Copy-Item -LiteralPath (Join-Path $stagedMod 'economy') -Destination $mission -Recurse
    $economyPath = Join-Path $mission 'cfgeconomycore.xml'
    [xml]$economy = Get-Content -LiteralPath $economyPath -Raw
    $set = $economy.CreateElement('ce')
    $set.SetAttribute('folder','economy')
    $file = $economy.CreateElement('file')
    $file.SetAttribute('name','zed_sled_parts.xml')
    $file.SetAttribute('type','types')
    [void]$set.AppendChild($file)
    [void]$economy.DocumentElement.AppendChild($set)
    $economy.Save($economyPath)
}
if ($Mode -eq 'Smoke') {
    $init = $init.Replace('const bool MTZSLabSmoke = false;', 'const bool MTZSLabSmoke = true;')
}
if ($Mode -eq 'ConnectedSmoke') {
    $init = $init.Replace('const bool MTZSLabConnectedSmoke = false;', 'const bool MTZSLabConnectedSmoke = true;')
}
if ($Mode -eq 'DriveSmoke') {
    $init = $init.Replace('const bool MTZSLabDriveSmoke = false;', 'const bool MTZSLabDriveSmoke = true;')
}
if ($Mode -eq 'RearTowSmoke') {
    $init = $init.Replace('const bool MTZSLabRearTowSmoke = false;', 'const bool MTZSLabRearTowSmoke = true;')
}
$init | Set-Content -LiteralPath "$mission\init.c" -Encoding ascii

$config = 'zed-sled.cfg'
@"
hostname = "Zed Sled isolated playtest";
maxPlayers = 1;
verifySignatures = 0;
BattlEye = 0;
forceSameBuild = 1;
steamPort = $($Port + 6);
steamQueryPort = $queryPort;
instanceId = $($Port + 1);
disableRespawnDialog = 1;
serverTime = "2026/12/02/13/00";
serverTimeAcceleration = 1;
class Missions { class DayZ { template = "$missionName"; }; };
"@ | Set-Content -LiteralPath "$server\$config" -Encoding ascii

$modules = $adminMods + @($Trolley, $stagedMod)
$serverArguments = @("`"-mod=$($modules -join ';')`"", '-server', "-config=$config", '-ip=127.0.0.1', "-port=$Port", "`"-profiles=$serverProfiles`"", '-adminlog', '-limitFPS=60') + $commonArguments
$process = Start-Process -FilePath "$server\$diagnostic" -WorkingDirectory $server -ArgumentList $serverArguments -WindowStyle Hidden -PassThru
$session = [pscustomobject]@{ Pid = $process.Id; Root = $run; Profile = $serverProfiles; Mod = $Mod; StagedMod = $stagedMod; Trolley = $Trolley; AdminMods = $adminMods; Port = $Port }
if ($Mode -in 'Server', 'ConnectedSmoke', 'RearTowSmoke', 'CaptureSmoke', 'ConstructionSmoke') {
    $session | ConvertTo-Json | Set-Content -LiteralPath $statePath
}
$session | ConvertTo-Json

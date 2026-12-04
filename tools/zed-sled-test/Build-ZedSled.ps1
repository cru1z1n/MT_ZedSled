[CmdletBinding()]
param(
    [string]$DayZTools = 'D:\games\steamapps\common\DayZ Tools',
    [string]$Output,
    [switch]$RequireCustomAnimations
)

$ErrorActionPreference = 'Stop'
$workspace = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..\..')).Path
if (!$Output) {
    $Output = Join-Path $workspace 'outputs\MT_ZedSled\steadier-push\@MT_ZedSled'
}
$bin = Join-Path (Resolve-Path -LiteralPath $DayZTools).Path 'Bin'
$binarizeDir = Join-Path $bin 'Binarize'
$scratch = Join-Path ([IO.Path]::GetTempPath()) ("MTZedSled-Pack-" + [guid]::NewGuid().ToString('N'))
$project = Join-Path $scratch 'project'
$stageMod = Join-Path $project 'AMTMods\MT_ZedSled'
$stageData = Join-Path $stageMod 'data'
$compiled = Join-Path $scratch 'compiled'
$compiledData = Join-Path $compiled 'AMTMods\MT_ZedSled\data'
$packOutput = Join-Path $scratch 'addons'
$packCache = Join-Path $scratch 'pack-cache'
New-Item -ItemType Directory -Path $stageMod,$compiledData,$packOutput,$packCache | Out-Null

$source = Join-Path $workspace 'MT_ZedSled'
Copy-Item -LiteralPath "$source\data","$source\scripts","$source\crafting" -Destination $stageMod -Recurse
Copy-Item -LiteralPath "$source\config.cpp","$source\inputs.xml" -Destination $stageMod
$clipSource = Join-Path $source 'anims\clips'
$graphSource = Join-Path $source 'anims\player_main'
$hasClips = Test-Path -LiteralPath $clipSource -PathType Container
$hasGraph = Test-Path -LiteralPath $graphSource -PathType Container
if (($RequireCustomAnimations -or $hasGraph -or $hasClips) -and (!$hasClips -or !$hasGraph)) {
    throw 'The custom animation clips and player graph must be packed together.'
}
if ($hasClips) {
    $clips = Get-ChildItem -LiteralPath $clipSource -Filter '*.anm' -File
    if (!$clips) { throw 'The native animation directory contains no compiled ANMs.' }
    $animationSet = Get-Content -LiteralPath (Join-Path $graphSource 'player_main.asi') -Raw
    $bindings = [regex]::Matches($animationSet, 'AMTMods/MT_ZedSled/anims/clips/(?<clip>[^"\r\n/]+\.anm)')
    if (!$bindings.Count) { throw 'The animation set contains no Zed Sled clip bindings.' }
    foreach ($binding in $bindings) {
        $name = $binding.Groups['clip'].Value
        if ($name -notin $clips.Name) { throw "The graph requires a compiled animation for $name." }
    }
    $stageClips = Join-Path $stageMod 'anims\clips'
    New-Item -ItemType Directory -Path $stageClips -Force | Out-Null
    Copy-Item -LiteralPath $clips.FullName -Destination $stageClips
}

$modelArgs = @('-noLogs', '-targetBonesInterval=56', '-maxProcesses=1', '-always', '-silent',
    "`"-addon=$project`"", "`"-textures=$compiled`"", "`"-binpath=$binarizeDir`"",
    "`"$stageData`"", "`"$compiledData`"")
$modelProcess = Start-Process -FilePath "$binarizeDir\binarize.exe" -ArgumentList $modelArgs -WorkingDirectory $project `
    -WindowStyle Hidden -PassThru -Wait -RedirectStandardOutput "$scratch\binarize.log" -RedirectStandardError "$scratch\binarize.err"
if ($modelProcess.ExitCode -ne 0) {
    throw "Binarize failed with code $($modelProcess.ExitCode). Logs are in $scratch."
}

foreach ($model in (Get-ChildItem -LiteralPath $stageData -Filter '*.p3d' -File)) {
    $candidate = Join-Path $compiledData $model.Name
    $bytes = [IO.File]::ReadAllBytes($candidate)
    if ($bytes.Length -lt 4 -or [Text.Encoding]::ASCII.GetString($bytes, 0, 4) -ne 'ODOL') {
        throw "Binarize did not emit a usable model for $($model.Name). Logs are in $scratch."
    }
    Copy-Item -LiteralPath $candidate -Destination $model.FullName -Force
}

function Pack-Addon([string]$sourceDir, [string]$prefix, [string]$cache, [string]$name) {
    $packArgs = @("`"$sourceDir`"", "`"$packOutput`"", "-prefix=$prefix",
        "`"-project=$project`"", "`"-temp=$cache`"", "`"-toolsDirectory=$DayZTools`"", '-packonly')
    $packProcess = Start-Process -FilePath "$bin\AddonBuilder\AddonBuilder.exe" -ArgumentList $packArgs `
        -WorkingDirectory $project -WindowStyle Hidden -PassThru -Wait
    $packed = Join-Path $packOutput "$name.pbo"
    if ($packProcess.ExitCode -ne 0 -or !(Test-Path -LiteralPath $packed -PathType Leaf)) {
        throw "AddonBuilder did not emit $name. See $bin\Logs\AddonBuilder.rpt and $scratch."
    }
    return $packed
}

$packed = @(Pack-Addon $stageMod 'AMTMods\MT_ZedSled' $packCache 'MT_ZedSled')
if ($hasGraph) {
    $stageGraph = Join-Path $project 'MT_ZedSled_AnimGraph'
    Copy-Item -LiteralPath $graphSource -Destination $stageGraph -Recurse
    $packed += Pack-Addon $stageGraph 'DZ\anims\workspaces\player\player_main' (Join-Path $scratch 'graph-cache') 'MT_ZedSled_AnimGraph'
}

$keyDir = Join-Path $env:LOCALAPPDATA 'MTZedSledSigning'
New-Item -ItemType Directory -Path $keyDir -Force | Out-Null
$privateKey = Join-Path $keyDir 'MT_ZedSled_v1.biprivatekey'
$publicKey = Join-Path $keyDir 'MT_ZedSled_v1.bikey'
if (!(Test-Path -LiteralPath $privateKey)) {
    if (Test-Path -LiteralPath $publicKey) { throw 'Found a public key without its private signing key.' }
    $keyProcess = Start-Process -FilePath "$bin\DsUtils\DSCreateKey.exe" -ArgumentList 'MT_ZedSled_v1' `
        -WorkingDirectory $keyDir -WindowStyle Hidden -PassThru -Wait
    if ($keyProcess.ExitCode -ne 0) { throw 'Failed to create the Zed Sled signing key.' }
}
foreach ($addon in $packed) {
    $signed = Start-Process -FilePath "$bin\DsUtils\DSSignFile.exe" -ArgumentList @("`"$privateKey`"", "`"$addon`"") `
        -WorkingDirectory $scratch -WindowStyle Hidden -PassThru -Wait
    if ($signed.ExitCode -ne 0 -or !(Test-Path -LiteralPath "$addon.MT_ZedSled_v1.bisign")) {
        throw "Failed to sign $addon."
    }
}

$addons = Join-Path $Output 'Addons'
$keys = Join-Path $Output 'keys'
New-Item -ItemType Directory -Path $addons,$keys -Force | Out-Null
Copy-Item -LiteralPath $publicKey -Destination $keys
foreach ($addon in $packed) {
    Copy-Item -LiteralPath $addon,"$addon.MT_ZedSled_v1.bisign" -Destination $addons -Force
    Get-FileHash -LiteralPath (Join-Path $addons (Split-Path $addon -Leaf))
}
Copy-Item -LiteralPath "$source\README.md" -Destination $Output
Copy-Item -LiteralPath "$source\economy" -Destination $Output -Recurse -Force

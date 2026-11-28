$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$paths = @(git -C $root -c core.quotepath=false ls-files)
if ($LASTEXITCODE -ne 0) { throw 'Could not read the Git index.' }

$required = @(
    'Assets/Scenes/Nursery.unity'
    'Assets/Scenes/Nursery.unity.meta'
    'Packages/manifest.json'
    'Packages/packages-lock.json'
    'ProjectSettings/EditorBuildSettings.asset'
    'ProjectSettings/ProjectVersion.txt'
)
foreach ($path in $required) {
    if ($path -cnotin $paths) { throw "Required Unity file is missing from Git: $path" }
}

$generated = $paths | Where-Object { $_ -match '^(Build|Library|Logs|Temp|UserSettings|obj)/' }
if ($generated) { throw "Generated Unity directories must remain outside Git: $($generated -join ', ')" }

$assets = $paths | Where-Object {
    $_.StartsWith('Assets/') -and $_ -notmatch '(^|/)[.~]|(~|\.tmp)$|\.meta$'
}
foreach ($asset in $assets) {
    if ("$asset.meta" -cnotin $paths) { throw "Asset is missing its tracked Unity metadata: $asset.meta" }
}

$meta = Get-Content -Raw -LiteralPath (Join-Path $root 'Assets/Scenes/Nursery.unity.meta')
$sceneGuid = [regex]::Match($meta, '(?m)^guid: ([a-f0-9]{32})\s*$')
$buildSettings = Get-Content -Raw -LiteralPath (Join-Path $root 'ProjectSettings/EditorBuildSettings.asset')
if (!$sceneGuid.Success -or $buildSettings -notmatch ('(?m)^\s*path: Assets/Scenes/Nursery\.unity\r?\n\s*guid: ' + $sceneGuid.Groups[1].Value + '\s*$')) {
    throw 'The Nursery scene GUID does not match the Unity build settings.'
}

Write-Output 'Unity source, asset metadata, and Nursery build scene checks passed.'

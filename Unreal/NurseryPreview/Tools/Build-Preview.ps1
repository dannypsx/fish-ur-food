param(
    [string]$EngineRoot = (Join-Path $env:ProgramFiles 'Epic Games/UE_5.8'),
    [switch]$OpenEditor,
    [switch]$Smoke,
    [switch]$Play,
    [switch]$Package
)

$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$project = Join-Path $projectRoot 'NurseryPreview.uproject'
$editorRoot = Join-Path $EngineRoot 'Engine/Binaries/Win64'
$editor = Join-Path $editorRoot 'UnrealEditor.exe'
$commandlet = Join-Path $editorRoot 'UnrealEditor-Cmd.exe'
$build = Join-Path $EngineRoot 'Engine/Build/BatchFiles/Build.bat'
foreach ($required in @($editor, $commandlet, $build)) {
    if (!(Test-Path -LiteralPath $required -PathType Leaf)) {
        throw "Unreal Engine 5.8 is incomplete or installed elsewhere. Missing: $required"
    }
}

& $build NurseryPreviewEditor Win64 Development "-Project=$project" -WaitMutex
if ($LASTEXITCODE -ne 0) { throw "UnrealBuildTool exited with $LASTEXITCODE. Check the MSVC and Windows SDK setup." }

$importer = Join-Path $PSScriptRoot 'import_nursery.py'
$logPath = Join-Path $projectRoot 'Saved/Logs/NurseryImport.log'
New-Item -ItemType Directory -Force -Path (Split-Path -Parent $logPath) | Out-Null
$arguments = @("`"$project`"", '-run=pythonscript', "-script=`"$importer`"",
    '-unattended', '-nop4', '-NullRHI', "-abslog=`"$logPath`"")
$process = Start-Process -FilePath $commandlet -ArgumentList $arguments -WindowStyle Hidden -PassThru -Wait
if ($process.ExitCode -ne 0 -or !(Select-String -LiteralPath $logPath -SimpleMatch 'NURSERY_ASSETS_READY' -Quiet)) {
    throw "Nursery asset import failed. See $logPath"
}
if ($Smoke) {
    $smokeLog = Join-Path $projectRoot 'Saved/Logs/NurserySmoke.log'
    $smokeArguments = @("`"$project`"",'-game','-NurserySmoke','-NullRHI','-unattended','-nosound',"-abslog=`"$smokeLog`"")
    $smokeProcess = Start-Process -FilePath $commandlet -ArgumentList $smokeArguments -WindowStyle Hidden -PassThru
    if (!$smokeProcess.WaitForExit(180000)) {
        Stop-Process -Id $smokeProcess.Id
        throw "Nursery smoke test timed out. See $smokeLog"
    }
    if ($smokeProcess.ExitCode -ne 0 -or !(Select-String -LiteralPath $smokeLog -SimpleMatch 'NURSERY_WORLD_READY' -Quiet)) {
        throw "Nursery smoke test failed. See $smokeLog"
    }
    Write-Output "Nursery smoke test passed: $smokeLog"
}
if ($Package) {
    $uat = Join-Path $EngineRoot 'Engine/Build/BatchFiles/RunUAT.bat'
    $archiveDir = Join-Path (Split-Path -Parent (Split-Path -Parent $projectRoot)) 'Build/UnrealNursery'
    New-Item -ItemType Directory -Force -Path $archiveDir | Out-Null
    & $uat BuildCookRun "-project=$project" -noP4 -platform=Win64 -clientconfig=Development -cook -build -stage -pak -archive "-archivedirectory=$archiveDir" -unattended
    if ($LASTEXITCODE -ne 0) { throw "Unreal Windows packaging failed with exit code $LASTEXITCODE." }
    Write-Output "Packaged Windows build ready: $archiveDir"
}
if ($Play) {
    Start-Process -FilePath $editor -ArgumentList @("`"$project`"",'-game','-windowed','-ResX=1280','-ResY=720')
} elseif ($OpenEditor) {
    Start-Process -FilePath $editor -ArgumentList @("`"$project`"")
}
Write-Output "Project ready: $project"

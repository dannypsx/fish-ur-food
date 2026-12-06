<#
.SYNOPSIS
    FISH UR FOOD (UE 5.8) automated build, 17-suite real-GPU smoke test, and EN/TH screenshot capture helper.
.EXAMPLE
    powershell -ExecutionPolicy Bypass -File ".agents/skills/fish-build-smoke-qa/scripts/build_and_verify.ps1" -Captures Hub -Languages English,Thai
.EXAMPLE
    powershell -ExecutionPolicy Bypass -File ".agents/skills/fish-build-smoke-qa/scripts/build_and_verify.ps1" -SkipBuild -Captures Hub,Loadout
#>
param(
    [switch]$SkipBuild,
    [switch]$FullCook,
    [switch]$SkipSmoke,
    [string[]]$Captures = @(),
    [string[]]$Languages = @('English', 'Thai'),
    [string]$OutDir = '',
    [int]$ResX = 1280,
    [int]$ResY = 720,
    [string]$UEPath = 'C:\Program Files\Epic Games\UE_5.8'
)

$ErrorActionPreference = 'Stop'

# Resolve repo root cleanly from script location (.agents/skills/fish-build-smoke-qa/scripts/)
$RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..\..\..\..')).Path
$UatBat   = Join-Path $UEPath 'Engine\Build\BatchFiles\RunUAT.bat'
$Uproject = Join-Path $RepoRoot 'Unreal\NurseryPreview\NurseryPreview.uproject'
$ArchDir  = Join-Path $RepoRoot 'Build\UnrealNursery'
$ExePath  = Join-Path $ArchDir 'Windows\NurseryPreview\Binaries\Win64\NurseryPreview.exe'
$ShotDir  = Join-Path $ArchDir 'Windows\NurseryPreview\Saved\Screenshots\Windows'

if ([string]::IsNullOrWhiteSpace($OutDir)) {
    $OutDir = Join-Path $ArchDir 'QACaptures'
}
New-Item -ItemType Directory -Path $OutDir -Force | Out-Null
$OutDir = (Resolve-Path $OutDir).Path

# 1. Build / Stage / Pak / Archive
if (-not $SkipBuild) {
    if (-not (Test-Path $UatBat)) { throw "UE_5_8_NOT_FOUND:$UatBat" }
    $cookArgs = if ($FullCook) { @('-cook') } else { @('-skipcook') }
    $uatArgs = @(
        'BuildCookRun',
        "-project=$Uproject",
        '-noP4',
        '-platform=Win64',
        '-clientconfig=Development'
    ) + $cookArgs + @(
        '-build', '-stage', '-pak', '-archive',
        "-archivedirectory=$ArchDir",
        '-unattended', '-utf8output'
    )
    Write-Host "=== Running UE 5.8 BuildCookRun ($(if ($FullCook) {'FULL COOK'} else {'FAST -skipcook'})) ==="
    & $UatBat @uatArgs | Select-Object -Last 20
    if ($LASTEXITCODE -ne 0) { throw "BUILD_FAILED:$LASTEXITCODE" }
    Write-Host "BUILD_EXIT=0"
}

if (-not (Test-Path $ExePath)) { throw "PACKAGED_EXE_MISSING:$ExePath" }

# 2. 20-Suite Real-GPU Smoke Test (+ Static Zero-Chamfer UI Regression Check)
if (-not $SkipSmoke) {
    $HudFiles = @(
        (Join-Path $RepoRoot 'Unreal\NurseryPreview\Source\NurseryPreview\NurseryHUD.h'),
        (Join-Path $RepoRoot 'Unreal\NurseryPreview\Source\NurseryPreview\NurseryHUD.cpp')
    )
    $ChamferHits = Select-String -Path $HudFiles -Pattern 'DrawChamferPanel'
    if ($ChamferHits) {
        throw "UI_REGRESSION_DRAWCHAMFERPANEL_FOUND:$($ChamferHits.Count)"
    }
    Write-Host "STATIC_UI_CHECK=ZERO_DRAWCHAMFERPANEL"

    $SmokeLog = Join-Path $OutDir 'nursery_smoke_latest.log'
    if (Test-Path $SmokeLog) { Remove-Item $SmokeLog -Force }
    Write-Host "=== Running 20-Suite GPU Smoke Test (-NurserySmoke) ==="
    $p = Start-Process -FilePath $ExePath `
        -ArgumentList "-NurserySmoke -windowed -ResX=$ResX -ResY=$ResY -abslog=`"$SmokeLog`"" `
        -Wait -PassThru
    Write-Host "SMOKE_EXIT=$($p.ExitCode)"
    $suites = Select-String -Path $SmokeLog -Pattern 'LogTemp: Display: NURSERY_'
    $suites | ForEach-Object { Write-Host $_.Line.Trim() }
    Write-Host "SMOKE_SUITES=$($suites.Count)"
    if ($p.ExitCode -ne 0) { throw "SMOKE_FAILED:$($p.ExitCode)" }
    if ($suites.Count -lt 20) { throw "SMOKE_SUITES_INCOMPLETE:$($suites.Count)" }
}

# 3. Deterministic Real-GPU Captures
$CaptureMap = @{
    'Hub'       = 'NurseryCaptureHub'
    'Loadout'   = 'NurseryCaptureLoadout'
    'Codex'     = 'NurseryCaptureCodex'
    'Evolution' = 'NurseryCaptureEvolution'
    'Mutation'  = 'NurseryCaptureMutation'
    'Trophies'  = 'NurseryCaptureTrophies'
    'Access'    = 'NurseryCaptureAccess'
    'Settings'  = 'NurseryCaptureAccess'
    'Report'    = 'NurseryCaptureReport'
    'ReefDay'   = 'NurseryCaptureReefDay'
    'HUD'       = 'NurseryCaptureReefDay'
    'Pause'     = 'NurseryCapturePause'
    'Death'     = 'NurseryCaptureDeath'
    'HudCalm'   = 'NurseryCaptureHudCalm'
    'HudCombat' = 'NurseryCaptureHudCombat'
    'HudExp'    = 'NurseryCaptureHudExp'
    'HudTimed'        = '-NurseryCaptureHudTimed'
    'SurfaceBreach'   = '-NurseryCaptureSurfaceBreach'
    'SplashReentry'   = '-NurseryCaptureSplashReentry'
    'UnderwaterPP'        = '-NurseryCaptureUnderwaterPP'
    'AboveWaterDay'       = '-NurseryCaptureAboveWater'
    'AboveWaterLagoon'    = '-NurseryCaptureAboveWater'
    'AboveWaterAbyss'     = '-NurseryCaptureAboveWater -NurseryAbyss'
    'AboveWaterShipwreck' = '-NurseryCaptureAboveWater -NurseryShipwreck'
    'AboveWaterMangrove'  = '-NurseryCaptureAboveWater -NurseryMangrove'
    'AboveWaterDusk'      = '-NurseryCaptureAboveWater -NurseryDusk'
    'AboveWaterNight'     = '-NurseryCaptureAboveWater -NurseryNight'
    'KaijuOvergrowth'     = '-NurseryCaptureKaijuOvergrowth'
    'StudioPhoto'         = '-NurseryCaptureStudioPhoto'
    'OvergrowthFinale'    = '-NurseryCaptureOvergrowthFinale'
    'ReefNight'       = '-NurseryCaptureReefNight'
    'Shipwreck'       = '-NurseryCaptureShipwreck'
    'Mangrove'        = '-NurseryCaptureMangrove'
}

# Normalize comma-separated args passed via powershell -File
$Captures  = @($Captures  | ForEach-Object { $_ -split ',' } | ForEach-Object { $_.Trim() } | Where-Object { $_ })
$Languages = @($Languages | ForEach-Object { $_ -split ',' } | ForEach-Object { $_.Trim() } | Where-Object { $_ })

foreach ($cap in $Captures) {
    if (-not $CaptureMap.ContainsKey($cap)) {
        throw "UNKNOWN_CAPTURE_TARGET:$cap (Valid: $($CaptureMap.Keys -join ', '))"
    }
    $capFlag = $CaptureMap[$cap]
    if (-not $capFlag.StartsWith('-')) { $capFlag = "-$capFlag" }
    foreach ($lang in $Languages) {
        $langFlag = if ($lang -match '^th') { 'NurseryThai' } else { 'NurseryEnglish' }
        $langTag  = if ($lang -match '^th') { 'th' } else { 'en' }
        if (Test-Path $ShotDir) {
            Remove-Item (Join-Path $ShotDir '*.png') -Force -ErrorAction SilentlyContinue
        }
        $outName = "$($cap.ToLowerInvariant())_$langTag.png"
        $outFile = Join-Path $OutDir $outName
        $capLog  = Join-Path $OutDir "$($cap.ToLowerInvariant())_$langTag.log"
        $c = Start-Process -FilePath $ExePath `
            -ArgumentList "$capFlag -$langFlag -windowed -ResX=$ResX -ResY=$ResY -abslog=`"$capLog`"" `
            -Wait -PassThru
        $perfLine = if (Test-Path $capLog) { (Select-String -Path $capLog -Pattern 'NURSERY_CAPTURE_PERF' | Select-Object -Last 1).Line } else { '' }
        if ($perfLine) { Write-Host $perfLine.Trim() }
        $latest = Get-ChildItem $ShotDir -Filter '*.png' -ErrorAction SilentlyContinue |
            Sort-Object LastWriteTime -Descending | Select-Object -First 1
        if (-not $latest) { throw "NO_SCREENSHOT_CAPTURED:$cap/$lang" }
        Copy-Item $latest.FullName $outFile -Force
        Write-Host "CAPTURED $outFile ($($latest.Length) bytes, exit=$($c.ExitCode))"
    }
}

Write-Host "QA_PIPELINE_COMPLETE"

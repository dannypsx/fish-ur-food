<#
.SYNOPSIS
    FISH UR FOOD (UE 5.8) Windows portable release packager, clean-extract verifier, and rollback drill script.
.DESCRIPTION
    Implements GitHub Issues #101 ([R40] Windows Release Build Packaging) and #102 ([R41] Rollback Archive & Drill):
      - Optionally builds & stages the UE 5.8 Win64 package via RunUAT.bat BuildCookRun
      - Stages a spotless portable Windows distribution folder FISH_UR_FOOD_<Version>_Win64/
      - Bundles README_PLAYER_GUIDE.md, THIRD_PARTY_NOTICES.txt (if present), VERSION.txt,
        Launch_FISH_UR_FOOD.bat, and Collect_Bug_Report.bat
      - Produces Build\Releases\FISH_UR_FOOD_<Version>_Win64.zip + .sha256 checksum
      - Preserves immutable rollback snapshots under Build\Releases\Archive\
      - Optionally verifies clean-folder extraction + -NurserySmoke (-VerifyCleanExtract)
      - Optionally executes a rollback extraction + -NurserySmoke drill (-VerifyRollback)
.EXAMPLE
    powershell -ExecutionPolicy Bypass -File Tools/package_windows_release.ps1 -Version "v1.0-rc1" -SkipBuild -VerifyCleanExtract -VerifyRollback
.EXAMPLE
    powershell -ExecutionPolicy Bypass -File Tools/package_windows_release.ps1 -Version "v1.0-rc1" -FullCook -VerifyCleanExtract -VerifyRollback
#>
[CmdletBinding()]
param(
    [string]$Version = 'v1.0-rc1',
    [switch]$SkipBuild,
    [switch]$FullCook,
    [switch]$VerifyCleanExtract,
    [switch]$VerifyRollback,
    [string]$OutRoot = 'Build\Releases',
    [string]$UEPath = 'C:\Program Files\Epic Games\UE_5.8',
    [ValidateSet('Development', 'Shipping', 'Test')]
    [string]$ClientConfig = 'Development',
    [int]$ResX = 1280,
    [int]$ResY = 720
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

# Compatible with both Windows PowerShell 5.1 and PowerShell 7+
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem

function Write-Utf8NoBom {
    param(
        [Parameter(Mandatory = $true)][string]$Path,
        [Parameter(Mandatory = $true)][string]$Text
    )
    $utf8NoBom = New-Object System.Text.UTF8Encoding($false)
    [System.IO.File]::WriteAllText($Path, $Text, $utf8NoBom)
}

function Write-AsciiCrLf {
    param(
        [Parameter(Mandatory = $true)][string]$Path,
        [Parameter(Mandatory = $true)][string]$Text
    )
    $normalized = $Text -replace "`r`n", "`n"
    $normalized = $normalized -replace "`r", "`n"
    $normalized = $normalized -replace "`n", "`r`n"
    $ascii = New-Object System.Text.ASCIIEncoding
    [System.IO.File]::WriteAllText($Path, $normalized, $ascii)
}

function Invoke-GitValue {
    param(
        [Parameter(Mandatory = $true)][string]$RepoRoot,
        [Parameter(Mandatory = $true)][string[]]$GitArgs,
        [string]$Fallback = 'unknown'
    )
    try {
        $result = @(& git -C $RepoRoot @GitArgs 2>$null)
        if ($LASTEXITCODE -eq 0 -and $result.Count -gt 0 -and -not [string]::IsNullOrWhiteSpace($result[0])) {
            return $result[0].Trim()
        }
    }
    catch {
        # Fall back cleanly when git metadata is unavailable
    }
    return $Fallback
}

function Write-Sha256File {
    param(
        [Parameter(Mandatory = $true)][string]$TargetFile,
        [Parameter(Mandatory = $true)][string]$ShaFile
    )
    $hashObj = Get-FileHash -LiteralPath $TargetFile -Algorithm SHA256
    $hashHex = $hashObj.Hash.ToLowerInvariant()
    $fileName = [System.IO.Path]::GetFileName($TargetFile)
    Write-Utf8NoBom -Path $ShaFile -Text ("$hashHex  $fileName`r`n")
    return $hashHex
}

function Test-Sha256File {
    param(
        [Parameter(Mandatory = $true)][string]$TargetFile,
        [Parameter(Mandatory = $true)][string]$ShaFile
    )
    if (-not (Test-Path -LiteralPath $ShaFile)) {
        return $null
    }
    $firstLine = (Get-Content -LiteralPath $ShaFile -TotalCount 1).Trim()
    if ([string]::IsNullOrWhiteSpace($firstLine)) {
        throw "SHA256_FILE_EMPTY:$ShaFile"
    }
    $expected = ($firstLine -split '\s+')[0].Trim().ToLowerInvariant()
    $actual = (Get-FileHash -LiteralPath $TargetFile -Algorithm SHA256).Hash.ToLowerInvariant()
    if ($expected -ne $actual) {
        throw "SHA256_MISMATCH: expected=$expected actual=$actual file=$TargetFile"
    }
    return $actual
}

function Resolve-ExtractedBundleRoot {
    param(
        [Parameter(Mandatory = $true)][string]$ExtractDir
    )
    if (Test-Path -LiteralPath (Join-Path $ExtractDir 'VERSION.txt')) {
        return $ExtractDir
    }
    $subDirs = @(Get-ChildItem -LiteralPath $ExtractDir -Directory -ErrorAction SilentlyContinue)
    foreach ($sub in $subDirs) {
        if (Test-Path -LiteralPath (Join-Path $sub.FullName 'VERSION.txt')) {
            return $sub.FullName
        }
    }
    $versionHit = Get-ChildItem -LiteralPath $ExtractDir -Filter 'VERSION.txt' -File -Recurse -ErrorAction SilentlyContinue |
        Select-Object -First 1
    if ($versionHit) {
        return $versionHit.DirectoryName
    }
    throw "EXTRACTED_BUNDLE_ROOT_NOT_FOUND:$ExtractDir"
}

function Resolve-BundleSmokeExe {
    param(
        [Parameter(Mandatory = $true)][string]$BundleRoot
    )
    $win64Exe = Join-Path $BundleRoot 'NurseryPreview\Binaries\Win64\NurseryPreview.exe'
    $rootExe  = Join-Path $BundleRoot 'NurseryPreview.exe'

    if (Test-Path -LiteralPath $win64Exe) {
        return $win64Exe
    }
    if (Test-Path -LiteralPath $rootExe) {
        return $rootExe
    }
    throw "BUNDLE_EXE_MISSING: checked '$win64Exe' and '$rootExe'"
}

function Assert-BundleContents {
    param(
        [Parameter(Mandatory = $true)][string]$BundleRoot,
        [Parameter(Mandatory = $true)][string]$Label
    )
    $requiredRelative = @(
        'VERSION.txt',
        'README_PLAYER_GUIDE.md',
        'Launch_FISH_UR_FOOD.bat',
        'Collect_Bug_Report.bat'
    )
    foreach ($rel in $requiredRelative) {
        $full = Join-Path $BundleRoot $rel
        if (-not (Test-Path -LiteralPath $full)) {
            throw "${Label}_MISSING_REQUIRED_FILE:$full"
        }
    }

    $smokeExe = Resolve-BundleSmokeExe -BundleRoot $BundleRoot
    $rootExe  = Join-Path $BundleRoot 'NurseryPreview.exe'
    $notices  = Join-Path $BundleRoot 'THIRD_PARTY_NOTICES.txt'

    $proprietaryFont = @(Get-ChildItem -LiteralPath $BundleRoot -Filter 'LeelaUIb.ttf' -File -Recurse -ErrorAction SilentlyContinue)
    if ($proprietaryFont.Count -gt 0) {
        throw "${Label}_PROPRIETARY_FONT_FOUND:$($proprietaryFont[0].FullName)"
    }

    Write-Host "[$Label] Verified bundle root: $BundleRoot"
    Write-Host "[$Label] Verified executable: $smokeExe (bootstrapRoot=$(Test-Path -LiteralPath $rootExe))"
    Write-Host "[$Label] Verified docs: VERSION.txt=OK, README_PLAYER_GUIDE.md=OK, THIRD_PARTY_NOTICES.txt=$(if (Test-Path -LiteralPath $notices) {'OK'} else {'NOT_BUNDLED'})"
    return $smokeExe
}

function Invoke-BundleSmokeTest {
    param(
        [Parameter(Mandatory = $true)][string]$ExePath,
        [Parameter(Mandatory = $true)][string]$WorkingDir,
        [Parameter(Mandatory = $true)][string]$LogPath,
        [Parameter(Mandatory = $true)][int]$Width,
        [Parameter(Mandatory = $true)][int]$Height,
        [Parameter(Mandatory = $true)][string]$Label
    )
    if (Test-Path -LiteralPath $LogPath) {
        Remove-Item -LiteralPath $LogPath -Force
    }
    $logParent = Split-Path -Path $LogPath -Parent
    if (-not (Test-Path -LiteralPath $logParent)) {
        New-Item -ItemType Directory -Path $logParent -Force | Out-Null
    }

    Write-Host "[$Label] Launching smoke test: $ExePath -NurserySmoke -windowed -ResX=$Width -ResY=$Height"
    $argString = "-NurserySmoke -windowed -ResX=$Width -ResY=$Height -abslog=`"$LogPath`""
    $proc = Start-Process -FilePath $ExePath `
        -ArgumentList $argString `
        -WorkingDirectory $WorkingDir `
        -Wait -PassThru

    $exitCode = $proc.ExitCode
    $suiteCount = 0
    if (Test-Path -LiteralPath $LogPath) {
        $suites = @(Select-String -Path $LogPath -Pattern 'LogTemp: Display: NURSERY_' -ErrorAction SilentlyContinue)
        $suiteCount = $suites.Count
        foreach ($s in $suites) {
            Write-Host "[$Label] $($s.Line.Trim())"
        }
    }
    Write-Host "[$Label] SMOKE_SUITES=$suiteCount EXIT=$exitCode"
    return [PSCustomObject]@{
        ExitCode   = $exitCode
        SuiteCount = $suiteCount
        LogPath    = $LogPath
    }
}

# ---- Resolve paths & sanitize version tag -------------------------------------------------------
$RepoRoot = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..')).Path
$SafeVersion = ($Version.Trim() -replace '[^A-Za-z0-9._-]', '_')
if ([string]::IsNullOrWhiteSpace($SafeVersion)) {
    throw "INVALID_VERSION:$Version"
}

if ([System.IO.Path]::IsPathRooted($OutRoot)) {
    $ResolvedOutRoot = $OutRoot
}
else {
    $ResolvedOutRoot = Join-Path $RepoRoot $OutRoot
}
New-Item -ItemType Directory -Path $ResolvedOutRoot -Force | Out-Null
$ResolvedOutRoot = (Resolve-Path -LiteralPath $ResolvedOutRoot).Path

$ArchiveDir = Join-Path $ResolvedOutRoot 'Archive'
New-Item -ItemType Directory -Path $ArchiveDir -Force | Out-Null

$UatBat           = Join-Path $UEPath 'Engine\Build\BatchFiles\RunUAT.bat'
$Uproject         = Join-Path $RepoRoot 'Unreal\NurseryPreview\NurseryPreview.uproject'
$UnrealArchDir    = Join-Path $RepoRoot 'Build\UnrealNursery'
$SourceWindowsDir = Join-Path $UnrealArchDir 'Windows'
$SourceWin64Exe   = Join-Path $SourceWindowsDir 'NurseryPreview\Binaries\Win64\NurseryPreview.exe'
$SourceRootExe    = Join-Path $SourceWindowsDir 'NurseryPreview.exe'

$PlayerGuideSrc   = Join-Path $RepoRoot 'docs\release\PLAYER_GUIDE_TH_EN.md'
$NoticesSrc       = Join-Path $RepoRoot 'docs\legal\THIRD_PARTY_NOTICES.txt'

$BundleName       = "FISH_UR_FOOD_${SafeVersion}_Win64"
$StageDir         = Join-Path $ResolvedOutRoot $BundleName
$ZipPath          = Join-Path $ResolvedOutRoot "$BundleName.zip"
$Sha256Path       = "$ZipPath.sha256"

$UtcNow           = [DateTime]::UtcNow
$BuildTimestamp   = $UtcNow.ToString('yyyy-MM-ddTHH:mm:ssZ')
$ArchiveStamp     = $UtcNow.ToString('yyyyMMdd_HHmmssZ')
$GitHead          = Invoke-GitValue -RepoRoot $RepoRoot -GitArgs @('rev-parse', 'HEAD')
$GitShort         = Invoke-GitValue -RepoRoot $RepoRoot -GitArgs @('rev-parse', '--short', 'HEAD')
$GitBranch        = Invoke-GitValue -RepoRoot $RepoRoot -GitArgs @('rev-parse', '--abbrev-ref', 'HEAD')

Write-Host "=== FISH UR FOOD Windows Release Packager (#101 / #102) ==="
Write-Host "Version    : $Version (bundle=$BundleName)"
Write-Host "Git Commit : $GitHead ($GitShort on $GitBranch)"
Write-Host "UTC Time   : $BuildTimestamp"
Write-Host "Config     : UE 5.8 Win64 $ClientConfig"
Write-Host "Output Root: $ResolvedOutRoot"

# ---- 1. Optional UE 5.8 Build / Cook / Stage / Archive ------------------------------------------
if (-not $SkipBuild) {
    if (-not (Test-Path -LiteralPath $UatBat)) {
        throw "UE_5_8_NOT_FOUND:$UatBat"
    }
    if (-not (Test-Path -LiteralPath $Uproject)) {
        throw "UPROJECT_NOT_FOUND:$Uproject"
    }
    $cookArgs = if ($FullCook) { @('-cook') } else { @('-skipcook') }
    $uatArgs = @(
        'BuildCookRun',
        "-project=$Uproject",
        '-noP4',
        '-platform=Win64',
        "-clientconfig=$ClientConfig"
    ) + $cookArgs + @(
        '-build', '-stage', '-pak', '-archive',
        "-archivedirectory=$UnrealArchDir",
        '-unattended', '-utf8output'
    )
    Write-Host "=== Step 1: Running UE 5.8 BuildCookRun ($(if ($FullCook) {'FULL COOK'} else {'FAST -skipcook'})) ==="
    & $UatBat @uatArgs | Select-Object -Last 25
    if ($LASTEXITCODE -ne 0) {
        throw "BUILD_FAILED:$LASTEXITCODE"
    }
    Write-Host "BUILD_EXIT=0"
}
else {
    Write-Host "=== Step 1: Skipping UE 5.8 build (-SkipBuild); using existing $SourceWindowsDir ==="
}

if (-not (Test-Path -LiteralPath $SourceWindowsDir)) {
    throw "PACKAGED_WINDOWS_DIR_MISSING:$SourceWindowsDir"
}
if (-not (Test-Path -LiteralPath $SourceWin64Exe) -and -not (Test-Path -LiteralPath $SourceRootExe)) {
    throw "PACKAGED_EXE_MISSING:$SourceWin64Exe"
}
if (-not (Test-Path -LiteralPath $PlayerGuideSrc)) {
    throw "PLAYER_GUIDE_MISSING:$PlayerGuideSrc"
}

# ---- 2. Preserve prior release artifacts in Archive\ before overwriting -------------------------
$ExistingArchivesBefore = @(Get-ChildItem -LiteralPath $ArchiveDir -Filter 'FISH_UR_FOOD_*_Win64*.zip' -File -ErrorAction SilentlyContinue |
    Sort-Object LastWriteTimeUtc -Descending)

if (Test-Path -LiteralPath $ZipPath) {
    $prevZipName = "${BundleName}_prev_${ArchiveStamp}.zip"
    $prevZipDest = Join-Path $ArchiveDir $prevZipName
    Copy-Item -LiteralPath $ZipPath -Destination $prevZipDest -Force
    $prevHash = Write-Sha256File -TargetFile $prevZipDest -ShaFile "$prevZipDest.sha256"
    Write-Host "Preserved previous release zip for rollback: $prevZipDest ($prevHash)"
    $ExistingArchivesBefore = @(Get-ChildItem -LiteralPath $ArchiveDir -Filter 'FISH_UR_FOOD_*_Win64*.zip' -File -ErrorAction SilentlyContinue |
        Sort-Object LastWriteTimeUtc -Descending)
}

# ---- 3. Stage clean portable Windows distribution folder ----------------------------------------
Write-Host "=== Step 2: Staging portable distribution folder $StageDir ==="
if (Test-Path -LiteralPath $StageDir) {
    Remove-Item -LiteralPath $StageDir -Recurse -Force
}
New-Item -ItemType Directory -Path $StageDir -Force | Out-Null

# Copy packaged runtime cleanly, excluding transient Saved/ dev logs, screenshots, saves, and proprietary fonts
$sourceSavedDir = Join-Path $SourceWindowsDir 'NurseryPreview\Saved'
$robocopyArgs = @(
    $SourceWindowsDir,
    $StageDir,
    '/E',
    '/R:2',
    '/W:2',
    '/NFL',
    '/NDL',
    '/NJH',
    '/NJS',
    '/NP',
    '/XD', $sourceSavedDir,
    '/XF', 'LeelaUIb.ttf'
)
& robocopy @robocopyArgs | Out-Null
$rc = $LASTEXITCODE
$global:LASTEXITCODE = 0
if ($rc -ge 8) {
    throw "ROBOCOPY_STAGE_FAILED:exit=$rc"
}

# Copy bilingual player guide as README_PLAYER_GUIDE.md
$guideDest = Join-Path $StageDir 'README_PLAYER_GUIDE.md'
Copy-Item -LiteralPath $PlayerGuideSrc -Destination $guideDest -Force

# Copy third-party legal notices if available
$noticesDest = Join-Path $StageDir 'THIRD_PARTY_NOTICES.txt'
if (Test-Path -LiteralPath $NoticesSrc) {
    Copy-Item -LiteralPath $NoticesSrc -Destination $noticesDest -Force
    Write-Host "Bundled legal notices: $noticesDest"
}
else {
    Write-Warning "Optional legal notice file not found at $NoticesSrc (will be included automatically once docs/legal/THIRD_PARTY_NOTICES.txt exists)."
}

# Generate VERSION.txt with exact commit SHA, UTC build timestamp, config note, and rollback command
$versionTxtPath = Join-Path $StageDir 'VERSION.txt'
$versionTxt = @"
================================================================================
FISH UR FOOD - Windows Portable Release Metadata
================================================================================
Product        : FISH UR FOOD (Single-Player 3D Underwater Ecosystem Action)
Version        : $Version
Package Folder : $BundleName
Package Zip    : $BundleName.zip
Git Commit     : $GitHead ($GitShort)
Git Branch     : $GitBranch
Build UTC      : $BuildTimestamp
Engine         : Unreal Engine 5.8 (Pure C++ Runtime module NurseryPreview)
Configuration  : Win64 $ClientConfig (Portable Build - DirectX 12 SM6)
Target OS      : Windows 10 / Windows 11 (64-bit)

--------------------------------------------------------------------------------
QUICK START / BUG REPORTING
--------------------------------------------------------------------------------
1. Launch Game       : Double-click Launch_FISH_UR_FOOD.bat (or NurseryPreview.exe)
2. Player Handbook   : Open README_PLAYER_GUIDE.md (Thai + English)
3. Export Bug Report : In-game Pause Menu or Settings -> Tab 2 ->
                       "Export Bug Report & Log" -> Saved\BugReports\FISHURFOOD_Report_*.txt
4. Collect Logs Fast : Double-click Collect_Bug_Report.bat to open Saved\BugReports\

--------------------------------------------------------------------------------
1-COMMAND ROLLBACK PROCEDURE (#102 / R41)
--------------------------------------------------------------------------------
Previous release archives are preserved under Build\Releases\Archive\.
To roll back to a prior verified archive on Windows PowerShell:

  powershell -NoProfile -Command "Expand-Archive -Path 'Build\Releases\Archive\<PreviousArchive>.zip' -DestinationPath 'C:\Games\FISH_UR_FOOD_Rollback' -Force"

Or re-run automated rollback verification from the repository root:

  powershell -ExecutionPolicy Bypass -File Tools\package_windows_release.ps1 -Version "$Version" -SkipBuild -VerifyRollback
================================================================================
"@
Write-Utf8NoBom -Path $versionTxtPath -Text $versionTxt

# Generate Launch_FISH_UR_FOOD.bat (clean CRLF ASCII, no UTF-8 BOM)
$launchBatPath = Join-Path $StageDir 'Launch_FISH_UR_FOOD.bat'
$launchBat = @'
@echo off
setlocal
set "ROOT=%~dp0"
set "WIN64_EXE=%ROOT%NurseryPreview\Binaries\Win64\NurseryPreview.exe"
set "BOOT_EXE=%ROOT%NurseryPreview.exe"

if exist "%WIN64_EXE%" (
    start "" /D "%ROOT%" "%WIN64_EXE%" %*
    exit /b 0
)

if exist "%BOOT_EXE%" (
    start "" /D "%ROOT%" "%BOOT_EXE%" %*
    exit /b 0
)

echo [ERROR] Could not locate NurseryPreview.exe inside "%ROOT%".
echo Please extract the full ZIP archive before launching FISH UR FOOD.
pause
exit /b 1
'@
Write-AsciiCrLf -Path $launchBatPath -Text $launchBat

# Generate Collect_Bug_Report.bat (opens Saved\BugReports cleanly for testers)
$collectBatPath = Join-Path $StageDir 'Collect_Bug_Report.bat'
$collectBat = @'
@echo off
setlocal
set "ROOT=%~dp0"
set "PORTABLE_REPORTS=%ROOT%NurseryPreview\Saved\BugReports"
set "LOCAL_REPORTS=%LOCALAPPDATA%\NurseryPreview\Saved\BugReports"
set "PORTABLE_LOGS=%ROOT%NurseryPreview\Saved\Logs"
set "TARGET_DIR="

if exist "%PORTABLE_REPORTS%\FISHURFOOD_*.txt" (
    set "TARGET_DIR=%PORTABLE_REPORTS%"
) else if exist "%LOCAL_REPORTS%\FISHURFOOD_*.txt" (
    set "TARGET_DIR=%LOCAL_REPORTS%"
) else if exist "%PORTABLE_REPORTS%" (
    set "TARGET_DIR=%PORTABLE_REPORTS%"
) else if exist "%LOCAL_REPORTS%" (
    set "TARGET_DIR=%LOCAL_REPORTS%"
) else (
    mkdir "%PORTABLE_REPORTS%" >nul 2>&1
    set "TARGET_DIR=%PORTABLE_REPORTS%"
)

echo ============================================================================
echo FISH UR FOOD - Bug Report & Crash Log Collector
echo ============================================================================
echo Bug Reports Folder : %TARGET_DIR%
echo Version Metadata   : %ROOT%VERSION.txt
echo Game Logs Folder   : %PORTABLE_LOGS%
echo.

dir /b /o-d "%TARGET_DIR%\FISHURFOOD_*.txt" >nul 2>&1
if errorlevel 1 (
    echo [INFO] No exported bug report found yet in:
    echo        %TARGET_DIR%
    echo.
    echo Tip: Inside the game, open Pause Menu [Esc] or Settings -^> Accessibility ^& Support
    echo      and click "Export Bug Report & Log" to generate FISHURFOOD_Report_*.txt.
) else (
    echo Latest exported report / crash files:
    dir /b /o-d "%TARGET_DIR%\FISHURFOOD_*.txt"
)

echo.
echo Opening BugReports folder in Windows Explorer...
echo Please attach the newest FISHURFOOD_Report_*.txt (or FISHURFOOD_Crash_*.txt)
echo together with VERSION.txt to your GitHub Bug Report!
start "" explorer.exe "%TARGET_DIR%"
exit /b 0
'@
Write-AsciiCrLf -Path $collectBatPath -Text $collectBat

# Validate staged bundle before zipping
Assert-BundleContents -BundleRoot $StageDir -Label 'STAGE' | Out-Null

# ---- 4. Create ZIP archive, SHA-256 checksum & Rollback Archive snapshot ------------------------
Write-Host "=== Step 3: Compressing $ZipPath ==="
if (Test-Path -LiteralPath $ZipPath) {
    Remove-Item -LiteralPath $ZipPath -Force
}
if (Test-Path -LiteralPath $Sha256Path) {
    Remove-Item -LiteralPath $Sha256Path -Force
}

[System.IO.Compression.ZipFile]::CreateFromDirectory(
    $StageDir,
    $ZipPath,
    [System.IO.Compression.CompressionLevel]::Optimal,
    $true
)

$zipItem = Get-Item -LiteralPath $ZipPath
$zipSizeMB = [Math]::Round($zipItem.Length / 1MB, 2)
$zipSha256 = Write-Sha256File -TargetFile $ZipPath -ShaFile $Sha256Path

Write-Host "RELEASE_ZIP=$ZipPath"
Write-Host "RELEASE_ZIP_BYTES=$($zipItem.Length)"
Write-Host "RELEASE_ZIP_MB=$zipSizeMB"
Write-Host "RELEASE_SHA256=$zipSha256"
Write-Host "RELEASE_SHA256_FILE=$Sha256Path"

# Save immutable snapshot in Build\Releases\Archive\ (baseline on first release, or versioned archive)
$snapshotKind = if ($ExistingArchivesBefore.Count -eq 0) { 'baseline' } else { 'snapshot' }
$archiveZipName = "${BundleName}_${snapshotKind}_${ArchiveStamp}.zip"
$archiveZipPath = Join-Path $ArchiveDir $archiveZipName
Copy-Item -LiteralPath $ZipPath -Destination $archiveZipPath -Force
$archiveSha256 = Write-Sha256File -TargetFile $archiveZipPath -ShaFile "$archiveZipPath.sha256"
Write-Host "ROLLBACK_ARCHIVE_SAVED=$archiveZipPath (kind=$snapshotKind, sha256=$archiveSha256)"

# ---- 5. Optional Clean-Extract Verification (-VerifyCleanExtract) -------------------------------
if ($VerifyCleanExtract) {
    Write-Host "=== Step 4: Clean-Extract Verification (-VerifyCleanExtract) ==="
    $verifiedHash = Test-Sha256File -TargetFile $ZipPath -ShaFile $Sha256Path
    Write-Host "[CLEAN_EXTRACT] SHA256 verified: $verifiedHash"

    $cleanDir = Join-Path $ResolvedOutRoot "CleanExtractVerify_$SafeVersion"
    if (Test-Path -LiteralPath $cleanDir) {
        Remove-Item -LiteralPath $cleanDir -Recurse -Force
    }
    New-Item -ItemType Directory -Path $cleanDir -Force | Out-Null

    [System.IO.Compression.ZipFile]::ExtractToDirectory($ZipPath, $cleanDir)
    $cleanBundleRoot = Resolve-ExtractedBundleRoot -ExtractDir $cleanDir

    # Ensure clean install does not ship stale developer SaveGames
    $staleSaves = Join-Path $cleanBundleRoot 'NurseryPreview\Saved\SaveGames'
    if (Test-Path -LiteralPath $staleSaves) {
        $saveFiles = @(Get-ChildItem -LiteralPath $staleSaves -File -ErrorAction SilentlyContinue)
        if ($saveFiles.Count -gt 0) {
            throw "CLEAN_EXTRACT_STALE_SAVES_FOUND:$staleSaves"
        }
    }

    $cleanExe = Assert-BundleContents -BundleRoot $cleanBundleRoot -Label 'CLEAN_EXTRACT'
    $cleanLog = Join-Path $ResolvedOutRoot "clean_extract_smoke_${SafeVersion}.log"
    $cleanResult = Invoke-BundleSmokeTest `
        -ExePath $cleanExe `
        -WorkingDir $cleanBundleRoot `
        -LogPath $cleanLog `
        -Width $ResX `
        -Height $ResY `
        -Label 'CLEAN_EXTRACT'

    Write-Host "CLEAN_EXTRACT_SMOKE_EXIT=$($cleanResult.ExitCode)"
    if ($cleanResult.ExitCode -ne 0) {
        throw "CLEAN_EXTRACT_SMOKE_FAILED:exit=$($cleanResult.ExitCode) log=$cleanLog"
    }
    if ($cleanResult.SuiteCount -lt 20) {
        throw "CLEAN_EXTRACT_SMOKE_SUITES_INCOMPLETE:$($cleanResult.SuiteCount)"
    }
}

# ---- 6. Optional Rollback Verification Drill (-VerifyRollback) ----------------------------------
if ($VerifyRollback) {
    Write-Host "=== Step 5: Rollback Archive Drill (-VerifyRollback) ==="
    # Prefer the most recent PRIOR archive if one existed before this run; otherwise use the baseline snapshot.
    if ($ExistingArchivesBefore.Count -gt 0) {
        $rollbackZip = $ExistingArchivesBefore[0].FullName
        $rollbackSource = 'previous_archive'
    }
    else {
        $rollbackZip = $archiveZipPath
        $rollbackSource = 'baseline_snapshot'
    }

    if (-not (Test-Path -LiteralPath $rollbackZip)) {
        throw "ROLLBACK_ARCHIVE_MISSING:$rollbackZip"
    }

    $rollbackShaFile = "$rollbackZip.sha256"
    $rollbackHash = Test-Sha256File -TargetFile $rollbackZip -ShaFile $rollbackShaFile
    Write-Host "[ROLLBACK] Selected archive: $rollbackZip (source=$rollbackSource, sha256=$(if ($rollbackHash) {$rollbackHash} else {'unverified'}))"

    $rollbackDir = Join-Path $ResolvedOutRoot 'RollbackVerify'
    if (Test-Path -LiteralPath $rollbackDir) {
        Remove-Item -LiteralPath $rollbackDir -Recurse -Force
    }
    New-Item -ItemType Directory -Path $rollbackDir -Force | Out-Null

    [System.IO.Compression.ZipFile]::ExtractToDirectory($rollbackZip, $rollbackDir)
    $rollbackBundleRoot = Resolve-ExtractedBundleRoot -ExtractDir $rollbackDir
    $rollbackExe = Assert-BundleContents -BundleRoot $rollbackBundleRoot -Label 'ROLLBACK'

    $rollbackLog = Join-Path $ResolvedOutRoot "rollback_drill_smoke_${SafeVersion}.log"
    $rollbackResult = Invoke-BundleSmokeTest `
        -ExePath $rollbackExe `
        -WorkingDir $rollbackBundleRoot `
        -LogPath $rollbackLog `
        -Width $ResX `
        -Height $ResY `
        -Label 'ROLLBACK'

    Write-Host "ROLLBACK_ARCHIVE_USED=$rollbackZip"
    Write-Host "ROLLBACK_DRILL_EXIT=$($rollbackResult.ExitCode)"
    if ($rollbackResult.ExitCode -ne 0) {
        throw "ROLLBACK_DRILL_FAILED:exit=$($rollbackResult.ExitCode) log=$rollbackLog"
    }
    if ($rollbackResult.SuiteCount -lt 20) {
        throw "ROLLBACK_DRILL_SUITES_INCOMPLETE:$($rollbackResult.SuiteCount)"
    }
}

Write-Host "WINDOWS_RELEASE_PACKAGING_COMPLETE"

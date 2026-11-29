param(
    [Parameter(Mandatory = $true)]
    [ValidateSet('Build', 'Test')]
    [string]$Action,
    [string]$UnityPath
)

$ErrorActionPreference = 'Stop'
$project = Split-Path -Parent $PSScriptRoot
if (!$UnityPath) {
    $versionFile = Join-Path $project 'ProjectSettings/ProjectVersion.txt'
    $version = [regex]::Match([IO.File]::ReadAllText($versionFile), '(?m)^m_EditorVersion: (\S+)').Groups[1].Value
    $UnityPath = Join-Path $env:ProgramFiles "Unity\Hub\Editor\$version\Editor\Unity.exe"
}
if (!(Test-Path -LiteralPath $UnityPath -PathType Leaf)) {
    throw "Unity was not found at '$UnityPath'. Pass -UnityPath for a custom installation."
}

$logs = Join-Path $project 'Logs'
New-Item -Path $logs -ItemType Directory -Force | Out-Null
$stamp = Get-Date -Format 'yyyyMMdd-HHmmssfff'
$log = Join-Path $logs "Nursery-$Action-$stamp.log"
$arguments = @(
    '-batchmode', '-nographics', '-projectPath', ('"{0}"' -f $project),
    '-logFile', ('"{0}"' -f $log)
)
if ($Action -eq 'Test') {
    $report = Join-Path $logs "Nursery-$stamp.xml"
    $arguments += @('-runTests', '-testPlatform', 'EditMode', '-testResults', ('"{0}"' -f $report))
} else {
    $arguments += @('-quit', '-executeMethod', 'BuildDive.Windows')
}

$process = Start-Process -FilePath $UnityPath -WorkingDirectory $project -ArgumentList $arguments -WindowStyle Hidden -PassThru -Wait
if ($process.ExitCode -ne 0) {
    throw "Unity $Action failed (exit $($process.ExitCode)). See $log"
}

if ($Action -eq 'Build') {
    $player = Join-Path $project 'Build/FishUrFood.exe'
    if (!(Test-Path -LiteralPath $player -PathType Leaf)) {
        throw "Unity did not create '$player'. See $log"
    }
    Write-Output "Windows build: $player"
} else {
    if (!(Test-Path -LiteralPath $report -PathType Leaf)) {
        throw "Unity produced no test report. See $log"
    }
    [xml]$result = Get-Content -LiteralPath $report -Raw
    $run = $result.'test-run'
    if ($run.result -ne 'Passed' -or [int]$run.passed -lt 1) {
        throw "Unity tests did not pass. See $report and $log"
    }
    Write-Output "Passed $($run.passed) tests. Report: $report"
}
Write-Output "Unity log: $log"

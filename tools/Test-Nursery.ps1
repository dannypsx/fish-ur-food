param(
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
$report = Join-Path $logs "Nursery-$stamp.xml"
$log = Join-Path $logs "Nursery-$stamp.log"
$arguments = @(
    '-batchmode', '-nographics', '-projectPath', ('"{0}"' -f $project),
    '-runTests', '-testPlatform', 'EditMode',
    '-testResults', ('"{0}"' -f $report), '-logFile', ('"{0}"' -f $log)
)
$process = Start-Process -FilePath $UnityPath -ArgumentList $arguments -WindowStyle Hidden -PassThru -Wait
if (!(Test-Path -LiteralPath $report -PathType Leaf)) {
    throw "Unity produced no test report (exit $($process.ExitCode)). See $log"
}

[xml]$result = Get-Content -LiteralPath $report -Raw
$run = $result.'test-run'
if ($process.ExitCode -ne 0 -or $run.result -ne 'Passed' -or [int]$run.passed -lt 1) {
    throw "Unity tests did not pass. See $report and $log"
}
Write-Output "Passed $($run.passed) tests. Report: $report"

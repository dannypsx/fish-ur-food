param(
    [string]$UnityPath
)

& (Join-Path $PSScriptRoot 'Invoke-Unity.ps1') -Action Test -UnityPath $UnityPath

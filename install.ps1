$ErrorActionPreference = 'Stop'
Set-Location -LiteralPath $PSScriptRoot
if (-not [Environment]::Is64BitOperatingSystem -or $env:PROCESSOR_ARCHITECTURE -ne 'AMD64') {
    throw 'Windows x64 and 64-bit PowerShell are required.'
}
$dev = Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\AppModelUnlock' -ErrorAction SilentlyContinue
if ($dev.AllowDevelopmentWithoutDevLicense -ne 1) {
    throw 'Enable Developer Mode in Windows Settings, then rerun.'
}
if (!(Test-Path -LiteralPath "$PSScriptRoot\CopyAsLinuxPath.dll") -or !(Test-Path -LiteralPath "$PSScriptRoot\Stub.exe")) {
    throw 'Missing compiled files. Download CopyAsLinuxPath-x64 from a successful GitHub Actions run.'
}
Add-AppxPackage -Register (Join-Path $PSScriptRoot 'AppxManifest.xml') -ErrorAction Stop
Get-AppxPackage -Name 'DhammaGo.CopyAsLinuxPath.Dev' -ErrorAction Stop |
    Select-Object Name, Version, InstallLocation | Format-List
Write-Host 'Installed. If the menu does not appear, sign out and sign back in.'
Write-Host 'Keep this directory in place. Do not move or delete it while registered.'


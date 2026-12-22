# Copy as Linux Path - install for the current user
$ErrorActionPreference = 'Stop'

# Windows PowerShell supplies the native Appx cmdlets.
if ($PSVersionTable.PSEdition -eq 'Core' -or $env:PROCESSOR_ARCHITECTURE -ne 'AMD64') {
    $ps = "$env:SystemRoot\System32\WindowsPowerShell\v1.0\powershell.exe"
    if (Test-Path "$env:SystemRoot\Sysnative\WindowsPowerShell\v1.0\powershell.exe") {
        $ps = "$env:SystemRoot\Sysnative\WindowsPowerShell\v1.0\powershell.exe"
    }
    if ($env:PROCESSOR_ARCHITECTURE -ne 'AMD64' -and !(Test-Path "$env:SystemRoot\Sysnative\WindowsPowerShell\v1.0\powershell.exe")) {
        throw 'Windows x64 is required.'
    }
    $params = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', $PSCommandPath)
    & $ps @params
    exit $LASTEXITCODE
}

$name = 'DhammaGo.CopyAsLinuxPath.Dev'
$dev = Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\AppModelUnlock' -ErrorAction SilentlyContinue
if ($dev.AllowDevelopmentWithoutDevLicense -ne 1) {
    throw 'Enable Developer Mode in Windows Settings, then rerun.'
}
$manifest = Join-Path $PSScriptRoot 'AppxManifest.xml'
foreach ($file in 'AppxManifest.xml','CopyAsLinuxPath.dll','Stub.exe') {
    if (!(Test-Path -LiteralPath (Join-Path $PSScriptRoot $file))) { throw "Missing $file" }
}
Add-AppxPackage -Register $manifest -ErrorAction Stop
$pkg = Get-AppxPackage -Name $name
$expectedVersion = ([xml](Get-Content -LiteralPath $manifest -Raw)).Package.Identity.Version
if (!$pkg -or ($pkg.Version.ToString() -ne $expectedVersion)) { throw 'Registration version could not be verified.' }
$pkg | Select-Object Name, Version, InstallLocation | Format-List
Write-Host 'Installed. Keep this folder in place. Sign out and back in if needed.'

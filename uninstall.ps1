# Copy as Linux Path - uninstall for the current user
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
$packages = @(Get-AppxPackage -Name $name)
if (!$packages) {
    Write-Host 'Not installed for the current user.'
    return
}
$packages | Remove-AppxPackage -ErrorAction Stop
if (Get-AppxPackage -Name $name) { throw 'Package still registered.' }
Write-Host 'Unregistered. Sign out and back in if Explorer still shows the menu.'

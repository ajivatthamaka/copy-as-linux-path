$ErrorActionPreference = 'Stop'
$packages = @(Get-AppxPackage -Name 'DhammaGo.CopyAsLinuxPath.Dev' -ErrorAction Stop)
if (!$packages) { Write-Host 'Not installed.'; exit 0 }
foreach ($pkg in $packages) {
    Remove-AppxPackage -Package $pkg.PackageFullName -ErrorAction Stop
}
Write-Host 'Unregistered. Sign out and back in if Explorer still shows the menu.'
Write-Host 'You can delete the project folder after the shell unloads the extension.'


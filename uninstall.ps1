$ErrorActionPreference = 'Stop'
Import-Module Appx -UseWindowsPowerShell
Get-AppxPackage -Name 'DhammaGo.CopyAsLinuxPath.Dev' | ForEach-Object { Remove-AppxPackage -Package $_.PackageFullName }

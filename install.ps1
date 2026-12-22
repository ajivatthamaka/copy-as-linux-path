$ErrorActionPreference = 'Stop'
Import-Module Appx -UseWindowsPowerShell
Add-AppxPackage -Register (Join-Path $PSScriptRoot 'AppxManifest.xml')

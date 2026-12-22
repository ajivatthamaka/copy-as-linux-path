@echo off
pwsh -nop -c "$ErrorActionPreference='Stop'; ipmo Appx -UseW -wa 0; Get-AppxPackage -Name DhammaGo.CopyAsLinuxPath.Dev | %% { Remove-AppxPackage $_.PackageFullName }"

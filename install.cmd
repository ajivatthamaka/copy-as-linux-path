@setlocal
@set "APPX_MANIFEST=%~dp0AppxManifest.xml"
@pwsh -nop -c "$ErrorActionPreference='Stop'; ipmo Appx -UseW -wa 0; Add-AppxPackage -Register $env:APPX_MANIFEST"

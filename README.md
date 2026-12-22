# Copy as Linux Path

Windows 11 x64 modern context menu extension for WSL Debian.

## Install

Extract the ZIP into a permanent directory, then run:

```powershell
pwsh -nop -ep bypass -f .\install.ps1
```

Developer Mode must be enabled. Keep the extracted directory in place.

## Uninstall

```powershell
pwsh -nop -ep bypass -f .\uninstall.ps1
```

Sign out and back in if Explorer caches the menu.

Explorer uses the built-in Windows Copy as path icon. The three generated transparent PNGs are mandatory Appx package logos, not command icons.

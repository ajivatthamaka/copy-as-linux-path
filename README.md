# Copy as Linux Path 1.1.1

A compact Windows 11 x64 modern context menu extension for WSL Debian, written in native C and built with Windows system DLLs only. No C/C++ runtime installation, WinUI, MSIX, certificate, background task, or local compiler.

## Setup

Extract the GitHub Actions **CopyAsLinuxPath-x64** artifact into a permanent directory (e.g. D:\Tools\CopyAsLinuxPath). Open PowerShell there and run:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\install.ps1
```

Or run `.\install.ps1` if script execution is already allowed. Developer Mode must be enabled. To uninstall:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\uninstall.ps1
```

ExecutionPolicy Bypass is only for the invoked process. Sign out/in if Explorer caches the entry. Keep the extracted files in place while the app is registered. To upgrade, use a new permanent directory and run setup; if an old registration blocks the update, uninstall the old version first.

## Usage

Select a file or folder and choose Copy as Linux Path. Windows drives map to /mnt/<drive>/ with default WSL automount settings; Debian UNC paths map to their Linux filesystem paths. Multiple paths are copied one per line as Unicode text. No wsl.exe process is launched. Uses the Windows Copy as path icon (imageres.dll,-5302); Windows controls menu placement and rendering.

## Build

GitHub Actions uses MSVC and Windows SDK to compile the DLL and placeholder EXE without a linked C/C++ runtime. The CI build runs 14 path tests, a COM icon test and MakeAppx manifest/layout validation. The runtime artifact contains install.ps1 and uninstall.ps1, DLL, EXE, manifest and required logo files. The build.cmd file is development-only.

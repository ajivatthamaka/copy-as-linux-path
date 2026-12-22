# Copy as Linux Path

Native Win32 x64 Windows 11 context menu command for WSL Debian. No local compiler, MSIX, certificate, Windows App SDK, or background application required for the precompiled bundle.

## Install

Download the **CopyAsLinuxPath-x64** artifact from the successful GitHub Actions run.
Extract into a permanent local directory, such as D:\Tools\CopyAsLinuxPath.
Ensure Developer Mode is enabled. Double-click install.cmd. It registers the loose app manifest for the current user.
If needed, sign out and sign back in, then enable the extension in Settings > Personalization > Context menu > App extensions.
Do not move or delete the extracted folder while registered.

## Function

Select files or folders and choose Copy as Linux Path. Windows drive paths map to /mnt/<drive>/, and WSL Debian UNC paths map to their Linux filesystem paths. Multiple selections are copied one per line as Unicode text. This uses native in-memory conversion (default WSL automount root), not a subprocess; unsupported paths are rejected. Windows determines exact menu placement. Version 1.0.1 uses the Windows Copy as path icon resource (imageres.dll,-5302).

## Uninstall

Run uninstall.cmd. Sign out/in if needed before deleting the folder.

## Build

GitHub Actions compiles with static MSVC runtime, runs 14 conversion tests plus a COM icon test, validates the application layout with MakeAppx, and uploads a compiler-free ZIP. To build locally, use the x64 Visual C++ Build Tools and Windows SDK, then run build.cmd.


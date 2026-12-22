# Copy as Linux Path

A tiny native Windows 11 x64 File Explorer extension that adds **Copy as Linux Path** to the modern right-click menu. Copy Windows and WSL Debian file paths directly to your clipboard, without launching WSL or opening a terminal.

## Install

### Requirements

- Windows 11 x64 (build 22000 or later)
- [PowerShell 7](https://learn.microsoft.com/powershell/scripting/install/installing-powershell-on-windows) available as `pwsh` on PATH
- Windows Developer Mode enabled (search **Developer Mode** in Windows Settings). This is required for registering the unsigned development package from its extracted folder; enable it only if your device policy permits it.

### Steps

1. Download `CopyAsLinuxPath-x64.zip` from the [latest release](https://github.com/ajivatthamaka/copy-as-linux-path/releases/latest). Do not download the source code ZIP for installation.
2. Extract the ZIP to a permanent folder, for example `C:\Tools\CopyAsLinuxPath`. Keep the files and `Assets` directory together.
3. Open that folder in File Explorer and double-click `install.cmd`. Alternatively, open PowerShell in the folder and run:

   ```powershell
   .\install.cmd
   ```

4. Right-click a file or folder and choose **Copy as Linux Path** from the modern context menu. If Explorer does not show the command immediately, sign out and back in.

No compiler, separate .NET runtime installation, WinUI or Windows App SDK is needed on the target computer. No PowerShell execution-policy changes are required. The package is registered from the extracted directory, so do not delete or move it while installed.

To verify the downloaded ZIP, compare its SHA-256 hash with the release's `SHA256SUMS.txt`:

```powershell
Get-FileHash .\CopyAsLinuxPath-x64.zip -Algorithm SHA256
```

## Examples

| Windows path | Copied Linux path |
| --- | --- |
| `C:\Users\Alice\Documents` | `/mnt/c/Users/Alice/Documents` |
| `D:\My Projects\demo` | `/mnt/d/My Projects/demo` |
| `\\wsl$\Debian\home\alice\projects` | `/home/alice/projects` |
| `\\wsl.localhost\Debian\home\alice` | `/home/alice` |

Select multiple files or folders to copy one path per line. Spaces and Unicode characters are preserved. Paths are copied as plain text, not shell-quoted commands; quote them yourself when necessary in a shell.

### Supported paths and limitations

- Drive-letter paths are mapped to WSL's default `/mnt/<drive>/` convention. Custom WSL automount roots are not supported.
- WSL UNC paths support the distribution registered as **Debian** only (case insensitive), including `\\wsl$` and `\\wsl.localhost`.
- Other network shares, other WSL distributions, relative paths and virtual Explorer items are not supported.
- Windows 11 x64 only; ARM64 and 32-bit Windows are not built or tested.

## Uninstall or update

Double-click `uninstall.cmd` in the installation folder, or run:

```powershell
.\uninstall.cmd
```

If updating, uninstall the old version first, sign out and back in if Explorer has cached the DLL, then extract and register the new release. Remove the previous folder only after uninstalling.

## Troubleshooting

- **`pwsh` not recognized:** install PowerShell 7 and ensure it is on PATH.
- **Registration fails:** verify Developer Mode is enabled, the ZIP is fully extracted and `AppxManifest.xml`, binaries, and `Assets` remain in the same directory. Run the CMD from an open terminal to read the error.
- **Menu missing:** sign out and back in, then right-click a normal file or directory.
- **Unsupported path:** check that the path is a drive-letter path or that the WSL distribution is named Debian (`wsl -l -q`).
- Report reproducible problems through [GitHub Issues](https://github.com/ajivatthamaka/copy-as-linux-path/issues), including Windows build and the path type (remove identifying details).

## Build from source

Requires Visual Studio/MSVC x64 C++ Build Tools and a Windows SDK.

```cmd
build.cmd
```

The build compiles the native C COM extension and stub executable and runs the path conversion and COM icon tests. GitHub Actions also prepares the installable folder with generated package logos and validates its manifest. The command icon comes from Windows itself.

The current CI verifies compilation and package layout; interactive Explorer installation and behavior require desktop testing.

## License

[MIT](LICENSE).

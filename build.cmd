@echo off
setlocal
cd /d "%~dp0"
where cl.exe >nul 2>&1
if not errorlevel 1 goto :compile
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto :missing
for /f "usebackq delims=" %%I in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%I"
if not defined VSROOT goto :missing
call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" || exit /b 1
:compile
if defined VSCMD_ARG_TGT_ARCH if /i not "%VSCMD_ARG_TGT_ARCH%"=="x64" (
  echo Please use an x64 Native Tools Command Prompt.
  exit /b 1
)
cl /nologo /std:c++17 /EHsc /utf-8 /MT /O2 /W4 Tests.cpp /Fe:PathTests.exe || exit /b 1
PathTests.exe || exit /b 1
cl /nologo /TC /c /utf-8 /O1 /Oi /W4 /Zl CopyAsLinuxPath.c || exit /b 1
link /nologo /DLL /NODEFAULTLIB /ENTRY:DllMain /OUT:CopyAsLinuxPath.dll /EXPORT:DllGetClassObject /EXPORT:DllCanUnloadNow /MACHINE:X64 /OPT:REF /OPT:ICF /DYNAMICBASE /NXCOMPAT CopyAsLinuxPath.obj kernel32.lib ole32.lib uuid.lib shlwapi.lib user32.lib || exit /b 1
cl /nologo /std:c++17 /EHsc /utf-8 /MT /O2 /W4 IconTest.cpp /Fe:IconTest.exe /link ole32.lib uuid.lib || exit /b 1
IconTest.exe || exit /b 1
cl /nologo /TC /c /O1 /Oi /W4 /Zl Stub.c || exit /b 1
link /nologo /NODEFAULTLIB /ENTRY:Entry /OUT:Stub.exe /SUBSYSTEM:WINDOWS /MACHINE:X64 /OPT:REF /DYNAMICBASE /NXCOMPAT Stub.obj kernel32.lib || exit /b 1
dumpbin /dependents CopyAsLinuxPath.dll Stub.exe
echo Build complete.
exit /b 0
:missing
echo MSVC x64 C++ Build Tools not found.
echo Install Visual Studio Build Tools with Desktop development with C++ and Windows SDK.
echo Then run build.cmd again.
exit /b 1



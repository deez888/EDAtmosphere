@echo off
setlocal
set "ROOT=%~dp0.."
set "VS=%EDATM_VSDEVCMD%"
if not defined VS (
  rem Locate Build Tools, Community, Professional or Enterprise on the host.
  for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -find Common7\Tools\VsDevCmd.bat`) do set "VS=%%i"
)
if not defined VS (
  echo Visual Studio C++ x64 tools not found. Set EDATM_VSDEVCMD to VsDevCmd.bat.
  exit /b 1
)
if not exist "%VS%" (
  echo Cannot find VsDevCmd.bat. Check EDATM_VSDEVCMD.
  exit /b 1
)
call "%VS%" -arch=x64 -host_arch=x64 >nul
if errorlevel 1 exit /b 1
if exist "%ROOT%\build\tools\llvm\bin\clang-cl.exe" set "PATH=%ROOT%\build\tools\llvm\bin;%PATH%"
if defined EDATM_LLVM set "PATH=%EDATM_LLVM%;%PATH%"
where clang-cl >nul 2>nul
if errorlevel 1 (
  echo Install LLVM or put clang-cl on PATH.
  exit /b 1
)
cd /d "%ROOT%"
cmake -S . -B build/native -G Ninja -DCMAKE_CXX_SCAN_FOR_MODULES=OFF -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=clang-cl -DEDATM_NATIVE_BUILD=ON
if errorlevel 1 exit /b 1
cmake --build build/native
exit /b %errorlevel%

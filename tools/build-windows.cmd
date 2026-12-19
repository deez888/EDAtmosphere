@echo off
setlocal
set "ROOT=%~dp0.."
set "VS=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\Tools\VsDevCmd.bat"
if not exist "%VS%" (
  echo Set VS to the path of VsDevCmd.bat for your Visual Studio installation.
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

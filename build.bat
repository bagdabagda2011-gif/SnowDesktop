@echo off
setlocal
set VSLANG=1033
cd /d "%~dp0"
for /f "usebackq tokens=*" %%v in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%v"
if not defined VS exit /b 1
call "%VS%\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64 >nul || exit /b 1
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release || exit /b 1
cmake --build build --parallel 2 || exit /b 1
ctest --test-dir build --output-on-failure || exit /b 1
if not exist portable mkdir portable
copy /y build\SnowDesktop.exe portable || exit /b 1
if exist README.md copy /y README.md portable


if exist TESTS.md copy /y TESTS.md portable

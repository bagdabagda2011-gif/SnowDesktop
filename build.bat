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
if /i "%~1"=="review" (
    cmake --build build --target SeasonReview || exit /b 1
    build\SeasonReview.exe || exit /b 1
    exit /b 0
)
set /p "release="<VERSION
set "out=portable"
if /i "%~1"=="release" set "out=dist\SnowDesktop-v%release%-x64"
if not exist "%out%" mkdir "%out%" || exit /b 1
for %%f in (build\SnowDesktop.exe TESTS.md) do copy /y "%%f" "%out%\" || exit /b 1
copy /y docs\portable.md "%out%\README.md" || exit /b 1
exit /b 0

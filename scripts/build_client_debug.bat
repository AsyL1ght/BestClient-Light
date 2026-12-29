@echo off
setlocal EnableExtensions

if "%~1"=="" goto :usage
if /I "%~1"=="-h" goto :usage
if /I "%~1"=="--help" goto :usage
if /I "%~1"=="/?" goto :usage

set "ROOT=%~f1"

if not exist "%ROOT%\CMakeLists.txt" (
	echo error: not a project root, CMakeLists.txt missing: "%ROOT%"
	exit /b 1
)

if not exist "%ROOT%\ddnet-libs\sdl\windows\lib64\SDL2.lib" (
	echo error: ddnet-libs is not initialized in "%ROOT%"
	echo run: git -C "%ROOT%" submodule update --init ddnet-libs
	exit /b 1
)

set "VCVARS="
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if exist "%VSWHERE%" (
	for /f "usebackq delims=" %%I in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath 2^>nul`) do set "VCVARS=%%I\VC\Auxiliary\Build\vcvars64.bat"
)
if defined VCVARS if exist "%VCVARS%" goto :found_vcvars

set "VCVARS=%ProgramFiles%\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat"
if exist "%VCVARS%" goto :found_vcvars
set "VCVARS=%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
if exist "%VCVARS%" goto :found_vcvars
set "VCVARS=%ProgramFiles%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if exist "%VCVARS%" goto :found_vcvars
set "VCVARS=%ProgramFiles%\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat"
if exist "%VCVARS%" goto :found_vcvars
set "VCVARS=%ProgramFiles%\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvars64.bat"
if exist "%VCVARS%" goto :found_vcvars

echo error: Visual Studio C++ tools not found; install the MSVC x64 workload
exit /b 1

:found_vcvars
call "%VCVARS%"
if errorlevel 1 (
	echo error: vcvars64.bat failed
	exit /b 1
)

cmake -S "%ROOT%" -B "%ROOT%\build" -G Ninja -DCMAKE_BUILD_TYPE=Debug -DDEV=ON -DPREFER_BUNDLED_LIBS=ON -DDOWNLOAD_GTEST=OFF -DCLIENT=ON -DSERVER=OFF -DTOOLS=OFF
if errorlevel 1 exit /b 1

ninja -C "%ROOT%\build"
if errorlevel 1 exit /b 1

echo Built: "%ROOT%\build\DDNet.exe"
exit /b 0

:usage
echo Usage: build_client_debug.bat ^<project-root^>
echo Example: build_client_debug.bat C:\dev\BestClient-Light
exit /b 1

@echo off
setlocal

set "MODE=%~1"
set "DEMO_DIR=%~dp0."
set "BUILD_DIR=%~dp0build"
set "REPO_DIR=%~dp0..\..\.."
set "OUTPUT_DIR=%REPO_DIR%\bin\windows-msvc-x64\debug"
set "EXE=%OUTPUT_DIR%\db_example.exe"
set "QT_ROOT=D:\software\Qt\Qt6\Qt6.10.3"
set "QT_KIT=%QT_ROOT%\6.10.3\msvc2022_64"
set "NINJA=%QT_ROOT%\Tools\Ninja\ninja.exe"
set "CMAKE=C:\Program Files\CMake\bin\cmake.exe"
set "VSDEVCMD=C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat"
set "VSLANG=1033"

if not exist "%QT_KIT%\bin\Qt6Core.dll" (
    echo Missing Qt MSVC kit: %QT_KIT%
    exit /b 2
)
if not exist "%NINJA%" (
    echo Missing Ninja: %NINJA%
    exit /b 2
)
if not exist "%CMAKE%" (
    echo Missing CMake: %CMAKE%
    exit /b 2
)
if not exist "%VSDEVCMD%" (
    echo Missing Visual Studio developer environment: %VSDEVCMD%
    exit /b 2
)

call "%VSDEVCMD%" -arch=x64 >nul
if errorlevel 1 exit /b %errorlevel%

"%CMAKE%" -S "%DEMO_DIR%" -B "%BUILD_DIR%" -G Ninja ^
  -DCMAKE_MAKE_PROGRAM="%NINJA%" ^
  -DCMAKE_PREFIX_PATH="%QT_KIT%" ^
  -DCMAKE_BUILD_TYPE=Debug
if errorlevel 1 exit /b %errorlevel%

"%CMAKE%" --build "%BUILD_DIR%"
if errorlevel 1 exit /b %errorlevel%

if /i "%MODE%"=="--build-only" exit /b 0

set "PATH=%QT_KIT%\bin;%PATH%"

if /i "%MODE%"=="--headless" (
    "%EXE%" --headless
    exit /b %errorlevel%
)

if /i "%MODE%"=="--qml-smoke" (
    "%EXE%" --qml-smoke
    exit /b %errorlevel%
)

if not "%MODE%"=="" (
    echo Usage: build_and_run.bat [--build-only^|--headless^|--qml-smoke]
    exit /b 2
)

"%EXE%"
exit /b %errorlevel%

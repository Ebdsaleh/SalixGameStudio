@echo off
rem Developer CMD Debug builder for app and test targets. In regression mode only test executables are
rem invalidated before reconfiguring, preventing stale pass results; it does not clean user projects
rem or write imgui.ini.
rem Warning: use after an approved substantive source milestone, not merely to verify comment edits.

setlocal EnableExtensions DisableDelayedExpansion

REM Configure before starting MSBuild, even for incremental builds.
REM A newly discovered test suite may otherwise be added to the solution
REM during ZERO_CHECK, too late for that invocation's original build graph.
REM Optional argument: an explicit CMake target, e.g. SalixEditor_tests.
REM No cache removal, global clean, installation or Git operations.
REM Explicit regression mode invalidates only the three generated test EXEs
REM before configuring, then builds the application and all test consumers.
REM A failed build must never leave a previously built test EXE runnable.

if not "%~2"=="" (
    echo Usage: build_debug.bat [CMake-target^|regression]
    exit /b 1
)

set "BUILD_ROOT_DIR=%~dp0build"
set "SOURCE_ROOT_DIR=%~dp0."
set "CONFIGURATION=Debug"

where cmake.exe >nul 2>&1
if errorlevel 1 (
    echo [Build - Debug] ERROR: cmake.exe not found on PATH.
    exit /b 1
)

if /i "%~1"=="regression" (
    echo [Build - Debug] Invalidating previous regression executables...
    for %%F in (SalixEngine_tests.exe SalixEditor_tests.exe Game_tests.exe) do (
        if exist "%BUILD_ROOT_DIR%\Debug\%%F" del /f /q "%BUILD_ROOT_DIR%\Debug\%%F"
        if exist "%BUILD_ROOT_DIR%\Debug\%%F" (
            echo [Build - Debug] ERROR: Cannot remove generated %%F. Close running tests.
            exit /b 1
        )
    )
)

echo [Build - Debug] Configuring before building...
if exist "%BUILD_ROOT_DIR%\CMakeCache.txt" (
    cmake -S "%SOURCE_ROOT_DIR%" -B "%BUILD_ROOT_DIR%"
) else (
    cmake -S "%SOURCE_ROOT_DIR%" -B "%BUILD_ROOT_DIR%" -G "Visual Studio 17 2022" -A x64 -T host=x64
)
if errorlevel 1 (
    echo [Build - Debug] ERROR: CMake configuration failed.
    exit /b 1
)

if /i "%~1"=="regression" goto :build_regression
if "%~1"=="" goto :build_all
echo [Build - Debug] Building target "%~1"...
cmake --build "%BUILD_ROOT_DIR%" --config "%CONFIGURATION%" --target "%~1" --parallel 4
goto :build_result

:build_regression
echo [Build - Debug] Building application and all regression targets...
cmake --build "%BUILD_ROOT_DIR%" --config "%CONFIGURATION%" --target SalixGameStudio SalixEngine_tests SalixEditor_tests Game_tests --parallel 4
if errorlevel 1 (
    echo [Build - Debug] ERROR: Regression build failed. Do not run tests.
    exit /b 1
)
for %%F in (SalixGameStudio.exe SalixEngine_tests.exe SalixEditor_tests.exe Game_tests.exe) do (
    if not exist "%BUILD_ROOT_DIR%\Debug\%%F" (
        echo [Build - Debug] ERROR: Missing generated %%F.
        exit /b 1
    )
)
echo [Build - Debug] Regression build successful.
exit /b 0

:build_all
echo [Build - Debug] Building all targets...
cmake --build "%BUILD_ROOT_DIR%" --config "%CONFIGURATION%" --parallel 4

:build_result
if errorlevel 1 (
    echo [Build - Debug] ERROR: Build failed.
    exit /b 1
)
echo [Build - Debug] Build successful.
exit /b 0

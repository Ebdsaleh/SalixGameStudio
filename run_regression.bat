@echo off
rem Nondestructive wrapper runs the CMake full regression driver with explicit Debug/Release and
rem optional log root; it does not compile.
rem Inspect the archived ZIP and per-suite exit codes; CMD percent expansion in a continued echo line
rem can display stale FINAL_EXIT.

setlocal EnableExtensions DisableDelayedExpansion
rem Full regression only; no build, cleanup, retry or PowerShell.
if not "%~3"=="" goto :usage
set "CONFIGURATION=%~1"
if not defined CONFIGURATION set "CONFIGURATION=Debug"
if /i "%CONFIGURATION%"=="Debug" goto :debug
if /i "%CONFIGURATION%"=="Release" goto :release
goto :usage
:debug
set "CONFIGURATION=Debug"
goto :run
:release
set "CONFIGURATION=Release"
:run
where cmake.exe >nul 2>&1
if errorlevel 1 (
    echo [Regression] ERROR: cmake.exe not found on PATH.
    exit /b 1
)
cmake "-DSALIX_CONFIGURATION=%CONFIGURATION%" "-DSALIX_LOG_ROOT=%~2" -P "%~dp0cmake\RunRegression.cmake"
exit /b %ERRORLEVEL%
:usage
echo Usage: run_regression.bat [Debug^|Release] [absolute-log-directory]
exit /b 1

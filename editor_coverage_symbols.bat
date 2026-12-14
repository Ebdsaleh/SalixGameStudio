@echo off
rem Standalone DIA symbol inspector compiles its own diagnostic and reads an existing Editor DLL/PDB;
rem it does not execute the Editor or calculate coverage.
rem The image/PDB match and emitted line mapping are symbol evidence, not proof those lines executed.

setlocal EnableExtensions DisableDelayedExpansion
rem Read existing Editor DLL/PDB only. Compile a standalone diagnostic, not the engine or editor.
rem Run from a VS2022 x64 Developer Command Prompt.
set "ROOT=%~dp0"
set "IMAGE=%ROOT%build\Debug\SalixEditor.dll"
set "OUT=%ROOT%build\EditorCoverageSymbols-%RANDOM%-%RANDOM%"
set "DIA=%VSINSTALLDIR%DIA SDK"
if not defined VSINSTALLDIR (
    echo ERROR: Use the Visual Studio x64 Developer Command Prompt.
    exit /b 1
)
if not exist "%IMAGE%" (
    echo ERROR: Missing existing Debug Editor DLL: "%IMAGE%"
    exit /b 1
)
if not exist "%DIA%\include\dia2.h" (
    echo ERROR: DIA SDK headers not found: "%DIA%"
    exit /b 1
)
if not exist "%DIA%\bin\amd64\msdia140.dll" (
    echo ERROR: x64 DIA SDK server not found: "%DIA%"
    exit /b 1
)
if not exist "%DIA%\lib\amd64\diaguids.lib" (
    echo ERROR: x64 DIA SDK library not found: "%DIA%"
    exit /b 1
)
where cl.exe >nul 2>&1 || exit /b 1
where dumpbin.exe >nul 2>&1 || exit /b 1
where tar.exe >nul 2>&1 || exit /b 1
mkdir "%OUT%" || exit /b 1
git -C "%ROOT%." log -1 --oneline > "%OUT%\metadata.txt" || exit /b 1
echo Existing image: "%IMAGE%" >> "%OUT%\metadata.txt"
echo [Symbols] Building standalone inspector...
cl /nologo /EHsc /std:c++17 /W4 /I"%DIA%\include" /Fo"%OUT%\EditorCoverageSymbols.obj" /Fe"%OUT%\EditorCoverageSymbols.exe" "%ROOT%src\tests\fixtures\EditorCoverageSymbols.cpp" /link "%DIA%\lib\amd64\diaguids.lib" ole32.lib oleaut32.lib
if errorlevel 1 exit /b 1
echo [Symbols] Reading source line records from the matching Editor PDB...
"%OUT%\EditorCoverageSymbols.exe" "%DIA%\bin\amd64\msdia140.dll" "%IMAGE%" ArchetypeInstantiator.cpp RealmDesignerPanel.cpp RealmSnapshot.cpp TypeDrawer.cpp WorldTreePanel.cpp > "%OUT%\lines.txt" 2>&1
if errorlevel 1 (
    type "%OUT%\lines.txt"
    exit /b 1
)
echo [Symbols] Extracting native disassembly...
dumpbin /NOLOGO /HEADERS /DISASM /OUT:"%OUT%\disassembly.txt" "%IMAGE%"
if errorlevel 1 exit /b 1
echo [Symbols] Packaging read-only diagnostics...
tar.exe -a -cf "%OUT%.zip" -C "%OUT%" metadata.txt lines.txt disassembly.txt
if errorlevel 1 exit /b 1
echo [Symbols] Send this archive: "%OUT%.zip"
exit /b 0

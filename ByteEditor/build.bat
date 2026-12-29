@echo off
rem Baut ByteEditor und die Tests mit MSVC und startet danach die Tests.
rem Ergebnis: build\byteeditor.exe und build\byteeditor_tests.exe
setlocal
cd /d "%~dp0"

rem vswhere liegt bei jeder Visual-Studio-Installation am selben Ort und
rem findet jede Edition (Community, Professional, Build Tools).
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
where cl >nul 2>nul
if errorlevel 1 (
    for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -property installationPath`) do call "%%i\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
)

if not exist build mkdir build
set "FLAGS=/nologo /EHsc /std:c++17 /W4 /utf-8 /Isrc /Fobuild\"
set "MODULES=src\ByteConverter.cpp src\EditorApp.cpp src\FileBuffer.cpp src\PageView.cpp"

cl %FLAGS% /Febuild\byteeditor.exe src\main.cpp %MODULES% || exit /b 1
cl %FLAGS% /Febuild\byteeditor_tests.exe tests\tests.cpp %MODULES% || exit /b 1
build\byteeditor_tests.exe

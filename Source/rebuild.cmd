@echo off
setlocal
cd /d "%~dp0" || exit /b 1
set "APP="
for /f "tokens=1,2,3" %%A in (application.h) do if "%%A"=="#define" if "%%B"=="APP_ID" set "APP=%%C"
if not defined APP goto failed
where cl.exe >nul 2>&1
if errorlevel 1 (
    echo Open the x64 Native Tools Command Prompt for Visual Studio and run rebuild.cmd.
    exit /b 1
)
if not exist "build\" mkdir "build"
if not exist "..\Test\" mkdir "..\Test"
if not exist "build\" goto failed
if not exist "..\Test\" goto failed
>build\sources.rsp echo window.c
for %%D in (Core Interface Projects Maps Editor) do (
    if exist "%%D\*.c" for %%F in ("%%D\*.c") do >>build\sources.rsp echo "%%~F"
)
cl /nologo /std:c11 /O2 /MT /D_WIN32_WINNT=0x0A00 /Fobuild\ /Fe"build\candidate.exe" @build\sources.rsp user32.lib gdi32.lib shell32.lib comdlg32.lib gdiplus.lib cabinet.lib /link /SUBSYSTEM:WINDOWS /INCREMENTAL:NO
if errorlevel 1 goto failed
move /Y "build\candidate.exe" "..\Test\%APP%.exe" >nul
if errorlevel 1 (
    echo Could not update the test executable. Close the test app and check write access.
    exit /b 1
)
echo Test build ready at "%~dp0..\Test\%APP%.exe"
exit /b 0
:failed
echo Build failed. Check the first error above. Any previous test build is out of date.
exit /b 1

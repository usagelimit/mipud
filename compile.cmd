@echo off
for /f "usebackq delims=" %%v in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%v"
call "%VSROOT%\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul || exit /b 1
cl /nologo /std:c++latest /EHsc /O1 /MT /Foout\mipud.obj /Feout\mipud.exe mipud.cpp
if errorlevel 1 exit /b 1
cl /nologo /std:c++latest /EHsc /O1 /MT /Foout\player.obj /Feout\player.exe player.cpp /link /SUBSYSTEM:WINDOWS
if errorlevel 1 exit /b 1
cl /nologo /std:c++latest /EHsc /O1 /MT /Foout\game_test.obj /Feout\game_test.exe game_test.cpp /link /SUBSYSTEM:CONSOLE
if errorlevel 1 exit /b 1
out\game_test.exe

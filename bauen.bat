@echo off
rem Baut SCP-RP-Tool.exe in den Ordner "bau". Braucht die Visual Studio Build Tools 2022 mit C++.
setlocal
cd /d "%~dp0"
for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
if not defined VS echo Visual Studio Build Tools 2022 mit C++ fehlen. & exit /b 1
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
if not exist bau mkdir bau
rc /nologo /fo"bau\tool.res" src\fundbuch.rc || exit /b 1
cl /nologo /std:c++20 /utf-8 /EHsc /W3 /O2 /MT /MP /bigobj /DUNICODE /D_UNICODE /DNDEBUG /Fo"bau\\" /Fe"bau\SCP-RP-Tool.exe" src\main.cpp src\imgui_alles.cpp bau\tool.res /link /SUBSYSTEM:WINDOWS windowsapp.lib d2d1.lib dwrite.lib windowscodecs.lib dwmapi.lib user32.lib gdi32.lib shell32.lib ole32.lib advapi32.lib winmm.lib shcore.lib d3d11.lib d3dcompiler.lib dxgi.lib || exit /b 1
echo Fertig: bau\SCP-RP-Tool.exe

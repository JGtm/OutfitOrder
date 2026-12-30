@echo off
rem Builds outfit_order.asi with Visual Studio or its Build Tools (x64).
cd /d "%~dp0"
for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath`) do set VS=%%i
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
ml64 /nologo /c /Fo weapons_call.obj weapons_call.asm || exit /b 1
cl /nologo /W3 /D_CRT_SECURE_NO_WARNINGS /O2 /EHa /LD /MT outfit_order.cpp weapons_call.obj /Fe:outfit_order.asi kernel32.lib || exit /b 1

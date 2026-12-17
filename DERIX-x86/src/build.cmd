@echo off
setlocal
cd /d "%~dp0"
where cl >nul 2>&1 || (echo Run from an x86 Native Tools Command Prompt. & exit /b 1)
cl /nologo /O2 /EHsc /utf-8 /std:c++17 /MT /Fo"%TEMP%\DERIX-x86.obj" DERIX.cpp /link /MANIFEST:EMBED /SUBSYSTEM:WINDOWS /OUT:..\DERIX.exe
exit /b %errorlevel%

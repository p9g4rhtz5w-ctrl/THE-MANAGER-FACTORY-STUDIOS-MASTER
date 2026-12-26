@echo off
cd /d "%~dp0"
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 || exit /b 1
cmake --build build --config Release --parallel || exit /b 1
echo.
echo VST3 generado en: build\TMFMaster_artefacts\Release\VST3
pause

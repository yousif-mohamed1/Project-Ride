@echo off
rem Builds what changed and starts the game, so it is never an old one.
cd /d "%~dp0"
set "PATH=%~dp0tools\python\Scripts;%PATH%"
where cmake >nul 2>nul || goto tools
where ninja >nul 2>nul || goto tools
cmake --preset release || goto failed
cmake --build --preset release --target game || goto failed
start "" build\ProjectRide.exe
exit /b 0

:tools
echo CMake and Ninja are missing. Install Python from https://www.python.org, then run setup.bat in this folder.
pause
exit /b 1

:failed
echo.
echo The game was not built, so it was not started. The reason is above.
pause
exit /b 1

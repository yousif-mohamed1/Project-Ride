@echo off
cd /d "%~dp0"
if not exist build\ProjectRide.exe call npm run game
start "" build\ProjectRide.exe

@echo off
rem Puts CMake, Ninja and clang-format into tools\python. Nothing is installed in Windows itself.
cd /d "%~dp0"
where python >nul 2>nul || (echo Python is missing. Get it from https://www.python.org. & pause & exit /b 1)
if not exist tools\python python -m venv tools\python || (pause & exit /b 1)
tools\python\Scripts\python -m pip install --disable-pip-version-check cmake==4.5.2 ninja==1.13.2 clang-format==23.1.8 || (pause & exit /b 1)
echo.
echo Ready. The compiler comes separately: unpack zig 0.17.1 from https://ziglang.org/download/ into tools\zig.

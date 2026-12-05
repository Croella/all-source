@echo off
REM generate.bat

echo Generating Visual Studio 2010 solution...

git submodule update --init --recursive

tools\premake5.exe vs2010

if %errorlevel% neq 0 (
    echo ERROR: Premake5 failed!
    pause
    exit /b 1
)

echo.
echo Solution generated successfully!
pause
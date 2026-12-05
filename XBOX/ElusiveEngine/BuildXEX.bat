@echo off
setlocal

:: ── Config ──────────────────────────────────────────────────────────────
set MSBUILD="C:\Windows\Microsoft.NET\Framework\v4.0.30319\MSBuild.exe"
set SOLUTION=".\build\ElusiveEngine.sln"
set CONFIG=Release
:: ────────────────────────────────────────────────────────────────────────

echo Building XEX...
echo.

%MSBUILD% %SOLUTION% /p:Configuration=%CONFIG% /p:Platform="Xbox 360" /t:Build /v:minimal

if %ERRORLEVEL% == 0 (
    echo.
    echo [SUCCESS] XEX built successfully!
) else (
    echo.
    echo [FAILED] Build failed. Check errors above.
)

pause
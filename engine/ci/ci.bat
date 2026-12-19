@echo off
rem Entry point for build, test and checks. Run "ci.bat --help" for usage.
setlocal
where python >nul 2>nul
if errorlevel 1 (
    echo [error] Python 3.10 or later is required on PATH.
    exit /b 1
)
python "%~dp0ci.py" %*
exit /b %errorlevel%

@echo off
setlocal
set "VIEWER_PY=%USERPROFILE%\.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe"
set "PYTHONPATH=%~dp0..\.viewer-deps"
if exist "%VIEWER_PY%" (
    "%VIEWER_PY%" "%~dp0gy86_viewer.py"
) else (
    py -3 "%~dp0gy86_viewer.py"
)
if errorlevel 1 pause

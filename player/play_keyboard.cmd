@echo off
setlocal
python -B "%~dp0ws_engine.py" %*
if errorlevel 1 pause

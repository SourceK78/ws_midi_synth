@echo off
setlocal
python -B "%~dp0ws_engine.py" --layer %*
if errorlevel 1 pause

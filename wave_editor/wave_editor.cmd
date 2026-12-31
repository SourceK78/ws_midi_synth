@echo off
setlocal
python -B "%~dp0wave_editor.py"
if errorlevel 1 pause

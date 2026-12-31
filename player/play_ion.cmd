@echo off
setlocal
python -B "%~dp0ws_play.py" "%~dp0..\samples\Ion_Breaker_MULTI.mid" --mode multi --channels 1,2,3,4
pause

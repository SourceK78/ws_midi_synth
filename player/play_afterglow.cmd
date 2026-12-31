@echo off
setlocal
python -B "%~dp0ws_play.py" "%~dp0..\samples\Stillwater_Afterglow_MULTI.mid" --mode multi --channels 1,2,3,4 --pitch-bend --direct-expression --gap-ms 7.5 --byte-ms 2 %*
pause

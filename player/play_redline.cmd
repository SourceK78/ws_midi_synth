@echo off
setlocal
echo REDLINE RELAY / 176 BPM
echo Transfer samples\Redline.csv in Wave Editor - MULTI - ADSR OFF - GAIN 100%%
echo PART 1 BLAZE / PART 2 TWIN5 / PART 3 GRIT / PART 4 NOISE
python -B "%~dp0ws_play.py" "%~dp0..\samples\Redline_Relay_MULTI.mid" --mode multi --byte-ms 2 --vibrato --live-expression --channels 1,2,3,4
pause

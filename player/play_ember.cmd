@echo off
setlocal
echo Select MULTI - PART 4 NOISE - ADSR OFF - GAIN 100%%
python -B "%~dp0ws_play.py" "%~dp0..\samples\Ember_Duel_MULTI.mid" --mode multi --channels 1,2,3,4
pause

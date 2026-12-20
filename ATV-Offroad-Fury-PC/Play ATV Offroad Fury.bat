@echo off
setlocal
rem Native PC launcher for ATV Offroad Fury (USA, v3.01).
if not exist "%~dp0game" mkdir "%~dp0game"
rem The portable clang++ lets the runtime translate any unseen code while playing.
for %%I in ("%~dp0..\upstream\ps2-native-recomp\tools\portable\llvm-mingw\bin") do set "PORTABLE_LLVM=%%~fI"
if exist "%PORTABLE_LLVM%\clang++.exe" set "PATH=%PATH%;%PORTABLE_LLVM%"
for %%I in ("%~dp0..\disc\ATV Offroad Fury (USA) (v3.01).iso") do set "ISO=%%~fI"
if exist "%ISO%" goto run
echo ATV Offroad Fury disc image not found at:
echo   "%ISO%"
echo Put the ISO back in the disc folder, then run this again.
pause
exit /b 1
:run
set "PS2_WINDOW_TITLE=ATV Offroad Fury"
"%~dp0ps2run.exe" --disc "%ISO%" --game-dir "%~dp0game" --memcard "%~dp0game\atv1.ps2" --window %*
exit /b %ERRORLEVEL%

@echo off
setlocal
rem 4x internal resolution (about 2556 x 1792), plus the default window.
set "PS2_SCALE=4"
call "%~dp0Play ATV Offroad Fury.bat" %*
exit /b %ERRORLEVEL%

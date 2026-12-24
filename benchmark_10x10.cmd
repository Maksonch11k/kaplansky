@echo off
setlocal DisableDelayedExpansion
call "%~dp0find_node.cmd"
if errorlevel 1 (
 pause
 exit /b 1
)
echo Turbo 7.4.0 - all 400 frozen intervals
"%NODE_EXE%" "%~dp0lab73\fringe.cjs"
set "RESULT=%ERRORLEVEL%"
pause
exit /b %RESULT%

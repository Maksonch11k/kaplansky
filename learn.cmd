@echo off
setlocal DisableDelayedExpansion
call "%~dp0find_node.cmd"
if errorlevel 1 (
 pause
 exit /b 1
)
if "%~1"=="" (
 echo Drop a legacy last.sqlite file onto learn.cmd while Turbo 6 is closed.
 pause
 exit /b 1
)
"%NODE_EXE%" "%~dp0learn.cjs" %*
pause

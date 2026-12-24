@echo off
setlocal DisableDelayedExpansion
call "%~dp0find_node.cmd"
if errorlevel 1 (
 pause
 exit /b 1
)
"%NODE_EXE%" "%~dp0start.cjs" %*
if errorlevel 1 pause

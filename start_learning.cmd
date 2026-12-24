@echo off
setlocal DisableDelayedExpansion
set "KAP_CLOSURES65=1"
set "KAP_MINING65=2"
call "%~dp0start_ram.cmd" %*
exit /b %errorlevel%

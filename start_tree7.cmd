@echo off
setlocal DisableDelayedExpansion
set "KAP_TREE7=1"
call "%~dp0start_ram.cmd" %*
exit /b %ERRORLEVEL%

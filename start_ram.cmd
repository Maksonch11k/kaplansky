@echo off
setlocal DisableDelayedExpansion
set "KAP_KNOWLEDGE_RAM=full"
set "KAP_REQUIRE_NATIVE=1"
call "%~dp0find_node.cmd"
if errorlevel 1 (
 pause
 exit /b 1
)
"%NODE_EXE%" "%~dp0start.cjs" %*
if errorlevel 1 pause

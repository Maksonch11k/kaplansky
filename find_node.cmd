@echo off
rem This helper runs inside the caller's SETLOCAL. No system PATH changes.
set "NODE_EXE="
set "KAP_NODE_CHECK=const [major,minor]=process.versions.node.split('.').map(Number);if(process.arch!=='x64'||major<22||(major===22&&minor<13))process.exit(1);require('node:sqlite')"
for /f "delims=" %%i in ('%SystemRoot%\System32\where.exe "$PATH:node.exe" 2^>nul') do if not defined NODE_EXE (
    "%%i" -e "%KAP_NODE_CHECK%" >nul 2>nul
    if not errorlevel 1 set "NODE_EXE=%%i"
)
if not defined NODE_EXE if exist "%ProgramFiles%\nodejs\node.exe" (
    "%ProgramFiles%\nodejs\node.exe" -e "%KAP_NODE_CHECK%" >nul 2>nul
    if not errorlevel 1 set "NODE_EXE=%ProgramFiles%\nodejs\node.exe"
)
rem WindowsApps enumeration is restricted. Resolve registered packages for this user.
if not defined NODE_EXE for /f "delims=" %%d in ('%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe -NoLogo -NoProfile -NonInteractive -Command "Get-AppxPackage -Name 'OpenAI.CodexPrimaryRuntime.*' -ErrorAction SilentlyContinue | Sort-Object -Property Version -Descending | Select-Object -ExpandProperty InstallLocation" 2^>nul') do if not defined NODE_EXE if exist "%%d\dependencies\node\bin\node.exe" (
    "%%d\dependencies\node\bin\node.exe" -e "%KAP_NODE_CHECK%" >nul 2>nul
    if not errorlevel 1 set "NODE_EXE=%%d\dependencies\node\bin\node.exe"
)
set "KAP_NODE_CHECK="
if defined NODE_EXE exit /b 0
echo No compatible Node.js x64 with SQLite found. Install Node.js 24 x64 and retry.
exit /b 1

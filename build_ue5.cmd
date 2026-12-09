@echo off
"C:\Users\Tim\AppData\Local\Microsoft\WindowsApps\pwsh.exe" -NoProfile -ExecutionPolicy Bypass -File "%~dp0build_ue5.ps1" %*
exit /b %ERRORLEVEL%

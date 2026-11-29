@echo off
setlocal
cd /d "%~dp0"
if not exist "node_modules\electron\dist\electron.exe" (echo Run npm ci first to download the Electron dependency. & exit /b 1)
if not exist "native\bin\prolego-engine.exe" (echo Run npm run build:native first to compile the local finance engine. & exit /b 1)
start "" "%~dp0node_modules\electron\dist\electron.exe" "%~dp0."

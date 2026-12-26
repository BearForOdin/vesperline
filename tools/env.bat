@echo off
if defined VSL_ENV goto :eof
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
set VSL_ENV=1
set TMP=%~dp0..\obj
set TEMP=%~dp0..\obj

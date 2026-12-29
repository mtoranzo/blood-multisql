@echo off
rem Runs blood inside src with the C++ environment of the Build Tools. Another Visual Studio without C++ confuses clang.
rem   .\blood.cmd build bmsql.main -o ..\bin\BloodMultiSQL.exe
rem   .\blood.cmd test
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul || (echo Visual Studio Build Tools 2022 with C++ not found. & exit /b 1)
set "PATH=%LOCALAPPDATA%\Programs\Blood\bin;%ProgramFiles%\LLVM\bin;%PATH%"
cd /d "%~dp0src"
if not exist ..\bin mkdir ..\bin
blood.exe %*

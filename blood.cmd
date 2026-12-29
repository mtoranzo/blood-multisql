@echo off
rem Corre blood dentro de src con el entorno de C++ de las Build Tools. Otro Visual Studio sin C++ confunde a clang.
rem   .\blood.cmd build bmsql.main -o ..\bin\BloodMultiSQL.exe
rem   .\blood.cmd test
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul || (echo Faltan las Visual Studio Build Tools 2022 con C++. & exit /b 1)
set "PATH=%LOCALAPPDATA%\Programs\Blood\bin;%ProgramFiles%\LLVM\bin;%PATH%"
cd /d "%~dp0src"
if not exist ..\bin mkdir ..\bin
blood.exe %*

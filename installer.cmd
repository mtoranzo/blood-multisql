@echo off
rem Builds the application and its installer: bin\BloodMultiSQL.exe and bin\BloodMultiSQL-Setup.exe
setlocal
call "%~dp0blood.cmd" build bmsql.main -o ..\bin\BloodMultiSQL.exe || exit /b 1
cd /d "%~dp0installer"
for /f tokens^=2^ delims^=^" %%v in ('findstr /b /c:"    version:" ..\src\package.blood') do set "VERSION=%%v"
if not defined VERSION echo The version was not found in src\package.blood. & exit /b 1
llvm-rc /D APP_VERSION=\"%VERSION%\" /D VERSION_NUMBERS=%VERSION:.=,%,0 /FO ..\bin\setup.res setup.rc || exit /b 1
clang -std=c23 -O2 -Wall -Wextra -DUNICODE -D_UNICODE -D_CRT_SECURE_NO_WARNINGS -DAPP_VERSION=\"%VERSION%\" setup.c ..\bin\setup.res -o ..\bin\BloodMultiSQL-Setup.exe -Wl,/SUBSYSTEM:WINDOWS -luser32 -lshell32 -lole32 -luuid -ladvapi32 -lcomctl32 || exit /b 1
del ..\bin\setup.res
echo ok: bin\BloodMultiSQL-Setup.exe %VERSION%

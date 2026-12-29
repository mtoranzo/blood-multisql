#!/bin/sh
# Prueba el motor contra las bases de Docker. Borra y vuelve a crear bm_1 a bm_3.
# Antes: ./blood.cmd build bmsql.integracion.main -o ../bin/integracion.exe
cd "$(dirname "$0")" || exit 1
. ./.env
export BMSQL_A="Driver={ODBC Driver 18 for SQL Server};Server=tcp:127.0.0.1,14333;UID=sa;PWD=$BMSQL_PWD;Encrypt=yes;TrustServerCertificate=yes"
export BMSQL_B="Driver={PostgreSQL Unicode(x64)};Server=127.0.0.1;Port=54329;Uid=postgres;Pwd=$BMSQL_PWD"
../bin/integracion.exe

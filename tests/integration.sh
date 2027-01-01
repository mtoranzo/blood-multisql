#!/bin/sh
# Tests the runner against the Docker databases. Drops and recreates bm_1 to bm_3, and in Oracle also BM_READER and BM_POOR.
# First: ./blood.cmd build bmsql.integration.main -o ../bin/integration.exe
cd "$(dirname "$0")" || exit 1
. ./.env
export BMSQL_A="Driver={ODBC Driver 18 for SQL Server};Server=tcp:127.0.0.1,14333;UID=sa;PWD=$BMSQL_PWD;Encrypt=yes;TrustServerCertificate=yes"
export BMSQL_B="Driver={PostgreSQL Unicode(x64)};Server=127.0.0.1;Port=54329;Uid=postgres;Pwd=$BMSQL_PWD"
# Only the password: the rest depends on the installed driver of Oracle, whose name changes with each version.
export BMSQL_C="$BMSQL_PWD"
../bin/integration.exe

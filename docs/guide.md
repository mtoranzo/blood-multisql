# User guide

[Español](es/guia.md)

## Getting started

1. **Set up lists and servers** (the gear button): add each server. Windows asks for the password and stores it in Credential Manager. **Test connection** checks the details before saving. Then check the databases of the list and choose its environment.
2. **Open…** or **New**: add the scripts and order them with the arrows.
3. **Validate** (Ctrl+F5): runs everything inside a transaction and rolls it back.
4. **Run** (F5): enabled when the validation passed and nothing has changed since. On a Production list it asks for one more confirmation.

**Check** looks at the connection, version, size, permissions and last backup of each database, without running scripts.

**Preview** shows what is sent to each database. The files aren't merged: each step goes separately, over the same connection.

**Test selection** validates only the SQL selected in the editor.

**Apply to** appears when the list mixes engines, and limits a script to one of them.

Shift + mouse wheel moves sideways in the SQL and in the results.

## Completion

While you type, the editor suggests the tables, views, columns and procedures of the database selected in the list, plus SQL keywords. After a table's alias and a dot it shows only that table's columns. The arrows choose, Tab or Enter accepts, and Esc closes. Ctrl+Space asks for the suggestions at any time.

The first time, it reads the structure of that database. If it can't connect, it only suggests keywords; Ctrl+Space tries again and shows the error.

## Comparing results

The **Differences** tab appears when at least two databases returned results. The most common result is the reference, and each database that returned something else shows the rows it lacks and the ones it has in excess. The order of the rows doesn't matter. The same rows are highlighted in **Results**.

## Comparing structures

**Compare structures**, above the database list, compares the selected databases with one of them, which you choose. It covers tables, views, columns with their type, procedures, functions and triggers. It doesn't cover indexes, keys, constraints or permissions. Only databases of the same engine are compared, and nothing is changed on any of them.

## Exporting

**Export…** saves the results. The file type chooses the format: Excel with one sheet per script, Excel with one sheet per database, CSV or text.

## Time limit

**Limit** sets how long each script may take on each database. When it runs out, the script is stopped and counts as an error, so its changes are rolled back.

When a run takes more than 10 seconds and the window isn't in front, Windows notifies you when it ends.

## Retrying

If some databases were left unchanged, **Retry** appears at the bottom. It selects only those, validates again and, if everything is fine, asks to confirm the run.

## If the connection fails because of the certificate

The connection to SQL Server is always encrypted. Many internal servers use a certificate that Windows can't verify, and the error says "The certificate chain was issued by an authority that is not trusted". If the server is yours or belongs to your network, edit it and check **Trust the certificate even if it can't be verified**. The connection is still encrypted, but nothing checks that the server is who it claims to be. The proper solution is to install a certificate from a trusted authority on the server.

## Scripts already run

The program remembers which scripts that change something were committed on each database, based on their contents. Next time it skips them there, unless you check **Run it there again**.

## Projects

The **Project** menu saves and opens `.bmsql` files (Ctrl+S and Ctrl+O). They carry the SQL of the scripts, their order, the selected databases and the options. They also carry the address and user of each server, but never the password.

When you open one:

- If a script is the same on disk, the file is used. If it changed or is missing, the copy in the project is used and the program tells you.
- Servers are recognized by their address. Missing ones are added without trusting their certificate and without a password.
- If you already have another list with that name, it isn't overwritten: one ending in "(project)" is created.

## History

Every run is recorded with the SQL, the messages and the status of each database. Validations aren't. "Unfinished" means the program was cut off before the end: check those databases.

## On error

- **Roll back every database**: none commits until all have succeeded. Meanwhile the transactions stay open and lock whatever they touched.
- **Roll back only that database**: each database commits or rolls back on its own.

"Check manually" means the final state of the database can't be guaranteed.

## Language

The application is in Spanish when Windows is in Spanish, and in English otherwise. Messages that come from the server or the ODBC driver appear in whatever language they use.

## Limits

- The commit goes database by database. If a server goes down at that very moment, some may be committed and others not; the program tells you.
- Validating really runs the scripts: it takes locks, uses up identity and sequence numbers, and can't undo what leaves the database (mail, `xp_cmdshell`, linked servers).
- A script with COMMIT, ROLLBACK or anything that doesn't allow transactions can't be run.
- If a script hides a COMMIT in dynamic SQL and the connection is also lost, the program can't detect it.
- Each result shows up to 500 rows. Exporting and comparing results use those same rows, and the program tells you when there were more.

## Where data is stored

`%APPDATA%\BloodMultiSQL\config.json`: servers, lists and chosen scripts, without passwords.

`%APPDATA%\BloodMultiSQL\ledger.json`: details of each database and scripts already run.

`%LOCALAPPDATA%\BloodMultiSQL\runs`: the history. It includes the SQL and the messages, which may hold sensitive data. SELECT rows aren't saved. It is never deleted automatically.

## Tests

```powershell
.\blood.cmd test
```

The integration tests check the runner against SQL Server and PostgreSQL in Docker. **They drop and recreate the databases `bm_1` to `bm_3` in those containers.** Using the SQL Server image means accepting Microsoft's license.

1. Copy `tests/.env.example` as `tests/.env` and set a password.
2. Start the containers:

   ```powershell
   docker compose -f tests/docker-compose.yml up -d
   ```

3. Build the test:

   ```powershell
   .\blood.cmd build bmsql.integration.main -o ..\bin\integration.exe
   ```

4. Run `sh tests/integration.sh` from Git Bash.

`BMSQL_CONFIG` changes the settings folder, `BMSQL_LANG` forces the language (`en` or `es`) and `BMSQL_THEME` the theme (`light` or `dark`).

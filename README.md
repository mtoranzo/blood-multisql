<p align="center"><img src="docs/images/logo.png" width="128" alt=""></p>

# Blood MultiSQL

[Español](README-es.md)

Windows desktop application that runs several SQL scripts on many databases at once. It validates first, without applying changes. If something fails during the run, it rolls back every database, or only the one that failed.

It is written in [BLOOD](https://blood.so) 0.0.26, a language in pre-alpha stage.

![Main window](docs/images/light.png)

<details><summary>Dark theme</summary>

![Main window, dark theme](docs/images/dark.png)

</details>

## What it does

- **Distribution lists** with databases from different servers and engines, and an environment: Production, Test or Development.
- **Ordered scripts**, with a built-in editor and warnings about risky statements, such as a `DELETE` without `WHERE`.
- **Validate**: runs everything inside a transaction and rolls it back.
- **Run**: only enabled after a successful validation. If the affected rows don't match those of the validation, it asks before committing (in "every database" mode).
- **Instant results** per database, status per script, comparison, report (HTML, PDF or text) and export.
- **Projects** (`.bmsql`) with the scripts, the databases and the options, without passwords.
- **Run history**. It doesn't repeat a script that was already run on a database, unless you ask for it.
- **English and Spanish**: it follows the display language of Windows. Spanish on a Windows in Spanish, English on any other.

## Status

| Engine | Status |
| --- | --- |
| SQL Server | Tested with SQL Server 2022 using a user name and password. Windows authentication and versions before 2016 haven't been tested. |
| PostgreSQL | Tested with PostgreSQL 16. |
| MySQL | Written, but not tested against a real server. It only accepts scripts that change data, because MySQL can't roll back schema changes. |

This is a new project: try it on test databases before using it in production, and read the [limits](docs/guide.md#limits).

## Build

You need 64-bit Windows 10 or 11 and:

- BLOOD 0.0.26
- LLVM
- Visual Studio Build Tools 2022 with C++
- The ODBC driver of each engine you use: [ODBC Driver 18 for SQL Server](https://learn.microsoft.com/sql/connect/odbc/download-odbc-driver-for-sql-server) or [psqlODBC](https://odbc.postgresql.org/)

```powershell
.\blood.cmd build bmsql.main -o ..\bin\BloodMultiSQL.exe
```

The program is written to `bin\BloodMultiSQL.exe`.

## Test

```powershell
.\blood.cmd test
```

The integration tests use Docker, with throwaway databases that only listen on your PC. The [guide](docs/guide.md#tests) explains them.

## Folders

| Folder | Contents |
| --- | --- |
| `src` | BLOOD code, and in `src/native` what needs C: Windows dialogs, clipboard, language and credentials |
| `docs` | [User guide](docs/guide.md) and images. `docs/es` has the [guide in Spanish](docs/es/guia.md) and the original interface prototype |
| `tests` | Containers and script of the integration tests |

## License

[MIT](LICENSE)

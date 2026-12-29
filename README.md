<p align="center"><img src="docs/images/logo.png" width="128" alt=""></p>

# Blood MultiSQL

[Español](README-es.md)

[![Release](https://img.shields.io/github/v/release/mtoranzo/blood-multisql?label=release)](https://github.com/mtoranzo/blood-multisql/releases/latest)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
![Windows 10 | 11](https://img.shields.io/badge/Windows-10%20%7C%2011-0078D4)
[![BLOOD 0.0.26](https://img.shields.io/badge/BLOOD-0.0.26-dc1f3a)](https://github.com/anomalyco/blood)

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
- **Retry** only on the databases left unchanged, after an error.
- **Instant results** per database, status per script, comparison with the validation and report (HTML, PDF or text). Export to Excel, CSV or text.
- **Differences**: points out the databases that returned something different from the rest, row by row.
- **Compare structures**: which tables, columns, procedures, functions and triggers each database lacks, has in excess or has differently.
- **Completion** in the editor, with the tables and columns of the chosen database.
- **Time limit** per script, and a Windows notification when a long run ends.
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

## Install

Download `BloodMultiSQL-Setup.exe` from the [latest release](https://github.com/mtoranzo/blood-multisql/releases/latest). It installs for your user, without administrator rights, and is removed from Windows Settings. If you prefer not to install anything, `BloodMultiSQL.exe` works on its own.

The installer isn't digitally signed, so Windows may show "Windows protected your PC". Each release includes the SHA-256 of its files so that you can check the download.

You also need the ODBC driver of each engine you use: [ODBC Driver 18 for SQL Server](https://learn.microsoft.com/sql/connect/odbc/download-odbc-driver-for-sql-server) or [psqlODBC](https://odbc.postgresql.org/).

## Build

You need 64-bit Windows 10 or 11 and:

- BLOOD 0.0.26
- LLVM
- Visual Studio Build Tools 2022 with C++

```powershell
.\blood.cmd build bmsql.main -o ..\bin\BloodMultiSQL.exe
```

The program is written to `bin\BloodMultiSQL.exe`. `.\installer.cmd` builds it together with its installer.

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
| `installer` | Source of the installer |
| `tests` | Containers and script of the integration tests |

## Development

[VISION.md](VISION.md) explains what the application is for and what it will never do, [DESIGN.md](DESIGN.md) how it is built, and [CLAUDE.md](CLAUDE.md) how it is developed with AI agents.

## License

[MIT](LICENSE)

<p align="center"><img src="docs/images/logo.png" width="128" alt=""></p>

# Blood MultiSQL

[Español](README-es.md)

[![Release](https://img.shields.io/github/v/release/mtoranzo/blood-multisql?label=release)](https://github.com/mtoranzo/blood-multisql/releases/latest)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
![Windows 10 | 11](https://img.shields.io/badge/Windows-10%20%7C%2011-0078D4)
[![BLOOD 0.0.28](https://img.shields.io/badge/BLOOD-0.0.28-dc1f3a)](https://github.com/anomalyco/blood)

Windows desktop application to explore databases, run several SQL scripts on many of them at once and compare their structures. It validates first, without applying changes. If something fails during the run, it rolls back every database, or only the one that failed.

It is written in [BLOOD](https://blood.so) 0.0.28, a language in pre-alpha stage.

![Explore: servers, databases, a query and its results](docs/images/light.png)

<details><summary>More screenshots: running on many databases, comparing structures and the dark theme</summary>

![Run on many databases: scripts, databases and the results of each one](docs/images/run.png)

![Compare structures: the objects that differ and their SQL side by side](docs/images/compare.png)

![Explore, dark theme](docs/images/dark.png)

</details>

## What it does

- **Explore** servers, databases, tables, views and code: sizes, last backup, columns, indexes, relations, definition and rows. It only reads. **Sessions** shows who is connected and who is blocking whom.
- **Query** any database in tabs, with the results of every `SELECT` one below the other. It is read-only until you allow changes in that tab. Writing `USE` offers the databases of the server and moves the tab to the one you choose. Opens and saves `.sql` files, with the last 20 at hand, writes the `SELECT`, `INSERT`, `UPDATE`, `DELETE` or `CREATE` of a table, and exports to Excel.
- **Execution plan**: how the server would run a query, without running it, or with the real rows after running it. It points out the costliest step and the indexes the server suggests.
- **Change data** from a query, with transactions: automatic, committed only if everything goes well, or manual, pending until you commit or roll back. What has no `WHERE` always waits for you.
- **Distribution lists** with databases from different servers and engines. Each server has an environment: Production, Test or Development.
- **Ordered scripts**, with a built-in editor and warnings about risky statements, such as a `DELETE` without `WHERE`.
- **Validate**: runs everything inside a transaction and rolls it back.
- **Run**: only enabled after a successful validation. If the affected rows don't match those of the validation, it asks before committing (in "every database" mode).
- **Retry** only on the databases left unchanged, after an error.
- **Instant results** per database, status per script, comparison with the validation and report (HTML, PDF or text). Export to Excel, CSV or text.
- **Differences**: points out the databases that returned something different from the rest, row by row.
- **Compare structures** of any two databases, or of several with one: which tables, views, procedures, functions and triggers each database lacks, has in excess or has differently, with the SQL of both side by side. In Oracle, also packages, types, sequences and synonyms.
- **Completion** in both editors: tables, columns and whole joins by foreign key, with their alias and condition. It doesn't ask the server while you type.
- **History and snippets**: every query you ran, with its database and result, and pieces of SQL to use again.
- **Time limit** per script, and a Windows notification when a long run ends.
- **Projects** (`.bmsql`) with the scripts, the databases and the options, without passwords.
- **Run history**. It doesn't repeat a script that was already run on a database, unless you ask for it.
- **Installing the drivers** of SQL Server, PostgreSQL and Oracle, if they are missing: it downloads them from their maker's site, only when you ask for it, and checks that they are the published ones.
- **The same settings on several PCs**, with the passwords of the servers encrypted with a master password that only you know.
- **English and Spanish**: it follows the display language of Windows. Spanish on a Windows in Spanish, English on any other.

## Status

| Engine | Status |
| --- | --- |
| SQL Server | Tested with SQL Server 2022 using a user name and password. Windows authentication and versions before 2016 haven't been tested. |
| PostgreSQL | Tested with PostgreSQL 16. |
| MySQL | Written, but not tested against a real server. It only accepts scripts that change data, because MySQL can't roll back schema changes. |
| Oracle | Tested with Oracle Database 26ai Free using a user name and password. Each schema counts as a database. It only accepts scripts that change data, because Oracle can't roll back changes to the structure. Versions before 26ai, clusters and other ways of connecting haven't been tested. The guide has [what it needs](docs/guide.md#connecting-to-oracle). |

Installing a driver has been tested up to the download and its checks. The last step, with the administrator permission of Windows on a PC without drivers, hasn't.

This is a new project: try it on test databases before using it in production, and read the [limits](docs/guide.md#limits).

## Performance

| What | SQL Server | PostgreSQL | Oracle |
| --- | ---: | ---: | ---: |
| Run a script of 4 statements on 1 database | 0.07 s | 0.07 s | 0.33 s |
| On 30 databases, one by one | 1.17 s | 1.50 s | not measured |
| On 30 databases, 6 at once | 0.47 s | 0.55 s | not measured |
| Query 50,000 rows | 0.26 s | 0.59 s | 1.38 s |
| Read and compare two databases of 3,000 objects | 1.30 s | 1.97 s | 4.65 s |

It opens in 0.30 s and is a single file of 5.5 MB. It uses 163 MB of memory when it has just been opened, 195 MB at the peak of running on 30 databases of SQL Server, and 209 MB with 50,000 rows on screen. After closing them, 194 MB remain. Comparing those two databases reaches 233 MB on SQL Server and 315 MB on Oracle.

Medians measured on 2027-01-01 with version 0.6.0 and an AMD Ryzen 7 7445HS, 64 GB and an NVMe disk, on Windows 11. The databases had little data and were in containers on the same PC, so there is no network delay: with real servers it takes longer. The [guide](docs/guide.md#performance) has all the numbers and how to repeat them.

## Install

Download `BloodMultiSQL-Setup.exe` from the [latest release](https://github.com/mtoranzo/blood-multisql/releases/latest). It installs for your user, without administrator rights, and is removed from Windows Settings. If you prefer not to install anything, `BloodMultiSQL.exe` works on its own.

Everything is saved in a folder next to the application, `BloodMultiSQL-Data`. Keep both in OneDrive or Google Drive to use them from several PCs, and read [how to do it](docs/guide.md#using-it-on-several-pcs) first: the last PC that saves wins, and that service gets the addresses, the users and the SQL of the histories. It hasn't been tested with those services yet.

The installer isn't digitally signed, so Windows may show "Windows protected your PC". Each release includes the SHA-256 of its files so that you can check the download.

Each engine needs its ODBC driver. If the one of SQL Server, PostgreSQL or Oracle is missing on the PC, the application offers to download it from its maker and install it, with administrator permission. You can also install it yourself: [ODBC Driver 18 for SQL Server](https://learn.microsoft.com/sql/connect/odbc/download-odbc-driver-for-sql-server) or [psqlODBC](https://github.com/postgresql-interfaces/psqlodbc/releases). The [guide](docs/guide.md#drivers) explains it.

## Build

You need 64-bit Windows 10 or 11 and:

- BLOOD 0.0.28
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
| `docs` | [User guide](docs/guide.md) and images. `docs/es` has the [guide in Spanish](docs/es/guia.md) and the prototypes of the interface: [explore](docs/es/prototipo/explorador.html) and [run](docs/es/prototipo/index.html) |
| `installer` | Source of the installer |
| `tests` | Containers and script of the integration tests, and the script that measures the performance |

## Development

[VISION.md](VISION.md) explains what the application is for and what it will never do, [DESIGN.md](DESIGN.md) how it is built, and [CLAUDE.md](CLAUDE.md) how it is developed with AI agents.

## License

[MIT](LICENSE)

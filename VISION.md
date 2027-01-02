# Vision

## The problem

Whoever maintains the same system for many customers has many databases with the same structure. A change has to reach all of them, in order, and it has to be known exactly where it arrived and where it didn't. Doing it by hand, one by one, is slow and leaves databases behind. And before changing anything, those databases have to be looked at: what is in them, how much they take up, when they were last backed up.

Blood MultiSQL replaces Redgate SQL Multi Script for that job and adds what was missing: knowing what will happen before it happens. Around that job, the same application explores the databases and compares their structures.

## Who it is for

A developer or database administrator who works on Windows, knows SQL, and is responsible for production databases on several servers and engines. They don't need SQL explained to them. They need not to make mistakes when they are in a hurry.

## Principles

In this order. When two of them clash, the first one wins.

1. **Never leave a database in doubt.** Each one ends up committed, rolled back or marked "check manually". If something can't be guaranteed, it says so.
2. **Validate before running.** Everything is tried inside a transaction that is rolled back. Running is enabled only afterwards, and if the outcome differs from the validation, it asks.
3. **Show what is going to happen.** The exact SQL, the databases, the environment and the rows. No hidden steps.
4. **Say it plainly.** Errors name the database, the script and the line, and what to do next, in the user's language.
5. **Be fast with many databases.** They run in parallel and the window never freezes.
6. **Feel like Windows.** Native dialogs, shortcuts and look. It isn't a web page in a window.

## What it will never do

- Save a password in plain text. They are in Windows Credential Manager or, encrypted with the master password of the user, in the settings next to the application. The master password is never saved.
- Send anything to anyone: no telemetry, accounts or cloud. If the user keeps the application in a folder that OneDrive or Google Drive synchronizes, those programs take it, not this one. Besides the servers of the user, it only contacts the Internet to download the driver of an engine from its maker's site, and only when the user presses the button that says so. It doesn't look for new versions of anything.
- Install something that it can't prove to be what the maker published.
- Change a database without the user having confirmed it.
- Rewrite the user's SQL silently.

## What it is not

- A replacement for the administration of a server: no users, permissions, jobs, backups or settings.
- A table designer, a data editor, a debugger or a diagram tool. Exploring only reads, and so does a query unless the user allows changes in its tab.
- A migration framework. It runs the scripts it is given; it doesn't generate them. Comparing structures shows the differences, but doesn't write the script that removes them.
- A server or a shared service. It is one person's tool, on their PC.

## Where it stands

| Area | State |
| --- | --- |
| Validate, run, roll back, resume the pending ones | Works on SQL Server 2022, PostgreSQL 16 and Oracle 26ai |
| Comparing results and structures, Excel, time limit | Works on the three |
| Exploring servers, databases, tables and code | Works on the three |
| Queries with their results, .sql files with the recent ones, and changing database with `USE` | Works on the three |
| Execution plans, estimated or with real rows, and sessions with who blocks whom | Works on the three |
| Changing data from a query, with automatic or manual transactions | Works on the three |
| Completion with joins by foreign key, query history and snippets | Works on the three |
| MySQL | Written, never tested against a real server |
| Oracle | Finished. Each schema is a database. Changes to the structure aren't run, because Oracle commits them immediately. Versions before 26ai, clusters and other ways of connecting haven't been tested |
| Windows authentication, SQL Server before 2016 | Written, not tested |
| Installer | Works, without a digital signature |
| Installing the drivers of SQL Server, PostgreSQL and Oracle | Written. Downloading and checking them is tested; the step that needs administrator permission isn't |

## What may come next

Proposed, not approved. Each one is agreed with the user before starting.

- Back up before running, and check that it succeeded.
- Variables in the scripts, with a value per database.
- Import the lists of SQL Multi Script.
- Lists that fill themselves in with a query.
- Run first on a pilot group, and then on the rest.
- Run from the command line, for scheduled tasks.
- Test MySQL and Windows authentication for real.
- Sign the installer.

## How to decide

Before adding something, answer:

1. What mistake does it prevent, or what repeated work does it remove?
2. Can someone in a hurry misunderstand it and damage a database?
3. Does it fit in one of the three spaces without hiding what matters?
4. Can it be tested without the user's databases?

If the first has no clear answer, it isn't added.

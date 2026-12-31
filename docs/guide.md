# User guide

[Español](es/guia.md)

## Getting started

The application has three spaces, in the tabs at the top: **Explore**, **Run on many databases** and **Compare structures**. You can change space at any time without losing anything.

Start by adding your servers, with **Add…** in Explore. Windows asks for the password and stores it in Credential Manager. **Test connection** checks the details before saving. Choose the **environment** of each server: Production, Test or Development. The **alias** is optional, and appears in gray next to the name.

## Exploring

Choose a server to see its databases. Nothing is read until then. Each database opens into its tables, views, procedures, functions and triggers. The bar behind a size compares it with the largest one.

- **All the databases of…** or **Only those of…** a list. With a list, the databases are grouped by server.
- **Search** finds databases, and objects of the databases that are open.
- **Properties**, on the right, shows the facts of what is chosen: space, contents, last backup, columns, location. The last backup is highlighted when it is over 48 hours old or there is none.
- A double click on an object, **Open detail**, or the right click opens a tab. A table has its data, columns, indexes, relations and definition; a database, the size of each table; a server, its databases by size and their last backup.
- The right click, the menu key or Shift+F10 also lead to **Compare with other databases** and **Run on many databases**. The latter selects only that database in the list that has it, or adds it to the current list.
- Tabs close with their ×, the middle button or Ctrl+W. F5 refreshes what is chosen: what was read is kept until then.

**Data** shows the first 50 rows. **Load all** brings up to 50,000 and says when there were more.

**Sessions**, in the tab of a server, shows who is connected: user, database, state, time and statement. The sessions that hold up others go first, with the ones waiting for them below, and **Blocking** says who each one waits for or how many it holds up. It is read when you open it and with **Refresh**; it doesn't update by itself. The application doesn't end sessions, and marks its own. The statements are only shown: they aren't saved anywhere.

If a server doesn't answer, it says **no connection** and you keep seeing the last thing read since you opened the application. **Retry** tries again.

What to know:

- The explorer only reads. Reading a table can wait for whoever is changing it: it gives up after 10 seconds.
- PostgreSQL and MySQL estimate the rows of a table, so it says "about". They also don't record backups, and it says "not available".
- SQL Server only shows the active connections and the backups to users with permission to see them.
- To see every session, SQL Server needs `VIEW SERVER STATE`, and PostgreSQL the role `pg_read_all_stats`. Without it, the tab says that it is incomplete, and doesn't count them. In PostgreSQL, another copy of the application with the same user and from the same address is also marked as this one.
- In MySQL it was never tested against a real server.

## Querying

**+**, next to the tabs, opens a query on the database you are looking at. **New query** in the right click of a table or a view, or **Query** in its detail, writes a `SELECT` with its columns. Each tab has its own text, database and results. The color of the tab is the environment of its server.

- **Run** (F5) runs everything, or what is selected. Ctrl+Enter runs only the query where the cursor is.
- The results go one below the other, with their table, rows and time. If a query fails, the previous results stay, the following ones aren't run, and **Go to line** takes you to the error.
- While it runs, the same button is **Stop**. There is no time limit. You can keep working in other tabs.
- **100 rows**, **1,000 rows** or **All**, for each result. "All" stops at 50,000 and says so.
- Click on a cell, or on the number of a row, and copy it with Ctrl+C. A double click, or Enter, shows the whole value.
- **Export to Excel…** saves all the results, one sheet each, with the rows that are shown.
- **Messages** has what the server says, such as `PRINT` or `RAISE NOTICE`.

**Read-only.** Unless you allow changes, nothing a query does stays in the database: it runs inside a transaction that is always rolled back. If it has something that writes, such as `UPDATE`, or that touches the transaction, such as `COMMIT`, it isn't sent. **Run on many databases…** takes that SQL to the other space as a new script, with only that database selected. In SQL Server `EXEC` isn't sent either, not even for a procedure that only reads.

### Changing database with USE

Write `USE ` and the databases of the server appear, with their size. Keep writing to filter them: `north` also finds `stores_north`. Enter, Tab or a click writes the name and moves the tab to that database, without running anything. The ones that are offline, or that your user can't enter, are shown dimmed and can't be chosen.

You can also run a text that starts with `USE`: the tab moves to that database and the rest runs there. If there is nothing else, it just moves.

- It works the same in PostgreSQL. The application changes the database: the server never receives the `USE`.
- It can only go at the beginning, after comments if you like. With another one further down nothing is run, and it says on which line it is. With a selection or Ctrl+Enter, what counts is the text you run.
- If the server doesn't have that database, nothing is run. The server's own ones, such as `master`, aren't opened.
- Changing database turns off **Allow changes**, so if the rest changes data it isn't run: the tab moves and you decide. With something pending, it asks first.

In **Run on many databases** nothing changes: the databases are the ones of the list.

### Execution plan

**Ctrl+L**, or its button next to Run, asks the server how it would run the query, **without running it**. As with F5, it takes the selection or everything. Each statement has its plan in the **Execution plan** tab, one below the other, and the last results stay.

The steps are a tree: each one takes what the ones below it give. You see the rows it expects and its part of the cost, with the costliest highlighted. Below, in words, what the plan says: a table read whole, a condition that converts types, or an index the server suggests. **Copy index** copies its SQL; the application never creates it.

**Run with real rows**, in that tab, runs the query and puts the real rows next to the estimated ones. When they are far apart, it says so. It is a run like any other: read-only unless you allow changes, with the same transactions.

- Estimating an `UPDATE` or a `DELETE` doesn't need **Allow changes**, because nothing runs. It goes on another connection, and doesn't touch what the tab has pending. It gives up after 30 seconds.
- With `USE` at the beginning, the tab moves to that database, as when running.
- What changes the structure has no plan. In PostgreSQL, neither does a procedure.
- SQL Server needs the `SHOWPLAN` permission. PostgreSQL, the permission to run the query.
- With real rows, the query is read to the end, although only the rows of the limit are shown. In PostgreSQL you get the plan instead of the rows, and the number of changed rows isn't reported.
- The percentages are of the cost that the server estimated, not of the time.
- PostgreSQL may calculate a function declared as `IMMUTABLE` while it plans. It does so in a read-only transaction.
- In MySQL there is only the estimated plan, and it was never tested against a real server. Old versions may run the subqueries of the `FROM` to estimate.
- Up to 100 plans are shown, with 2,000 steps each, and it says when there are more.

### Changing data

Check **Allow changes** in the tab. In production it asks you to confirm. It is off in every new tab, when you open the application again and when the tab changes database.

- **Automatic transactions**: each run is one transaction. If everything goes well it is committed; if something fails or you stop it, everything is rolled back. An `UPDATE` or `DELETE` without `WHERE`, a `TRUNCATE` or a `DROP` isn't committed by itself: you see how many rows it touched and decide.
- **Manual transactions**: what you run stays pending until you choose **Commit** or **Roll back**. You can run more in the same transaction, such as a `SELECT` to check what you changed.

What is pending rolls back by itself after 5 minutes. Each run starts the count again. Meanwhile the tab has a **•**, the other spaces show it at the bottom, and other people may have to wait for that data. Closing the tab or the application, or changing its database or its options, asks first.

If a run fails with something pending, only that run is rolled back. When the server doesn't allow that, the notice says whether you can only roll back, or that everything was already rolled back.

**Check manually**, in red, means that it can't be known what was left in the database: a procedure ended the transaction on its own, or the connection was lost while committing. Look at the data before running it again.

What isn't sent, even with changes allowed:

- `BEGIN`, `COMMIT`, `ROLLBACK` and the like: the application handles the transaction.
- What can't go in a transaction, such as `CREATE DATABASE`, `VACUUM` or `CREATE INDEX CONCURRENTLY`.
- A `USE` that isn't [at the beginning](#changing-database-with-use).
- In SQL Server, what acts outside the database, such as `xp_cmdshell` or `OPENQUERY`.
- In MySQL, changes to the structure: MySQL commits them immediately.

What isn't guaranteed:

- Rolling back doesn't return identity or sequence numbers, or undo what a procedure did outside the database, such as sending mail.
- Only the text you run is looked at. A `WHERE` that is always true, or a `DELETE` without `WHERE` inside a procedure, doesn't wait for you.
- When SQL Server can't tell them apart, the rows affected include those of triggers and procedures, and the notice says so. With `SET NOCOUNT ON` the server doesn't report how many.
- In SQL Server, a procedure that rolls back on its own also ends in "check manually", because what came after it may have been committed.
- PostgreSQL has to be version 10 or later. In MySQL none of this was tested against a real server.

**Generate** `SELECT`, `INSERT`, `UPDATE`, `DELETE` or `CREATE`, in the right click of a table, writes it in a new tab with its real columns. Fill in what is between `<` and `>`.

**Files.** **Open .sql…** shows the last 20 files you opened or saved, here or in **Run on many databases**. Choose one with a click, or with the arrows and Enter; check several to open them together; or search by name or folder. **Browse…** opens the Windows dialog, which opens directly if the list is empty. A file that was moved or deleted, or whose drive doesn't answer, is dimmed, and its × removes it from the list.

Each file opens on the last database it was used on, or on the one you are looking at if that server is no longer there. Opening runs nothing. If it is already open, it goes to its tab.

Files are saved with the encoding and the line ends they had. A `*` next to the name means there are unsaved changes. If another program changed the file, it asks before replacing it. When you open the application again, the tabs are still there with their text, without results.

| Shortcut | What it does |
| --- | --- |
| F5 | Run everything, or the selection |
| Ctrl+Enter | Run the query at the cursor |
| Ctrl+L | See the estimated execution plan, without running |
| Ctrl+O | Open .sql files |
| Ctrl+S | Save |
| Ctrl+W | Close the tab |
| Arrows, Page Up and Page Down | Move through the cells, after choosing one |
| Ctrl+C | Copy the cell or the row |
| Enter | See the whole value |

**History**, in the panel on the right, has the queries you ran, with their time, database and result, and whether what they changed was committed. Search by text or database. A click opens one in a new tab with its database, without running it. It keeps the last 500, up to 2 MB in all, and none of more than 500 KB. The SQL may have sensitive data: with **Save queries** unchecked, the new ones aren't kept, and **Clear…** deletes all of them. The runs on many databases have [their own history](#history).

**Snippets**, in the same panel, are pieces of SQL with a name. A click writes one where the cursor is. The right click, or **…**, opens it in a new tab, renames it or deletes it. **Save query as snippet…** takes what is selected, or the whole tab. There are some to start with: tables by size, open sessions, a column by its name and repeated values. In a query you see those of its engine and yours.

What to know:

- A query still takes locks while it runs, and uses up sequence numbers. A function that acts outside the transaction, such as `dblink` or `pg_terminate_backend`, can't be undone.
- In SQL Server, a batch with variables is always sent whole, also with Ctrl+Enter.
- Each run keeps up to 100 results and 400 MB. A value is cut at a million letters, and at 32,000 in Excel.
- In MySQL it was never tested against a real server.

## Running on many databases

1. **Set up lists and servers** (the gear button): check the databases of the list. A list takes the most delicate environment among its servers: with one in Production, the whole list is Production.
2. **Open…**, with the same [recent files](#querying), or **New**: add the scripts and order them with the arrows.
3. **Validate** (Ctrl+F5): runs everything inside a transaction and rolls it back.
4. **Run** (F5): enabled when the validation passed and nothing has changed since. On a Production list it asks for one more confirmation.

**Check** looks at the connection, version, size, permissions and last backup of each database, without running scripts.

**Preview** shows what is sent to each database. The files aren't merged: each step goes separately, over the same connection.

**Test selection** validates only the SQL selected in the editor.

**Apply to** appears when the list mixes engines, and limits a script to one of them.

Shift + mouse wheel moves sideways in the SQL and in the results.

## Completion

It works in the queries and in **Run on many databases**, with the database selected in the list.

- After `JOIN`: first the whole joins by foreign key with the tables you already wrote, with alias and condition, such as `customers c ON c.id = o.customer_id`. Then the other tables. After `ON`, the conditions by foreign key.
- After `FROM`, `UPDATE` or `INTO`: tables and views. In `FROM` and `JOIN`, with an alias that you aren't using.
- After an alias and a dot: its columns, with their type, whether they are part of the key and the table they point to. Also those of a subquery or a `WITH`, when they can be deduced.
- In the rest: columns of the tables of that statement, functions and keywords.
- With the cursor right after the `*` of a `SELECT`: replace it with its columns.

You don't need to type the beginning: `cid` finds `customer_id`. What you choose the most goes first, until you close the application.

The arrows choose, Tab or Enter accepts, and Esc closes. If what you typed may be complete, such as an alias, Enter is a new line until you choose with the arrows. Ctrl+Space asks for the suggestions at any time.

The names of each database are read once, when you start writing in it, and kept for the last 6 databases. If its structure changed, use **Refresh** in the right click of the database. If it can't connect, there are only keywords; Ctrl+Space tries again and shows the error.

## Comparing results

The **Differences** tab appears when at least two databases returned results. The most common result is the reference, and each database that returned something else shows the rows it lacks and the ones it has in excess. The order of the rows doesn't matter. The same rows are highlighted in **Results**.

## Comparing structures

In the **Compare structures** space, choose the **reference** and the database to compare it with, among those of all your servers. To compare several with the same reference, select them in the distribution list and choose **Compare structures** above it. Nothing is changed on any of them. **Compare with** also says how many objects differ in each one, or why it couldn't be compared. Only databases of the same engine are compared.

The list shows the objects that are different, missing or only in that database. Choose one to see its SQL on both sides, with the lines that differ marked: `≠` changed, `−` only in the reference, `+` only in the compared one. The arrows, or F8 and Shift+F8, go from one difference to the next; up and down move through the list.

A table is a single object: its columns, keys, constraints and indexes are lines of its SQL. The same goes for the indexes of a view.

**Ignore** leaves aside, when comparing, what usually doesn't matter. The SQL is always shown whole.

- **White space**: blanks and line breaks outside texts and quoted names.
- **Comments**: those of views, procedures, functions and triggers.
- **Automatic names**: those the engine gives to constraints and indexes when nobody chooses one. PostgreSQL doesn't say which ones they are: a name counts as automatic if it is exactly the one PostgreSQL would give.

**Copy all** and **Export…** give the differences of every database as text. The comparison stays there until you choose **Clear** or start another one.

What it doesn't do:

- It doesn't compare permissions, the order of the columns, whether a constraint or a trigger is disabled, or storage options such as compression, partitions or fill factor. Sequences, types and synonyms aren't compared either.
- An encrypted object, or one you don't have permission to see, appears as **not compared**. It's never counted as equal.
- If two definitions are too different, it only matches how they start and end, and says so.
- In MySQL it was never tested against a real server. Before version 8.0.16 the check constraints aren't compared.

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

The **Project** menu, in **Run on many databases**, saves and opens `.bmsql` files (Ctrl+S and Ctrl+O). They carry the SQL of the scripts, their order, the selected databases and the options. They also carry the address and user of each server, but never the password.

When you open one:

- If a script is the same on disk, the file is used. If it changed or is missing, the copy in the project is used and the program tells you.
- Servers are recognized by their address. Missing ones are added without trusting their certificate and without a password.
- A server you already have keeps its environment, unless the project has a more delicate one.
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

`%APPDATA%\BloodMultiSQL\config.json`: servers, lists, chosen scripts, where the recent files are and the text of the open queries, without passwords or results.

`%APPDATA%\BloodMultiSQL\ledger.json`: details of each database and scripts already run.

`%APPDATA%\BloodMultiSQL\queries.json`: the history of the queries, with their SQL, which may hold sensitive data. It doesn't have the rows they returned.

`%APPDATA%\BloodMultiSQL\snippets.json`: the snippets.

`%LOCALAPPDATA%\BloodMultiSQL\runs`: the history of the runs on many databases. It includes the SQL and the messages, which may hold sensitive data. SELECT rows aren't saved. It is never deleted automatically.

## Performance

Median, with the minimum and the maximum in parentheses. Measured on 2026-12-30 with the development build of version 0.5.0:

- **PC**: AMD Ryzen 7 7445HS (6 cores, 12 threads), 64 GB of memory, NVMe disk, Windows 11 Pro 10.0.26300. The processor was at 5 or 6 % before starting.
- **Servers**: SQL Server 2022 (16.0.4335.5) and PostgreSQL 16.16, in containers on the same PC. There is no network delay: with real servers, everything that asks a database takes longer.
- **Drivers**: ODBC Driver 18 for SQL Server (2018.187.1.1) and PostgreSQL Unicode (18.0.0.9).

| Opening | Milliseconds |
| --- | ---: |
| First time of a new copy of the program, 10 times | 288 (286 to 318) |
| Following times, 20 times | 220 (204 to 253) |

It counts from starting the process until the window can be seen and answers. The first time after turning on the PC wasn't measured, and probably takes longer. The window was on a Windows desktop that isn't shown on the screen, which may change this time a little.

| Runs and queries, in milliseconds | SQL Server | PostgreSQL |
| --- | ---: | ---: |
| Validate, 1 database | 59 (51 to 63) | 61 (59 to 84) |
| Validate, 30 databases, one by one | 1,238 (1,193 to 2,485) | 1,386 (1,332 to 1,438) |
| Validate, 30 databases, 6 at once | 331 (318 to 339) | 433 (412 to 463) |
| Run, 1 database | 59 (54 to 71) | 63 (57 to 100) |
| Run, 30 databases, one by one | 1,120 (1,074 to 1,152) | 1,679 (1,612 to 1,761) |
| Run, 30 databases, 6 at once | 465 (455 to 496) | 523 (501 to 543) |
| First 100 rows, connecting | 25 (23 to 30) | 35 (32 to 57) |
| First 100 rows, already connected | 7 (6 to 8) | 9 (8 to 10) |
| 50,000 rows | 169 (151 to 185) | 418 (397 to 425) |

10 rounds, after one that isn't counted. Each round goes in the opposite order to the previous one, except that the validation always goes before its run. The script has 4 statements: `UPDATE`, `INSERT`, `DELETE` and `SELECT`, on tables of 10,000 rows. These times are of the same code that the application uses, without drawing the window. Validating one by one on SQL Server took twice as long once, in the same round of both measurements: it may be a task of the server that comes after a certain amount of work, but it wasn't confirmed.

| Memory, in MB | Private | In physical memory |
| --- | ---: | ---: |
| Just opened | 156 (156 to 157) | 124 (124 to 124) |
| With a server and a database open in Explore | 163 (162 to 164) | 130 (130 to 130) |
| Peak validating on 30 databases, 6 at once | 188 (185 to 189) | 138 (137 to 140) |
| After 1 validation | 184 (183 to 184) | 134 (134 to 134) |
| After 5 validations | 186 (185 to 187) | 136 (135 to 136) |
| Peak running on 30 databases, 6 at once | 191 (190 to 192) | 142 (141 to 142) |
| With 50,000 rows on screen, first time | 205 (204 to 206) | 155 (155 to 155) |
| After closing them | 189 (186 to 192) | 140 (140 to 140) |
| With 50,000 rows on screen, fifth time | 207 (202 to 208) | 166 (162 to 166) |
| After closing them, and 30 seconds later | 193 (188 to 194) | 151 (147 to 152) |

5 sessions. "Private" is what only the application uses, and is the one in the README. "In physical memory" also counts what it shares with other programs, such as Windows' own libraries, and leaves out what Windows moved to disk.

What to know:

- Closing a large result doesn't return all of its memory. In another trial, running a query of 50,000 rows 120 times in the same tab went from 213 MB, after 10 times, to 255 MB. With 100 rows it doesn't grow. Closing the application frees everything.
- Programs that read the window, such as a screen reader, make its memory grow: reading it whole 90 times added 25 MB.
- The whole measurement was repeated from the beginning, and the medians of the times and of the memory differed by up to 7 %.

To repeat it, with the containers and the password of the [tests](#tests):

```powershell
.\blood.cmd build bmsql.main -o ..\bin\BloodMultiSQL.exe
.\blood.cmd build bmsql.measure.main -o ..\bin\measure.exe
powershell -ExecutionPolicy Bypass -File tests\measure.ps1
```

It takes about 12 minutes, and opens and closes the window many times. It creates the databases `measure_01` to `measure_30` in the containers and two passwords in Credential Manager (`BloodMultiSQL/9001` and `9002`), and removes them at the end. **If those databases already exist, it drops them.** The results are left in `bin\measure`.

## Tests

```powershell
.\blood.cmd test
```

The integration tests check the runner, the comparison, the explorer, the queries, the plans, the sessions and the suggestions against SQL Server and PostgreSQL in Docker. **They drop and recreate the databases `bm_1` to `bm_3` in those containers, and the users `bm_reader` and `bm_poor`.** Using the SQL Server image means accepting Microsoft's license.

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

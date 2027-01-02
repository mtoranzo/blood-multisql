# User guide

[Español](es/guia.md)

## Getting started

The application has three spaces, in the tabs at the top: **Explore**, **Run on many databases** and **Compare structures**. You can change space at any time without losing anything.

Start by adding your servers, with **Add…** in Explore. Windows asks for the password and stores it in Credential Manager, or [encrypted with your master password](#master-password). **Test connection** checks the details before saving. Choose the **environment** of each server: Production, Test or Development. The **alias** is optional, and appears in gray next to the name.

### Connecting to Oracle

An Oracle server needs its address, its port (1521 if you leave it empty), its **service name**, such as `ORCLPDB1`, and a user and password. In Oracle, **each schema counts as a database**: the application connects with your user and then moves to the schema, so a name without a schema is looked for there.

The connection has to be encrypted. If the server doesn't allow it, the connection fails, unless you check **Allow unencrypted connection**.

Your user needs `CREATE SESSION`, and permission for what your scripts and queries do. The rest is optional, and the application says when it is missing. The role `SELECT_CATALOG_ROLE` includes all of these. It doesn't give access to the tables, but it does show the SQL that other users run, which may hold data:

| For | It needs to read | Without it |
| --- | --- | --- |
| Seeing the size of other schemas | `DBA_SEGMENTS` | Only the size of your own |
| Seeing the last backup | `V$BACKUP_DATAFILE` | "Not available" |
| Seeing the sessions, and canceling a change that waits more than 30 seconds for another session | `GV$SESSION` | There are no sessions, and the change goes on waiting until you stop it |
| Knowing that a procedure committed something apart | `V$MYSTAT` | It says that it can't know |
| Execution plan with real rows | `V$SESSION` and `V$SQL_PLAN_STATISTICS_ALL` | The query isn't run. The estimated plan works |
| Comparing a schema that isn't yours | The `DBA_` views of the dictionary | Only what you can see is compared, and nothing is said to be missing |

Not available for Oracle: connecting with a wallet, with `tnsnames.ora` or with the Windows user. It was only tested with version 26ai: earlier versions and clusters weren't.

## Drivers

Windows connects to each engine through a driver. When you choose an engine whose driver is missing on the PC, or use a server that needs it, the application says so and offers to install it. This works for SQL Server, PostgreSQL and Oracle.

1. **Install the driver** downloads it from the maker's site: microsoft.com (10 MB), github.com (5 MB) or oracle.com (145 MB). Microsoft and Oracle ask you to accept their license first.
2. The application checks that the file is exactly the one that was published. If it isn't, it is deleted and never used.
3. Windows asks for administrator permission, and the driver is installed. What you had written in the form is still there.

**I'd rather do it myself** shows the steps, which you can copy and send to whoever administers the PC. They also appear if the download or the installation fails, or if the permission is refused. **Check again** looks for the driver once it is installed.

What to know:

- Nothing is downloaded until you press the button, and the application doesn't look for new versions.
- Windows shows the program that asks for permission as from an unknown publisher, because it isn't digitally signed.
- Oracle's driver goes to `Oracle\instantclient_23_26`, in Program Files. If that folder already exists it isn't touched, and it has to be installed by hand. The other two are removed from Windows Settings, like any program.
- MySQL's driver isn't installed from here: there is only the link to its page.
- The installation hasn't been tested yet on a PC without the drivers, nor with the real permission prompt of Windows. The download and the checks have.

## Exploring

Choose a server to see its databases. Nothing is read until then. Each database opens into its tables, views, procedures, functions and triggers; in Oracle, also packages, types, sequences and synonyms. The bar behind a size compares it with the largest one.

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
- In Oracle, seeing the sessions needs permission to read `GV$SESSION`, which the role `SELECT_CATALOG_ROLE` includes. Without it, the tab says so. In a cluster, the session is shown with its instance, such as `57@2`; that wasn't tested.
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
- What changes the structure has no plan. In PostgreSQL and Oracle, neither does a procedure or a block.
- SQL Server needs the `SHOWPLAN` permission. PostgreSQL and Oracle, the permission to run the query.
- With real rows, the query is read to the end, although only the rows of the limit are shown. In PostgreSQL you get the plan instead of the rows, and the number of changed rows isn't reported.
- In Oracle, the real rows need permission to read `V$SESSION` and `V$SQL_PLAN_STATISTICS_ALL`. Without it, the query isn't run and it says which one is missing. If the query has columns that have to be converted to be shown, such as intervals, you get the plan without the rows.
- Oracle doesn't suggest indexes in its plans.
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
- In MySQL and Oracle, changes to the structure, `TRUNCATE` included: they are committed immediately, along with what came before.
- In Oracle, the commands of SQL*Plus and its `&` variables. The blocks between `BEGIN` and `END` are sent.

What isn't guaranteed:

- Rolling back doesn't return identity or sequence numbers, or undo what a procedure did outside the database, such as sending mail.
- Only the text you run is looked at. A `WHERE` that is always true, or a `DELETE` without `WHERE` inside a procedure, doesn't wait for you.
- When SQL Server can't tell them apart, the rows affected include those of triggers and procedures, and the notice says so. With `SET NOCOUNT ON` the server doesn't report how many.
- In SQL Server, a procedure that rolls back on its own also ends in "check manually", because what came after it may have been committed.
- In Oracle, a trigger or a procedure can commit changes apart, and rolling back doesn't undo them. It says so when it happens, if your user can read `V$MYSTAT`; if not, it says that it can't know.
- Oracle doesn't say how many rows a block changed, and the notice says so.
- In Oracle, waiting more than 30 seconds for data that another session has locked cancels the statement. It needs permission to read `GV$SESSION`; without it, it goes on waiting until you stop it.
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
- **Comments**: those of views, procedures, functions and triggers; in Oracle, also packages and types.
- **Automatic names**: those the engine gives to constraints and indexes when nobody chooses one. PostgreSQL doesn't say which ones they are: a name counts as automatic if it is exactly the one PostgreSQL would give.

In Oracle, a schema is compared with another one, also of the same server. Besides, **packages** (specification and body), **types**, **sequences** and **synonyms** are compared; materialized views go with the views. What isn't counted as a difference:

- The name of each schema, in its own code and definitions. A reference to a third schema does count.
- The number that a sequence is at. How it counts, such as its increment or its maximum, does.
- Quotes and case in a name that means the same without them: `"ID"` and `id`.

**Copy all** and **Export…** give the differences of every database as text. The comparison stays there until you choose **Clear** or start another one.

What it doesn't do:

- It doesn't compare permissions, the order of the columns, whether a constraint or a trigger is disabled, or storage options such as compression, partitions or fill factor. Sequences, types and synonyms are only compared in Oracle. There, a disabled constraint does count, and a disabled trigger doesn't.
- An encrypted object, or one you don't have permission to see, appears as **not compared**. It's never counted as equal.
- In Oracle, a table with partitions, a cluster, an external or index-organized table, or one with nested tables also appears as **not compared**, because the application doesn't read all of its definition.
- In Oracle, if your user doesn't see everything in a schema, what isn't seen there also appears as **not compared**, and the comparison says that there may be more differences. The owner of the schema, or a user with the role `SELECT_CATALOG_ROLE`, sees it whole.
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
- In MySQL and Oracle, a script that changes the structure can't be run: those engines commit it immediately, and it couldn't be rolled back.
- Each result shows up to 500 rows. Exporting and comparing results use those same rows, and the program tells you when there were more.

## Where data is stored

In the `BloodMultiSQL-Data` folder, next to `BloodMultiSQL.exe`. If you installed it, that is `%LOCALAPPDATA%\Programs\Blood MultiSQL\BloodMultiSQL-Data`. Updating and uninstalling keep it.

| File | What it has |
| --- | --- |
| `config.json` | Servers, lists, chosen scripts, where the recent files are and the text of the open queries, without results. Also the passwords of the servers, encrypted, if you chose a [master password](#master-password) |
| `ledger.json` | Details of each database and scripts already run |
| `queries.json` | The history of the queries, with their SQL, which may hold sensitive data. It doesn't have the rows they returned |
| `snippets.json` | The snippets |
| `runs` | The history of the runs on many databases. It includes the SQL and the messages, which may hold sensitive data. SELECT rows aren't saved. It is never deleted automatically |

The first time, the application copies what earlier versions saved in `%APPDATA%\BloodMultiSQL` and `%LOCALAPPDATA%\BloodMultiSQL`, and this PC's passwords. What was there isn't touched or used again.

If it can't write next to the `.exe`, as in `Program Files`, it uses those folders of Windows and says so each time it opens.

### Using it on several PCs

Keep the folder of the application, with the `.exe` and `BloodMultiSQL-Data`, in OneDrive, Google Drive or a similar service, and open it from there on each PC. If you installed it, copy `BloodMultiSQL.exe` and `BloodMultiSQL-Data` to that folder, and use that copy from then on.

- **Close it on one PC, and let it finish synchronizing before opening it on the other.** If both have it open, the last one that saves wins. That also applies to the record of the [scripts already run](#scripts-already-run): what the other one ran may be missing from it, and you wouldn't be warned before running it again.
- If `config.json` hasn't arrived yet, the application says so and saves nothing. Close it and open it again later.
- The `.sql` files aren't in the folder: their full paths are saved. If one isn't on this PC, the application says so, and its script or its tab stays in place.
- Each PC needs the [drivers](#drivers) of its engines.
- **The service gets everything in the table above**: the addresses and users of the servers, and the SQL of the open queries and of the histories. None of that is encrypted. Only the passwords are.

### Master password

Without it, the passwords of the servers are only on this PC, in Windows Credential Manager, and you type them again on each one. With it, they are saved encrypted in `config.json`, and on each new PC you only type the master password, once.

The application offers it when you save the first password of a server, or when it brings your settings from an earlier version. If you leave it for later, it is in **Lists and servers**, the gear in **Run on many databases**, with **Master password**.

- It needs at least 12 characters. Choose a long one, such as several words: whoever gets the file can try without limit.
- It isn't saved anywhere. Each PC keeps in Credential Manager the key that comes from it, for your Windows user.
- **Change it…** encrypts all the passwords again. The other PCs will ask for the new one. It doesn't ask for the current one, so it is also the way out if you forgot it and a PC still remembers it.
- **I forgot it**, on a PC that doesn't remember it, deletes the saved passwords of the servers after confirming, so that you can start again. Nothing else is lost.
- If the address, the port, the user or the trust in the certificate of a server is altered in the file, its password isn't used, and the application says that it is missing. Check the details of the server before typing it again. The rest of the file, such as the environments and the lists, has no such protection.

Changing the master password doesn't protect the copies of the file that someone already has, nor the earlier versions that OneDrive or Google Drive keep. If you think that someone got it, change the passwords of the servers.

It was tested by copying the folder from one place to another on the same PC, with a local SQL Server. It hasn't been tested with OneDrive or Google Drive, or on two real PCs.

## Performance

Median, with the minimum and the maximum in parentheses. Measured on 2027-01-01 with version 0.6.0:

- **PC**: AMD Ryzen 7 7445HS (6 cores, 12 threads), 64 GB of memory, NVMe disk, Windows 11 Pro 10.0.26300. The processor was between 5 and 9 % before starting each part.
- **Servers**: SQL Server 2022 (16.0.4335.5), PostgreSQL 16.16 and Oracle Database 26ai Free (23.26.4.0.0), in containers on the same PC. There is no network delay: with real servers, everything that asks a database takes longer.
- **Drivers**: ODBC Driver 18 for SQL Server (2018.187.1.1), PostgreSQL Unicode (18.0.0.9) and the one of Oracle Instant Client 23.26.

| Opening | Milliseconds |
| --- | ---: |
| First time of a new copy of the program, 10 times | 396 (383 to 433) |
| Following times, 20 times | 303 (301 to 322) |

It counts from starting the process until the window can be seen and answers. The first time after turning on the PC wasn't measured, and probably takes longer. The window was on a Windows desktop that isn't shown on the screen, which may change this time a little.

| Runs and queries, in milliseconds | SQL Server | PostgreSQL | Oracle |
| --- | ---: | ---: | ---: |
| Validate, 1 database | 66 (60 to 71) | 67 (66 to 77) | 333 (323 to 344) |
| Validate, 3 databases, one by one | 152 (147 to 239) | 158 (153 to 182) | 660 (643 to 684) |
| Validate, 3 databases, 3 at once | 84 (76 to 89) | 81 (77 to 97) | 371 (349 to 392) |
| Validate, 30 databases, one by one | 1,357 (1,332 to 2,510) | 1,512 (1,488 to 1,552) | – |
| Validate, 30 databases, 6 at once | 338 (326 to 349) | 463 (435 to 484) | – |
| Run, 1 database | 68 (63 to 72) | 71 (65 to 75) | 331 (328 to 352) |
| Run, 3 databases, one by one | 137 (133 to 156) | 163 (153 to 193) | 590 (573 to 651) |
| Run, 3 databases, 3 at once | 91 (86 to 94) | 87 (85 to 104) | 380 (361 to 395) |
| Run, 30 databases, one by one | 1,168 (1,129 to 1,233) | 1,504 (1,451 to 1,599) | – |
| Run, 30 databases, 6 at once | 466 (446 to 511) | 546 (537 to 575) | – |
| First 100 rows, connecting | 31 (29 to 33) | 40 (39 to 44) | 122 (120 to 128) |
| First 100 rows, already connected | 7 (6 to 9) | 10 (9 to 11) | 18 (17 to 22) |
| 50,000 rows | 256 (245 to 289) | 594 (579 to 617) | 1,382 (1,358 to 1,416) |

10 rounds, after one that isn't counted. Each round goes in the opposite order to the previous one, except that the validation always goes before its run. The script has 4 statements: `UPDATE`, `INSERT`, `DELETE` and `SELECT`, on tables of 10,000 rows. These times are of the same code that the application uses, without drawing the window. Oracle was only measured with up to 3 schemas. Validating one by one on 30 databases of SQL Server took twice as long in one round of every measurement: it may be a task of the server that comes after a certain amount of work, but it wasn't confirmed.

| Large databases, in milliseconds | SQL Server | PostgreSQL | Oracle |
| --- | ---: | ---: | ---: |
| List its objects in Explore | 107 (103 to 109) | 736 (708 to 760) | 538 (515 to 1,033) |
| Read the names for the editor | 270 (261 to 280) | 342 (324 to 367) | 1,177 (1,158 to 2,076) |
| Read two databases to compare them | 1,298 (1,236 to 2,058) | 1,960 (1,779 to 2,061) | 4,646 (4,510 to 5,843) |
| Compare them, once read | 7 (6 to 10) | 7 (6 to 12) | 6 (5 to 8) |

10 rounds. Each database has 2,000 tables of 10 columns, 500 views and 500 procedures of about 100 lines, and the two differ in one column.

| Memory, in MB | Private | In physical memory |
| --- | ---: | ---: |
| Just opened | 163 (162 to 163) | 125 (125 to 126) |
| With a server and a database open in Explore | 168 (166 to 168) | 130 (130 to 131) |
| Peak validating on 30 databases, 6 at once | 192 (190 to 193) | 139 (137 to 140) |
| After 1 validation | 188 (187 to 189) | 134 (134 to 135) |
| After 5 validations | 191 (189 to 191) | 136 (136 to 136) |
| Peak running on 30 databases, 6 at once | 195 (193 to 195) | 142 (142 to 143) |
| With 50,000 rows on screen, first time | 209 (208 to 210) | 156 (156 to 156) |
| After closing them | 192 (188 to 194) | 141 (141 to 141) |
| With 50,000 rows on screen, fifth time | 209 (202 to 216) | 164 (160 to 170) |
| After closing them, and 30 seconds later | 194 (188 to 203) | 149 (145 to 156) |

5 sessions, with SQL Server. "Private" is what only the application uses, and is the one in the README. "In physical memory" also counts what it shares with other programs, such as Windows' own libraries, and leaves out what Windows moved to disk.

| Private memory with large databases, in MB | SQL Server | Oracle |
| --- | ---: | ---: |
| With a large database open in Explore | 169 (166 to 169) | 177 (173 to 178) |
| With 50,000 rows on screen, first time | 194 (192 to 195) | 213 (211 to 214) |
| With 50,000 rows on screen, fifth time | 207 (203 to 208) | 239 (236 to 241) |
| After closing them | 193 (189 to 195) | 221 (218 to 223) |
| Peak comparing two large databases | 233 (231 to 239) | 315 (313 to 317) |
| With the comparison on screen | 217 (212 to 218) | 255 (254 to 260) |

5 sessions for each engine, doing everything in that order. It wasn't measured with PostgreSQL.

What to know:

- These times can't be compared with the ones published for version 0.5.0: the PC was slower this time. Measured in turns on the same day, both versions took about the same.
- Closing a large result doesn't return all of its memory. In another trial, with version 0.5.0, running a query of 50,000 rows 120 times in the same tab went from 213 MB, after 10 times, to 255 MB. With 100 rows it doesn't grow. Closing the application frees everything.
- Programs that read the window, such as a screen reader, make its memory grow: with version 0.5.0, reading it whole 90 times added 25 MB.
- The measurement was made twice, and the medians differed by up to 7 %, or about 1 ms in the shortest times. The runs on Oracle were timed differently the first time, so they aren't part of that comparison.

To repeat it, with the containers and the password of the [tests](#tests):

```powershell
.\blood.cmd build bmsql.main -o ..\bin\BloodMultiSQL.exe
.\blood.cmd build bmsql.measure.main -o ..\bin\measure.exe
powershell -ExecutionPolicy Bypass -File tests\measure.ps1
```

It takes about half an hour, and opens and closes the window many times. It creates the databases `measure_01` to `measure_30`, `measure_large_1` and `measure_large_2` in the containers, in Oracle the schemas `BM_1` to `BM_3`, and three passwords in Credential Manager (`BloodMultiSQL/measure/9001` to `9003`), and removes them at the end. **If those databases or schemas already exist, it drops them.** The results are left in `bin\measure`.

## Tests

```powershell
.\blood.cmd test
```

The integration tests check the runner, the comparison, the explorer, the queries, the plans, the sessions and the suggestions against SQL Server, PostgreSQL and Oracle in Docker. **They drop and recreate the databases `bm_1` to `bm_3` in those containers, and the users `bm_reader` and `bm_poor`. In Oracle, the schemas `BM_1` to `BM_3`, `BM_READER` and `BM_POOR`.** Using the SQL Server image means accepting Microsoft's license, and using the Oracle one, Oracle's.

You need Git, and the drivers of the three engines. If Oracle's isn't installed, that part counts as an error.

1. Copy `tests/.env.example` as `tests/.env` and set a password.
2. Start the containers. Oracle takes longer than the others until it can be used:

   ```powershell
   docker compose -f tests/docker-compose.yml up -d
   ```

3. Build the test:

   ```powershell
   .\blood.cmd build bmsql.integration.main -o ..\bin\integration.exe
   ```

4. Run `sh tests/integration.sh` from Git Bash. It takes about 12 minutes.

The drivers that the application installs have their own test, which downloads and checks them for real, about 160 MB, without installing any. It is worth running before publishing a version, because the addresses can stop working:

```powershell
.\blood.cmd build bmsql.integration.drivers.main -o ..\bin\drivers.exe
.\bin\drivers.exe | Out-Host
```

`BMSQL_CONFIG` changes the data folder, `BMSQL_LANG` forces the language (`en` or `es`) and `BMSQL_THEME` the theme (`light` or `dark`). `BMSQL_DRIVERS=missing` hides the installed drivers, and while it is set none is installed.

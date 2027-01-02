# Design

How Blood MultiSQL is built, and the rules that keep it consistent. The reasons behind them are in [VISION.md](VISION.md).

## Code

### Shape

The window follows one direction: `State` → drawing → `Msg` → `State`.

```text
view, dialogs, output  ──Msg──▶  actions  ──Order──▶  worker (threads)  ──▶  runner, schema, definition  ──▶  odbc
explorer                 ──Msg──▶  explorer_actions  ──Job──▶  reader (threads)  ──▶  catalog  ──────────────▶  odbc
query_tabs               ──Msg──▶  query_actions     ──Job──▶  reader (threads)  ──▶  querier  ──────────────▶  odbc
        ▲                          │                       │
        └────────── State ◀────────┴── events, on each tick┘
```

- **Drawing** only reads `State` and sends messages. It calculates sizes, not results.
- **`actions`**, with `explorer_actions` for the explorer and `query_actions` for the queries, is the only place that changes `State`.
- **`worker`** has two threads: one for runs and one for lookups (listing databases, reading structures), so that a slow server never delays a run. Results come back through queues protected by a mutex, and the window collects them on each tick. There are ticks only while something is running.
- **`reader`** has the explorer's own threads, so that it delays neither a run nor a comparison, and they don't delay it. They are a third of the processors, between 2 and 8, because each call to ODBC holds one of the threads that BLOOD shares out. One server takes half of them at most, so a slow one doesn't delay the others.
- Queries have a second `reader`, with 8 threads of its own: each tab has its turn and its connection, and a query of an hour delays nothing else.
- Two more threads look whether the recent files are still there: a shared folder that doesn't answer holds one for many seconds, and has nothing else waiting behind it. They also calculate the key of the master password, which takes up to a second. A file of the list is only read once it is known to be there.
- BLOOD shares out as many blocking threads as `BLOOD_THREADS` says, and `start.c` raises it by 16 before anything starts: those 8, the 2 of the files, 2 that watch what is pending, 3 for the locks of Oracle (one for the runs and one for each `reader`) and the one that installs drivers.
- What is canceled on a server is a job, not a connection: a connection that has already moved to another job isn't touched.

### Files

| File in `src` | Responsibility |
| --- | --- |
| `main` | Starts the window and the threads |
| `state`, `messages`, `actions` | What the window knows, what can be done and what happens |
| `view`, `dialogs`, `structures`, `output`, `controls` | "Run on many databases", dialogs, "Compare structures", bottom area, and colors and shared controls |
| `explorer`, `explorer_tabs`, `explorer_actions` | "Explore": the three spaces, servers, tree and Properties; its tabs; and what happens in it |
| `explore` | The tree: what is known of each server, its rows, their order and search, and how sizes are written |
| `query_tabs`, `query_actions` | Query tabs: their drawing, and what happens in them |
| `moving`, `moving_actions` | The `USE` of a query: reading it, which databases it offers, and moving the tab |
| `recent`, `recent_actions` | The last .sql files: their list, whether they are there, and the dialog that shows them |
| `aside`, `aside_actions` | The panel on the right of the explorer: Properties, History and Snippets |
| `change_tabs`, `change_actions` | What lets a query tab change data: its tools, its notice, and what happens with what is pending |
| `transaction`, `changing`, `changer` | The states of a transaction and how it moves between them; what isn't sent and what waits to be seen; and running it, committing it and checking it |
| `query`, `template`, `querier` | Splitting a text into queries and refusing what writes; the SQL that is generated for a table; and running a query without leaving anything |
| `plan`, `unpack` | A plan, the same for every engine: its steps, their part of the cost and what is said about it; and reading it from the XML or JSON of each one |
| `explaining`, `planner` | The SQL that asks for a plan, and asking for it without running anything |
| `plan_actions`, `plan_tabs` | The plan of a query tab: what happens in it, and its drawing |
| `sessions` | Who is connected: the queries, and the order of who blocks whom |
| `catalog`, `reader` | Queries of the explorer, and the threads that make them |
| `readable` | The types of Oracle that its driver can't give, asked for as text |
| `worker`, `runner`, `odbc` | Threads, running with transactions, and access to the engines |
| `oracle`, `waits` | What only Oracle has: splitting its scripts, with their blocks and what is refused; and its transaction, its messages and its lock limit |
| `driver`, `unzip`, `driver_actions` | Installing the driver of an engine: its sources, checking it and what runs as administrator; reading a ZIP; and how it is offered in the window |
| `sql`, `highlight`, `editor` | Script analysis, color and text editing |
| `complete`, `scene`, `words` | Suggestions: what can go at the cursor; the statement around it, with its tables, subqueries and `WITH`; and the reserved words and functions of each engine |
| `run`, `contrast` | A run and its messages, comparing results |
| `schema`, `names` | Reading the names of a database; and those names prepared to be searched while typing |
| `oracle_definition` | The SQL of an object of Oracle, put together from its dictionary |
| `definition`, `normal`, `compare` | Comparing structures: reading the SQL of each object, what matters of it, and which objects and lines differ |
| `report`, `excel` | What is exported |
| `config`, `project`, `history`, `ledger`, `past`, `snippets`, `file` | What is saved: settings, projects, runs, scripts already committed, history of queries, snippets, and encodings |
| `home` | Which folder everything is saved in, and bringing there what earlier versions saved |
| `vault`, `master_actions` | Encrypting the passwords of the servers; and the master password in the window: when it is asked for, what it changes and its dialog |
| `system`, `credentials`, `native/*.c` | What is asked of Windows |
| `lang` | Language of the application |
| `integration` | Tests against real engines, `drivers`, which downloads and checks the drivers without installing them, and `measure`, which times runs and queries for `tests/measure.ps1`. Not part of the application |

`*_tests.blood` goes next to what it tests. `installer` has the installer, in C, and `tests` the containers and the scripts that use them.

### Rules

- Logic that decides something is a pure function with a test: `sql`, `contrast`, `normal`, `compare`, `complete`, `names`, `explore`, `query`, `template`, `transaction`, `changing`, `moving`, `recent`, `past`, `snippets`, `plan`, `unpack`, `explaining`, `sessions`, `unzip`. Queries and Windows stay outside it.
- What comes from outside is declared with `needs`, so that a test can replace it.
- Heavy work isn't done while drawing. It is calculated when the data changes and kept in `State`.
- Everything unbounded has a limit, and the window says when it was reached: 500 rows per result, 200 different rows per database, 200 suggestions, 6 databases whose names are kept, 20 recent files, 500 queries and 2 MB of history, 1000 changed lines to match two definitions, 50 rows of a table and 50,000 when asking for all of them, 50,000 rows for each result of a query, 100 results and 400 MB for each run of it, 100 plans of 2,000 steps, 30 seconds to estimate them, a million letters per value, 20 tables studied at once.
- When comparing structures, a doubt counts as different: saying that two databases are equal when they aren't is the worst mistake.
- To compare, Oracle's dictionary is read whole through the `DBA_` views, or through the `ALL_` ones if the user can't. Those hide things without saying so: unless the schema is the user's own, the reading isn't `whole`, and what is absent from it is "not compared" instead of missing. What is listed and can't be put together, such as a table with partitions, is "not compared" too.
- An Oracle definition is shown as it is and compared without what each schema has of its own: its name (`without_schema`), and the number that a sequence is at. The object and its table are already matched, so how their names are written doesn't count either.
- That reading asks the driver for 4 MB in each trip (`in_bulk`). With its usual 64 KB, reading a schema of 3,000 objects took two and a half times longer. The connections of the queries don't have it: the first rows would wait for the whole trip.

### Exploring

- It only reads. Every query comes from the application, inside a read-only transaction in PostgreSQL and MySQL, and in one that is always rolled back in SQL Server. Names are quoted for each engine in `catalog`.
- Each thing is read when it is opened and kept until it is refreshed. Opening the application contacts no server.
- Each reading has 30 seconds, and 120 when loading a whole table. Then it is canceled on the server.
- What a user can't read doesn't hide the rest, and what an engine doesn't have is "not available". Nothing is made up.
- The environment belongs to the server. A list has the most delicate one among its servers. When opening old settings, each server takes the most delicate of the lists it is in, or Production if it is in none: the protection never goes down.
- In Oracle, what exists is asked of the `ALL_` views, which show each user what it can see, and the space of `DBA_SEGMENTS`: without permission it isn't known, except for one's own schema. The dictionary is read in simple queries that are joined here, because some joins take the server more than half a minute with 3,000 tables.
- The definition of an object of Oracle is put together here: `DBMS_METADATA` adds the storage of the server, takes seconds and isn't in every installation. What can't be put together, such as partitions, is said.

### Querying

- A query is read-only, and that doesn't depend on a single thing: what writes or touches the transaction isn't sent; PostgreSQL and MySQL open a read-only transaction; it is always rolled back; and at the end it is checked that the transaction is still the one that was opened. If it isn't, it says "check manually".
- SQL Server has no read-only transactions. There, `EXEC` is refused too, because what it does can't be known by reading it.
- Oracle opens a read-only transaction, and there only `SELECT` and `WITH` are sent. `NEXTVAL` is refused, because a number of a sequence is spent even if everything is rolled back. A function can still commit in a transaction of its own (`AUTONOMOUS_TRANSACTION`), and nothing prevents it: it is found by counting the commits of the session, if the user can read `V$MYSTAT`. Without that permission it isn't noticed.
- The driver of Oracle fails with some types and changes others without a word. So a query is described first and, if it has any of them, it is sent inside another one that only converts them to text. If that fails, it is sent as it was written.
- That driver also joins the spaces outside the texts, and loses count of the apostrophes if there is one in a comment or in a `q'[...]'`: it would change the texts that follow. `for_driver`, in `oracle`, writes those two in another way just before sending. So a block arrives with its texts and its lines, but not with its indentation nor the apostrophes of its comments. The server keeps none of that, because what creates code isn't sent.
- A text is split only where it can't change its meaning. When in doubt it is sent whole, and all the results that come back are shown.
- There is no time limit: the user stops it. A tab that is closed cancels what it was running.

- `USE` is of the application, and no server receives it: it moves the tab, on every engine alike. So it can only go at the beginning, and another one further down stops the whole run. Nothing runs on a database that the tab doesn't show.
- A `USE` moves the tab as its list does: what is pending asks first, and the permission to change data is lost before the rest is looked at.

### Explaining and sessions

These guarantees need integration tests too.

- An estimated plan never runs the statement. It has its own connection, which is closed at the end, so neither the tab's transaction nor its next run can notice it.
- SQL Server: `SHOWPLAN_XML` is turned on, and before each part a harmless query has to come back as a plan. If it comes back as rows, nothing else is sent. A text that names `SHOWPLAN` is refused.
- PostgreSQL: `EXPLAIN` goes inside a block that only accepts one statement, because `EXPLAIN` followed by several would run the rest. The transaction is read-only and is rolled back. An estimate never has `ANALYZE`.
- Oracle: `EXPLAIN PLAN` writes the plan in a table that each session sees apart. It goes on its own connection, which rolls it back, so nothing remains.
- With real rows, Oracle counts them with `STATISTICS_LEVEL`, and its plan is read from `V$SQL_PLAN_STATISTICS_ALL` right after the query, by the number of the last statement of the session. The permission is looked at before running. If the query has types that have to be converted, it runs inside the server as it was written and its rows aren't shown: the plan has to be the one of the user's query, not of the one that converts.
- The plan with real rows is a run like any other, with the rules of the tab. It is asked for expressly, because measuring makes the query slower.
- Only what the plan says is explained. An index is copied, never created.
- The plans are read without recursion: the text comes from outside, and its depth is unknown. What isn't understood is "couldn't be read".
- Sessions are only read, when asked for. Their statements stay in memory: they never reach a file, the history or a report. With partial permission nothing is counted, because the number would be false. In Oracle the permission is for all of them or none: without it, it says which one is missing, and not that there are none.

### Changing data from a query

These guarantees are the product too. Changing them requires integration tests.

- It is allowed tab by tab, and in production it is confirmed. The permission isn't saved, and is lost when the tab changes database. Without it, everything in "Querying" applies.
- `transaction` is the only place that says which state follows which. What isn't in its table doesn't happen.
- Automatic: a run is one transaction, committed whole or rolled back whole. An `UPDATE` or `DELETE` without `WHERE`, a `TRUNCATE` or a `DROP` waits for the user. Manual: every run waits.
- What is pending keeps its connection. Each run in it has its savepoint, so one that fails undoes only itself where the engine allows it.
- What is pending rolls back by itself after 5 minutes without a run. `reader` counts them, not the window. Meanwhile it checks every 10 seconds that the connection is still there.
- The application handles the transaction. What touches it in plain sight isn't sent, nor what can't go inside one, what acts outside the database, or what MySQL and Oracle commit immediately. What can't be seen, such as a `COMMIT` in a procedure, is found by checking after each part that the transaction is the same one.
- In Oracle the mark is the number of the transaction and how many times its session committed. If the number changes, it is "check manually". If only the count does, something was committed apart, in a transaction of its own: what is pending goes on, and it is never said that everything was undone. Without permission for `V$MYSTAT` it says that it can't know.
- An Oracle block doesn't say how many rows it changed, although its driver answers 1: it is said that it isn't known.
- "Rolled back" is said when the server confirms it, or when another connection sees that the session is over. A commit without an answer is always "check manually".
- Nothing pending is left behind in silence: closing the tab or the application, changing database, mode or permission asks first. Every space shows it in its status bar.

### Suggesting

- Typing never asks the server. The names of a database are read once, on another thread, when its first tab is used, and searched in memory. Until they arrive there are only keywords, and then the list completes itself.
- A key has 5 ms, with 5,000 tables and 60,000 columns. The integration tests measure it. Only the statement around the cursor is analyzed, and the texts are made only for what will be seen.
- Oracle keeps names in upper case. They are suggested in the case that the user is writing with, and in quotes only when they need them.
- What can't be deduced isn't suggested: an unknown table has no columns, and a `*` is replaced only if all of its columns are known.
- Enter only accepts by itself where a name is missing. If what was typed may be complete, Enter is a new line until the user chooses with the arrows.

### History and snippets

- They are two files of the data folder, apart from the history of runs. They are written on another thread, and replaced whole: a cut leaves the previous one.
- A file that can't be read isn't overwritten, and the panel says so.
- Results live in memory, and are freed when running again or closing the tab. Only the text of the tabs is saved.

### Running

These guarantees are the product. Changing them requires integration tests.

- Each database has its own connection and transaction. With "roll back every database", none commits until all have succeeded.
- `GO` splits batches and never reaches the server. Statements that would break the transaction are rejected before starting.
- After each script the transaction is checked: if a hidden `COMMIT` closed it, the database is marked "check manually".
- In Oracle a database is a schema: the connection is the user's, and moves to the schema with `CURRENT_SCHEMA`. It has no lock limit for changes, so another connection watches the ones that take long, in the runs and in the query tabs, and cancels them at 30 seconds; without permission to see the sessions, nothing is canceled and it says so.
- A cancel can take seconds to be noticed, so `native/odbc.c` sends each one from its own thread. No statement is freed while its cancel is on its way.
- Stopping and the time limit cancel the statement on the server, and the database is rolled back. The limit counts the whole script, with all its batches.
- A script that changes something and was committed isn't repeated on that database, unless the user asks for it.

### Installing drivers

The only thing that the application downloads, and the only one that runs as administrator.

- Nothing is contacted until the user presses "Install the driver". The addresses, sizes and SHA-256 are constants of `driver`: a new version of a driver needs a new version of the application. When an address stops working, the steps to do it by hand are shown.
- HTTPS only, also when redirected, with the certificates that Windows accepts. What is downloaded stays in memory until its SHA-256 matches, and only then it is saved to a folder of its own in the temporary files, which is always deleted.
- Installing needs administrator permission, so the application starts itself again with `--install-driver`, the number of the engine and that folder. That process opens no window and does nothing else. It trusts nothing it receives: it reads each file once, checks it again in memory, and writes it from there to a new folder in Program Files that only administrators can write. What runs comes from that folder, never from one of the user. Microsoft's package must also have its signature.
- It runs `msiexec` for SQL Server and PostgreSQL, and `odbc_install` for Oracle, with fixed arguments and without a shell. A folder of Oracle that was already there isn't touched.
- PostgreSQL and SQL Server bring the Visual C++ library. Oracle doesn't: if the PC lacks it, the driver isn't installed from here, and the steps begin with it.
- `BMSQL_DRIVERS` hides the installed drivers, to see the window without them: `missing`, and after a comma `granted`, `failed` or `offline` for how it ends. While it is set nothing is installed, because the program never asks Windows for permission. It can't skip a check or change an address.

### Saved files

Readable JSON, written in one go so that an interruption doesn't damage it. Without passwords, except the encrypted ones of `config.json`. The old formats, including the first ones in Spanish, are still read.

Everything is in `BloodMultiSQL-Data`, next to the program (`home`):

- `BMSQL_CONFIG` goes first. If the folder can't be written, the one of Windows (`%APPDATA%\BloodMultiSQL`) is used, as in earlier versions, and the window says so each time it opens.
- The first time, what is in the folder of Windows is copied, and stays there untouched. `config.json` is the last file to be written, and `copying.tmp` says which PC is copying: with that mark, the same PC starts again. Once there is a `config.json`, the folder of Windows is never read again.
- Without `config.json` but with other files, and no copy of this PC halfway, the folder may be still synchronizing: it is reported and nothing is written.
- Nobody looks whether another PC saved meanwhile: the last one wins.

### Passwords

- The settings have a random `id`, and what they keep in Credential Manager carries it: `BloodMultiSQL/<id>/<server>`. Each one is also marked with the SHA-256 of `Server.tie`: the engine, address, port, service and user of its server, and whether its certificate is trusted. If they changed, perhaps on another PC, it counts as missing.
- With a master password they are in `config.json` (`Server.sealed`), and not in Credential Manager. Each one is encrypted with AES-256-GCM and a new nonce, and bound to the `id` of the settings, the server and its `tie`: an altered file can't send a password to another address, nor let it be read on its way. A new field of the server that changes where it connects, or how that is protected, goes in `tie`.
- Changing in the window whether the certificate is trusted ties the same password again. If it is locked, the master password is asked for before saving.
- The key comes from PBKDF2-HMAC-SHA256 with 1,000,000 rounds and a random salt, which are saved with it. Fewer than 600,000 are refused. A check encrypted with the key tells whether the master password is right.
- The master password is typed in a dialog of Windows, in `native/vault.c`, and never gets to BLOOD: C keeps it until the key is calculated on another thread, and wipes it. Only the key is kept, in Credential Manager (`BloodMultiSQL/<id>/key`).
- A password leaves Credential Manager only once it is encrypted on the disk. A key that no longer opens the settings isn't deleted: it was changed on another PC, and the new one is asked for.
- All the encryption is Windows' own (`bcrypt.dll`), checked against published values.

## Window

The approved prototypes are the reference: [the explorer and the three spaces](docs/es/prototipo/explorador.html) and [running](docs/es/prototipo/index.html). A change to the layout is agreed with the user first.

### Layout

One application with three spaces, as tabs below the title: **Explore**, **Run on many databases** and **Compare structures**. Changing space loses nothing. The last one used is remembered.

**Explore**

- **Left:** servers, and the databases of one of them, or of a list, as a tree. Below, the facts of what is chosen.
- **Center:** tabs with the detail of a table, a view, a procedure, a database or a server. `PageKind` says what each one is, ready for other kinds. A query is another tab: its tools, the editor and the results, one below the other.
- **Right:** a panel with Properties, History and Snippets, which can be closed. In windows narrower than 1150 it starts closed.
- **Status bar:** the server and database of the tab, with their environment. In a query, also its file, whether it can change data, its results and the place of the cursor. In every space, what is pending in a tab that isn't being seen.

**Compare structures** has the two databases at the top, the objects in the middle and their SQL below.

**Run on many databases**

- **Top bar:** what is done, from left to right in the order it is used: project, validate, preview, run, stop. Then the options of the run, and the history.
- **Center:** scripts, editor and distribution list.
- **Bottom:** runs, where they ran, and tabs with messages, results, status, comparison and differences.
- **Status bar:** the outcome of the last run and the next logical step, such as retrying.

The minimum window is 1100 × 640. When space is short, labels are shortened first and then removed if the option explains itself; nothing is wrapped or hidden.

### Style

- Look of Windows 11: Windows' interface font at 13 points, monospaced for SQL, thin borders, rounded corners and flat buttons for secondary actions.
- Colors come only from `Theme` in `controls.blood`, which has a light and a dark version. Never a color written in a view.
- **One primary button at a time**: the next step. Validate, and once it passes, Run.
- The color of an environment always goes with its word, or with the name of the server and its environment for screen readers.
- Color has a meaning, and never carries it alone. There is always an icon or a word.

| Color | Meaning |
| --- | --- |
| `accent` | Next step and selection |
| `ok` | Committed, correct |
| `err` | Error, missing |
| `warn` | Attention: different, extra, risky |
| `dim` | Secondary information |

- Use the controls that exist: `button`, `icon_button`, `dropdown`, `option`, `checkbox`, `picker`, `field`, `dialog_box`, `sheet`, `scroller`. If a new one is needed, it goes in `controls` or `dialogs`, not in the view that uses it.
- Files, passwords and notifications use Windows' own dialogs. The controls of BLOOD can't hide what is typed: that is why the master password is typed in one, with its explanation and its buttons in the application's.
- A button with only an icon says its name under the mouse.
- Every control has a name for screen readers, and every main action a shortcut.

### Text

- English and Spanish, side by side in the code. Spanish usually takes more room: check both.
- Buttons say what they do ("Retry the 3 databases left unchanged"), not "OK".
- Messages say what happened, where, and what to do. Counts agree in number: "1 row", "2 rows".
- The word for each thing is always the same: *validate* (try and roll back), *run* (apply), *commit*, *roll back*, *database*, *script*, *distribution list*. In Spanish: *validar*, *ejecutar*, *confirmar*, *volver atrás*, *base*, *script*, *lista de distribución*.

### Risk

- What can't be undone is confirmed in a dialog that shows how many scripts, how many databases, which list and which environment.
- Production looks different from Test and asks for one more confirmation.
- Risky statements are pointed out before running, not after.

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
- Queries have a second `reader`, with 8 threads of its own, and 2 more that watch what is pending: each tab has its turn and its connection, and a query of an hour delays nothing else.
- Two more threads look whether the recent files are still there: a shared folder that doesn't answer holds one for many seconds, and has nothing else waiting behind it. A file of the list is only read once it is known to be there.
- BLOOD shares out as many blocking threads as `BLOOD_THREADS` says, and `start.c` raises it by those 12 before anything starts.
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
| `worker`, `runner`, `odbc` | Threads, running with transactions, and access to the engines |
| `sql`, `highlight`, `editor` | Script analysis, color and text editing |
| `complete`, `scene`, `words` | Suggestions: what can go at the cursor; the statement around it, with its tables, subqueries and `WITH`; and the reserved words and functions of each engine |
| `run`, `contrast` | A run and its messages, comparing results |
| `schema`, `names` | Reading the names of a database; and those names prepared to be searched while typing |
| `definition`, `normal`, `compare` | Comparing structures: reading the SQL of each object, what matters of it, and which objects and lines differ |
| `report`, `excel` | What is exported |
| `config`, `project`, `history`, `ledger`, `past`, `snippets`, `file` | What is saved: settings, projects, runs, scripts already committed, history of queries, snippets, and encodings |
| `system`, `credentials`, `native/*.c` | What is asked of Windows |
| `lang` | Language of the application |
| `integration` | Tests against real engines, and `measure`, which times runs and queries for `tests/measure.ps1`. Not part of the application |

`*_tests.blood` goes next to what it tests. `installer` has the installer, in C, and `tests` the containers and the scripts that use them.

### Rules

- Logic that decides something is a pure function with a test: `sql`, `contrast`, `normal`, `compare`, `complete`, `names`, `explore`, `query`, `template`, `transaction`, `changing`, `moving`, `recent`, `past`, `snippets`, `plan`, `unpack`, `explaining`, `sessions`. Queries and Windows stay outside it.
- What comes from outside is declared with `needs`, so that a test can replace it.
- Heavy work isn't done while drawing. It is calculated when the data changes and kept in `State`.
- Everything unbounded has a limit, and the window says when it was reached: 500 rows per result, 200 different rows per database, 200 suggestions, 6 databases whose names are kept, 20 recent files, 500 queries and 2 MB of history, 1000 changed lines to match two definitions, 50 rows of a table and 50,000 when asking for all of them, 50,000 rows for each result of a query, 100 results and 400 MB for each run of it, 100 plans of 2,000 steps, 30 seconds to estimate them, a million letters per value, 20 tables studied at once.
- When comparing structures, a doubt counts as different: saying that two databases are equal when they aren't is the worst mistake.

### Exploring

- It only reads. Every query comes from the application, inside a read-only transaction in PostgreSQL and MySQL, and in one that is always rolled back in SQL Server. Names are quoted for each engine in `catalog`.
- Each thing is read when it is opened and kept until it is refreshed. Opening the application contacts no server.
- Each reading has 30 seconds, and 120 when loading a whole table. Then it is canceled on the server.
- What a user can't read doesn't hide the rest, and what an engine doesn't have is "not available". Nothing is made up.
- The environment belongs to the server. A list has the most delicate one among its servers. When opening old settings, each server takes the most delicate of the lists it is in, or Production if it is in none: the protection never goes down.

### Querying

- A query is read-only, and that doesn't depend on a single thing: what writes or touches the transaction isn't sent; PostgreSQL and MySQL open a read-only transaction; it is always rolled back; and at the end it is checked that the transaction is still the one that was opened. If it isn't, it says "check manually".
- SQL Server has no read-only transactions. There, `EXEC` is refused too, because what it does can't be known by reading it.
- A text is split only where it can't change its meaning. When in doubt it is sent whole, and all the results that come back are shown.
- There is no time limit: the user stops it. A tab that is closed cancels what it was running.

- `USE` is of the application, and no server receives it: it moves the tab, on every engine alike. So it can only go at the beginning, and another one further down stops the whole run. Nothing runs on a database that the tab doesn't show.
- A `USE` moves the tab as its list does: what is pending asks first, and the permission to change data is lost before the rest is looked at.

### Explaining and sessions

These guarantees need integration tests too.

- An estimated plan never runs the statement. It has its own connection, which is closed at the end, so neither the tab's transaction nor its next run can notice it.
- SQL Server: `SHOWPLAN_XML` is turned on, and before each part a harmless query has to come back as a plan. If it comes back as rows, nothing else is sent. A text that names `SHOWPLAN` is refused.
- PostgreSQL: `EXPLAIN` goes inside a block that only accepts one statement, because `EXPLAIN` followed by several would run the rest. The transaction is read-only and is rolled back. An estimate never has `ANALYZE`.
- The plan with real rows is a run like any other, with the rules of the tab. It is asked for expressly, because measuring makes the query slower.
- Only what the plan says is explained. An index is copied, never created.
- The plans are read without recursion: the text comes from outside, and its depth is unknown. What isn't understood is "couldn't be read".
- Sessions are only read, when asked for. Their statements stay in memory: they never reach a file, the history or a report. With partial permission nothing is counted, because the number would be false.

### Changing data from a query

These guarantees are the product too. Changing them requires integration tests.

- It is allowed tab by tab, and in production it is confirmed. The permission isn't saved, and is lost when the tab changes database. Without it, everything in "Querying" applies.
- `transaction` is the only place that says which state follows which. What isn't in its table doesn't happen.
- Automatic: a run is one transaction, committed whole or rolled back whole. An `UPDATE` or `DELETE` without `WHERE`, a `TRUNCATE` or a `DROP` waits for the user. Manual: every run waits.
- What is pending keeps its connection. Each run in it has its savepoint, so one that fails undoes only itself where the engine allows it.
- What is pending rolls back by itself after 5 minutes without a run. `reader` counts them, not the window. Meanwhile it checks every 10 seconds that the connection is still there.
- The application handles the transaction. What touches it in plain sight isn't sent, nor what can't go inside one, what acts outside the database, or what MySQL commits immediately. What can't be seen, such as a `COMMIT` in a procedure, is found by checking after each part that the transaction is the same one.
- "Rolled back" is said when the server confirms it, or when another connection sees that the session is over. A commit without an answer is always "check manually".
- Nothing pending is left behind in silence: closing the tab or the application, changing database, mode or permission asks first. Every space shows it in its status bar.

### Suggesting

- Typing never asks the server. The names of a database are read once, on another thread, when its first tab is used, and searched in memory. Until they arrive there are only keywords, and then the list completes itself.
- A key has 5 ms, with 5,000 tables and 60,000 columns. The integration tests measure it. Only the statement around the cursor is analyzed, and the texts are made only for what will be seen.
- What can't be deduced isn't suggested: an unknown table has no columns, and a `*` is replaced only if all of its columns are known.
- Enter only accepts by itself where a name is missing. If what was typed may be complete, Enter is a new line until the user chooses with the arrows.

### History and snippets

- They are two files of the settings folder, apart from the history of runs. They are written on another thread, and replaced whole: a cut leaves the previous one.
- A file that can't be read isn't overwritten, and the panel says so.
- Results live in memory, and are freed when running again or closing the tab. Only the text of the tabs is saved.

### Running

These guarantees are the product. Changing them requires integration tests.

- Each database has its own connection and transaction. With "roll back every database", none commits until all have succeeded.
- `GO` splits batches and never reaches the server. Statements that would break the transaction are rejected before starting.
- After each script the transaction is checked: if a hidden `COMMIT` closed it, the database is marked "check manually".
- Stopping and the time limit cancel the statement on the server, and the database is rolled back. The limit counts the whole script, with all its batches.
- A script that changes something and was committed isn't repeated on that database, unless the user asks for it.

### Saved files

Readable JSON, written in one go so that an interruption doesn't damage it. Always without passwords. The old formats, including the first ones in Spanish, are still read.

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
- Files, passwords and notifications use Windows' own dialogs.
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

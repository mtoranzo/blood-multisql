# Design

How Blood MultiSQL is built, and the rules that keep it consistent. The reasons behind them are in [VISION.md](VISION.md).

## Code

### Shape

The window follows one direction: `State` → drawing → `Msg` → `State`.

```text
view, dialogs, output  ──Msg──▶  actions  ──Order──▶  worker (threads)  ──▶  runner, schema  ──▶  odbc
        ▲                          │                       │
        └────────── State ◀────────┴── events, on each tick┘
```

- **Drawing** only reads `State` and sends messages. It calculates sizes, not results.
- **`actions`** is the only place that changes `State`.
- **`worker`** has two threads: one for runs and one for lookups (listing databases, reading structures), so that a slow server never delays a run. Results come back through queues protected by a mutex, and the window collects them on each tick. There are ticks only while something is running.

### Files

| File in `src` | Responsibility |
| --- | --- |
| `main` | Starts the window and the threads |
| `state`, `messages`, `actions` | What the window knows, what can be done and what happens |
| `view`, `dialogs`, `output`, `controls` | Main window, dialogs, bottom area, and colors and shared controls |
| `worker`, `runner`, `odbc` | Threads, running with transactions, and access to the engines |
| `sql`, `highlight`, `editor`, `complete` | Script analysis, color, text editing and suggestions |
| `run`, `contrast`, `schema` | A run and its messages, comparing results, comparing structures |
| `report`, `excel` | What is exported |
| `config`, `project`, `history`, `ledger`, `file` | What is saved: settings, projects, runs, scripts already committed, and encodings |
| `system`, `credentials`, `native/*.c` | What is asked of Windows |
| `lang` | Language of the application |
| `integration` | Tests against real engines. Not part of the application |

`*_tests.blood` goes next to what it tests. `installer` has the installer, in C, and `tests` the containers.

### Rules

- Logic that decides something is a pure function with a test: `sql`, `contrast`, `schema.compare`, `complete`. Queries and Windows stay outside it.
- What comes from outside is declared with `needs`, so that a test can replace it.
- Heavy work isn't done while drawing. It is calculated when the data changes and kept in `State`.
- Everything unbounded has a limit, and the window says when it was reached: 500 rows per result, 200 different rows per database, 60 suggestions.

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

The [approved prototype](docs/es/prototipo/index.html) is the reference, and the screenshots in `docs/images` show the current state. A change to the layout is agreed with the user first.

### Layout

- **Top bar:** what is done, from left to right in the order it is used: project, validate, preview, run, stop. Then the options of the run, and the history.
- **Center:** scripts, editor and distribution list.
- **Bottom:** runs, where they ran, and tabs with messages, results, status, comparison and differences.
- **Status bar:** the outcome of the last run and the next logical step, such as retrying.

The minimum window is 1100 × 640. When space is short, labels are shortened first and then removed if the option explains itself; nothing is wrapped or hidden.

### Style

- Look of Windows 11: Windows' interface font at 13 points, monospaced for SQL, thin borders, rounded corners and flat buttons for secondary actions.
- Colors come only from `Theme` in `controls.blood`, which has a light and a dark version. Never a color written in a view.
- **One primary button at a time**: the next step. Validate, and once it passes, Run.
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

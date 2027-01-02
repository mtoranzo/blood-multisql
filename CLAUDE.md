# Working on Blood MultiSQL

Windows desktop application, written in BLOOD 0.0.28, that runs SQL scripts on many databases at once. Read these before changing anything:

- [VISION.md](VISION.md): what it is for, what it will never do, and how to choose what comes next.
- [DESIGN.md](DESIGN.md): how the code and the window are built, and the rules that keep them consistent.

## How development works

**Every new development is done by the `core-writer` agent** (`.claude/agents/core-writer.md`): features, fixes and refactors. It loads the official BLOOD skill (`.claude/skills/blood`) and follows these three documents. That keeps a single line of development, whoever starts the task.

The main session talks with the user, and for each task:

1. **Agrees on it.** If it changes the window or how something behaves, it proposes it first. Small fixes don't need this.
2. **Delegates it** to `core-writer`, one task at a time, with: the goal, the files or area, what done looks like, and what the user already decided. Two agents never edit the same files at once.
3. **Checks the result** itself: reads the diff, repeats the tests and looks at the window. The agent's report is not proof.
4. **Tells the user** what changed and what wasn't checked, and commits only if they asked.

Questions, reading code and one-line corrections don't need the agent.

## Commands

From the root, in PowerShell. `blood.cmd` prepares the C++ environment and enters `src`.

| For | Command |
| --- | --- |
| Check | `.\blood.cmd check` |
| Unit tests | `.\blood.cmd test` |
| Build | `.\blood.cmd build bmsql.main -o ..\bin\BloodMultiSQL.exe` |
| Build with installer | `.\installer.cmd` |
| Integration tests | See [the guide](docs/guide.md#tests). They drop and recreate `bm_1` to `bm_3` in the containers |

- Run one `blood` command at a time: two at once damaged the compiler's cache (`DiskFault.Corrupt`). It is repaired by moving away the `k2-cache` folder of the project, inside `%LOCALAPPDATA%\blood\cache\v1\ws`.
- To try the window without touching the user's settings: `BMSQL_CONFIG` (settings folder), `BMSQL_LANG` (`en` or `es`) and `BMSQL_THEME` (`light` or `dark`).

## Rules

**Security**

- Passwords live only in Windows Credential Manager or, encrypted with the user's master password, in the settings file next to the application. The master password is never saved: each PC keeps only the key derived from it, in Credential Manager. Never in plain text in a file, and never in projects, logs, reports, commits or test output. `tests/.env` is never printed or committed.
- This repository is public: no real servers, databases, customers or users, not even in screenshots. Use names like `sql-server-1` and `customers`.
- Test only against the containers in `tests`. Never against the user's databases, unless they ask for it and say which one.
- The credentials are named `BloodMultiSQL/<folder id>/<server id>`, and the key of the master password `BloodMultiSQL/<folder id>/key`. Up to 0.6.0 they were `BloodMultiSQL/<server id>`. Tests use server ids from 9001 on and delete theirs afterwards, never the user's.
- Without `BMSQL_CONFIG`, the application copies the user's settings from `%APPDATA%\BloodMultiSQL`. Tests that start it that way point `APPDATA` and `LOCALAPPDATA` to made-up folders.

**Language**

- Code, comments, tests, commits and documents: English. `README-es.md` and `docs/es` are the Spanish versions and change together with the English ones.
- Every text of the window goes in both languages: `lang.tr("English", "Español")`. The Spanish uses "vos". No abbreviations or internal terms.

**Compatibility**

- Settings and projects from earlier versions must keep opening. New fields have a default value, and a test covers it.

**Dependencies**

- Only BLOOD's official packages. A new one, or any download, needs the user's approval.

## Done means

- `check` and `test` pass, with tests for the new logic.
- If the runner, ODBC or the structure queries changed: the integration tests pass on SQL Server and PostgreSQL.
- If the window changed: seen in English and Spanish, light and dark, at 1100 × 640 and at 1280 × 800, with nothing cut off or overlapping.
- README, guide and their Spanish versions describe the new behavior, including what wasn't tested.

## Publishing a version

Only when the user asks for it.

1. Raise `version` in `src/package.blood`. The installer reads it from there.
2. Run every test, then `.\installer.cmd`.
3. Try the installer: install, open, update over the previous version and uninstall.
4. Commit, push to `main`, and create the release `vX.Y.Z` with `BloodMultiSQL-Setup.exe`, `BloodMultiSQL.exe` and their SHA-256.

## BLOOD on Windows: learned the hard way

- There are no mutable globals. What touches the outside is an `extern service` that functions declare with `needs`.
- `priv` is visible in the whole namespace, which can span several files.
- `ui.desktop` doesn't build on Windows in 0.0.26: that is why file dialogs, clipboard, credentials and notifications are in `src/native`.
- Array literals passed to a function that takes a `Vec` need their type: `let a: Vec<Item> = [...]`.
- Iterating over `[x.a, x.b]` moves those fields: clone them.
- An icon given to a Windows notification must stay loaded. If it is freed right away, Windows says yes and shows nothing.

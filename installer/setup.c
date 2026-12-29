// Installer and uninstaller of Blood MultiSQL, for the current user and without administrator rights.
//   BloodMultiSQL-Setup.exe               installs, asking first
//   BloodMultiSQL-Setup.exe /quiet        installs without asking
//   uninstall.exe [/quiet]                removes the program and leaves its settings
// The application travels inside this same file, as a resource.
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <shlobj.h>
#include <stdbool.h>
#include <stdio.h>
#include <wchar.h>

#define NAME L"Blood MultiSQL"
#define APP_FILE L"BloodMultiSQL.exe"
#define UNINSTALL_FILE L"uninstall.exe"
#define UNINSTALL_KEY L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\BloodMultiSQL"
#define DRIVER_URL L"https://learn.microsoft.com/sql/connect/odbc/download-odbc-driver-for-sql-server"
#define WIDEN2(x) L##x
#define WIDEN(x) WIDEN2(x)
#define VERSION_W WIDEN(APP_VERSION)

enum { APP_RESOURCE = 10, OPEN = 100, INSTALL, REMOVE };

static bool spanish, quiet;
static wchar_t folder[MAX_PATH], app[MAX_PATH], uninstaller[MAX_PATH];

static const wchar_t *tr(const wchar_t *en, const wchar_t *es) { return spanish ? es : en; }

static HRESULT CALLBACK on_dialog(HWND h, UINT m, WPARAM w, LPARAM l, LONG_PTR data) {
    (void)w; (void)data;
    if (m == TDN_HYPERLINK_CLICKED) ShellExecuteW(h, L"open", (const wchar_t *)l, NULL, NULL, SW_SHOWNORMAL);
    return S_OK;
}

// Asks with a Windows dialog. `action` is an extra button besides `common`; NULL leaves it out.
static int ask(const wchar_t *title, const wchar_t *text, const wchar_t *action, int id, TASKDIALOG_COMMON_BUTTON_FLAGS common, const wchar_t *check, BOOL *checked, bool warning) {
    TASKDIALOG_BUTTON b = {id, action};
    TASKDIALOGCONFIG c = {.cbSize = sizeof c, .hInstance = GetModuleHandleW(NULL), .dwFlags = TDF_ENABLE_HYPERLINKS | TDF_USE_HICON_MAIN | TDF_SIZE_TO_CONTENT, .dwCommonButtons = common, .pszWindowTitle = NAME, .pszMainInstruction = title, .pszContent = text, .cButtons = action ? 1 : 0, .pButtons = &b, .nDefaultButton = action ? id : 0, .pszVerificationText = check, .pfCallback = on_dialog};
    c.hMainIcon = LoadIconW(c.hInstance, MAKEINTRESOURCEW(1));
    if (warning) { c.dwFlags &= ~TDF_USE_HICON_MAIN; c.pszMainIcon = TD_WARNING_ICON; }
    int button = 0;
    if (FAILED(TaskDialogIndirect(&c, &button, NULL, checked))) return IDCANCEL;
    return button;
}

static int failure(const wchar_t *what, DWORD code) {
    wchar_t reason[400] = L"", text[600];
    FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, code, 0, reason, ARRAYSIZE(reason), NULL);
    swprintf(text, ARRAYSIZE(text), L"%ls\n\n%ls", what, reason);
    if (!quiet) ask(tr(L"It couldn't be completed", L"No se pudo completar"), text, NULL, 0, TDCBF_CLOSE_BUTTON, NULL, NULL, true);
    return 1;
}

static bool join(wchar_t *out, const wchar_t *a, const wchar_t *b) { return swprintf(out, MAX_PATH, L"%ls\\%ls", a, b) > 0; }

// `out` gets the path of a shortcut in a folder of the user.
static bool shortcut_path(const KNOWNFOLDERID *where, wchar_t *out) {
    wchar_t *p = NULL;
    bool ok = SUCCEEDED(SHGetKnownFolderPath(where, KF_FLAG_CREATE, NULL, &p)) && join(out, p, NAME L".lnk");
    CoTaskMemFree(p);
    return ok;
}

static bool create_shortcut(const KNOWNFOLDERID *where) {
    wchar_t path[MAX_PATH];
    if (!shortcut_path(where, path)) return false;
    IShellLinkW *s = NULL;
    IPersistFile *f = NULL;
    if (FAILED(CoCreateInstance(&CLSID_ShellLink, NULL, CLSCTX_INPROC_SERVER, &IID_IShellLinkW, (void **)&s))) return false;
    s->lpVtbl->SetPath(s, app);
    s->lpVtbl->SetWorkingDirectory(s, folder);
    s->lpVtbl->SetDescription(s, tr(L"Runs SQL scripts on many databases", L"Ejecuta scripts SQL en muchas bases"));
    bool ok = SUCCEEDED(s->lpVtbl->QueryInterface(s, &IID_IPersistFile, (void **)&f)) && SUCCEEDED(f->lpVtbl->Save(f, path, TRUE));
    if (f) f->lpVtbl->Release(f);
    s->lpVtbl->Release(s);
    return ok;
}

static bool write_file(const wchar_t *path, const void *data, DWORD n) {
    HANDLE h = CreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD done = 0;
    bool ok = WriteFile(h, data, n, &done, NULL) && done == n;
    DWORD e = GetLastError();
    CloseHandle(h);
    if (!ok) { DeleteFileW(path); SetLastError(e); }
    return ok;
}

// Windows doesn't let a program that is open be replaced. Returns false if the user gives up.
static bool wait_until_closed(void) {
    for (;;) {
        HANDLE h = CreateFileW(app, GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
        if (h != INVALID_HANDLE_VALUE) { CloseHandle(h); return true; }
        if (GetLastError() != ERROR_SHARING_VIOLATION) return true;
        if (quiet) return false;
        if (ask(tr(L"Blood MultiSQL is open", L"Blood MultiSQL está abierto"), tr(L"Close it to continue. If a run is in progress, let it finish first.", L"Cerralo para seguir. Si hay una ejecución en curso, dejá que termine primero."), NULL, 0, TDCBF_RETRY_BUTTON | TDCBF_CANCEL_BUTTON, NULL, NULL, true) != IDRETRY) return false;
    }
}

static void put_text(HKEY k, const wchar_t *name, const wchar_t *t) { RegSetValueExW(k, name, 0, REG_SZ, (const BYTE *)t, (DWORD)((wcslen(t) + 1) * sizeof *t)); }
static void put_number(HKEY k, const wchar_t *name, DWORD n) { RegSetValueExW(k, name, 0, REG_DWORD, (const BYTE *)&n, sizeof n); }

// Lets it be removed from Windows Settings.
static bool register_uninstaller(DWORD bytes) {
    HKEY k;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, UNINSTALL_KEY, 0, NULL, 0, KEY_WRITE, NULL, &k, NULL)) return false;
    wchar_t t[MAX_PATH + 20];
    put_text(k, L"DisplayName", NAME);
    put_text(k, L"DisplayVersion", VERSION_W);
    put_text(k, L"DisplayIcon", app);
    put_text(k, L"Publisher", L"mtoranzo");
    put_text(k, L"URLInfoAbout", L"https://github.com/mtoranzo/blood-multisql");
    put_text(k, L"InstallLocation", folder);
    swprintf(t, ARRAYSIZE(t), L"\"%ls\"", uninstaller);
    put_text(k, L"UninstallString", t);
    swprintf(t, ARRAYSIZE(t), L"\"%ls\" /quiet", uninstaller);
    put_text(k, L"QuietUninstallString", t);
    put_number(k, L"EstimatedSize", bytes / 1024);
    put_number(k, L"NoModify", 1);
    put_number(k, L"NoRepair", 1);
    RegCloseKey(k);
    return true;
}

static bool has_driver(const wchar_t *name) {
    wchar_t v[32];
    DWORD n = sizeof v;
    return !RegGetValueW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\ODBC\\ODBCINST.INI\\ODBC Drivers", name, RRF_RT_REG_SZ, NULL, v, &n);
}

static int install(void) {
    BOOL desktop = FALSE;
    if (!quiet) {
        wchar_t text[700];
        swprintf(text, ARRAYSIZE(text), tr(L"It will be installed only for your user, in:\n%ls\n\nIt doesn't need administrator rights.", L"Se instala solo para tu usuario, en:\n%ls\n\nNo necesita permisos de administrador."), folder);
        if (ask(tr(L"Install Blood MultiSQL " VERSION_W, L"Instalar Blood MultiSQL " VERSION_W), text, tr(L"Install", L"Instalar"), INSTALL, TDCBF_CANCEL_BUTTON, tr(L"Create a desktop shortcut", L"Crear un acceso directo en el escritorio"), &desktop, false) != INSTALL) return 2;
    }
    HRSRC r = FindResourceW(NULL, MAKEINTRESOURCEW(APP_RESOURCE), RT_RCDATA);
    HGLOBAL g = r ? LoadResource(NULL, r) : NULL;
    if (!g) return failure(tr(L"The installer is damaged. Download it again.", L"El instalador está dañado. Descargalo de nuevo."), GetLastError());
    if (!wait_until_closed()) return 2;
    int made = SHCreateDirectoryExW(NULL, folder, NULL);
    if (made && made != ERROR_ALREADY_EXISTS && made != ERROR_FILE_EXISTS) return failure(folder, (DWORD)made);
    // Written on the side and then swapped, so that an interruption never leaves half a program.
    wchar_t fresh[MAX_PATH], self[MAX_PATH];
    join(fresh, folder, L"BloodMultiSQL.new");
    DWORD size = SizeofResource(NULL, r);
    if (!write_file(fresh, LockResource(g), size) || !MoveFileExW(fresh, app, MOVEFILE_REPLACE_EXISTING)) {
        DWORD e = GetLastError();
        DeleteFileW(fresh);
        return failure(app, e);
    }
    GetModuleFileNameW(NULL, self, ARRAYSIZE(self));
    if (_wcsicmp(self, uninstaller) && !CopyFileW(self, uninstaller, FALSE)) return failure(uninstaller, GetLastError());
    if (!register_uninstaller(size * 2)) return failure(tr(L"It couldn't be added to the installed applications.", L"No se pudo agregar a las aplicaciones instaladas."), GetLastError());
    if (!create_shortcut(&FOLDERID_Programs)) return failure(tr(L"The Start menu shortcut couldn't be created.", L"No se pudo crear el acceso directo del menú Inicio."), GetLastError());
    if (desktop) create_shortcut(&FOLDERID_Desktop);
    if (quiet) return 0;
    bool driver = has_driver(L"ODBC Driver 18 for SQL Server");
    const wchar_t *text = driver ? tr(L"You will find it in the Start menu.", L"Lo vas a encontrar en el menú Inicio.")
        : tr(L"You will find it in the Start menu.\n\nTo connect to SQL Server, this PC still needs <a href=\"" DRIVER_URL L"\">Microsoft's ODBC driver</a>.", L"Lo vas a encontrar en el menú Inicio.\n\nPara conectarse a SQL Server, a esta PC le falta el <a href=\"" DRIVER_URL L"\">controlador ODBC de Microsoft</a>.");
    if (ask(tr(L"Blood MultiSQL is installed", L"Blood MultiSQL quedó instalado"), text, tr(L"Open", L"Abrir"), OPEN, TDCBF_CLOSE_BUTTON, NULL, NULL, false) == OPEN) ShellExecuteW(NULL, L"open", app, NULL, folder, SW_SHOWNORMAL);
    return 0;
}

static int uninstall(void) {
    if (!quiet && ask(tr(L"Remove Blood MultiSQL?", L"¿Quitar Blood MultiSQL?"), tr(L"Your lists, history and saved passwords are kept, in case you install it again.", L"Tus listas, el historial y las contraseñas guardadas se conservan, por si lo volvés a instalar."), tr(L"Remove", L"Quitar"), REMOVE, TDCBF_CANCEL_BUTTON, NULL, NULL, false) != REMOVE) return 2;
    if (!wait_until_closed()) return 2;
    if (!DeleteFileW(app) && GetLastError() != ERROR_FILE_NOT_FOUND && GetLastError() != ERROR_PATH_NOT_FOUND) return failure(app, GetLastError());
    const KNOWNFOLDERID *places[] = {&FOLDERID_Programs, &FOLDERID_Desktop};
    wchar_t path[MAX_PATH], temp[MAX_PATH];
    for (int i = 0; i < 2; i++) if (shortcut_path(places[i], path)) DeleteFileW(path);
    RegDeleteKeyW(HKEY_CURRENT_USER, UNINSTALL_KEY);
    // A program can't delete itself while it runs, but it can be moved: Windows empties the temporary folder.
    if (GetTempPathW(ARRAYSIZE(temp), temp) && GetTempFileNameW(temp, L"bms", 0, path)) MoveFileExW(uninstaller, path, MOVEFILE_REPLACE_EXISTING);
    // Only if it was left empty: anything the user put there stays.
    RemoveDirectoryW(folder);
    if (!quiet) ask(tr(L"Blood MultiSQL was removed", L"Blood MultiSQL se quitó"), NULL, NULL, 0, TDCBF_CLOSE_BUTTON, NULL, NULL, false);
    return 0;
}

int WINAPI wWinMain(HINSTANCE a, HINSTANCE b, wchar_t *args, int show) {
    (void)a; (void)b; (void)show;
    wchar_t lang[8] = L"", self[MAX_PATH], *base = NULL;
    GetEnvironmentVariableW(L"BMSQL_LANG", lang, ARRAYSIZE(lang));
    spanish = lang[0] ? !_wcsicmp(lang, L"es") : PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_SPANISH;
    quiet = wcsstr(args, L"/quiet") != NULL;
    if (FAILED(CoInitializeEx(NULL, COINIT_APARTMENTTHREADED))) return 1;
    if (FAILED(SHGetKnownFolderPath(&FOLDERID_UserProgramFiles, KF_FLAG_CREATE, NULL, &base))) return failure(tr(L"The programs folder wasn't found.", L"No se encontró la carpeta de programas."), GetLastError());
    bool ok = join(folder, base, NAME) && join(app, folder, APP_FILE) && join(uninstaller, folder, UNINSTALL_FILE);
    CoTaskMemFree(base);
    if (!ok) return failure(tr(L"The path is too long.", L"La ruta es demasiado larga."), ERROR_FILENAME_EXCED_RANGE);
    GetModuleFileNameW(NULL, self, ARRAYSIZE(self));
    const wchar_t *file = wcsrchr(self, L'\\');
    return file && !_wcsicmp(file + 1, UNINSTALL_FILE) ? uninstall() : install();
}

// Encryption of the server passwords that are saved in the settings, with the cryptography of Windows (CNG).
// The master password is typed and turned into a key here: it never reaches the memory of BLOOD, which can't be cleared.
#include <windows.h>
#include <bcrypt.h>
#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define KEY 32
#define NONCE 12
#define TAG 16
#define SHORTEST 12
#define LONGEST 128

int32_t bmsql_random(uint8_t *out, size_t n) { return n <= ULONG_MAX && BCryptGenRandom(NULL, out, (ULONG)n, BCRYPT_USE_SYSTEM_PREFERRED_RNG) == 0 ? 1 : -1; }

// PBKDF2 with HMAC-SHA256.
int32_t bmsql_pbkdf2(const uint8_t *password, size_t pn, const uint8_t *salt, size_t sn, uint64_t rounds, uint8_t *out, size_t n) {
    if (pn > ULONG_MAX || sn > ULONG_MAX || n > ULONG_MAX || rounds == 0) return -1;
    return BCryptDeriveKeyPBKDF2(BCRYPT_HMAC_SHA256_ALG_HANDLE, (PUCHAR)password, (ULONG)pn, (PUCHAR)salt, (ULONG)sn, rounds, out, (ULONG)n, 0) == 0 ? 1 : -1;
}

// AES-256-GCM. What is sealed is the text followed by its tag. `bound` isn't saved: opening it needs the same one.
static int32_t gcm(int sealing, const uint8_t *key, size_t kn, const uint8_t *nonce, size_t nn, const uint8_t *bound, size_t bn, const uint8_t *in, size_t n, uint8_t *out, size_t cap) {
    if (kn != KEY || nn != NONCE || n > ULONG_MAX - TAG || bn > ULONG_MAX || (!sealing && n < TAG)) return -1;
    size_t text = sealing ? n : n - TAG;
    if (cap != (sealing ? text + TAG : text)) return -1;
    uint8_t tag[TAG], none = 0;
    if (!sealing) memcpy(tag, in + text, TAG);
    BCRYPT_KEY_HANDLE k = NULL;
    if (BCryptGenerateSymmetricKey(BCRYPT_AES_GCM_ALG_HANDLE, &k, NULL, 0, (PUCHAR)key, KEY, 0)) return -1;
    BCRYPT_AUTHENTICATED_CIPHER_MODE_INFO i;
    BCRYPT_INIT_AUTH_MODE_INFO(i);
    i.pbNonce = (PUCHAR)nonce; i.cbNonce = NONCE;
    i.pbAuthData = bn ? (PUCHAR)bound : NULL; i.cbAuthData = (ULONG)bn;
    i.pbTag = tag; i.cbTag = TAG;
    ULONG done = 0;
    PUCHAR from = text ? (PUCHAR)in : &none, to = text ? out : &none;
    NTSTATUS r = sealing ? BCryptEncrypt(k, from, (ULONG)text, &i, NULL, 0, to, (ULONG)text, &done, 0) : BCryptDecrypt(k, from, (ULONG)text, &i, NULL, 0, to, (ULONG)text, &done, 0);
    BCryptDestroyKey(k);
    if (r || done != text) { if (cap) SecureZeroMemory(out, cap); return -1; }
    if (sealing) memcpy(out + text, tag, TAG);
    return 1;
}

int32_t bmsql_seal(const uint8_t *key, size_t kn, const uint8_t *nonce, size_t nn, const uint8_t *bound, size_t bn, const uint8_t *in, size_t n, uint8_t *out, size_t cap) { return gcm(1, key, kn, nonce, nn, bound, bn, in, n, out, cap); }
int32_t bmsql_unseal(const uint8_t *key, size_t kn, const uint8_t *nonce, size_t nn, const uint8_t *bound, size_t bn, const uint8_t *in, size_t n, uint8_t *out, size_t cap) { return gcm(0, key, kn, nonce, nn, bound, bn, in, n, out, cap); }

// ---- The master password

// What was typed, as UTF-8, until the thread that calculates the key takes it.
static SRWLOCK lock = SRWLOCK_INIT;
static char typed[LONGEST * 3];
static int typed_n;

static void forget(void) { SecureZeroMemory(typed, sizeof typed); typed_n = 0; }

void bmsql_master_forget(void) { AcquireSRWLockExclusive(&lock); forget(); ReleaseSRWLockExclusive(&lock); }

// Key of what was typed, which is forgotten.
int32_t bmsql_master_derive(const uint8_t *salt, size_t sn, uint64_t rounds, uint8_t *out, size_t cap) {
    char p[sizeof typed];
    AcquireSRWLockExclusive(&lock);
    int n = typed_n;
    memcpy(p, typed, sizeof p);
    forget();
    ReleaseSRWLockExclusive(&lock);
    int32_t r = n > 0 && cap == KEY ? bmsql_pbkdf2((uint8_t *)p, (size_t)n, salt, sn, rounds, out, cap) : -1;
    SecureZeroMemory(p, sizeof p);
    return r;
}

int32_t bmsql_spanish(void);

enum { FIRST = 100, SECOND, PROBLEM, NOTE };

typedef struct { int twice, spanish; HBRUSH back, field; COLORREF ink, error; } Look;

static const wchar_t *say(const Look *a, const wchar_t *en, const wchar_t *es) { return a->spanish ? es : en; }

static HWND put(HWND d, const wchar_t *kind, const wchar_t *text, DWORD style, DWORD ex, int id, int x, int y, int w, int h) {
    RECT r = {x, y, x + w, y + h};
    MapDialogRect(d, &r);
    HWND c = CreateWindowExW(ex, kind, text, WS_CHILD | WS_VISIBLE | style, r.left, r.top, r.right - r.left, r.bottom - r.top, d, (HMENU)(INT_PTR)id, GetModuleHandleW(NULL), NULL);
    SendMessageW(c, WM_SETFONT, SendMessageW(d, WM_GETFONT, 0, 0), FALSE);
    return c;
}

// Windows has no public way to ask for dark buttons and edges. If it isn't there, they stay light.
static void darken(HWND d) {
    HMODULE dwm = LoadLibraryExW(L"dwmapi.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32), ux = LoadLibraryExW(L"uxtheme.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    HRESULT (WINAPI *attribute)(HWND, DWORD, LPCVOID, DWORD) = dwm ? (void *)GetProcAddress(dwm, "DwmSetWindowAttribute") : NULL;
    HRESULT (WINAPI *theme)(HWND, LPCWSTR, LPCWSTR) = ux ? (void *)GetProcAddress(ux, "SetWindowTheme") : NULL;
    BOOL yes = TRUE;
    if (attribute) attribute(d, 20, &yes, sizeof yes);
    for (HWND c = theme ? GetWindow(d, GW_CHILD) : NULL; c; c = GetWindow(c, GW_HWNDNEXT)) theme(c, GetDlgCtrlID(c) == FIRST || GetDlgCtrlID(c) == SECOND ? L"DarkMode_CFD" : L"DarkMode_Explorer", NULL);
}

static void build(HWND d, const Look *a) {
    SetWindowTextW(d, L"Blood MultiSQL");
    int y = 8;
    put(d, L"STATIC", a->twice ? say(a, L"At least 12 characters. Write it down somewhere safe: it can't be recovered.", L"Al menos 12 caracteres. Anotala en un lugar seguro: no se puede recuperar.") : say(a, L"The one you chose for the passwords of this folder.", L"La que elegiste para las contraseñas de esta carpeta."), SS_NOPREFIX, 0, NOTE, 10, y, 220, 18);
    y += 22;
    put(d, L"STATIC", say(a, L"Master password", L"Contraseña maestra"), SS_NOPREFIX, 0, -1, 10, y, 220, 9);
    HWND first = put(d, L"EDIT", L"", WS_TABSTOP | ES_PASSWORD | ES_AUTOHSCROLL, WS_EX_CLIENTEDGE, FIRST, 10, y + 10, 220, 13);
    SendMessageW(first, EM_SETLIMITTEXT, LONGEST, 0);
    y += 28;
    if (a->twice) {
        put(d, L"STATIC", say(a, L"Type it again", L"Escribila otra vez"), SS_NOPREFIX, 0, -1, 10, y, 220, 9);
        SendMessageW(put(d, L"EDIT", L"", WS_TABSTOP | ES_PASSWORD | ES_AUTOHSCROLL, WS_EX_CLIENTEDGE, SECOND, 10, y + 10, 220, 13), EM_SETLIMITTEXT, LONGEST, 0);
        y += 28;
    }
    put(d, L"STATIC", L"", SS_NOPREFIX, 0, PROBLEM, 10, y, 220, 9);
    y += 13;
    put(d, L"BUTTON", say(a, L"OK", L"Aceptar"), WS_TABSTOP | BS_DEFPUSHBUTTON, 0, IDOK, 126, y, 50, 14);
    put(d, L"BUTTON", say(a, L"Cancel", L"Cancelar"), WS_TABSTOP, 0, IDCANCEL, 180, y, 50, 14);
    RECT r = {0, 0, 240, y + 22}, o, w;
    MapDialogRect(d, &r);
    AdjustWindowRectExForDpi(&r, (DWORD)GetWindowLongW(d, GWL_STYLE), FALSE, (DWORD)GetWindowLongW(d, GWL_EXSTYLE), GetDpiForWindow(d));
    int width = r.right - r.left, height = r.bottom - r.top;
    HWND owner = GetParent(d);
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &w, 0);
    if (!owner || !GetWindowRect(owner, &o)) o = w;
    SetWindowPos(d, NULL, o.left + (o.right - o.left - width) / 2, o.top + (o.bottom - o.top - height) / 2, width, height, SWP_NOZORDER);
    if (a->back) darken(d);
    SetFocus(first);
}

// Keeps what was typed, or says what is wrong with it.
static const wchar_t *take(HWND d, const Look *a) {
    wchar_t p[LONGEST + 1] = {0}, q[LONGEST + 1] = {0};
    const wchar_t *wrong = NULL;
    int n = GetDlgItemTextW(d, FIRST, p, LONGEST + 1);
    if (a->twice) GetDlgItemTextW(d, SECOND, q, LONGEST + 1);
    if (n == 0) wrong = say(a, L"Type the master password.", L"Escribí la contraseña maestra.");
    else if (a->twice && n < SHORTEST) wrong = say(a, L"It needs at least 12 characters.", L"Tiene que tener al menos 12 caracteres.");
    else if (a->twice && wcscmp(p, q)) wrong = say(a, L"The two don't match.", L"Las dos no coinciden.");
    else {
        AcquireSRWLockExclusive(&lock);
        forget();
        typed_n = WideCharToMultiByte(CP_UTF8, 0, p, n, typed, sizeof typed, NULL, NULL);
        ReleaseSRWLockExclusive(&lock);
    }
    SecureZeroMemory(p, sizeof p);
    SecureZeroMemory(q, sizeof q);
    return wrong;
}

static INT_PTR CALLBACK on_dialog(HWND d, UINT m, WPARAM w, LPARAM l) {
    Look *a = (Look *)GetWindowLongPtrW(d, DWLP_USER);
    switch (m) {
    case WM_INITDIALOG:
        SetWindowLongPtrW(d, DWLP_USER, l);
        build(d, (Look *)l);
        return FALSE;
    case WM_CTLCOLORDLG: case WM_CTLCOLORSTATIC: case WM_CTLCOLOREDIT: case WM_CTLCOLORBTN: {
        int problem = m == WM_CTLCOLORSTATIC && GetDlgCtrlID((HWND)l) == PROBLEM;
        if (!a || (!a->back && !problem)) return FALSE;
        SetTextColor((HDC)w, problem ? a->error : a->ink);
        SetBkMode((HDC)w, TRANSPARENT);
        HBRUSH b = m == WM_CTLCOLOREDIT ? a->field : a->back;
        LOGBRUSH shade;
        if (b && GetObjectW(b, sizeof shade, &shade)) SetBkColor((HDC)w, shade.lbColor);
        return (INT_PTR)(b ? b : GetSysColorBrush(COLOR_3DFACE));
    }
    case WM_COMMAND:
        if (LOWORD(w) == IDOK) {
            const wchar_t *wrong = take(d, a);
            if (wrong) { SetDlgItemTextW(d, PROBLEM, wrong); SetFocus(GetDlgItem(d, FIRST)); SendDlgItemMessageW(d, FIRST, EM_SETSEL, 0, -1); return TRUE; }
        } else if (LOWORD(w) != IDCANCEL) return FALSE;
        SetDlgItemTextW(d, FIRST, L"");
        if (a->twice) SetDlgItemTextW(d, SECOND, L"");
        EndDialog(d, LOWORD(w) == IDOK);
        return TRUE;
    }
    return FALSE;
}

// Asks for the master password in a dialog of Windows, which never shows it. With `twice` it is a new one, and it is typed two times.
// 1: typed, and `bmsql_master_derive` can use it. 0: the person canceled. -1: error.
int32_t bmsql_master_ask(int32_t twice, int32_t dark) {
    struct { DLGTEMPLATE t; WORD menu, kind, title, pt; wchar_t face[9]; } t = {
        .t = {.style = WS_POPUP | WS_CAPTION | WS_SYSMENU | DS_MODALFRAME | DS_SETFONT, .cx = 240, .cy = 110}, .pt = 9, .face = L"Segoe UI"};
    Look a = {.twice = twice != 0, .spanish = bmsql_spanish(), .ink = RGB(255, 255, 255), .error = dark ? RGB(255, 153, 164) : RGB(196, 43, 28)};
    if (dark) { a.back = CreateSolidBrush(RGB(32, 32, 32)); a.field = CreateSolidBrush(RGB(45, 45, 45)); }
    // The program doesn't ask for the current controls of Windows, and without this they look like the ones of Windows 95. shell32 brings the request.
    wchar_t shell[MAX_PATH];
    ACTCTXW x = {.cbSize = sizeof x, .dwFlags = ACTCTX_FLAG_RESOURCE_NAME_VALID, .lpSource = shell, .lpResourceName = MAKEINTRESOURCEW(124)};
    UINT n = GetSystemDirectoryW(shell, MAX_PATH - 13);
    HANDLE context = INVALID_HANDLE_VALUE;
    if (n && n < MAX_PATH - 13) { wcscat_s(shell, MAX_PATH, L"\\shell32.dll"); context = CreateActCtxW(&x); }
    ULONG_PTR cookie = 0;
    BOOL on = context != INVALID_HANDLE_VALUE && ActivateActCtx(context, &cookie);
    INT_PTR r = DialogBoxIndirectParamW(GetModuleHandleW(NULL), &t.t, GetActiveWindow(), on_dialog, (LPARAM)&a);
    if (on) DeactivateActCtx(0, cookie);
    if (context != INVALID_HANDLE_VALUE) ReleaseActCtx(context);
    if (dark) { DeleteObject(a.back); DeleteObject(a.field); }
    return (int32_t)r;
}

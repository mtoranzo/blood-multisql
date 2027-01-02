// Text clipboard, theme and language of the system. BLOOD 0.0.26 doesn't expose them to programs.
#include <windows.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

static int open_clipboard(void) {
    // Another program may hold it for a moment.
    for (int i = 0; i < 10; i++) {
        if (OpenClipboard(GetActiveWindow())) return 1;
        Sleep(10);
    }
    return 0;
}

int32_t bmsql_copy(const uint16_t *t, size_t n) {
    HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, (n + 1) * sizeof(wchar_t));
    wchar_t *p = h ? GlobalLock(h) : NULL;
    if (!p) return -1;
    if (n) memcpy(p, t, n * sizeof(wchar_t));
    p[n] = 0;
    GlobalUnlock(h);
    int ok = 0;
    if (open_clipboard()) {
        ok = EmptyClipboard() && SetClipboardData(CF_UNICODETEXT, h);
        CloseClipboard();
    }
    if (!ok) GlobalFree(h);
    return ok ? 1 : -1;
}

// With cap 0 it returns how many characters there are; otherwise, how many it copied.
int64_t bmsql_paste(uint16_t *out, size_t cap) {
    int64_t n = 0;
    if (!open_clipboard()) return 0;
    HANDLE h = GetClipboardData(CF_UNICODETEXT);
    const wchar_t *p = h ? GlobalLock(h) : NULL;
    if (p) {
        size_t length = wcsnlen(p, GlobalSize(h) / sizeof(wchar_t));
        if (cap && length > cap) length = cap;
        if (cap) memcpy(out, p, length * sizeof(wchar_t));
        n = (int64_t)length;
        GlobalUnlock(h);
    }
    CloseClipboard();
    return n;
}

// Full path of this program.
int32_t bmsql_program(uint16_t *out, size_t cap) {
    DWORD n = GetModuleFileNameW(NULL, (wchar_t *)out, (DWORD)cap);
    return n > 0 && n < cap ? (int32_t)n : -1;
}

int32_t bmsql_dark(void) {
    // BMSQL_THEME forces "light" or "dark".
    wchar_t theme[16];
    if (GetEnvironmentVariableW(L"BMSQL_THEME", theme, 16)) return theme[0] == L'd';
    DWORD light = 1, n = sizeof light;
    RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"AppsUseLightTheme", RRF_RT_REG_DWORD, NULL, &light, &n);
    return light == 0;
}

// 1 if the Windows display language is Spanish. BMSQL_LANG forces "en" or "es".
int32_t bmsql_spanish(void) {
    wchar_t lang[16];
    if (GetEnvironmentVariableW(L"BMSQL_LANG", lang, 16)) return lang[0] == L'e' && lang[1] == L's';
    return PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_SPANISH;
}

// `ui` ignores the key that opens the context menu. Here it becomes F10, which the application doesn't use for anything else.
static LRESULT CALLBACK on_key(int code, WPARAM w, LPARAM l) {
    MSG *m = (MSG *)l;
    if (code == HC_ACTION && (m->message == WM_KEYDOWN || m->message == WM_KEYUP) && m->wParam == VK_APPS) m->wParam = VK_F10;
    return CallNextHookEx(NULL, code, w, l);
}

// It is called from the thread of the window.
void bmsql_menu_key(void) { SetWindowsHookExW(WH_GETMESSAGE, on_key, NULL, GetCurrentThreadId()); }

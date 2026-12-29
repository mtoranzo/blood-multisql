// Windows notification for when a long run ends. It is the balloon of a tray icon, which Windows 10 and 11 show as a
// notification without having to register the application.
#include <windows.h>
#include <shellapi.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

enum { TRAY = WM_APP + 1, ICON_ID = 1 };

static HWND owner, tray;
// They stay loaded: Windows draws them after the call returns, and without them it shows nothing.
static HICON small_icon, large_icon;

static BOOL CALLBACK find_window(HWND h, LPARAM out) {
    if (!IsWindowVisible(h) || GetWindow(h, GW_OWNER)) return TRUE;
    *(HWND *)out = h;
    return FALSE;
}

static void remove_icon(void) {
    NOTIFYICONDATAW n = {.cbSize = sizeof n, .hWnd = tray, .uID = ICON_ID};
    Shell_NotifyIconW(NIM_DELETE, &n);
}

static LRESULT CALLBACK on_message(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m != TRAY) return DefWindowProcW(h, m, w, l);
    if (l == NIN_BALLOONUSERCLICK || l == WM_LBUTTONUP) {
        if (IsIconic(owner)) ShowWindow(owner, SW_RESTORE);
        SetForegroundWindow(owner);
        remove_icon();
    }
    if (l == NIN_BALLOONTIMEOUT) remove_icon();
    return 0;
}

static void copy_text(wchar_t *out, size_t cap, const uint16_t *t, size_t n) {
    if (n >= cap) n = cap - 1;
    memcpy(out, t, n * sizeof(wchar_t));
    out[n] = 0;
}

// 1: shown. 0: not needed, because the window is in front. -1: error.
int32_t bmsql_notify(const uint16_t *title, size_t title_n, const uint16_t *text, size_t text_n) {
    owner = NULL;
    EnumThreadWindows(GetCurrentThreadId(), find_window, (LPARAM)&owner);
    if (!owner) return -1;
    if (GetForegroundWindow() == owner) return 0;
    FLASHWINFO f = {.cbSize = sizeof f, .hwnd = owner, .dwFlags = FLASHW_TRAY | FLASHW_TIMERNOFG};
    FlashWindowEx(&f);
    HINSTANCE app = GetModuleHandleW(NULL);
    if (!tray) {
        WNDCLASSW c = {.lpfnWndProc = on_message, .hInstance = app, .lpszClassName = L"BloodMultiSQLNotice"};
        RegisterClassW(&c);
        // Hidden, but not message-only: that kind doesn't get the clicks on the notification on every version.
        tray = CreateWindowExW(WS_EX_TOOLWINDOW, c.lpszClassName, L"", WS_POPUP, 0, 0, 0, 0, NULL, NULL, app, NULL);
        if (!tray) return -1;
        atexit(remove_icon);
    }
    remove_icon();
    wchar_t path[MAX_PATH];
    NOTIFYICONDATAW n = {.cbSize = sizeof n, .hWnd = tray, .uID = ICON_ID, .uCallbackMessage = TRAY, .szTip = L"Blood MultiSQL", .dwInfoFlags = NIIF_USER | NIIF_LARGE_ICON};
    if (!small_icon && GetModuleFileNameW(NULL, path, MAX_PATH)) ExtractIconExW(path, 0, &large_icon, &small_icon, 1);
    n.hIcon = small_icon;
    n.hBalloonIcon = large_icon;
    copy_text(n.szInfoTitle, ARRAYSIZE(n.szInfoTitle), title, title_n);
    copy_text(n.szInfo, ARRAYSIZE(n.szInfo), text, text_n);
    n.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    BOOL ok = Shell_NotifyIconW(NIM_ADD, &n);
    n.uFlags = NIF_INFO;
    if (ok) ok = Shell_NotifyIconW(NIM_MODIFY, &n);
    return ok ? 1 : -1;
}

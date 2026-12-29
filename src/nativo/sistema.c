// Portapapeles de texto y tema del sistema. BLOOD 0.0.26 no los expone a los programas.
#include <windows.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

static int abrir_portapapeles(void) {
    // Otro programa puede tenerlo tomado un instante.
    for (int i = 0; i < 10; i++) {
        if (OpenClipboard(GetActiveWindow())) return 1;
        Sleep(10);
    }
    return 0;
}

int32_t bmsql_copiar(const uint16_t *t, size_t n) {
    HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, (n + 1) * sizeof(wchar_t));
    wchar_t *p = h ? GlobalLock(h) : NULL;
    if (!p) return -1;
    if (n) memcpy(p, t, n * sizeof(wchar_t));
    p[n] = 0;
    GlobalUnlock(h);
    int bien = 0;
    if (abrir_portapapeles()) {
        bien = EmptyClipboard() && SetClipboardData(CF_UNICODETEXT, h);
        CloseClipboard();
    }
    if (!bien) GlobalFree(h);
    return bien ? 1 : -1;
}

// Con cap 0 devuelve cuántos caracteres hay; si no, cuántos copió.
int64_t bmsql_pegar(uint16_t *out, size_t cap) {
    int64_t n = 0;
    if (!abrir_portapapeles()) return 0;
    HANDLE h = GetClipboardData(CF_UNICODETEXT);
    const wchar_t *p = h ? GlobalLock(h) : NULL;
    if (p) {
        size_t largo = wcsnlen(p, GlobalSize(h) / sizeof(wchar_t));
        if (cap && largo > cap) largo = cap;
        if (cap) memcpy(out, p, largo * sizeof(wchar_t));
        n = (int64_t)largo;
        GlobalUnlock(h);
    }
    CloseClipboard();
    return n;
}

int32_t bmsql_oscuro(void) {
    // BMSQL_TEMA fuerza "claro" u "oscuro".
    wchar_t tema[16];
    if (GetEnvironmentVariableW(L"BMSQL_TEMA", tema, 16)) return tema[0] == L'o';
    DWORD claro = 1, n = sizeof claro;
    RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"AppsUseLightTheme", RRF_RT_REG_DWORD, NULL, &claro, &n);
    return claro == 0;
}

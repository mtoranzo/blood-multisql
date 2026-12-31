// Entry point of a windowed program: without it, a double click also opens a console.
#include <windows.h>
#include <stdlib.h>

int main(int argc, char **argv);

// BLOOD runs as many tasks at once as processors there are, and one that waits for ODBC keeps its place.
// The queries of the user can wait for hours: this adds a place for each one that can run (`QUERY_LANES`),
// for the ones that look after the pending transactions (`mind`), and for the two that look whether files are there (`serve_looks`).
static void make_room(void) {
    SYSTEM_INFO s;
    wchar_t n[16];
    if (GetEnvironmentVariableW(L"BLOOD_THREADS", n, 16)) return;
    GetSystemInfo(&s);
    _ultow_s(s.dwNumberOfProcessors + 12, n, 16, 10);
    SetEnvironmentVariableW(L"BLOOD_THREADS", n);
}

int WINAPI WinMain(HINSTANCE a, HINSTANCE b, LPSTR c, int d) {
    (void)a; (void)b; (void)c; (void)d;
    make_room();
    return main(__argc, __argv);
}

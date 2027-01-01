// What installing an ODBC driver needs from Windows: downloading, checking what was downloaded and asking for administrator permission.
#include <windows.h>
#include <winhttp.h>
#include <bcrypt.h>
#include <softpub.h>
#include <wintrust.h>
#include <sddl.h>
#include <shellapi.h>
#include <shlobj.h>
#include <objbase.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define JOB L"--install-driver"
#define LONGEST 1024

static int copy_text(wchar_t *out, const uint16_t *t, size_t n) {
    if (n == 0 || n >= LONGEST) return 0;
    memcpy(out, t, n * sizeof(wchar_t));
    out[n] = 0;
    return wcslen(out) == n;
}

// ---- To see the window on a PC that has the drivers

// BMSQL_DRIVERS hides the installed drivers. While it is set, nothing is ever installed: `bmsql_elevate` answers without starting anything.
// It can't make a file pass as authentic, or change what is downloaded.
//   missing           no driver is seen, and the permission is refused
//   missing,granted   the same, but the permission is given: the drivers of the PC are seen again
//   missing,failed    the permission is given and the installation fails
//   missing,offline   nothing can be downloaded
static int asked(const wchar_t *word) {
    wchar_t t[64];
    DWORD n = GetEnvironmentVariableW(L"BMSQL_DRIVERS", t, 64);
    return n > 0 && n < 64 && (!word || wcsstr(t, word));
}

static volatile LONG shown;

int32_t bmsql_drivers_hidden(void) { return asked(NULL) && !shown; }

// ---- Download

typedef struct { HINTERNET session, server, request; } Download;

void bmsql_download_close(uint64_t handle) {
    Download *d = (Download *)(uintptr_t)handle;
    if (!d) return;
    if (d->request) WinHttpCloseHandle(d->request);
    if (d->server) WinHttpCloseHandle(d->server);
    if (d->session) WinHttpCloseHandle(d->session);
    free(d);
}

// 0 if it couldn't be opened. `status` is what the server answered, or 0 if it didn't.
uint64_t bmsql_download_open(const uint16_t *url, size_t n, int32_t *status) {
    wchar_t u[LONGEST], host[256], path[LONGEST];
    URL_COMPONENTS c = {.dwStructSize = sizeof c, .lpszHostName = host, .dwHostNameLength = 256, .lpszUrlPath = path, .dwUrlPathLength = LONGEST};
    *status = 0;
    if (!copy_text(u, url, n) || asked(L"offline")) return 0;
    if (!WinHttpCrackUrl(u, 0, 0, &c) || c.nScheme != INTERNET_SCHEME_HTTPS) return 0;
    Download *d = calloc(1, sizeof *d);
    if (!d) return 0;
    d->session = WinHttpOpen(L"BloodMultiSQL", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (d->session) {
        // Windows 10 doesn't know 1.3, and then refuses both.
        DWORD both = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2 | WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_3, one = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2;
        if (!WinHttpSetOption(d->session, WINHTTP_OPTION_SECURE_PROTOCOLS, &both, sizeof both)) WinHttpSetOption(d->session, WINHTTP_OPTION_SECURE_PROTOCOLS, &one, sizeof one);
        // It is also what canceling can take, if the server stops answering.
        WinHttpSetTimeouts(d->session, 15000, 15000, 15000, 15000);
        d->server = WinHttpConnect(d->session, host, c.nPort, 0);
    }
    if (d->server) d->request = WinHttpOpenRequest(d->server, L"GET", path, NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
    DWORD never = WINHTTP_OPTION_REDIRECT_POLICY_DISALLOW_HTTPS_TO_HTTP, code = 0, size = sizeof code;
    int ok = d->request && WinHttpSetOption(d->request, WINHTTP_OPTION_REDIRECT_POLICY, &never, sizeof never)
        && WinHttpSendRequest(d->request, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) && WinHttpReceiveResponse(d->request, NULL)
        && WinHttpQueryHeaders(d->request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &code, &size, WINHTTP_NO_HEADER_INDEX);
    if (ok) *status = (int32_t)code;
    if (ok && code == 200) return (uint64_t)(uintptr_t)d;
    bmsql_download_close((uint64_t)(uintptr_t)d);
    return 0;
}

// Bytes read, fewer than asked for only at the end, and -1 if it was cut off.
int64_t bmsql_download_read(uint64_t handle, uint8_t *out, size_t cap) {
    size_t all = 0;
    DWORD got = 0;
    do {
        if (!WinHttpReadData(((Download *)(uintptr_t)handle)->request, out + all, (DWORD)(cap - all), &got)) return -1;
        all += got;
    } while (got && all < cap);
    return (int64_t)all;
}

// ---- Checking

int32_t bmsql_sha256(const uint8_t *data, size_t n, uint8_t *out, size_t cap) {
    if (cap != 32 || n > ULONG_MAX) return -1;
    return BCryptHash(BCRYPT_SHA256_ALG_HANDLE, NULL, 0, (PUCHAR)data, (ULONG)n, out, 32) == 0 ? 1 : -1;
}

// Whether the file has a valid signature of that organization. It doesn't ask the Internet whether the certificate was revoked: only what the user accepted is downloaded.
int32_t bmsql_signed_by(const uint16_t *path, size_t n, const uint16_t *who, size_t who_n) {
    wchar_t p[LONGEST], expected[LONGEST], name[256] = L"";
    if (!copy_text(p, path, n) || !copy_text(expected, who, who_n)) return 0;
    WINTRUST_FILE_INFO f = {.cbStruct = sizeof f, .pcwszFilePath = p};
    WINTRUST_DATA d = {.cbStruct = sizeof d, .dwUIChoice = WTD_UI_NONE, .fdwRevocationChecks = WTD_REVOKE_NONE, .dwUnionChoice = WTD_CHOICE_FILE, .pFile = &f, .dwStateAction = WTD_STATEACTION_VERIFY, .dwProvFlags = WTD_CACHE_ONLY_URL_RETRIEVAL};
    GUID action = WINTRUST_ACTION_GENERIC_VERIFY_V2;
    int ok = WinVerifyTrust((HWND)INVALID_HANDLE_VALUE, &action, &d) == 0;
    if (ok) {
        CRYPT_PROVIDER_DATA *data = WTHelperProvDataFromStateData(d.hWVTStateData);
        CRYPT_PROVIDER_SGNR *signer = data ? WTHelperGetProvSignerFromChain(data, 0, FALSE, 0) : NULL;
        CRYPT_PROVIDER_CERT *cert = signer ? WTHelperGetProvCertFromChain(signer, 0) : NULL;
        ok = cert && CertGetNameStringW(cert->pCert, CERT_NAME_ATTR_TYPE, 0, (void *)szOID_ORGANIZATION_NAME, name, 256) > 1 && !wcscmp(name, expected);
    }
    d.dwStateAction = WTD_STATEACTION_CLOSE;
    WinVerifyTrust((HWND)INVALID_HANDLE_VALUE, &action, &d);
    return ok;
}

// The Visual C++ library that Oracle's driver uses and doesn't bring.
int32_t bmsql_has_runtime(void) {
    const wchar_t *names[] = {L"vcruntime140.dll", L"vcruntime140_1.dll"};
    for (int i = 0; i < 2; i++) {
        HMODULE m = LoadLibraryExW(names[i], NULL, LOAD_LIBRARY_AS_DATAFILE | LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!m) return 0;
        FreeLibrary(m);
    }
    return 1;
}

// ---- Permission

static BOOL CALLBACK find_window(HWND h, LPARAM out) {
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    if (pid != GetCurrentProcessId() || !IsWindowVisible(h) || GetWindow(h, GW_OWNER)) return TRUE;
    *(HWND *)out = h;
    return FALSE;
}

// Starts this same program as administrator, to install the driver whose files are in `folder`. 1: started. 0: the user refused. -1: error.
int32_t bmsql_elevate(int32_t engine, const uint16_t *folder, size_t n, uint64_t *process) {
    wchar_t self[LONGEST], from[LONGEST], line[LONGEST + 64];
    *process = 0;
    if (asked(NULL)) {
        Sleep(4000);
        return asked(L"granted") || asked(L"failed");
    }
    DWORD k = GetModuleFileNameW(NULL, self, LONGEST);
    if (!copy_text(from, folder, n) || wcschr(from, L'"') || k == 0 || k == LONGEST) return -1;
    swprintf(line, ARRAYSIZE(line), JOB L" %d \"%ls\"", engine, from);
    HWND owner = NULL;
    // Without a window, Windows can leave the prompt minimized in the taskbar.
    EnumWindows(find_window, (LPARAM)&owner);
    HRESULT com = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    SHELLEXECUTEINFOW x = {.cbSize = sizeof x, .fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC | SEE_MASK_FLAG_NO_UI, .hwnd = owner, .lpVerb = L"runas", .lpFile = self, .lpParameters = line, .nShow = SW_HIDE};
    BOOL ok = ShellExecuteExW(&x);
    DWORD error = ok ? 0 : GetLastError();
    if (SUCCEEDED(com)) CoUninitialize();
    *process = (uint64_t)(uintptr_t)x.hProcess;
    if (ok) return x.hProcess ? 1 : -1;
    return error == ERROR_CANCELLED ? 0 : -1;
}

// Waits for it, and says how it ended.
int64_t bmsql_wait(uint64_t process) {
    DWORD code = 1;
    if (asked(NULL)) {
        Sleep(4000);
        if (!asked(L"granted")) return 1;
        InterlockedExchange(&shown, 1);
        return 0;
    }
    HANDLE h = (HANDLE)(uintptr_t)process;
    if (!h) return -1;
    WaitForSingleObject(h, INFINITE);
    BOOL ok = GetExitCodeProcess(h, &code);
    CloseHandle(h);
    return ok ? (int64_t)code : -1;
}

// ---- What runs as administrator

// Number of the engine whose driver this process was started to install, and the folder with its files. 0 if it was started as usual, and -1 if what it says isn't understood.
int32_t bmsql_job(uint16_t *folder, size_t cap) {
    int n = 0, engine = 0;
    // The arguments that `main` receives lose the letters that aren't in the alphabet of Windows.
    wchar_t **a = CommandLineToArgvW(GetCommandLineW(), &n);
    if (a && n > 1 && !wcscmp(a[1], JOB)) {
        engine = -1;
        if (n == 4 && wcslen(a[2]) == 1 && a[2][0] >= L'1' && a[2][0] <= L'9' && wcslen(a[3]) < cap) {
            engine = a[2][0] - L'0';
            wcscpy_s((wchar_t *)folder, cap, a[3]);
        }
    }
    LocalFree(a);
    return engine;
}

// 0: Program Files. 1: the folder of the programs of Windows. They don't come from the environment, which the user can change.
int32_t bmsql_known_folder(int32_t which, uint16_t *out, size_t cap) {
    if (which == 1) { UINT n = GetSystemDirectoryW((wchar_t *)out, (UINT)cap); return n > 0 && n < cap ? (int32_t)n : -1; }
    wchar_t *p = NULL;
    int32_t n = -1;
    if (SUCCEEDED(SHGetKnownFolderPath(&FOLDERID_ProgramFiles, KF_FLAG_DEFAULT, NULL, &p)) && wcslen(p) < cap) {
        n = (int32_t)wcslen(p);
        wcscpy_s((wchar_t *)out, cap, p);
    }
    CoTaskMemFree(p);
    return n;
}

// Creates a folder that only administrators can write, and with `open` anyone can read. 1: created. 0: it was already there. -1: error.
// Until `bmsql_release` nobody can rename it or put another one in its place.
int32_t bmsql_private_folder(const uint16_t *path, size_t n, int32_t open, uint64_t *held) {
    wchar_t p[LONGEST];
    SECURITY_ATTRIBUTES a = {.nLength = sizeof a};
    *held = 0;
    if (!copy_text(p, path, n)) return -1;
    if (!ConvertStringSecurityDescriptorToSecurityDescriptorW(open ? L"D:P(A;OICI;FA;;;SY)(A;OICI;FA;;;BA)(A;OICI;0x1200a9;;;BU)" : L"D:P(A;OICI;FA;;;SY)(A;OICI;FA;;;BA)", SDDL_REVISION_1, &a.lpSecurityDescriptor, NULL)) return -1;
    BOOL ok = CreateDirectoryW(p, &a);
    DWORD error = GetLastError();
    LocalFree(a.lpSecurityDescriptor);
    if (!ok) return error == ERROR_ALREADY_EXISTS ? 0 : -1;
    HANDLE h = CreateFileW(p, FILE_LIST_DIRECTORY, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, NULL);
    if (h == INVALID_HANDLE_VALUE) { RemoveDirectoryW(p); return -1; }
    *held = (uint64_t)(uintptr_t)h;
    return 1;
}

void bmsql_release(uint64_t held) { if (held) CloseHandle((HANDLE)(uintptr_t)held); }

// Runs a program without a window and waits for it. It returns how it ended, or -1 if it couldn't start. There is no shell in between.
int64_t bmsql_run(const uint16_t *program, size_t n, const uint16_t *line, size_t line_n, const uint16_t *folder, size_t folder_n) {
    wchar_t p[LONGEST], l[LONGEST], f[LONGEST];
    if (!copy_text(p, program, n) || !copy_text(l, line, line_n) || !copy_text(f, folder, folder_n)) return -1;
    STARTUPINFOW s = {.cb = sizeof s};
    PROCESS_INFORMATION i = {0};
    if (!CreateProcessW(p, l, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, f, &s, &i)) return -1;
    DWORD code = 1;
    WaitForSingleObject(i.hProcess, INFINITE);
    GetExitCodeProcess(i.hProcess, &code);
    CloseHandle(i.hThread);
    CloseHandle(i.hProcess);
    return (int64_t)code;
}

// ---- Pages of the makers

int32_t bmsql_browse(const uint16_t *url, size_t n) {
    wchar_t u[LONGEST];
    if (!copy_text(u, url, n) || wcsncmp(u, L"https://", 8)) return -1;
    HRESULT com = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    INT_PTR r = (INT_PTR)ShellExecuteW(NULL, L"open", u, NULL, NULL, SW_SHOWNORMAL);
    if (SUCCEEDED(com)) CoUninitialize();
    return r > 32 ? 1 : -1;
}

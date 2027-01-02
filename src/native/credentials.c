// Passwords in Windows Credential Manager. BLOOD 0.0.26 doesn't offer it yet.
// The password is asked for in the Windows dialog, so it is never drawn in the application window.
#include <windows.h>
#include <wincred.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define MAX_TARGET 128
#define MAX_PASSWORD 256
// Letters of the mark that says whose password it is.
#define MAX_MARK 64

static int target(const uint16_t *s, size_t n, wchar_t out[MAX_TARGET]) {
    if (n == 0 || n >= MAX_TARGET) return 0;
    memcpy(out, s, n * sizeof(wchar_t));
    out[n] = 0;
    return 1;
}

static int mark(const uint16_t *s, size_t n, wchar_t out[MAX_MARK + 1]) {
    if (n > MAX_MARK) return 0;
    if (n) memcpy(out, s, n * sizeof(wchar_t));
    out[n] = 0;
    return 1;
}

static int32_t save(wchar_t *t, wchar_t *m, wchar_t *user, void *data, size_t bytes) {
    CREDENTIALW c = {.Type = CRED_TYPE_GENERIC, .TargetName = t, .Comment = m, .UserName = user, .Persist = CRED_PERSIST_LOCAL_MACHINE, .CredentialBlob = data, .CredentialBlobSize = (DWORD)bytes};
    return CredWriteW(&c, 0) ? 1 : -1;
}

// Returns the password length in characters, or -1 if there is none, or if it was saved with another mark.
int32_t bmsql_password_read(const uint16_t *d, size_t dn, const uint16_t *k, size_t kn, uint16_t *out, size_t cap) {
    wchar_t t[MAX_TARGET], m[MAX_MARK + 1];
    PCREDENTIALW c = NULL;
    if (!target(d, dn, t) || !mark(k, kn, m) || !CredReadW(t, CRED_TYPE_GENERIC, 0, &c)) return -1;
    size_t n = c->CredentialBlobSize / sizeof(wchar_t);
    int32_t r = -1;
    if (n <= cap && !wcscmp(m, c->Comment ? c->Comment : L"")) {
        if (n) memcpy(out, c->CredentialBlob, n * sizeof(wchar_t));
        r = (int32_t)n;
    }
    if (c->CredentialBlobSize) SecureZeroMemory(c->CredentialBlob, c->CredentialBlobSize);
    CredFree(c);
    return r;
}

// Asks for the password and saves it. 1: saved. 0: the person canceled. -1: error.
int32_t bmsql_password_ask(const uint16_t *d, size_t dn, const uint16_t *k, size_t kn, const uint16_t *user, size_t un, const uint16_t *text, size_t tn) {
    wchar_t t[MAX_TARGET], whose[MAX_MARK + 1], u[CREDUI_MAX_USERNAME_LENGTH + 1] = {0}, m[256] = {0}, p[MAX_PASSWORD + 1] = {0};
    if (!target(d, dn, t) || !mark(k, kn, whose) || un > CREDUI_MAX_USERNAME_LENGTH || tn >= 256) return -1;
    if (un) memcpy(u, user, un * sizeof(wchar_t));
    if (tn) memcpy(m, text, tn * sizeof(wchar_t));
    CREDUI_INFOW info = {.cbSize = sizeof info, .hwndParent = GetActiveWindow(), .pszMessageText = m, .pszCaptionText = L"Blood MultiSQL"};
    DWORD r = CredUIPromptForCredentialsW(&info, t, NULL, 0, u, CREDUI_MAX_USERNAME_LENGTH + 1, p, MAX_PASSWORD + 1, NULL,
        CREDUI_FLAGS_GENERIC_CREDENTIALS | CREDUI_FLAGS_ALWAYS_SHOW_UI | CREDUI_FLAGS_DO_NOT_PERSIST | CREDUI_FLAGS_KEEP_USERNAME);
    int32_t res = -1;
    if (r == ERROR_CANCELLED) res = 0;
    if (r == NO_ERROR) res = save(t, whose, u, p, wcslen(p) * sizeof(wchar_t));
    SecureZeroMemory(p, sizeof p);
    return res;
}

int32_t bmsql_password_delete(const uint16_t *d, size_t dn) {
    wchar_t t[MAX_TARGET];
    return target(d, dn, t) && CredDeleteW(t, CRED_TYPE_GENERIC, 0) ? 1 : 0;
}

// Saves a text that the user didn't type: the key of the passwords.
int32_t bmsql_password_write(const uint16_t *d, size_t dn, const uint16_t *text, size_t n) {
    wchar_t t[MAX_TARGET];
    return target(d, dn, t) && n <= MAX_PASSWORD ? save(t, NULL, L"Blood MultiSQL", (void *)text, n * sizeof(wchar_t)) : -1;
}

// Saves under `to`, with that mark, the password stored under `d`.
int32_t bmsql_password_copy(const uint16_t *d, size_t dn, const uint16_t *to, size_t tn, const uint16_t *k, size_t kn) {
    wchar_t t[MAX_TARGET], u[MAX_TARGET], m[MAX_MARK + 1];
    PCREDENTIALW c = NULL;
    if (!target(d, dn, t) || !target(to, tn, u) || !mark(k, kn, m) || !CredReadW(t, CRED_TYPE_GENERIC, 0, &c)) return -1;
    int32_t r = save(u, m, c->UserName, c->CredentialBlob, c->CredentialBlobSize);
    if (c->CredentialBlobSize) SecureZeroMemory(c->CredentialBlob, c->CredentialBlobSize);
    CredFree(c);
    return r;
}

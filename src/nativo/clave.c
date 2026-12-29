// Contraseñas en el Administrador de credenciales de Windows. BLOOD 0.0.26 todavía no lo ofrece.
// La clave se pide con el cuadro de Windows, así nunca se dibuja en la ventana de la aplicación.
#include <windows.h>
#include <wincred.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define MAX_DESTINO 128
#define MAX_CLAVE 256

static int destino(const uint16_t *s, size_t n, wchar_t out[MAX_DESTINO]) {
    if (n == 0 || n >= MAX_DESTINO) return 0;
    memcpy(out, s, n * sizeof(wchar_t));
    out[n] = 0;
    return 1;
}

// Devuelve el largo de la clave en caracteres, o -1 si no hay.
int32_t bmsql_clave_leer(const uint16_t *d, size_t dn, uint16_t *out, size_t cap) {
    wchar_t t[MAX_DESTINO];
    PCREDENTIALW c = NULL;
    if (!destino(d, dn, t) || !CredReadW(t, CRED_TYPE_GENERIC, 0, &c)) return -1;
    size_t n = c->CredentialBlobSize / sizeof(wchar_t);
    int32_t r = -1;
    if (n <= cap) {
        if (n) memcpy(out, c->CredentialBlob, n * sizeof(wchar_t));
        r = (int32_t)n;
    }
    if (c->CredentialBlobSize) SecureZeroMemory(c->CredentialBlob, c->CredentialBlobSize);
    CredFree(c);
    return r;
}

// Pide la clave y la guarda. 1: guardada. 0: la persona canceló. -1: error.
int32_t bmsql_clave_pedir(const uint16_t *d, size_t dn, const uint16_t *usuario, size_t un, const uint16_t *texto, size_t tn) {
    wchar_t t[MAX_DESTINO], u[CREDUI_MAX_USERNAME_LENGTH + 1] = {0}, m[256] = {0}, p[MAX_CLAVE + 1] = {0};
    if (!destino(d, dn, t) || un > CREDUI_MAX_USERNAME_LENGTH || tn >= 256) return -1;
    if (un) memcpy(u, usuario, un * sizeof(wchar_t));
    if (tn) memcpy(m, texto, tn * sizeof(wchar_t));
    CREDUI_INFOW info = {.cbSize = sizeof info, .hwndParent = GetActiveWindow(), .pszMessageText = m, .pszCaptionText = L"Blood MultiSQL"};
    DWORD r = CredUIPromptForCredentialsW(&info, t, NULL, 0, u, CREDUI_MAX_USERNAME_LENGTH + 1, p, MAX_CLAVE + 1, NULL,
        CREDUI_FLAGS_GENERIC_CREDENTIALS | CREDUI_FLAGS_ALWAYS_SHOW_UI | CREDUI_FLAGS_DO_NOT_PERSIST | CREDUI_FLAGS_KEEP_USERNAME);
    int32_t res = -1;
    if (r == ERROR_CANCELLED) res = 0;
    if (r == NO_ERROR) {
        CREDENTIALW c = {.Type = CRED_TYPE_GENERIC, .TargetName = t, .UserName = u, .Persist = CRED_PERSIST_LOCAL_MACHINE,
            .CredentialBlob = (LPBYTE)p, .CredentialBlobSize = (DWORD)(wcslen(p) * sizeof(wchar_t))};
        if (CredWriteW(&c, 0)) res = 1;
    }
    SecureZeroMemory(p, sizeof p);
    return res;
}

int32_t bmsql_clave_borrar(const uint16_t *d, size_t dn) {
    wchar_t t[MAX_DESTINO];
    return destino(d, dn, t) && CredDeleteW(t, CRED_TYPE_GENERIC, 0) ? 1 : 0;
}

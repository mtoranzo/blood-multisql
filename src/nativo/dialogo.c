// Cuadro "Abrir" y "mostrar en la carpeta" de Windows. El paquete ui.desktop de BLOOD 0.0.26 no compila en Windows.
#include <windows.h>
#include <commdlg.h>
#include <objbase.h>
#include <shlobj.h>
#include <stddef.h>
#include <stdint.h>

typedef struct { const wchar_t *titulo, *filtro, *extension; int guardar, varios; } Cuadro;

static const Cuadro CUADROS[] = {
    {L"Abrir scripts", L"Scripts SQL (*.sql)\0*.sql\0Todos los archivos\0*.*\0", NULL, 0, 1},
    {L"Abrir proyecto", L"Proyectos de Blood MultiSQL (*.bmsql)\0*.bmsql\0", L"bmsql", 0, 0},
    {L"Guardar proyecto", L"Proyectos de Blood MultiSQL (*.bmsql)\0*.bmsql\0", L"bmsql", 1, 0},
    {L"Guardar script", L"Scripts SQL (*.sql)\0*.sql\0Todos los archivos\0*.*\0", L"sql", 1, 0},
    {L"Exportar resultados", L"CSV (*.csv)\0*.csv\0Texto (*.txt)\0*.txt\0", L"csv", 1, 0},
    {L"Guardar informe", L"Página web (*.html)\0*.html\0PDF (*.pdf)\0*.pdf\0", L"html", 1, 0},
};

// `que` es la posición en CUADROS. Al guardar, `out` trae el nombre propuesto.
// Deja en `out` la respuesta de GetOpenFileNameW: una ruta, o carpeta\0archivo\0archivo\0\0.
// 1: eligió. 0: canceló. -1: error, por ejemplo demasiados archivos.
int32_t bmsql_abrir(int32_t que, uint16_t *out, size_t cap) {
    if (cap < 2 || cap > 65535 || que < 0 || que >= (int32_t)(sizeof CUADROS / sizeof *CUADROS)) return -1;
    const Cuadro *c = &CUADROS[que];
    if (!c->guardar) out[0] = 0;
    out[cap - 1] = 0;
    OPENFILENAMEW o = {.lStructSize = sizeof o, .hwndOwner = GetActiveWindow(), .lpstrFilter = c->filtro, .lpstrFile = (LPWSTR)out,
        .nMaxFile = (DWORD)cap, .lpstrTitle = c->titulo, .lpstrDefExt = c->extension,
        .Flags = OFN_EXPLORER | OFN_NOCHANGEDIR | OFN_HIDEREADONLY | (c->guardar ? OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST : OFN_FILEMUSTEXIST) | (c->varios ? OFN_ALLOWMULTISELECT : 0)};
    if (c->guardar ? GetSaveFileNameW(&o) : GetOpenFileNameW(&o)) return 1;
    return CommDlgExtendedError() == 0 ? 0 : -1;
}

int32_t bmsql_mostrar(const uint16_t *ruta, size_t n) {
    wchar_t p[1024];
    if (n == 0 || n >= 1024) return -1;
    memcpy(p, ruta, n * sizeof(wchar_t));
    p[n] = 0;
    HRESULT com = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    PIDLIST_ABSOLUTE id = ILCreateFromPathW(p);
    HRESULT r = id ? SHOpenFolderAndSelectItems(id, 0, NULL, 0) : E_FAIL;
    if (id) ILFree(id);
    if (SUCCEEDED(com)) CoUninitialize();
    return SUCCEEDED(r) ? 1 : -1;
}

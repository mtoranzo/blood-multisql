// Windows' file dialogs and "show in folder". The ui.desktop package of BLOOD 0.0.26 doesn't build on Windows.
#include <windows.h>
#include <commdlg.h>
#include <objbase.h>
#include <shlobj.h>
#include <stddef.h>
#include <stdint.h>

typedef struct { const wchar_t *title, *filter, *extension; int save, many; } Dialog;

int32_t bmsql_spanish(void);

static const Dialog DIALOGS[2][8] = {
    {
        {L"Open scripts", L"SQL scripts (*.sql)\0*.sql\0All files\0*.*\0", NULL, 0, 1},
        {L"Open project", L"Blood MultiSQL projects (*.bmsql)\0*.bmsql\0", L"bmsql", 0, 0},
        {L"Save project", L"Blood MultiSQL projects (*.bmsql)\0*.bmsql\0", L"bmsql", 1, 0},
        {L"Save script", L"SQL scripts (*.sql)\0*.sql\0All files\0*.*\0", L"sql", 1, 0},
        {L"Export results", L"Excel, one sheet per script (*.xlsx)\0*.xlsx\0Excel, one sheet per database (*.xlsx)\0*.xlsx\0CSV (*.csv)\0*.csv\0Text (*.txt)\0*.txt\0", L"xlsx", 1, 0},
        {L"Save report", L"Web page (*.html)\0*.html\0PDF (*.pdf)\0*.pdf\0", L"html", 1, 0},
        {L"Export comparison", L"Text (*.txt)\0*.txt\0", L"txt", 1, 0},
        {L"Export to Excel", L"Excel, one sheet per result (*.xlsx)\0*.xlsx\0", L"xlsx", 1, 0},
    },
    {
        {L"Abrir scripts", L"Scripts SQL (*.sql)\0*.sql\0Todos los archivos\0*.*\0", NULL, 0, 1},
        {L"Abrir proyecto", L"Proyectos de Blood MultiSQL (*.bmsql)\0*.bmsql\0", L"bmsql", 0, 0},
        {L"Guardar proyecto", L"Proyectos de Blood MultiSQL (*.bmsql)\0*.bmsql\0", L"bmsql", 1, 0},
        {L"Guardar script", L"Scripts SQL (*.sql)\0*.sql\0Todos los archivos\0*.*\0", L"sql", 1, 0},
        {L"Exportar resultados", L"Excel, una hoja por script (*.xlsx)\0*.xlsx\0Excel, una hoja por base (*.xlsx)\0*.xlsx\0CSV (*.csv)\0*.csv\0Texto (*.txt)\0*.txt\0", L"xlsx", 1, 0},
        {L"Guardar informe", L"Página web (*.html)\0*.html\0PDF (*.pdf)\0*.pdf\0", L"html", 1, 0},
        {L"Exportar comparación", L"Texto (*.txt)\0*.txt\0", L"txt", 1, 0},
        {L"Exportar a Excel", L"Excel, una hoja por resultado (*.xlsx)\0*.xlsx\0", L"xlsx", 1, 0},
    },
};

// `which` is the position in DIALOGS. When saving, `out` brings the suggested name.
// Leaves in `out` the answer of GetOpenFileNameW: a path, or folder\0file\0file\0\0.
// 1 or more: chosen, and it is the position of the file type. 0: canceled. -1: error, for example too many files.
int32_t bmsql_open(int32_t which, uint16_t *out, size_t cap) {
    if (cap < 2 || cap > 65535 || which < 0 || which >= 8) return -1;
    const Dialog *c = &DIALOGS[bmsql_spanish()][which];
    if (!c->save) out[0] = 0;
    out[cap - 1] = 0;
    OPENFILENAMEW o = {.lStructSize = sizeof o, .hwndOwner = GetActiveWindow(), .lpstrFilter = c->filter, .lpstrFile = (LPWSTR)out,
        .nMaxFile = (DWORD)cap, .lpstrTitle = c->title, .lpstrDefExt = c->extension,
        .Flags = OFN_EXPLORER | OFN_NOCHANGEDIR | OFN_HIDEREADONLY | (c->save ? OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST : OFN_FILEMUSTEXIST) | (c->many ? OFN_ALLOWMULTISELECT : 0)};
    if (c->save ? GetSaveFileNameW(&o) : GetOpenFileNameW(&o)) return o.nFilterIndex ? (int32_t)o.nFilterIndex : 1;
    return CommDlgExtendedError() == 0 ? 0 : -1;
}

int32_t bmsql_reveal(const uint16_t *path, size_t n) {
    wchar_t p[1024];
    if (n == 0 || n >= 1024) return -1;
    memcpy(p, path, n * sizeof(wchar_t));
    p[n] = 0;
    HRESULT com = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    PIDLIST_ABSOLUTE id = ILCreateFromPathW(p);
    HRESULT r = id ? SHOpenFolderAndSelectItems(id, 0, NULL, 0) : E_FAIL;
    if (id) ILFree(id);
    if (SUCCEEDED(com)) CoUninitialize();
    return SUCCEEDED(r) ? 1 : -1;
}

// What ODBC needs from Windows and BLOOD can't do.
#include <windows.h>
#include <sql.h>
#include <sqlext.h>
#include <stdint.h>
#include <stdlib.h>

// SQLCancel can wait: Oracle's returns only when the server notices, and a session that sleeps or waits for a lock looks every 3 s.
// It would hold the window, and stopping many databases would take the sum of all. So each one goes in its own thread: a task of BLOOD
// might not start, because the statements being canceled can hold all of its threads.
#define MOST 256
static uint64_t going[MOST];
static SRWLOCK lock = SRWLOCK_INIT;
static CONDITION_VARIABLE ended = CONDITION_VARIABLE_INIT;

static int find(uint64_t stmt) {
    for (int i = 0; i < MOST; i++) if (going[i] == stmt) return i;
    return -1;
}

static DWORD WINAPI cancel(void *stmt) {
    SQLCancel((SQLHSTMT)stmt);
    AcquireSRWLockExclusive(&lock);
    int i = find((uint64_t)(uintptr_t)stmt);
    if (i >= 0) going[i] = 0;
    ReleaseSRWLockExclusive(&lock);
    WakeAllConditionVariable(&ended);
    return 0;
}

// Asking again while one is going does nothing.
int16_t bmsql_cancel(uint64_t stmt) {
    AcquireSRWLockExclusive(&lock);
    int i = find(stmt) >= 0 ? -1 : find(0);
    if (i >= 0) {
        going[i] = stmt;
        HANDLE t = CreateThread(NULL, 0, cancel, (void *)(uintptr_t)stmt, 0, NULL);
        // Whoever asks does it again shortly.
        if (t) CloseHandle(t); else going[i] = 0;
    }
    ReleaseSRWLockExclusive(&lock);
    return 0;
}

// Before a statement is freed: a cancel that arrives late would touch memory that is no longer its own, or cut the next one of the connection.
void bmsql_settle(uint64_t stmt) {
    AcquireSRWLockExclusive(&lock);
    while (find(stmt) >= 0) SleepConditionVariableSRW(&ended, &lock, INFINITE, 0);
    ReleaseSRWLockExclusive(&lock);
}

// Oracle's client converts every text to the alphabet named here, and without it the letters it doesn't know are lost, also when saving them.
// It only reads it from the environment, when its driver loads.
void bmsql_unicode_oracle(void) {
    const wchar_t *now = _wgetenv(L"NLS_LANG");
    if (!now || wcscmp(now, L".AL32UTF8")) _wputenv_s(L"NLS_LANG", L".AL32UTF8");
}

/* Dawn of War II ultrawide UI fix, as a drop-in version.dll.
 *
 * The game loads this at startup in place of the Windows version.dll. It applies the UI fix
 * in memory, so DOW2.exe on disk is never changed, and passes every version.dll call on to
 * the real Windows copy. If the game's code is not exactly as expected, it changes nothing.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

typedef struct {
    DWORD address;
    DWORD length;
    const char *original;
    const char *patched;
} Patch;

#include "patches.h"

#define COUNT(a) (sizeof(a) / sizeof((a)[0]))
#define IMAGE_BASE_EXPECTED 0x400000

static const struct {
    const char *name;
    const Patch *patches;
    unsigned count;
} games[] = {
    {"Dawn of War II / Chaos Rising", dow2_patches, COUNT(dow2_patches)},
    {"Retribution", retribution_patches, COUNT(retribution_patches)},
};

/* ---- log ---- */

static HANDLE log_file = INVALID_HANDLE_VALUE;

static void log_open(HMODULE self) {
    WCHAR path[MAX_PATH + 32];
    DWORD n = GetModuleFileNameW(self, path, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) return;
    while (n && path[n - 1] != L'\\') n--;
    lstrcpyW(path + n, L"dow2-ultrawide.log");
    log_file = CreateFileW(path, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS,
                           FILE_ATTRIBUTE_NORMAL, NULL);
}

static void log_line(const char *text) {
    DWORD written;
    if (log_file == INVALID_HANDLE_VALUE) return;
    WriteFile(log_file, text, lstrlenA(text), &written, NULL);
    WriteFile(log_file, "\r\n", 2, &written, NULL);
}

/* Helper programs in the game folder, such as the crash reporter, may load this file too. */
static BOOL host_is_game(void) {
    WCHAR path[MAX_PATH];
    DWORD n = GetModuleFileNameW(NULL, path, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) return FALSE;
    while (n && path[n - 1] != L'\\') n--;
    return lstrcmpiW(path + n, L"DOW2.exe") == 0;
}

/* ---- patching ---- */

/* True if the whole range is committed memory inside the exe's code section. */
static BOOL in_code(DWORD address, DWORD length) {
    MEMORY_BASIC_INFORMATION m;
    if (!VirtualQuery((void *)address, &m, sizeof m)) return FALSE;
    return m.State == MEM_COMMIT && m.AllocationBase == (void *)IMAGE_BASE_EXPECTED &&
           (m.Protect & (PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) &&
           address + length <= (DWORD)m.BaseAddress + m.RegionSize;
}

static BOOL matches(const Patch *p, unsigned count, BOOL patched) {
    for (unsigned i = 0; i < count; i++) {
        const char *want = patched ? p[i].patched : p[i].original;
        if (!in_code(p[i].address, p[i].length)) return FALSE;
        for (DWORD j = 0; j < p[i].length; j++)
            if (((const volatile char *)p[i].address)[j] != want[j]) return FALSE;
    }
    return TRUE;
}

static BOOL write_code(DWORD address, const char *bytes, DWORD length) {
    DWORD old;
    if (!VirtualProtect((void *)address, length, PAGE_EXECUTE_READWRITE, &old)) return FALSE;
    for (DWORD j = 0; j < length; j++) ((volatile char *)address)[j] = bytes[j];
    VirtualProtect((void *)address, length, old, &old);
    FlushInstructionCache(GetCurrentProcess(), (void *)address, length);
    return TRUE;
}

static void apply(void) {
    if (GetModuleHandleW(NULL) != (HMODULE)IMAGE_BASE_EXPECTED) {
        log_line("Not a supported game. Nothing was changed.");
        return;
    }
    for (unsigned g = 0; g < COUNT(games); g++) {
        const Patch *p = games[g].patches;
        unsigned n = games[g].count;
        if (matches(p, n, TRUE)) {
            log_line(games[g].name);
            log_line("DOW2.exe already contains the fix. Nothing was changed.");
            return;
        }
        if (!matches(p, n, FALSE)) continue;
        log_line(games[g].name);
        for (unsigned i = 0; i < n; i++) {
            if (write_code(p[i].address, p[i].patched, p[i].length)) continue;
            while (i--) write_code(p[i].address, p[i].original, p[i].length);
            log_line("Failed: Windows did not allow the change. Nothing was changed.");
            return;
        }
        log_line(matches(p, n, TRUE) ? "Fix applied in memory." : "Failed: the check after applying did not match.");
        return;
    }
    log_line("This version of DOW2.exe is not supported. Nothing was changed.");
}

/* ---- passing calls on to the real version.dll ---- */

#define EXPORTS(X) \
    X(0, GetFileVersionInfoA) X(1, GetFileVersionInfoByHandle) X(2, GetFileVersionInfoExA) \
    X(3, GetFileVersionInfoExW) X(4, GetFileVersionInfoSizeA) X(5, GetFileVersionInfoSizeExA) \
    X(6, GetFileVersionInfoSizeExW) X(7, GetFileVersionInfoSizeW) X(8, GetFileVersionInfoW) \
    X(9, VerFindFileA) X(10, VerFindFileW) X(11, VerInstallFileA) X(12, VerInstallFileW) \
    X(13, VerLanguageNameA) X(14, VerLanguageNameW) X(15, VerQueryValueA) X(16, VerQueryValueW)

#define NAME(i, name) #name,
static const char *const export_names[] = {EXPORTS(NAME)};
static FARPROC real[COUNT(export_names)];

/* Loaded on first use, because loading a library while Windows is still loading us is unsafe. */
__attribute__((used)) static FARPROC __stdcall resolve(DWORD index) {
    if (!real[index]) {
        WCHAR path[MAX_PATH + 16];
        UINT n = GetSystemDirectoryW(path, MAX_PATH);
        HMODULE dll = NULL;
        if (n && n < MAX_PATH) {
            lstrcpyW(path + n, L"\\version.dll");
            dll = LoadLibraryW(path);
        }
        if (dll) real[index] = GetProcAddress(dll, export_names[index]);
        if (!real[index]) {
            MessageBoxW(NULL, L"Could not load the Windows version.dll.", L"DoW2 ultrawide fix", MB_ICONERROR);
            ExitProcess(1);
        }
    }
    return real[index];
}

/* Leaves the caller's arguments and registers untouched, then jumps to the real function. */
__attribute__((naked, used)) static void forward(void) {
    __asm__("pushal\n\t"
            "pushl 32(%esp)\n\t"
            "call _resolve@4\n\t"
            "movl %eax, 32(%esp)\n\t"
            "popal\n\t"
            "ret");
}

#define THUNK(i, name) \
    __attribute__((naked)) void proxy_##name(void) { __asm__("pushl $" #i "\n\tjmp _forward"); }
EXPORTS(THUNK)

BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(self);
        if (host_is_game()) {
            log_open(self);
            apply();
            if (log_file != INVALID_HANDLE_VALUE) CloseHandle(log_file);
        }
    }
    return TRUE;
}

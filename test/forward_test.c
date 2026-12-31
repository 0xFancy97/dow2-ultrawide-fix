/* Checks that our version.dll gives the same answers as the Windows one. */
#include <windows.h>
#include <stdio.h>
#include <string.h>

#define FILE_A "C:\\Windows\\System32\\kernel32.dll"
#define FN(m, name, ret, ...) ((ret(WINAPI *)(__VA_ARGS__))(void *)GetProcAddress(m, #name))

static const char *const names[] = {
    "GetFileVersionInfoA", "GetFileVersionInfoByHandle", "GetFileVersionInfoExA", "GetFileVersionInfoExW",
    "GetFileVersionInfoSizeA", "GetFileVersionInfoSizeExA", "GetFileVersionInfoSizeExW", "GetFileVersionInfoSizeW",
    "GetFileVersionInfoW", "VerFindFileA", "VerFindFileW", "VerInstallFileA", "VerInstallFileW",
    "VerLanguageNameA", "VerLanguageNameW", "VerQueryValueA", "VerQueryValueW"};

static DWORD stack_pointer(void) {
    DWORD r;
    __asm__ volatile("movl %%esp, %0" : "=r"(r));
    return r;
}

static void ask(HMODULE m, char *out) {
    static char a[65536], w[65536];
    char lang[128] = "";
    VS_FIXEDFILEINFO *v = NULL;
    UINT n = 0;
    DWORD z, size = FN(m, GetFileVersionInfoSizeA, DWORD, LPCSTR, LPDWORD)(FILE_A, &z);
    BOOL got = FN(m, GetFileVersionInfoA, BOOL, LPCSTR, DWORD, DWORD, LPVOID)(FILE_A, 0, sizeof a, a);
    BOOL query = FN(m, VerQueryValueA, BOOL, LPCVOID, LPCSTR, LPVOID *, PUINT)(a, "\\", (void **)&v, &n);
    DWORD size_ex = FN(m, GetFileVersionInfoSizeExW, DWORD, DWORD, LPCWSTR, LPDWORD)(2, L"" FILE_A, &z);
    BOOL got_ex = FN(m, GetFileVersionInfoExW, BOOL, DWORD, LPCWSTR, DWORD, DWORD, LPVOID)(2, L"" FILE_A, 0, sizeof w, w);
    DWORD len = FN(m, VerLanguageNameA, DWORD, DWORD, LPSTR, DWORD)(0x809, lang, sizeof lang);
    DWORD missing = FN(m, GetFileVersionInfoSizeA, DWORD, LPCSTR, LPDWORD)("C:\\no such file.dll", &z);
    DWORD error = GetLastError();
    sprintf(out, "size %lu got %d query %d version %lx.%lx sizeEx %lu gotEx %d language %lu %s missing %lu error %lu",
            size, got, query, v ? v->dwFileVersionMS : 0, v ? v->dwFileVersionLS : 0, size_ex, got_ex, len, lang,
            missing, error);
}

int main(int argc, char **argv) {
    char path[MAX_PATH], ours[512], real[512];
    if (argc < 2 || !GetFullPathNameA(argv[1], MAX_PATH, path, NULL)) return 2;
    HMODULE o = LoadLibraryA(path), r = LoadLibraryA("C:\\Windows\\SysWOW64\\version.dll");
    if (!o || !r || o == r) return puts("FAIL: could not load both DLLs"), 1;
    for (unsigned i = 0; i < sizeof names / sizeof *names; i++)
        if (!GetProcAddress(o, names[i])) return printf("FAIL: %s is missing\n", names[i]), 1;
    DWORD before = stack_pointer();
    ask(o, ours);
    DWORD after = stack_pointer();
    ask(r, real);
    if (before != after || strcmp(ours, real)) return printf("FAIL\nours: %s\nreal: %s\n", ours, real), 1;
    puts("PASS: calls reach the Windows version.dll");
    return 0;
}

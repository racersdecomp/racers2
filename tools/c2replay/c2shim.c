/* c2shim.dll: stands in for c2.dll under cl.exe (`cl /B2<path>\c2shim.dll`), copies the intermediate files cl's
   own front end wrote (<prefix>gl sy ex in db, prefix = the value after -il) into the directory named by the
   environment variable C2SHIM_OUT (as il<suffix>), then (unless C2SHIM_NOBACKEND is set) forwards to the real back end named by C2SHIM_REAL.
   Used by tools/c2replay.py `capture --via-cl` to check that the driver-made capture equals what cl.exe makes.
   Build: cl -nologo -LD c2shim.c (tools/c2replay.py does it, into build/c2replay/); never commit the DLL. */
#include <windows.h>
#include <stdio.h>
#include <string.h>

typedef int (__stdcall *PASS)(int, char**, void*);
typedef void (__stdcall *ABORT)(int);
static HMODULE real;

static HMODULE load(void) {
    if (!real) real = LoadLibraryA(getenv("C2SHIM_REAL"));
    return real;
}

__declspec(dllexport) int __stdcall InvokeCompilerPass(int argc, char** argv, void* x) {
    static const char* suf[] = { "gl", "sy", "ex", "in", "db" };
    const char* out = getenv("C2SHIM_OUT");
    char a[1024], b[1024];
    int i, k;
    PASS p;
    for (i = 1; out && i + 1 < argc; i++) {
        if (!strcmp(argv[i], "-il")) {
            for (k = 0; k < 5; k++) {
                sprintf(a, "%s%s", argv[i + 1], suf[k]);
                sprintf(b, "%s\\il%s", out, suf[k]);
                CopyFileA(a, b, FALSE);
            }
        }
    }
    if (out && getenv("C2SHIM_NOBACKEND")) return 0;  /* front end only (tools/ilmap.py): IL copied, no c2 */
    if (!load()) { fprintf(stderr, "c2shim: cannot load C2SHIM_REAL\n"); return 1; }
    p = (PASS) GetProcAddress(real, "_InvokeCompilerPass@12");
    return p(argc, argv, x);
}

__declspec(dllexport) void __stdcall AbortCompilerPass(int x) {
    ABORT p;
    if (!load()) return;
    p = (ABORT) GetProcAddress(real, "_AbortCompilerPass@4");
    if (p) p(x);
}

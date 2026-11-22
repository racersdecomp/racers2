/* c2drv.exe: run ONE compiler pass DLL (c1xx.dll or c2.dll) outside cl.exe (tools/c2replay.py).
   usage: c2drv.exe <pass.dll> <the pass's own arguments, as `cl -Bd` prints them>
   The pass entry is the exported _InvokeCompilerPass@12(argc, argv, x); argv[0] is the DLL path.
   Build with the VC6 cl (tools/c2replay.py builds it into build/c2replay/); never commit the exe. */
#include <windows.h>
#include <stdio.h>

typedef int (__stdcall *PASS)(int, char**, void*);

int main(int argc, char** argv) {
    HMODULE h; PASS p;
    if (argc < 2) { fprintf(stderr, "usage: c2drv pass.dll args...\n"); return 2; }
    h = LoadLibraryA(argv[1]);
    if (!h) { fprintf(stderr, "c2drv: cannot load %s (%lu)\n", argv[1], GetLastError()); return 2; }
    p = (PASS) GetProcAddress(h, "_InvokeCompilerPass@12");
    if (!p) { fprintf(stderr, "c2drv: no _InvokeCompilerPass@12 in %s\n", argv[1]); return 2; }
    return p(argc - 1, argv + 1, 0);
}

// FPU control.cpp (the PS2 link map's name: FPUSetLowPrecisionMode, FPUSetHighPrecisionMode, FPUSaveState,
// FPURestoreState). Original file (PS2 link map name; lay23): unused on PC (Direct3D sets the x87 precision itself); one of the 4
// maths-free C++ objects the original's Rich header counts beyond ours (see Debug Helper.cpp). Identity UNVERIFIED.
// Declarations only: defining the functions (even discarded ones) moves /OPT:ICF fold-group copies (lay23).
// Linked from the command line (tools/link_order.txt, before Load World.cpp): nothing references it, and an unreferenced member of
// engine.lib is never linked (op203), so there it dropped out of the Rich count (278 instead of 281; op298).

void FPUSetLowPrecisionMode();
void FPUSetHighPrecisionMode();
void FPUSaveState();
void FPURestoreState();

// FPU control.cpp (the PS2 link map's name: FPUSetLowPrecisionMode, FPUSetHighPrecisionMode, FPUSaveState,
// FPURestoreState). Original file (PS2 link map name; lay23): unused on PC (Direct3D sets the x87 precision itself); one of the 4
// maths-free C++ objects the original's Rich header counts beyond ours (see debughelper.cpp). Identity UNVERIFIED.
// Declarations only: defining the functions (even discarded ones) moves /OPT:ICF fold-group copies (lay23).

void FPUSetLowPrecisionMode();
void FPUSetHighPrecisionMode();
void FPUSaveState();
void FPURestoreState();

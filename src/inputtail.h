#ifndef INPUTTAIL_H
#define INPUTTAIL_H

#include <windows.h>

// Tail of the DirectInput unit (that unit starts below 0x4af000; its Init, 0x4aed30, creates the
// devices and calls FUN_004af090 / FUN_004af130). These declarations belong in that unit's
// header; the names are guesses.


extern HRESULT g_directInputResult;

#endif // INPUTTAIL_H

#ifndef INPUTTAIL_H
#define INPUTTAIL_H

// Tail of the DirectInput unit (that unit starts below 0x4af000; its Init, 0x4aed30, creates the
// devices and calls FUN_004af090 / FUN_004af130). These declarations belong in that unit's
// header; the names are guesses.

#include "inputdevice.h"

extern HRESULT g_unk0x653114;

#endif // INPUTTAIL_H

// Debug Helper.cpp (the PS2 link map's name; on PS2 it holds GetSystemMemory and HaltMachine).
// NECESSARY (lay23; contents unrecoverable): nothing in the shipped game calls any of this, so /OPT:REF discards every function and the
// unit leaves no code or data in the exe. It exists for the PE "Rich" header: the original links 4 more C++
// objects that never include maths.h, 9 more Win32 import records and 1 more DX8 import than our build, all from
// code it discarded. WHICH functions the original's discarded code imported is
// not recorded anywhere in the exe; the set below is a plausible PC debug helper chosen to meet the measured counts
// (each import is one no other unit loads). Identity of the unit and of every import: UNVERIFIED.
// Constraints the original's discarded objects meet (measured): no maths.h (no pi initialiser), no dynamic
// initialisers, no string literals (no unreferenced strings in the original's .data), no globals.
// Linked from the command line (tools/link_order.txt, before Load World.cpp): nothing references it, and an unreferenced member of
// engine.lib is never linked (op203), so there it dropped out of the Rich count (278 instead of 281; op298).

// Declarations only for now (lay23): defining the functions, even though /OPT:REF drops them all, moved the kept
// copy of 2 /OPT:ICF fold groups (2 functions at 100% dropped). The full version that also reproduces the 9 Win32 +
// 1 DirectSound import records (its import set and shape).

void GetSystemMemory(unsigned int& p_total, unsigned int& p_free);
void HaltMachine();

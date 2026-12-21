// Ensure Objects Linked.cpp (the PS2 link map's name: ForceGameObjectLinking). On PS2 it references the game
// object factories so the library linker keeps them; on PC every game unit is a command-line object, so nothing
// calls it and /OPT:REF discards it. Original file (PS2 link map name; lay23): one of the 4 maths-free C++ objects the original's Rich
// header counts beyond ours (see Debug Helper.cpp). Identity UNVERIFIED.
// The PC body of ForceGameObjectLinking is 0x49a490 (Ensure Objects Linked.cpp), called by InitialiseAllObjects.

void ForceGameObjectLinking();

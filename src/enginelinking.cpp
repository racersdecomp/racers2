// Engine Linking.cpp (the PS2 link map's name: ForceEngineObjectLinking). The engine-side twin of
// ensureobjectslinked.cpp: uncalled on PC, discarded by /OPT:REF. Original file (PS2 link map name; lay23): one of the 4 maths-free C++
// objects the original's Rich header counts beyond ours (see debughelper.cpp). Identity UNVERIFIED.
// The PC body of ForceEngineObjectLinking is 0x4e7080 (enginefactoryrefs.cpp), called by InitialiseAllObjects.
// Linked from the command line (tools/link_order.txt, before app.cpp): nothing references it, and an unreferenced member of
// engine.lib is never linked (op203), so there it dropped out of the Rich count (278 instead of 281; op298).

void ForceEngineObjectLinking();

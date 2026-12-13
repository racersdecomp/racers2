#ifndef OBJECTACCESS_H
#define OBJECTACCESS_H

#include "objectlist.h"

// Small accessors on game objects and their cAtomPhysics part, used by the sound code (0x4f1180 unit).
// The names are guesses.
cObject* FUN_004f11a0(String24 p_name);                                   // find an object by name
int FUN_004f11c0(cObject* p_object);                                     // has a cAtomPhysics part
void FUN_004f11e0(cObject* p_object, Vector* p_out);                      // position (zero if no part)
void FUN_004f1240(cObject* p_object, Vector* p_out);                      // vector at +0xc0 of the part
void FUN_004f1270(cObject* p_object, Vector* p_x, Vector* p_y, Vector* p_z); // matrix columns
float FUN_004f12e0();                                                    // 1.0 / cApplication::GetPhysicsFPS()

#endif // OBJECTACCESS_H

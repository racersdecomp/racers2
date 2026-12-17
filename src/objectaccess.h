#ifndef OBJECTACCESS_H
#define OBJECTACCESS_H

#include "objectlist.h"

// Small accessors on game objects and their cAtomPhysics part, used by the sound code (0x4f1180 unit).
// PS2 names: cSoundInterface's Sound Engine External.cpp functions, in the same order. PC calls them without a
// this pointer, so they are free functions here.
cObject* ObjectGetFromName(String24 p_name);
int ObjectHasPhysics(cObject* p_object);
void ObjectGetPositionVector(cObject* p_object, Vector* p_out); // zero if no physics part
void ObjectGetVelocityVector(cObject* p_object, Vector* p_out);
void ObjectGetOrientMat(cObject* p_object, Vector* p_x, Vector* p_y, Vector* p_z); // matrix columns
float GetSecondsPerFrame(); // 1 / physics FPS

#endif // OBJECTACCESS_H

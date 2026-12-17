#ifndef OBJECTACCESS_H
#define OBJECTACCESS_H

#include "objectlist.h"

// Small accessors on game objects and their cAtomPhysics part, used by the sound code (0x4f1180 unit).
// The names are guesses.
cObject* FindObject(String24 p_name); // UNSURE-NAME
int HasPhysics(cObject* p_object); // has a physics part. UNSURE-NAME
void GetObjectPosition(cObject* p_object, Vector* p_out); // zero if no physics part. UNSURE-NAME
void GetObjectVelocity(cObject* p_object, Vector* p_out); // UNSURE-NAME
void GetObjectAxes(cObject* p_object, Vector* p_x, Vector* p_y, Vector* p_z); // matrix columns. UNSURE-NAME
float GetPhysicsFrameTime(); // 1 / physics FPS. UNSURE-NAME

#endif // OBJECTACCESS_H

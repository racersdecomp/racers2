#ifndef CINESLOT_H
#define CINESLOT_H

#include "cinematicmanager.h" // cCinematicDirector, cCinematicCamera, sCineEntry, cCinematicOperator
#include "spotlightlinker.h"  // cUnk0x4d1d90 (the spline)

// One slot of the cinematic camera manager (0x45c490 - 0x45daf0): a camera shot that follows or
// looks at a target, picking its behaviour from tables indexed by the entry's mode. Names are
// guesses from behaviour. cCinematicOperator / sCineEntry are declared in
// cinematicmanager.h, cCinematicSpline (spline follower) in cinematiccamera.h.

// The spline a follower runs along.
typedef cUnk0x4d1d90 sCineSpline;

#endif // CINESLOT_H

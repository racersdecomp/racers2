#ifndef CINESLOT_H
#define CINESLOT_H

#include "Game Code/Cinematics/CinematicDirector.h" // cCinematicDirector, cCinematicCamera, sCinematicShot, cCinematicOperator
#include "Engine/Render/SpotLightLinker.h"  // cSpline

// One slot of the cinematic camera manager (0x45c490 - 0x45daf0): a camera shot that follows or
// looks at a target, picking its behaviour from tables indexed by the entry's mode. Names are
// guesses from behaviour. cCinematicOperator / sCinematicShot are declared in
// CinematicDirector.h, cCinematicSpline (spline follower) in CinematicCamera.h.

// The spline a follower runs along.
typedef cSpline sCineSpline;

#endif // CINESLOT_H

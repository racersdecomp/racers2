#ifndef GAMESTATICS_H
#define GAMESTATICS_H

#include "name.h"

// Statics of a game header included by several game units (0x43c3a0 cLegoMiniFig factory, 0x43c930
// cCollisionSFXManager, 0x43cd60 cReverbArea, ...): every including unit gets its own copies and the
// initialisers below (a String24 constructor call and two divisions). The header's real name and
// purpose are unknown; so are the names of the values.
// A unit that has named (annotated) its copy of the 0.25 constant / of its inverse defines
// LR2_UNIT_QUARTER / LR2_UNIT_INVQUARTER to that name before including this header and defines the
// variable itself (the inverse after this header, so that the initialisers keep their order): one copy.
static String24 g_noname("noname");
static float g_unkHalf = 0.5f;           // in .data
#ifdef LR2_UNIT_QUARTER
extern const float LR2_UNIT_QUARTER;
#define g_unkQuarter LR2_UNIT_QUARTER
#else
static const float g_unkQuarter = 0.25f; // in .rdata
#endif
static float g_unkInvHalf = 1.0f / g_unkHalf;
#ifdef LR2_UNIT_INVQUARTER
extern float LR2_UNIT_INVQUARTER;
#define g_unkInvQuarter LR2_UNIT_INVQUARTER
#else
static float g_unkInvQuarter = 1.0f / g_unkQuarter;
#endif

#endif // GAMESTATICS_H

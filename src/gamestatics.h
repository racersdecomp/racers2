#ifndef GAMESTATICS_H
#define GAMESTATICS_H

#include "name.h"

// Statics of a game header included by several game units (0x43c3a0 cMiniFig factory, 0x43c930
// cImpactSounds, 0x43cd60 cReverbArea, ...): every including unit gets its own copies and the
// initialisers below (a sName24 constructor call and two divisions). The header's real name and
// purpose are unknown; so are the names of the values.
static sName24 g_noname("noname");
static float g_unkHalf = 0.5f;           // in .data
static const float g_unkQuarter = 0.25f; // in .rdata
static float g_unkInvHalf = 1.0f / g_unkHalf;
static float g_unkInvQuarter = 1.0f / g_unkQuarter;

#endif // GAMESTATICS_H

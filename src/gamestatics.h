#ifndef GAMESTATICS_H
#define GAMESTATICS_H

#include "name.h"

// The minifig animation header's statics (the original header's file name is unknown). Every including unit
// gets its own copies and, in this order, three start-up initialisers: the String24 constructor of NoName and
// the two divisions.
// - NoName, MF_IntoRunTime and MF_IntoRunBlend are the PS2 names: three local data symbols repeated in exactly
//   the 67 files whose PC units carry these initialisers (notes/header_reconstruction.md 1.1).
// - MF_IntoRunTime is not const: the PC copies live in .data (PS2 .sdata).
// - The 0.25 pair has no PS2 symbol (Metrowerks folded it, so it was const). Its readers are cLegoMiniFig's
//   builder-mode functions. The names MF_BuilderAnimTime / MF_BuilderAnimBlend are UNVERIFIED; the inverse's
//   name puts it between MF_IntoRunBlend and NoName in .bss, as in the original units (rule D10).
// - NoName is the default name of newly built objects (actor factory, foyer hot spots, secondary manager).
static String24 NoName("noname");
static float MF_IntoRunTime = 0.5f;
static float MF_IntoRunBlend = 1.0f / MF_IntoRunTime;
const float MF_BuilderAnimTime = 0.25f;
const float MF_BuilderAnimBlend = 1.0f / MF_BuilderAnimTime;

#endif // GAMESTATICS_H

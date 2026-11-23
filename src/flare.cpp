// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x531038
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "speedconv.h"
#include "flare.h"

// Static initialisers: 0x43c5b0/0x43c5c0 (2 pi, from maths.h), 0x43c5d0/0x43c5e0 (cFlare
// factory), 0x43c720/0x43c730 (cFlareCircle factory).


// GLOBAL: LEGORACERS2 0x56ccf0
cRegisterFlare g_flareFactory = cRegisterFlare("cFlare");

// GLOBAL: LEGORACERS2 0x56ccd0
cRegisterFlareCircle g_flareCircleFactory = cRegisterFlareCircle("cFlareCircle");

// GLOBAL: LEGORACERS2 0x54220c
cObjectFactory* g_unk0x54220c = &g_flareFactory;

// GLOBAL: LEGORACERS2 0x542210
cObjectFactory* g_unk0x542210 = &g_flareCircleFactory;

#include "Engine/Core/Speed Conversion.h"
#include "Game Code/Game Objects/cFlare.h"

// Static initialisers: 0x43c5b0/0x43c5c0 (2 pi, from maths.h), 0x43c5d0/0x43c5e0 (cFlare
// factory), 0x43c720/0x43c730 (cFlareCircle factory).


// GLOBAL: LEGORACERS2 0x56ccf0
cRegisterFlare gRegisterFlare = cRegisterFlare("cFlare");

// GLOBAL: LEGORACERS2 0x56ccd0
cRegisterFlareCircle gRegisterFlareCircle = cRegisterFlareCircle("cFlareCircle");

// GLOBAL: LEGORACERS2 0x54220c
cObjectFactory* pRegisterFlare = &gRegisterFlare;

// GLOBAL: LEGORACERS2 0x542210
cObjectFactory* pRegisterFlareCircle = &gRegisterFlareCircle;

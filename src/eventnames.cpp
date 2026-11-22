#include "eventnames.h"
#include "maths.h"
#include "stubs.h"

// Unit 0x491800-0x4919c0: event-name globals. Each is a sName24 built by a dynamic
// initialiser (the 16-byte functions at 0x491830 ... 0x4919b0, each reached through a 5-byte jmp
// thunk from the CRT initialiser table). The thunks and initialisers are compiler-generated and
// are not annotated. The 0x491810 initialiser is the maths.h g_twoPi.
// link order: unit starts at 0x491800

// GLOBAL: LEGORACERS2 0x576fb0
sName24 g_pitSurfaceContact = sName24("PIT SURFACE CONTACT");

// GLOBAL: LEGORACERS2 0x577078
sName24 g_hitAPickup = sName24("HIT A PICKUP");

// GLOBAL: LEGORACERS2 0x577060
sName24 g_hitAGoldenBrick = sName24("HIT A GOLDEN BRICK");

// GLOBAL: LEGORACERS2 0x576f50
sName24 g_hitABonusVortex = sName24("HIT A BONUS VORTEX");

// GLOBAL: LEGORACERS2 0x576f80
sName24 LRMSG_PlayerWantsWeapon = sName24("PLAYER WANTS WEAPON");

// GLOBAL: LEGORACERS2 0x576ff8
sName24 LRMSG_PlayerDemandsWeapon = sName24("PLAYER DEMANDS WEAPON");

// GLOBAL: LEGORACERS2 0x577010
sName24 LRMSG_PlayerFiresWeapon = sName24("PLAYER FIRES WEAPON");

// GLOBAL: LEGORACERS2 0x576fc8
sName24 g_hitByCorkScrew = sName24("HIT BY CORK SCREW");

// GLOBAL: LEGORACERS2 0x577048
sName24 g_hitBySlizer = sName24("HIT BY SLIZER");

// GLOBAL: LEGORACERS2 0x576fe0
sName24 LRMSG_HitByBloodhound = sName24("HIT BY BLOODHOUND");

// GLOBAL: LEGORACERS2 0x576f68
sName24 g_hitABonusPickup = sName24("HIT A BONUS PICKUP");

// GLOBAL: LEGORACERS2 0x577030
sName24 LRMSG_HitRacer = sName24("HIT A RACER");

// GLOBAL: LEGORACERS2 0x576f98
sName24 g_hitAnIceSpike = sName24("HIT AN ICE SPIKE");

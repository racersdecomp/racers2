#include "eventnames.h"
#include "maths.h"
#include "stubs.h"

// Unit 0x491800-0x4919c0: event-name globals. Each is a sName24 built by a dynamic
// initialiser (the 16-byte functions at 0x491830 ... 0x4919b0, each reached through a 5-byte jmp
// thunk from the CRT initialiser table). The thunks and initialisers are compiler-generated and
// are not annotated. The 0x491810 initialiser is the maths.h g_twoPi.

// GLOBAL: LEGORACERS2 0x576fb0
sName24 g_pitSurfaceContact("PIT SURFACE CONTACT");

// GLOBAL: LEGORACERS2 0x577078
sName24 g_hitAPickup("HIT A PICKUP");

// GLOBAL: LEGORACERS2 0x577060
sName24 g_hitAGoldenBrick("HIT A GOLDEN BRICK");

// GLOBAL: LEGORACERS2 0x576f50
sName24 g_hitABonusVortex("HIT A BONUS VORTEX");

// GLOBAL: LEGORACERS2 0x576f80
sName24 g_playerWantsWeapon("PLAYER WANTS WEAPON");

// GLOBAL: LEGORACERS2 0x576ff8
sName24 g_playerDemandsWeapon("PLAYER DEMANDS WEAPON");

// GLOBAL: LEGORACERS2 0x577010
sName24 g_playerFiresWeapon("PLAYER FIRES WEAPON");

// GLOBAL: LEGORACERS2 0x576fc8
sName24 g_hitByCorkScrew("HIT BY CORK SCREW");

// GLOBAL: LEGORACERS2 0x577048
sName24 g_hitBySlizer("HIT BY SLIZER");

// GLOBAL: LEGORACERS2 0x576fe0
sName24 g_hitByBloodhound("HIT BY BLOODHOUND");

// GLOBAL: LEGORACERS2 0x576f68
sName24 g_hitABonusPickup("HIT A BONUS PICKUP");

// GLOBAL: LEGORACERS2 0x577030
sName24 g_hitARacer("HIT A RACER");

// GLOBAL: LEGORACERS2 0x576f98
sName24 g_hitAnIceSpike("HIT AN ICE SPIKE");

#include "speedconv.h"
#include "eventnames.h"
#include "maths.h"
#include "stubs.h"

// Unit 0x491800-0x4919c0: event-name globals. Each is a String24 built by a dynamic
// initialiser (the 16-byte functions at 0x491830 ... 0x4919b0, each reached through a 5-byte jmp
// thunk from the CRT initialiser table). The thunks and initialisers are compiler-generated and
// are not annotated. The 0x491810 initialiser is the maths.h DOUBLE_PI.
// link order: unit starts at 0x491800

// GLOBAL: LEGORACERS2 0x576fb0
String24 g_pitSurfaceContact = String24("PIT SURFACE CONTACT");

// GLOBAL: LEGORACERS2 0x577078
String24 g_hitAPickup = String24("HIT A PICKUP");

// GLOBAL: LEGORACERS2 0x577060
String24 g_hitAGoldenBrick = String24("HIT A GOLDEN BRICK");

// GLOBAL: LEGORACERS2 0x576f50
String24 g_hitABonusVortex = String24("HIT A BONUS VORTEX");

// GLOBAL: LEGORACERS2 0x576f80
String24 LRMSG_PlayerWantsWeapon = String24("PLAYER WANTS WEAPON");

// GLOBAL: LEGORACERS2 0x576ff8
String24 LRMSG_PlayerDemandsWeapon = String24("PLAYER DEMANDS WEAPON");

// GLOBAL: LEGORACERS2 0x577010
String24 LRMSG_PlayerFiresWeapon = String24("PLAYER FIRES WEAPON");

// GLOBAL: LEGORACERS2 0x576fc8
String24 g_hitByCorkScrew = String24("HIT BY CORK SCREW");

// GLOBAL: LEGORACERS2 0x577048
String24 g_hitBySlizer = String24("HIT BY SLIZER");

// GLOBAL: LEGORACERS2 0x576fe0
String24 LRMSG_HitByBloodhound = String24("HIT BY BLOODHOUND");

// GLOBAL: LEGORACERS2 0x576f68
String24 g_hitABonusPickup = String24("HIT A BONUS PICKUP");

// GLOBAL: LEGORACERS2 0x577030
String24 LRMSG_HitRacer = String24("HIT A RACER");

// GLOBAL: LEGORACERS2 0x576f98
String24 g_hitAnIceSpike = String24("HIT AN ICE SPIKE");

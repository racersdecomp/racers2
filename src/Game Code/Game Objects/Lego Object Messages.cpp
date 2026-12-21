#include "Engine/Core/Speed Conversion.h"
#include "Game Code/Game Objects/Lego Object Messages.h"
#include "Engine/Core/maths.h"

// Unit 0x491800-0x4919c0: event-name globals. Each is a String24 built by a dynamic
// initialiser (the 16-byte functions at 0x491830 ... 0x4919b0, each reached through a 5-byte jmp
// thunk from the CRT initialiser table). The thunks and initialisers are compiler-generated and
// are not annotated. The 0x491810 initialiser is the maths.h TWOPI.
// link order: unit starts at 0x491800

// GLOBAL: LEGORACERS2 0x576fb0
String24 LRMSG_HitPits = String24("PIT SURFACE CONTACT");

// GLOBAL: LEGORACERS2 0x577078
String24 LRMSG_HitPickup = String24("HIT A PICKUP");

// GLOBAL: LEGORACERS2 0x577060
String24 LRMSG_HitGoldenBrick = String24("HIT A GOLDEN BRICK");

// GLOBAL: LEGORACERS2 0x576f50
String24 LRMSG_HitBonusVortex = String24("HIT A BONUS VORTEX");

// GLOBAL: LEGORACERS2 0x576f80
String24 LRMSG_PlayerWantsWeapon = String24("PLAYER WANTS WEAPON");

// GLOBAL: LEGORACERS2 0x576ff8
String24 LRMSG_PlayerDemandsWeapon = String24("PLAYER DEMANDS WEAPON");

// GLOBAL: LEGORACERS2 0x577010
String24 LRMSG_PlayerFiresWeapon = String24("PLAYER FIRES WEAPON");

// GLOBAL: LEGORACERS2 0x576fc8
String24 LRMSG_HitByCorkScrew = String24("HIT BY CORK SCREW");

// GLOBAL: LEGORACERS2 0x577048
String24 LRMSG_HitBySlizer = String24("HIT BY SLIZER");

// GLOBAL: LEGORACERS2 0x576fe0
String24 LRMSG_HitByBloodhound = String24("HIT BY BLOODHOUND");

// GLOBAL: LEGORACERS2 0x576f68
String24 LRMSG_HitBonusPickup = String24("HIT A BONUS PICKUP");

// GLOBAL: LEGORACERS2 0x577030
String24 LRMSG_HitRacer = String24("HIT A RACER");

// GLOBAL: LEGORACERS2 0x576f98
String24 LRMSG_HitIceSpike = String24("HIT AN ICE SPIKE");

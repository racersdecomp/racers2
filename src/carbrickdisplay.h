#ifndef CARBRICKDISPLAY_H
#define CARBRICKDISPLAY_H

#include "carbuilderbrick.h"
#include "carbuilderwheel.h"
#include "memmanager.h"
#include "objflags.h"
#include "maths.h"

// Unit 0x46a240 - 0x46a920: the "lego brick array in Car Display in car builder" (string at
// 0x546f88). It owns 36 brick objects (9 rows of 4, models listed in a table of nine 0x80-byte
// file names at 0x56d998) and a heap block of 36 more objects built by FUN_00403fd0. The class and
// member names are guesses.

// A brick object (0x104 bytes, constructor 0x403890): cCarBuilderBrick (carbuilderbrick.h).
typedef cCarBuilderBrick cCarBrick;
// FUN_004042a0: carbuilderwheel.h.

// What FUN_0046a500 shows: a car (chassis) with its bricks. In the game manager it is the
// 0x2f4-byte record of a built car (0x6c / 0x94c into the player's slot). The names are guesses.
// SIZE 0x24 (header)
struct sCarBrickEntry {
	sVec3 m_pos;  // 0x00
	int m_brick;  // 0x0c
	int m_rot;    // 0x10
};

struct sCarBrickData {
	int m_count;        // 0x00 number of entries
	int m_numA;         // 0x04 (below 3: chassis 0)
	int m_chassis;      // 0x08 chassis index into the table at 0x570e08
	sVec3 m_min;        // 0x0c bounding box of the car
	sVec3 m_max;        // 0x18
	sCarBrickEntry m_entries[1]; // 0x24 (m_count of them)
};

// SIZE 0xa0
class cCarBrickDisplay {
public:
	void FUN_0046a2e0();
	void FUN_0046a4a0();
	void FUN_0046a500(sCarBrickData* p_data, sVec3* p_pos, sQuat* p_rot, int p_d);
	void FUN_0046a880();
	void FUN_0046a8e0(sCarBrickData* p_data, sVec3* p_pos, sQuat* p_rot, int p_d);

	cObject** m_bricks; // 0x00 heap block of 36 pointers
	char* m_unk0x04;    // 0x04 the unique-brick table (brick * 0x13c + rot * 0x28 + 0x2a4 is a position)
	int m_count;        // 0x08
	sCarBrickData* m_unk0x0c; // 0x0c
	cObject* m_objs[9][4]; // 0x10 the pegs, four per wheel model
};

#endif // CARBRICKDISPLAY_H

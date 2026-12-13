#ifndef UNIQUEBRICKS_H
#define UNIQUEBRICKS_H

#include "objectlist.h"

struct sBrickCreationWrapper; // brickcreation.h

class cBrickCollisionData;

// One line of UniqueBricks*.txt as parsed by ParseUniqueBricksLine, e.g.
// "game data\objects\bricks\sandy\Chassis\Chassis CG4x4.MD2   SCALE=1.5  ORI=225  OFFSET=0.2".
// SIZE 0x90
struct sBrickInfo {
	sFileName m_name; // 0x00 model file name; empty for comment and blank lines
	int m_category;   // 0x80 index into g_brickCategories (the model's directory), or -1
	float m_scale;    // 0x84 SCALE=
	int m_ori;        // 0x88 ORI= (degrees)
	float m_offset;   // 0x8c OFFSET=
};

// 0x28-byte record, four per brick; its empty constructor is the shared folded 0x409190 (D1).
// SIZE 0x28
struct sUniqueBrickUnk0x28 {
	// FUNCTION: LEGORACERS2 0x409190 FOLDED
	sUniqueBrickUnk0x28() {}

	char m_unk0x00[0x28]; // 0x00
};

// One brick of the list.
// SIZE 0x13c
struct sUniqueBrick {
	struct sUniqueBrickVariant* GetVariants() { return (struct sUniqueBrickVariant*) m_unk0x8c; } // op63: was a file-local copy in uniquebrickmodels.cpp. UNSURE-NAME
	int m_unk0x00;                       // 0x00 cleared by AddName; nonzero when the brick is in use?
	sFileName m_name;                    // 0x04
	int m_unk0x84;                       // 0x84
	int m_category;                      // 0x88
	sUniqueBrickUnk0x28 m_unk0x8c[4];    // 0x8c
	float m_scale;                       // 0x12c
	int m_ori;                           // 0x130
	float m_offset;                      // 0x134
	int m_unk0x138;                      // 0x138
};

class cModel;
struct cRenderGroup;

// One rotation of a brick (the 0x28-byte records of sUniqueBrick::m_unk0x8c): the model, its bounding
// box and the offset of the model's origin from the brick's grid.
// SIZE 0x28
struct sUniqueBrickVariant {
	cModel* m_model;   // 0x00 (rotation 0 comes from the model cache, the others are copies)
	Vector m_min;       // 0x04
	Vector m_max;       // 0x10
	Vector m_offset;    // 0x1c
};

// What the brick list's constructor copies in (w/g38).
struct sUniqueBricksInit {
	sFileName m_name0x60;
	sFileName m_name0xe0;
	sFileName m_name0x160;
	sBrickCreationWrapper** m_unk0x1e0;
	int m_unk0x1e4;
	sBrickCreationWrapper** m_unk0x1e8;
	int m_unk0x1ec;
	int m_unk0x1f0;
	int m_useCollision;
	float m_unk0x279fc;
	float m_unk0x27a00;
};

// The cLegoUniqueBlocks description (name after the PS2 sInit<Class> convention; no PS2 symbol survives): the
// object head, then the sUniqueBricksInit block as plain data - the original runs no sFileName constructor for
// it. Built by cGameFlow (0x4297d0: head only, fields stored after) and cGameManager (0x408bf0: everything).
// SIZE 0x1d4
struct sInitLegoUniqueBlocks {
	sInitLegoUniqueBlocks(const sInitCObject& p_head) : m_head(p_head) {}
	sInitLegoUniqueBlocks(const sInitCObject& p_head, sBrickCreationWrapper** p_players, int p_count, float p_second,
		float p_scale, const sFileName& p_0, const sFileName& p_1, const sFileName& p_2)
		: m_head(p_head)
	{
		*(sFileName*) m_name0x60 = p_0;
		*(sFileName*) m_name0xe0 = p_1;
		*(sFileName*) m_name0x160 = p_2;
		m_unk0x1e0 = p_players;
		m_unk0x1e4 = p_count;
		m_unk0x1e8 = 0;
		m_unk0x1ec = 0;
		m_unk0x1f0 = 0;
		m_useCollision = 0;
		m_unk0x279fc = p_second;
		m_unk0x27a00 = p_scale;
	}

	sInitCObject m_head;      // 0x00
	char m_name0x60[0x80];    // 0x34
	char m_name0xe0[0x80];    // 0xb4
	char m_name0x160[0x80];   // 0x134
	sBrickCreationWrapper** m_unk0x1e0; // 0x1b4
	int m_unk0x1e4;           // 0x1b8
	sBrickCreationWrapper** m_unk0x1e8; // 0x1bc
	int m_unk0x1ec;           // 0x1c0
	int m_unk0x1f0;           // 0x1c4
	int m_useCollision;       // 0x1c8
	float m_unk0x279fc;       // 0x1cc
	float m_unk0x27a00;       // 0x1d0
};

// PS2 names the type; the enumerators are ours.
enum tBrickType { tBrickTypeChassis = 0, tBrickTypeSquare = 1, tBrickTypeSloped = 2, tBrickTypeWeird = 3, tBrickTypeWindow = 4, tBrickTypeTrim = 5 };
// UNSURE-ENUM (hsolve4): the six categories = the brick directory names in g_brickCategories (category < 6 loops in
// uniquebricks.cpp / carbuilderscreen.cpp); a -1 / count enumerator unattested

// The list of LEGO bricks the car builder can use ("game data\objects\bricks\UniqueBricks.txt",
// "invalid name ID in uniqueblocknames"). Its constructor is inlined at 0x408ec2 and 0x42a11d.
// The name is a guess.
// SIZE 0x27a10
// VTABLE: LEGORACERS2 0x52f68c
class cLegoUniqueBlocks : public cObject {
public:
	static int FindStringInString(char* p_needle, char* p_haystack); // 0x4059a0 (PS2 cLegoUniqueBlocks::FindStringInString)
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int ReInitialisable() { return 0; } // VTable0x14
	// The inline constructor (w/g38, at 0x42a11d): every brick is default-constructed (its name and
	// its four 0x28-byte records, the vector constructor iterator over 0x200 bricks). Everything is in the
	// init list: the original stores m_unk0x279fc / m_unk0x27a00 after the bricks and BEFORE the vptr (hierscan).
	cLegoUniqueBlocks(sObjectDesc* p_desc, const sUniqueBricksInit* p_init)
		: cObject(tGeneral, p_desc, 0), m_unk0x58(0.4f), m_unk0x5c(0.16f), m_fileName(p_init->m_name0x60),
		  m_unk0xe0(p_init->m_name0xe0), m_unk0x160(p_init->m_name0x160), m_unk0x1e0(p_init->m_unk0x1e0),
		  m_unk0x1e4(p_init->m_unk0x1e4), m_unk0x1e8(p_init->m_unk0x1e8), m_unk0x1ec(p_init->m_unk0x1ec),
		  m_unk0x1f0(p_init->m_unk0x1f0), m_useCollision(p_init->m_useCollision),
		  m_unk0x279fc(p_init->m_unk0x279fc), m_unk0x27a00(p_init->m_unk0x27a00)
	{
	}

	void InitialiseObject();                  // 0x404300: load the list
	void ShutDownObject();                  // 0x404420
	int UpdateObject(float p_time);           // VTable0x18: 0x4047a0
	virtual int GetObjectSize();             // 0x409180: returns sizeof (not in this unit)

	static int ParseUniqueBricksLine(char** p_cursor, char* p_end, sBrickInfo* p_out, int p_skip);
	void AddName(const sBrickInfo& p_info);
	sFileName* GetName(int p_id, tBrickType& p_category);
	int GetUniqueIDFromName(const sFileName& p_name);
	int IsBlockActive(int p_id);
	float GetBrickScale(int p_id);
	int GetBrickOriIndex(int p_id);
	float GetBrickOffset(int p_id);
	int GetWorldMask(int p_id);

	int FUN_00404e70(const char* p_name, unsigned int* p_mask, int p_slot); // marks the bricks listed in a file
	void RotateUniqueModel(sUniqueBrick* p_brick, int p_rot);  // turn the copy of the model, rotate its box
	void GridAlignUniqueModel(sUniqueBrick* p_brick, int p_rot);  // snap the box to the grid, work out the offset
	void CentreUniqueModel(sUniqueBrick* p_brick);             // bounding box of rotation 0
	int UniquePinTypeTextureExists(cRenderGroup* p_mesh);                 // vertex count of a pin / hole mesh, else 0
	int GetPointOnGridFromRenderGroup(cRenderGroup* p_mesh, Vector& p_out);   // a mesh's stud position
	int UniqueSeatPosTextureExists(cRenderGroup* p_mesh);                 // vertex count of the SEAT_POS mesh, else 0
	void SetWorldMask(int p_world, const sFileName& p_generic, const sFileName& p_list, const sFileName& p_extra); // next unit: loads the lists of a world
	void InitialiseUniqueModelBlocks(int p_a); // next unit
	void ShutDownUniqueModelBlocks();        // next unit
	cModel* GetUniqueModel(int p_brick, int p_rot); // next unit: the model of a brick in a rotation (carbuilder.cpp)
	int FindSeatPosition(int p_brick, int p_rot, Vector& p_out, int p_flag); // next unit (carbuilder.cpp)

	float m_unk0x58;                     // 0x58 0.4
	float m_unk0x5c;                     // 0x5c 0.16
	sFileName m_fileName;                // 0x60 the brick list (UniqueBricks*.txt)
	sFileName m_unk0xe0;                 // 0xe0
	sFileName m_unk0x160;                // 0x160
	sBrickCreationWrapper** m_unk0x1e0;  // 0x1e0 cars (player slots / the saved-car store)
	int m_unk0x1e4;                      // 0x1e4
	sBrickCreationWrapper** m_unk0x1e8;  // 0x1e8 more cars (the garage)
	int m_unk0x1ec;                      // 0x1ec
	int m_unk0x1f0;                      // 0x1f0
	int m_useCollision;                  // 0x1f4 load the car builder collision data
	int m_count;                         // 0x1f8
	sUniqueBrick m_bricks[0x200];        // 0x1fc
	float m_unk0x279fc;                  // 0x279fc (0.34)
	float m_unk0x27a00;                  // 0x27a00 (0.7)
	cBrickCollisionData* m_collision;   // 0x27a04
	int m_unk0x27a08;                    // 0x27a08
	int m_unk0x27a0c;                    // 0x27a0c
	void SetUniqueBlockMask(const sFileName&, int*, int); // PS2 (no PC body; return type assumed)
};

extern sFileName UniqueBrickNamesFile;


#endif // UNIQUEBRICKS_H

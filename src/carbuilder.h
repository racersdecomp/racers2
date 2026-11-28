#ifndef CARBUILDER_H
#define CARBUILDER_H

#include "carbuilderbrick.h"
#include "carbuilderwheel.h"
#include "carbuildercollision.h"
#include "name.h"
#include "objectlist.h"
#include "uniquebricks.h"
#include "unk554470.h"

void FUN_004042a0(cObject* p_object); // free a brick (carbuilderwheel.h)

// The lists of bricks that make up one world's brick set ("UniqueBricks<World>.txt"), one file name
// per world. The static initialiser at 0x4010f0 builds the five normal lists (consecutive in
// memory, indexed by the bits of cBrickManager::m_worlds), the one at 0x401150 the five "Special"
// lists. Each is a single global with a constructor, which is why each gets one initialiser.
// SIZE 0x280
struct sBrickFileList {
	sBrickFileList()
		: m_sandy("game data\\objects\\bricks\\UniqueBricksSandy.txt"),
		  m_arctic("game data\\objects\\bricks\\UniqueBricksArctic.txt"),
		  m_adventure("game data\\objects\\bricks\\UniqueBricksAdventure.txt"),
		  m_mars("game data\\objects\\bricks\\UniqueBricksMars.txt"),
		  m_carCraze("game data\\objects\\bricks\\UniqueBricksCarCraze.txt")
	{
	}

	sFileName m_sandy;     // 0x000
	sFileName m_arctic;    // 0x080
	sFileName m_adventure; // 0x100
	sFileName m_mars;      // 0x180
	sFileName m_carCraze;  // 0x200
};

// SIZE 0x280
struct sSpecialBrickFileList {
	sSpecialBrickFileList()
		: m_sandy("game data\\objects\\bricks\\UniqueBricksSpecialSandy.txt"),
		  m_arctic("game data\\objects\\bricks\\UniqueBricksSpecialArctic.txt"),
		  m_adventure("game data\\objects\\bricks\\UniqueBricksSpecialAdventure.txt"),
		  m_mars("game data\\objects\\bricks\\UniqueBricksSpecialMars.txt"),
		  m_carCraze("game data\\objects\\bricks\\UniqueBricksSpecialCarCraze.txt")
	{
	}

	sFileName m_sandy;     // 0x000
	sFileName m_arctic;    // 0x080
	sFileName m_adventure; // 0x100
	sFileName m_mars;      // 0x180
	sFileName m_carCraze;  // 0x200
};

// A car saved by the car builder ("Game Data\Car Builder\saved.ccd", 0x2f4 bytes) - also the
// working copy kept in cBrickManager::m_saved. PS2 sBrickCreationWrapper / sBrickCreationInfo (ps2_types: same layout).
// SIZE 0x2f4
struct sBrickCreationInfo {
	// The shared empty constructor (inline; the original's cBrickManager constructor, expanded in
	// cCarBuilderManager::Initialise, builds m_saved.m_bricks with the vector constructor iterator and it).
	// FUNCTION: LEGORACERS2 0x409190 FOLDED
	sBrickCreationInfo() {}

	Vector m_pos;    // 0x00 position relative to the first brick
	int m_brick;    // 0x0c brick id
	int m_rot;      // 0x10 rotation, 0-3
};

// SIZE 0x2f4
struct sBrickCreationWrapper {
	int m_count;                // 0x00 number of bricks
	int m_version;              // 0x04 0x13
	int m_chassis;              // 0x08 result of GetChassisIndexFromChassisName on the first brick's model
	Vector m_min;                // 0x0c bounding box
	Vector m_max;                // 0x18
	sBrickCreationInfo m_bricks[0x24]; // 0x24
};

// One rotation of a brick in cLegoUniqueBlocks (the 0x28-byte records at sUniqueBrick::m_unk0x8c): the
// model and the model's bounding box and offset (seen through the car builder only).
// SIZE 0x28
struct sUniqueBrickRot {
	sUnk0x48Inner* m_model; // 0x00
	Vector m_min;            // 0x04
	Vector m_max;            // 0x10
	Vector m_offset;         // 0x1c
};

// Controller state passed to Update.
struct sBrickInput {
	int m_unk0x00;          // 0x00
	unsigned int m_buttons; // 0x04 0x120 = rotate one way, 0x90 = the other
	int m_unk0x08;          // 0x08
	unsigned int m_dpad;    // 0x0c bits 1/2 = x -1/+1, 4/8 = z -1/+1
};

// Chassis lookup, a member object of the game state (0x554470 + 0x6c); the name is a guess.
class cCarBuilderChassis {
public:
	int GetChassisIndexFromChassisName(sFileName* p_name); // 0x46a200: chassis id of a model file
};

// Hot state of the game that the builder reads (the object at 0x554470): cUnk0x554470 (unk554470.h).
typedef cUnk0x554470 sCarBuilderGame;

// The description of a car builder (built by cCarBuilderManager::Initialise): the common head,
// then the world mask, the origin and two cell sizes.
// SIZE 0x4c
struct sCarBuilderDesc {
	sCarBuilderDesc(const sObjectDescHeadCB& p_head, unsigned int p_worlds, const Vector& p_origin, const sBrickCell& p_dims, const sBrickCell& p_cell)
		: m_head(p_head), m_worlds(p_worlds), m_origin(p_origin), m_dims(p_dims), m_cell(p_cell)
	{
	}

	sObjectDescHeadCB m_head; // 0x00
	unsigned int m_worlds;    // 0x34
	Vector m_origin;           // 0x38
	sBrickCell m_dims;        // 0x44 size of the voxel grid
	sBrickCell m_cell;        // 0x48 size of the origin cell
};

// match-only (I2): a grid cell copied with an inline copy constructor (the original's cBrickManager constructor counts these two copies as
// inline call sites: with them the brick records of m_saved are built through the vector constructor iterator).
// SIZE 0x03
struct sCarBuilderCell : public sBrickCell {
	sCarBuilderCell(const sBrickCell& p_cell) : sBrickCell(p_cell) {}
};

// The car builder: a cObject that lets the player pick up, move, rotate and drop bricks on a grid
// of "voxels" (a byte per cell, "Voxel array for brick builder collision"), holds up to 0x24
// bricks ("lego brick array in brickmanager") and saves the result. The name is a guess;
// the constructor (0x467cc9) and destructor (0x467db0) are in the unit at 0x467xxx.
// SIZE 0x550
// VTABLE: LEGORACERS2 0x532930
class cBrickManager : public cObject {
public:
	// INLINE (the only construction is in cCarBuilderManager::Initialise)
	cBrickManager(sObjectDesc* p_desc)
		: cObject(9, p_desc, 0), m_cellSize(0.4f), m_cellHeight(0.16f), m_worlds(((sCarBuilderDesc*) p_desc)->m_worlds),
		  m_hasCar(0), m_origin(((sCarBuilderDesc*) p_desc)->m_origin), m_originCell(((sCarBuilderDesc*) p_desc)->m_cell),
		  m_dims(((sCarBuilderDesc*) p_desc)->m_dims)
	{
	}
	virtual ~cBrickManager();                    // 0x467db0 (scalar deleting), carbuilderscreen.cpp
	// FUNCTION: LEGORACERS2 0x467da0
	virtual int VTable0x50() { return sizeof(*this); }

	void InitialiseObject();                  // 0x4011b0 slot 4: create the bricks
	void ShutDownObject();                  // 0x401420 slot 7: destroy the bricks

	void Update(float p_time, sBrickInput* p_input);
	int ChangeBrickToNewUniqueBlock(int p_brick, int p_rot);
	int ActivateANewBrick(int p_brick, int p_rot);
	void DeselectCurrentBrick();
	int DeactivateCurrentBrick();
	void CycleThruActiveBricks(int p_step);
	void PositionSelectedBrick(const Vector* p_pos, int p_offset);
	void MoveSelectedBrick(int p_dx, int p_dy, int p_dz);
	void RotateSelectedBrick(int p_step);
	void ClearBrickManager();
	int GetCurrentChassisSeatPos(Vector* p_out, int p_absolute);
	int FUN_00402050();
	void InitialiseGrid();
	void ClearGrid();
	void ShutDownGrid();
	int PlaceCurrentBrick();
	void RemoveCurrentBrick();
	void PositionCurrentBrickInBestPos(const Vector* p_pos, int p_flag);
	void FlagCoveredBricks(int p_brick, int p_rot, sBrickCell* p_cell, int p_add);
	int BricksCoincideInXZ(int p_brickA, int p_rotA, sBrickCell* p_cellA, int p_brickB, int p_rotB, sBrickCell* p_cellB);
	void GetBrickBounds(int p_brick, int p_rot, sBrickCell* p_cell, int* p_out);
	void FUN_00402770(const Vector* p_pos, sBrickCell* p_cell);
	void GetWorldPosFromGridPos(Vector* p_pos, sBrickCell* p_cell);
	void AddBrickToGrid(int p_brick, int p_rot, sBrickCell* p_cell);
	void RemoveBrickFromGrid(int p_brick, int p_rot, sBrickCell* p_cell);
	int CheckBrickCollision(int p_brick, int p_rot, sBrickCell* p_cell);
	int FindBestGridPos(int p_brick, int p_rot, sBrickCell* p_cell, int p_unk);
	int CheckBrickPins(int p_brick, int p_rot, sBrickCell* p_cell);
	void StoreOutCarCreationData(int p_save);
	void FUN_004031e0(sBrickCreationWrapper* p_car);
	void CreateEscapeList();

	// cLegoBrickObject methods used by the builder are in carbuilderbrick.h.
	float m_cellSize;                          // 0x58 horizontal size of a cell
	float m_cellHeight;                        // 0x5c vertical size of a cell
	unsigned int m_worlds;                     // 0x60 bit mask of the worlds whose brick lists are loaded
	int m_numBricks;                           // 0x64 bricks in m_bricks (0x24)
	int m_numActive;                           // 0x68 bricks placed
	cLegoBrickObject** m_bricks;               // 0x6c array of 0x24 bricks
	sBrickCell m_cells[0x24];                  // 0x70 grid position of each brick
	int m_current;                             // 0x100 index of the brick being moved, or -1
	cLegoBrickObject* m_currentBrick;          // 0x104
	cLegoBrickObject* m_pegs[9][4];            // 0x108 the 36 "peg" bricks of the base plate
	int m_held;                                // 0x198 index of the brick the player holds, or -1
	cLegoBrickObject* m_heldBrick;             // 0x19c
	cLegoUniqueBlocks* m_uniqueBricks;             // 0x1a0
	int m_unk0x1a4;                            // 0x1a4
	sBrickCreationWrapper m_saved;                         // 0x1a8
	int m_hasCar;                              // 0x49c
	int m_carCount;                            // 0x4a0
	cLegoBrickObject* m_car[0x24];             // 0x4a4
	Vector m_origin;                            // 0x534
	sCarBuilderCell m_originCell;              // 0x540
	sCarBuilderCell m_dims;                    // 0x544 size of the voxel grid
	int m_voxelCount;                          // 0x548
	unsigned char* m_voxels;                   // 0x54c
};

#endif // CARBUILDER_H

#ifndef CARBUILDER_H
#define CARBUILDER_H

class cModel;
typedef cModel sUnk0x48Inner;

#include "brickcreation.h"
#include "carbuilderwheel.h"
#include "carbuildercollision.h"
#include "name.h"
#include "objectlist.h"
#include "unk554470.h"

class cLegoBrickObject;
class cLegoUniqueBlocks;
class cGeneralStatic;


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

// sBrickCreationInfo / sBrickCreationWrapper: brickcreation.h.

// One rotation of a brick in cLegoUniqueBlocks (the 0x28-byte records at sUniqueBrick::m_variants): the
// model and the model's bounding box and offset (seen through the car builder only).
// SIZE 0x28
struct sUniqueBrickRot {
	sUnk0x48Inner* m_model; // 0x00
	Vector m_min;            // 0x04
	Vector m_max;            // 0x10
	Vector m_offset;         // 0x1c
};

// How a brick fits at a grid cell (CheckBrickCollision, FindBestGridPos). UNSURE-NAME: names from behaviour.
enum eBrickFit {
	eBrickFit_OutOfBounds = 0, // outside the grid (FindBestGridPos: nothing fits)
	eBrickFit_Blocked = 1,     // overlaps a filled voxel
	eBrickFit_AboveGrid = 2,   // fits, but sticks out of the top of the grid
	eBrickFit_Unsupported = 3, // fits, but no pin holds it
	eBrickFit_Supported = 4    // fits on a pin
};

// Controller state passed to Update.
struct sBrickInput {
	int m_unk0x00;          // 0x00
	unsigned int m_buttons; // 0x04 0x120 = rotate one way, 0x90 = the other
	int m_unk0x08;          // 0x08
	unsigned int m_dpad;    // 0x0c bits 1/2 = x -1/+1, 4/8 = z -1/+1
};

// Chassis lookup, a member object of the game state (0x554470 + 0x6c); the name is a guess.
// Hot state of the game that the builder reads (the object at 0x554470): cSecondaryManager (unk554470.h).

// The description of a car builder (built by cCarBuilderManager::Initialise): the common head,
// then the world mask, the origin and two cell sizes.
// The head is the base as in PS2 sInitAmbientLight (DWARF); PS2 has no cBrickManager ctor (inlined), so its sInit name is
// unknown (op141).
// SIZE 0x4c
struct sCarBuilderDesc : public sInitCObject {
	sCarBuilderDesc(const sInitCObject& p_head, unsigned int p_worlds, const Vector& p_origin, const sBrickCell& p_dims, const sBrickCell& p_cell)
		: sInitCObject(p_head), m_worlds(p_worlds), m_origin(p_origin), m_dims(p_dims), m_cell(p_cell)
	{
	}

	unsigned int m_worlds;    // 0x34
	Vector m_origin;           // 0x38
	sBrickCell m_dims;        // 0x44 size of the voxel grid
	sBrickCell m_cell;        // 0x48 size of the origin cell
};

// match-only (I2): a grid cell copied with an inline copy constructor (the original's cBrickManager constructor counts these two copies as
// inline call sites: with them the brick records of m_saved are built through the vector constructor iterator).
// SIZE 0x04 (sBrickCell is 4: three bytes and a pad, copied as a dword)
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
	cBrickManager(sCarBuilderDesc* p_desc)
		: cObject(tGeneral, p_desc, 0), m_cellSize(0.4f), m_cellHeight(0.16f), m_worlds(p_desc->m_worlds),
		  m_hasCar(0), m_origin(p_desc->m_origin), m_originCell(p_desc->m_cell),
		  m_dims(p_desc->m_dims)
	{
	}
	virtual ~cBrickManager();                    // 0x467db0 (scalar deleting), carbuilderscreen.cpp
	// FUNCTION: LEGORACERS2 0x467da0
	virtual int GetObjectSize() { return sizeof(*this); } // VTable0x50

	void InitialiseObject();                  // 0x4011b0 slot 4: create the bricks
	void ShutDownObject();                  // 0x401420 slot 7: destroy the bricks

	void Update(float p_time, sBrickInput& p_input);
	int ChangeBrickToNewUniqueBlock(int p_brick, int p_rot);
	int ActivateANewBrick(int p_brick, int p_rot);
	void DeselectCurrentBrick();
	int DeactivateCurrentBrick();
	void CycleThruActiveBricks(int p_step);
	void PositionSelectedBrick(const Vector* p_pos, int p_offset);
	void MoveSelectedBrick(int p_dx, int p_dy, int p_dz);
	void RotateSelectedBrick(int p_step);
	void ClearBrickManager();
	int GetCurrentChassisSeatPos(Vector& p_out, int p_absolute);
	int GetCurrentBrickUniqueID();
	void InitialiseGrid();
	void ClearGrid();
	void ShutDownGrid();
	int PlaceCurrentBrick();
	void RemoveCurrentBrick();
	void PositionCurrentBrickInBestPos(const Vector& p_pos, int p_flag);
	void FlagCoveredBricks(int p_brick, int p_rot, const sBrickCell& p_cell, int p_add);
	int BricksCoincideInXZ(int p_brickA, int p_rotA, const sBrickCell& p_cellA, int p_brickB, int p_rotB, const sBrickCell& p_cellB);
	// PS2 cBrickManager::sBrickBounds: cell box of a placed brick (member names ours)
	struct sBrickBounds {
		int m_minX, m_minY, m_minZ;
		int m_maxX, m_maxY, m_maxZ;
	};
	void GetBrickBounds(int p_brick, int p_rot, const sBrickCell& p_cell, sBrickBounds& p_out);
	void GetGridPosFromWorldPos(const Vector& p_pos, sBrickCell& p_cell);
	void GetWorldPosFromGridPos(Vector& p_pos, const sBrickCell& p_cell);
	void AddBrickToGrid(int p_brick, int p_rot, const sBrickCell& p_cell);
	void RemoveBrickFromGrid(int p_brick, int p_rot, const sBrickCell& p_cell);
	int CheckBrickCollision(int p_brick, int p_rot, const sBrickCell& p_cell);
	int FindBestGridPos(int p_brick, int p_rot, sBrickCell& p_cell, int p_unk);
	int CheckBrickPins(int p_brick, int p_rot, const sBrickCell& p_cell);
	void StoreOutCarCreationData(int p_save);
	void CalcCarBounds(sBrickCreationWrapper* p_car);
	void CreateEscapeList();
	// PS2 cBrickManager::LoadInCarCreationData(const sFileName&, sBrickCreationWrapper*): reads one car file
	// (0x2f4 bytes); called by the secondaries (gameflow.cpp) and the game manager.
	static void LoadInCarCreationData(const sFileName& p_file, sBrickCreationWrapper* p_data);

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
	cGeneralStatic* m_pegs[9][4];              // 0x108 the 36 "peg" bricks of the base plate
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
	int GetCurrentChassisUniqueID(); // absent from PS2 function list (no PC body; return type assumed)
};

struct sBrickFileList;
extern sFileName g_uniqueBricksGeneric;
extern sBrickFileList UniqueBrickNamesWorldSpecific;

#endif // CARBUILDER_H

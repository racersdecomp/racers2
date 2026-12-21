#ifndef BRICKCREATION_H
#define BRICKCREATION_H

#include "Engine/Core/maths.h"

// A car saved by the car builder ("Game Data\Car Builder\saved.ccd", 0x2f4 bytes) - also the
// working copy kept in cBrickManager::m_saved, the Game Manager's 40 garage cars (0xa7c) and the
// Bricks of each racer's set-up record (0x8138 + 0x20). PS2 sBrickCreationWrapper / sBrickCreationInfo
// (ps2_types: same layout).
// SIZE 0x14
struct sBrickCreationInfo {
	// The shared empty constructor (inline; the original's cBrickManager constructor, expanded in
	// cCarBuilderManager::Initialise, builds m_saved.m_bricks with the vector constructor iterator and it).
	// FUNCTION: LEGORACERS2 0x409190 FOLDED
	sBrickCreationInfo() {}

	Vector Position;    // 0x00 position relative to the first brick
	int UniqueID;    // 0x0c brick id
	int UniqueRotation;      // 0x10 rotation, 0-3
};

// SIZE 0x2f4
struct sBrickCreationWrapper {
	sBrickCreationInfo* GetLastBrick() { return &BrickData[ActiveBricks - 1]; } // op63: was a file-local copy in Brick Builder.cpp. UNSURE-NAME
	// Copy: implicit (PS2 has operator=; the four PC copy sites 0x467f80, 0x468350 x2, 0x4238e0 are all `mov ecx,0xbd; rep movsd`).
	// PS2 sBrickCreationWrapper::sBrickCreationWrapper() (Game Control.cpp): a user-declared default ctor.
	// FUNCTION: LEGORACERS2 0x409190 FOLDED
	sBrickCreationWrapper() {}

	int ActiveBricks;               // 0x00 number of bricks
	int VersionNumber;              // 0x04 0x13
	int ChassisIndex;              // 0x08 result of GetChassisIndexFromChassisName on the first brick's model
	Vector CarMinBound;                // 0x0c bounding box
	Vector CarMaxBound;                // 0x18
	sBrickCreationInfo BrickData[0x24]; // 0x24
};

#endif // BRICKCREATION_H

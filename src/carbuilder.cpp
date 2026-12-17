#include "speedconv.h"
#include "carbuilder.h"

#include "file.h"
#include "maths.h"
#include "carbuilderwheel.h"
#include "memmanager.h"
#include "objflags.h"

// ci-ui merge: views of other units forward inline to the real classes.
#include "carbuilderscreen.h"
#include "gamestatics.h"
#include "gameflow.h"
#include "model.h"
#include "modelinstance.h"
#include "soundmanager.h"
#include "legocar.h"




// 0x401000 / 0x401010: dynamic initialiser of this unit's copy of DOUBLE_PI (maths.h).

// Unit constants (loaded, not folded, so they need to be real objects).

// 0x52f2d0 (1.0) and 0x52f2d4 (-1.0): the shared engine pool, engineconsts.h (not annotated).

// 0x401050 / 0x401060: dynamic initialiser of NoName.

// 0x401070 / 0x401080

// 0x4010a0 / 0x4010b0

// 0x4010d0 / 0x4010e0
// GLOBAL: LEGORACERS2 0x5537e8
sFileName g_uniqueBricksGeneric = sFileName("game data\\objects\\bricks\\UniqueBricksGeneric.txt");

// The empty name many units pass (4 bytes, after the file name above).
// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x553888
extern "C" {
char g_emptyName[4];
}

// 0x4010f0 / 0x401100
// GLOBAL: LEGORACERS2 0x553140
sBrickFileList UniqueBrickNamesWorldSpecific;

// 0x401150 / 0x401160
// GLOBAL: LEGORACERS2 0x5533c0
sSpecialBrickFileList UniqueBrickNamesWorldSpecificSpecial;

// Swaps x and z of a cell for an odd rotation.
inline void RotateCell(sBCDGridVector* p_out, const sBCDGridVector* p_in, int p_rot)
{
	if (p_rot & 1) {
		p_out->m_x = p_in->m_z;
		p_out->m_y = p_in->m_y;
		p_out->m_z = p_in->m_x;
	} else {
		*p_out = *p_in;
	}
}

// FloatToInt: maths.h.

inline char ToCellCoord(float p_v, float p_inv)
{
	return (char) FloatToInt(p_v * p_inv);
}

// The footprint scratch map of the collision test (14 x 30 bytes).
// GLOBAL: LEGORACERS2 0x553640
unsigned char XZGridFlags[0x1a4];

// The 36 "peg" objects are plain static objects with the wheel models (legocar.cpp).

// WheelData: carbuilderentry.h (sCarBuilderEntry[41], the same 0x28-byte layout)

// A rotation from a vector part and w.

// Creates the bricks and pegs of the builder.
// FUNCTION: LEGORACERS2 0x4011b0
void cBrickManager::InitialiseObject()
{
	m_uniqueBricks = FUN_inline_SecondaryManager()->m_pUniqueBlocksManager;
	for (int i = 0; i < 5; i++) {
		if (m_worlds & (1 << i)) {
			m_uniqueBricks->SetWorldMask(i, g_uniqueBricksGeneric, *(&(&UniqueBrickNamesWorldSpecific.m_sandy)[i]), sFileName(g_emptyName));
		}
	}

	m_numActive = 0;
	m_numBricks = 0;
	m_current = -1;
	m_currentBrick = 0;
	m_held = -1;
	m_heldBrick = 0;
	m_bricks = (cLegoBrickObject**) cMemorySystem::GetMemorySys()->GetMemory(0x90, "lego brick array in brickmanager");
	m_unk0x1a4 = 0;
	int n = 0x24;
	do {
		m_bricks[m_numBricks] = cLegoBrickUtils::CreateALegoBrick();
		n--;
		m_numBricks++;
	} while (n != 0);

	sInitGeneralStatic desc(sInitCObject(cObjectControl(1, 1, 1, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_emptyName)),
		sPlacementDesc(Vector(0.0f, 0.0f, 0.0f), Quaternion(Vector(0.0f, 0.0f, 0.0f), 1.0f), 0.0f, 0.0f, 0));
	for (int wheel = 0; wheel < 9; wheel++) {
		AsFileName(desc.m_model) = gLegoWheelModelFileNames[wheel];
		for (int corner = 0; corner < 4; corner++) {
			cGeneralStatic* object = new cGeneralStatic(9, &desc);
			m_pegs[wheel][corner] = object;
			object->InitialiseObject();
			m_pegs[wheel][corner]->GetControl().SetNoAutoDelete(1);
		}
	}

	InitialiseGrid();
	cObject::InitialiseObject();
}

// FUNCTION: LEGORACERS2 0x401420
void cBrickManager::ShutDownObject()
{
	cObject::ShutDownObject();
	ShutDownGrid();
	for (int i = 8; i >= 0; i--) {
		for (int j = 3; j >= 0; j--) {
			m_pegs[i][j]->ShutDownObject();
			delete m_pegs[i][j];
		}
	}

	int k = 0x23;
	do {
		DestroyALegoBrick(m_bricks[k]);
		k--;
	} while (k >= 0);

	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	mm->FreeMemory(m_bricks);
}

// Snaps a cell to the best grid position for a brick and returns that position in world space
// (the inline's arguments are evaluated before the call's pushes: INLINE-ARG-PREEVAL).
static inline int FindFitAndPos(cBrickManager* p_mgr, int p_brick, int p_rot, sBCDGridVector* p_cell, int p_flag, Vector* p_pos)
{
	int fit = p_mgr->FindBestGridPos(p_brick, p_rot, *p_cell, p_flag);
	p_mgr->GetWorldPosFromGridPos(*p_pos, *p_cell);
	return fit;
}

// Per-axis difference of two grid cells.
static inline void CellDelta(const sBCDGridVector& p_a, const sBCDGridVector& p_b, int& p_x, int& p_y, int& p_z)
{
	p_x = p_a.m_x - p_b.m_x;
	p_y = p_a.m_y - p_b.m_y;
	p_z = p_a.m_z - p_b.m_z;
}

// Moves or rotates the brick being held by one step according to the controller.
// FUNCTION: LEGORACERS2 0x401490
void cBrickManager::Update(float p_time, sEdgeControlData& p_input)
{
	if (m_current < 0 || m_current == m_held) {
		return;
	}

	int dx = 0;
	int dz = 0;
	int rot = 0;
	unsigned int dpad = p_input.EdgeAxesBits;
	if (dpad != 0) {
		if (dpad & 1) {
			dz = -1;
		}
		else if (dpad & 2) {
			dz = 1;
		}

		if (dpad & 4) {
			dx = -1;
		}
		else if (dpad & 8) {
			dx = 1;
		}
	}
	else if (p_input.m_pressed & 0x120) {
		rot = 1;
	}
	else if (p_input.m_pressed & 0x90) {
		rot = 3;
	}

	if ((rot | dz | dx) == 0) {
		return;
	}

	sBCDGridVector cur = m_cells[m_current];
	sBCDGridVector cand = cur;
	if ((dz | dx) != 0) {
		int x = cand.m_x + dx;
		int z = cand.m_z + dz;
		if (x >= 0 && z >= 0 && x < m_dims.m_x && z < m_dims.m_z) {
			cand.m_x = (unsigned char) x;
			cand.m_z = (unsigned char) z;
		}
	}

	int turned = m_currentBrick->m_rotation + rot;
	if (turned >= 4) {
		turned -= 4;
	}

	int result = 2;
	int kind = m_currentBrick->m_brickId;
	if (FindBestGridPos(kind, turned, cand, 0) >= eBrickFit_AboveGrid) {
		// the requested step becomes the step actually taken (one variable per meaning, A3)
		int dy;
		CellDelta(cand, cur, dx, dy, dz);
		MoveSelectedBrick(dx, dy, dz);
		if (rot != 0) {
			result = 1;
			RotateSelectedBrick(rot);
		}

		if ((dz | dx) != 0) {
			result = 3;
		}

		if ((rot | dz | dx) != 0) {
			sBCDGridVector placed = cand;
			Vector pos;
			int placedFit = FindFitAndPos(this, m_currentBrick->m_brickId, m_currentBrick->m_rotation, &placed, 1, &pos);
			m_currentBrick->SetNewWireframeEffectPos(*(m_currentBrick->GetPos()), pos, placedFit == eBrickFit_Supported);
		}

		if (result == -1) {
			return;
		}
	}

	cSoundVoice* sound = FUN_inline_SecondaryManager()->m_pSounds[result];
	if (sound) {
		sound->StartSound();
	}
}

// FUNCTION: LEGORACERS2 0x4016c0
int cBrickManager::ChangeBrickToNewUniqueBlock(int p_brick, int p_rot)
{
	if (p_brick >= m_uniqueBricks->m_numModels) {
		return 0;
	}

	if (m_uniqueBricks->IsBlockActive(p_brick) == 0) {
		return 0;
	}

	cLegoBrickObject* brick = m_currentBrick;
	cModel* model = m_uniqueBricks->GetUniqueModel(p_brick, p_rot);
	if (brick == m_heldBrick) {
		if (m_uniqueBricks->m_bricks[p_brick].m_category != 0) {
			return 0;
		}
	} else if (m_uniqueBricks->m_bricks[p_brick].m_category == 0) {
		return 0;
	}

	brick->ChangeBrickModel(p_brick, p_rot, model);
	Vector* offset = &brick->m_offset;
	Vector undo = *offset;
	undo *= -1.0f;
	brick->MoveThisBrick(undo);
	undo = m_uniqueBricks->m_bricks[p_brick].m_variants[p_rot].m_offset;
	brick->MoveThisBrick(undo);
	*offset = undo;
	return 1;
}

// Takes the next free brick object and shows brick p_brick on it (rotation p_rot). When the brick
// is a chassis (category 0) the pegs under it are moved into place. Then looks for the next brick
// that can be placed (at most 0x65 tries).
// FUNCTION: LEGORACERS2 0x401830
int cBrickManager::ActivateANewBrick(int p_brick, int p_rot)
{
	int i = 0;
	cLegoBrickObject** bricks = m_bricks;
	for (; i < m_numBricks; i++, bricks++) {
		if (!((*bricks)->m_state & 0x10)) {
			goto found;
		}
	}
	return 0;

found:
	if (m_current > -1) {
		m_currentBrick->DeselectBrick();
	}
	m_current = i;
	m_currentBrick = m_bricks[i];
	m_currentBrick->Activate();

	if (m_uniqueBricks->m_bricks[p_brick].m_category == 0) {
		m_held = m_current;
		m_heldBrick = m_currentBrick;
		tBrickType category;
		sFileName name = *m_uniqueBricks->GetName(p_brick, category);
		int chassis = gTheGameManager.m_pSecondaryManager->m_pCarBuilder->GetChassisIndexFromChassisName(name);
		sCarBuilderEntry* info = WheelData + chassis;
		Vector base = m_uniqueBricks->m_bricks[p_brick].m_variants[p_rot].m_offset;

		for (int row = 0; row < 9; row++) {
			for (int corner = 0; corner < 4; corner++) {
				m_pegs[row][corner]->GetControl().SetRenderSleep(1);
			}
		}

		if (info->m_type <= 8) {
			Quaternion flipped(Vector(0.0f, 1.0f, 0.0f), 0.0f);
			Quaternion identity(Vector(0.0f, 0.0f, 0.0f), 1.0f);
			for (int j = 0; j < 4; j++) {
				Vector pos;
				if (info->m_type >= 2 && info->m_type <= 8) {
					switch (j) {
					case 0:
						pos.m_x = info->m_b.m_x + info->m_a.m_x;
						pos.m_z = info->m_b.m_z + info->m_a.m_z;
						break;
					case 2:
						pos.m_x = info->m_b.m_x + info->m_a.m_x;
						pos.m_z = info->m_a.m_z - info->m_b.m_z;
						break;
					case 3:
						pos.m_x = info->m_a.m_x - info->m_b.m_x;
						pos.m_z = info->m_a.m_z - info->m_b.m_z;
						break;
					default:
						pos.m_x = info->m_a.m_x - info->m_b.m_x;
						pos.m_z = info->m_b.m_z + info->m_a.m_z;
						break;
					}
				}
				else {
					switch (j) {
					case 1:
						pos.m_x = info->m_b.m_x + info->m_a.m_x;
						pos.m_z = info->m_b.m_z + info->m_a.m_z;
						break;
					case 2:
						pos.m_x = info->m_a.m_x - info->m_b.m_x;
						pos.m_z = info->m_a.m_z - info->m_b.m_z;
						break;
					case 3:
						pos.m_x = info->m_b.m_x + info->m_a.m_x;
						pos.m_z = info->m_a.m_z - info->m_b.m_z;
						break;
					default:
						pos.m_x = info->m_a.m_x - info->m_b.m_x;
						pos.m_z = info->m_b.m_z + info->m_a.m_z;
						break;
					}
				}

				pos.m_y = info->m_a.m_y;
				pos += m_origin;
				pos.m_x = base.m_x + pos.m_x;
				pos.m_y = base.m_y + pos.m_y;
				pos.m_z = base.m_z + pos.m_z;
				cGeneralStatic* peg = m_pegs[info->m_type][j];
				peg->SetPos(pos);
				if (j & 1) {
					peg->SetRot(identity);
				}
				else {
					peg->SetRot(flipped);
				}
				peg->GetControl().SetRenderSleep(0);
			}
		}
	}

	int tries = 0;
	while (1) {
		if (ChangeBrickToNewUniqueBlock(p_brick, p_rot) != 0) {
			break;
		}
		p_brick++;
		tries++;
		if (p_brick >= m_uniqueBricks->m_numModels) {
			p_brick = 0;
		}
		if (tries > 0x64) {
			break;
		}
	}

	m_numActive++;
	return 1;
}

// FUNCTION: LEGORACERS2 0x401b80
void cBrickManager::DeselectCurrentBrick()
{
	if (m_current >= 0) {
		if (m_current != m_held) {
			m_currentBrick->EndFadingWireframeEffect();
		}

		m_currentBrick->DeselectBrick();
		m_current = -1;
		m_currentBrick = 0;
	}
}

// FUNCTION: LEGORACERS2 0x401bd0
int cBrickManager::DeactivateCurrentBrick()
{
	int cur = m_current;
	if (cur < 0) {
		return 0;
	}

	if (cur == m_held || (m_currentBrick->EndFadingWireframeEffect(), cur == m_held)) {
		if (m_numActive != 1) {
			return 0;
		}

		m_held = -1;
		m_heldBrick = 0;
		for (int i = 0; i < 9; i++) {
			for (int j = 0; j < 4; j++) {
				m_pegs[i][j]->GetControl().SetRenderSleep(1);
			}
		}
	}

	m_bricks[cur]->Deactivate();
	m_numActive--;
	if (m_numActive == 0) {
		m_current = -1;
		m_currentBrick = 0;
		return 1;
	}

	CycleThruActiveBricks(-1);
	return 1;
}

// FUNCTION: LEGORACERS2 0x401cb0
void cBrickManager::CycleThruActiveBricks(int p_step)
{
	if (m_numActive == 0) {
		return;
	}

	int cur = m_current;
	if (cur > -1) {
		m_currentBrick->DeselectBrick();
		if (cur != m_held) {
			m_currentBrick->EndFadingWireframeEffect();
		}
	}

	int count = m_numBricks;
	cLegoBrickObject** bricks = m_bricks;
	do {
		cur += p_step;
		if (cur >= count) {
			cur = 0;
		} else if (cur < 0) {
			cur = count - 1;
		}

		m_currentBrick = bricks[cur];
	} while (!(m_currentBrick->m_state & 0x10) || m_currentBrick->m_coverCount > 0);

	m_current = cur;
	if (m_uniqueBricks->m_bricks[m_currentBrick->m_brickId].m_category == 0) {
		m_held = cur;
		m_heldBrick = m_currentBrick;
	}
	else {
		Vector pos = *m_currentBrick->GetPos();
		m_currentBrick->StartFadingWireframeEffect(pos, pos, 1);
	}

	m_currentBrick->SelectBrick();
}

// FUNCTION: LEGORACERS2 0x401db0
void cBrickManager::PositionSelectedBrick(const Vector* p_pos, int p_offset)
{
	if (m_current >= 0) {
		m_currentBrick->PositionThisBrick(p_pos);
		if (p_offset) {
			m_currentBrick->MoveThisBrick(m_currentBrick->m_offset);
		}

		GetGridPosFromWorldPos(*p_pos, m_cells[m_current]);
	}
}

// FUNCTION: LEGORACERS2 0x401e00
void cBrickManager::MoveSelectedBrick(int p_dx, int p_dy, int p_dz)
{
	if (m_current >= 0 && m_current != m_held) {
		Vector delta;
		delta.m_x = p_dx * m_cellSize;
		delta.m_y = p_dy * m_cellHeight;
		delta.m_z = p_dz * m_cellSize;
		m_currentBrick->MoveThisBrick(delta);
		int y = m_cells[m_current].m_y + p_dy;
		int z = m_cells[m_current].m_z + p_dz;
		m_cells[m_current].m_x += p_dx;
		m_cells[m_current].m_y = y;
		m_cells[m_current].m_z = z;
	}
}

// FUNCTION: LEGORACERS2 0x401e90
void cBrickManager::RotateSelectedBrick(int p_step)
{
	if (m_current >= 0 && m_current != m_held) {
		cLegoBrickObject* brick = m_currentBrick;
		int id = brick->m_brickId;
		int rot = brick->m_rotation + p_step;
		if (rot < 0) {
			rot += 4;
		}

		if (rot > 3) {
			rot -= 4;
		}

		ChangeBrickToNewUniqueBlock(id, rot);
	}
}

// FUNCTION: LEGORACERS2 0x401ee0
void cBrickManager::ClearBrickManager()
{
	int i;
	int j;
	for (i = 0; i < 0x24; i++) {
		if (m_bricks[i]->m_state & 0x10) {
			m_bricks[i]->Deactivate();
			m_numActive--;
		}
	}

	for (i = 0; i < 9; i++) {
		for (j = 0; j < 4; j++) {
			m_pegs[i][j]->GetControl().SetRenderSleep(1);
		}
	}

	ClearGrid();
	m_current = -1;
	m_currentBrick = 0;
	m_held = -1;
	m_heldBrick = 0;
	m_hasCar = 0;
}

// FUNCTION: LEGORACERS2 0x401f80
int cBrickManager::GetCurrentChassisSeatPos(Vector& p_out, int p_absolute)
{
	int id;
	int rot;
	if (m_hasCar != 0) {
		id = m_car[m_carCount - 1]->m_brickId;
		rot = m_car[m_carCount - 1]->m_rotation;
	} else {
		if (m_held < 0) {
			return 0;
		}

		id = m_heldBrick->m_brickId;
		rot = m_heldBrick->m_rotation;
	}

	int result = m_uniqueBricks->FindSeatPosition(id, rot, p_out, 0);
	if (p_absolute != 0 && result != 0) {
		Vector* offset = &m_uniqueBricks->m_bricks[id].m_variants[rot].m_offset;
		Vector seatOffset = *offset;
		p_out += seatOffset;
	}

	return result;
}

// FUNCTION: LEGORACERS2 0x402050
int cBrickManager::GetCurrentBrickUniqueID()
{
	if (m_current < 0) {
		return -1;
	}

	return m_currentBrick->m_brickId;
}

// FUNCTION: LEGORACERS2 0x402070
void cBrickManager::InitialiseGrid()
{
	m_voxelCount = m_dims.m_z * m_dims.m_y * m_dims.m_x;
	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	m_voxels = (unsigned char*) mm->GetMemory(m_voxelCount, "Voxel array for brick builder collision");
	ClearGrid();
}

// FUNCTION: LEGORACERS2 0x4020c0
void cBrickManager::ClearGrid()
{
	unsigned char* voxel = m_voxels;
	for (int i = 0; i < m_voxelCount; i++, voxel++) {
		*voxel = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4020f0
void cBrickManager::ShutDownGrid()
{
	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	mm->FreeMemory(m_voxels);
}

// FUNCTION: LEGORACERS2 0x402110
int cBrickManager::PlaceCurrentBrick()
{
	if (m_current < 0) {
		return 0;
	}

	int brick = m_currentBrick->m_brickId;
	int rot = m_currentBrick->m_rotation;
	sBCDGridVector cell = m_cells[m_current];
	if (m_current != m_held) {
		if (FindBestGridPos(brick, rot, cell, 1) != eBrickFit_Supported) {
			return 0;
		}

		m_cells[m_current] = cell;
		Vector pos;
		GetWorldPosFromGridPos(pos, cell);
		PositionCurrentBrickInBestPos(pos, 1);
		m_currentBrick->EndFadingWireframeEffect();
	}

	AddBrickToGrid(brick, rot, cell);
	FlagCoveredBricks(brick, rot, cell, 1);
	return 1;
}

// FUNCTION: LEGORACERS2 0x4021d0
void cBrickManager::RemoveCurrentBrick()
{
	if (m_current >= 0) {
		int brick = m_currentBrick->m_brickId;
		int rot = m_currentBrick->m_rotation;
		sBCDGridVector cell = m_cells[m_current];
		RemoveBrickFromGrid(brick, rot, cell);
		FlagCoveredBricks(brick, rot, cell, 0);
	}
}

// FUNCTION: LEGORACERS2 0x402220
void cBrickManager::PositionCurrentBrickInBestPos(const Vector& p_pos, int p_flag)
{
	if (m_current >= 0) {
		Vector pos;
		if (m_current == m_held) {
			pos = p_pos;
		} else {
			sBCDGridVector cell;
			GetGridPosFromWorldPos(p_pos, cell);
			FindBestGridPos(m_currentBrick->m_brickId, m_currentBrick->m_rotation, cell, p_flag);
			GetWorldPosFromGridPos(pos, cell);
		}

		PositionSelectedBrick(&pos, 1);
		if (m_currentBrick != m_heldBrick) {
			sBCDGridVector cell;
			GetGridPosFromWorldPos(p_pos, cell);
			int rot = m_currentBrick->m_rotation;
			int brick = m_currentBrick->m_brickId;
			int result = FindBestGridPos(brick, rot, cell, 1);
			Vector target;
			GetWorldPosFromGridPos(target, cell);
			m_currentBrick->StartFadingWireframeEffect(*(m_currentBrick->GetPos()), target, result == eBrickFit_Supported);
		}
	}
}

// FUNCTION: LEGORACERS2 0x402350
void cBrickManager::FlagCoveredBricks(int p_brick, int p_rot, const sBCDGridVector& p_cell, int p_add)
{
	int step = (p_add != 0) ? 1 : -1;
	sBrickBounds box;
	GetBrickBounds(p_brick, p_rot, p_cell, box);
	cLegoBrickObject** bricks = m_bricks;
	int i = 0;
	if (i < m_numBricks) {
		sBCDGridVector* cell = m_cells;
		do {
			if (i != m_current) {
				cLegoBrickObject* other = *bricks;
				if (other->m_state & 0x10) {
					int id;
					id = other->m_brickId;
					int rot = other->m_rotation;
					sBrickBounds box2;
					GetBrickBounds(id, rot, *cell, box2);
					if (box2.m_minX <= box.m_maxX && box2.m_maxX >= box.m_minX && box2.m_minZ <= box.m_maxZ && box2.m_maxZ >= box.m_minZ) {
						if (BricksCoincideInXZ(p_brick, p_rot, p_cell, id, rot, *cell) != 0) {
							other->m_coverCount += step;
						}
					}
				}
			}

			i++;
			cell++;
			bricks++;
		} while (i < m_numBricks);
	}
}

// FUNCTION: LEGORACERS2 0x402470
int cBrickManager::BricksCoincideInXZ(int p_brickA, int p_rotA, const sBCDGridVector& p_cellA, int p_brickB, int p_rotB, const sBCDGridVector& p_cellB)
{
	cBrickCollisionData* collision = m_uniqueBricks->m_collision;
	memset(XZGridFlags, 0, sizeof(XZGridFlags));

	sBrickBounds box;
	GetBrickBounds(p_brickA, p_rotA, p_cellA, box);
	sBCDGridVector size;
	size.m_x = (char) box.m_maxX - (char) box.m_minX + 1;
	size.m_y = (char) box.m_maxY - (char) box.m_minY + 1;
	size.m_z = (char) box.m_maxZ - (char) box.m_minZ + 1;
	sBCDGridVector cell;
	for (cell.m_y = 0; cell.m_y < size.m_y; cell.m_y++) {
		for (cell.m_z = 0; cell.m_z < size.m_z; cell.m_z++) {
			for (cell.m_x = 0; cell.m_x < size.m_x; cell.m_x++) {
				if (collision->GetVoxelFlags(p_brickA, p_rotA, cell) != 0) {
					XZGridFlags[(cell.m_z + box.m_minZ) * 14 + box.m_minX + cell.m_x] = 1;
				}
			}
		}
	}

	GetBrickBounds(p_brickB, p_rotB, p_cellB, box);
	size.m_x = (char) box.m_maxX - (char) box.m_minX + 1;
	size.m_y = (char) box.m_maxY - (char) box.m_minY + 1;
	size.m_z = (char) box.m_maxZ - (char) box.m_minZ + 1;
	for (cell.m_y = 0; cell.m_y < size.m_y; cell.m_y++) {
		for (cell.m_z = 0; cell.m_z < size.m_z; cell.m_z++) {
			for (cell.m_x = 0; cell.m_x < size.m_x; cell.m_x++) {
				if (collision->GetVoxelFlags(p_brickB, p_rotB, cell) != 0 && XZGridFlags[(cell.m_z + box.m_minZ) * 14 + box.m_minX + cell.m_x] != 0) {
					return 1;
				}
			}
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x402680
void cBrickManager::GetBrickBounds(int p_brick, int p_rot, const sBCDGridVector& p_cell, sBrickBounds& p_out)
{
	sBrickCollisionHeader* header = m_uniqueBricks->m_collision->m_headers[p_brick];
	sBCDGridVector origin;
	RotateCell(&origin, &header->m_origin, p_rot);
	sBCDGridVector size;
	RotateCell(&size, &header->m_size, p_rot);
	p_out.m_minX = p_cell.m_x - origin.m_x;
	p_out.m_minY = p_cell.m_y - origin.m_y;
	p_out.m_minZ = p_cell.m_z - origin.m_z;
	p_out.m_maxX = (size.m_x - 1) + p_out.m_minX;
	p_out.m_maxY = (size.m_y - 1) + p_out.m_minY;
	p_out.m_maxZ = (size.m_z - 1) + p_out.m_minZ;
}

// FUNCTION: LEGORACERS2 0x402770
void cBrickManager::GetGridPosFromWorldPos(const Vector& p_pos, sBCDGridVector& p_cell)
{
	Vector rel = p_pos;
	rel -= m_origin;
	float invx = 1.0f / m_cellSize;
	float invy = 1.0f / m_cellHeight;
	char x = ToCellCoord(rel.m_x, invx);
	char y = ToCellCoord(rel.m_y, invy);
	char z = ToCellCoord(rel.m_z, invx);
	p_cell.m_x = m_originCell.m_x + x;
	p_cell.m_y = m_originCell.m_y + y;
	p_cell.m_z = m_originCell.m_z + z;
}

// FUNCTION: LEGORACERS2 0x402820
void cBrickManager::GetWorldPosFromGridPos(Vector& p_pos, const sBCDGridVector& p_cell)
{
	int dx = p_cell.m_x - m_originCell.m_x;
	int dy = p_cell.m_y - m_originCell.m_y;
	int dz = p_cell.m_z - m_originCell.m_z;
	p_pos = m_origin;
	p_pos.m_x = (float) dx * m_cellSize + p_pos.m_x;
	p_pos.m_y = (float) dy * m_cellHeight + p_pos.m_y;
	p_pos.m_z = (float) dz * m_cellSize + p_pos.m_z;
}

// FUNCTION: LEGORACERS2 0x4028b0
void cBrickManager::AddBrickToGrid(int p_brick, int p_rot, const sBCDGridVector& p_cell)
{
	sBrickBounds box;
	GetBrickBounds(p_brick, p_rot, p_cell, box);
	sBCDGridVector size;
	size.m_x = (char) box.m_maxX - (char) box.m_minX + 1;
	size.m_y = (char) box.m_maxY - (char) box.m_minY + 1;
	size.m_z = (char) box.m_maxZ - (char) box.m_minZ + 1;
	cBrickCollisionData* collision = m_uniqueBricks->m_collision;
	unsigned char* voxel = m_voxels + ((m_dims.m_z * box.m_minY + box.m_minZ) * m_dims.m_x) + box.m_minX;
	sBCDGridVector cell;
	cell.m_x = 0;
	cell.m_z = 0;
	cell.m_y = 0;
	if (size.m_y > 0) {
		do {
			cell.m_z = 0;
			if (size.m_z > 0) {
				do {
					cell.m_x = 0;
					if (size.m_x > 0) {
						do {
							*voxel |= collision->GetVoxelFlags(p_brick, p_rot, cell);
							voxel++;
							cell.m_x++;
						} while (cell.m_x < size.m_x);
					}

					voxel += m_dims.m_x - size.m_x;
					cell.m_z++;
				} while (cell.m_z < size.m_z);
			}

			voxel += (m_dims.m_z - size.m_z) * m_dims.m_x;
			cell.m_y++;
		} while (cell.m_y < size.m_y);
	}
}

// FUNCTION: LEGORACERS2 0x402a10
void cBrickManager::RemoveBrickFromGrid(int p_brick, int p_rot, const sBCDGridVector& p_cell)
{
	sBrickBounds box;
	GetBrickBounds(p_brick, p_rot, p_cell, box);
	sBCDGridVector size;
	size.m_x = (char) box.m_maxX - (char) box.m_minX + 1;
	size.m_y = (char) box.m_maxY - (char) box.m_minY + 1;
	size.m_z = (char) box.m_maxZ - (char) box.m_minZ + 1;
	cBrickCollisionData* collision = m_uniqueBricks->m_collision;
	unsigned char* voxel = m_voxels + ((m_dims.m_z * box.m_minY + box.m_minZ) * m_dims.m_x) + box.m_minX;
	sBCDGridVector cell;
	cell.m_x = 0;
	cell.m_z = 0;
	cell.m_y = 0;
	if (size.m_y > 0) {
		do {
			cell.m_z = 0;
			if (size.m_z > 0) {
				do {
					cell.m_x = 0;
					if (size.m_x > 0) {
						do {
							if (collision->GetVoxelFlags(p_brick, p_rot, cell) != 0) {
								*voxel = 0;
							}

							voxel++;
							cell.m_x++;
						} while (cell.m_x < size.m_x);
					}

					voxel += m_dims.m_x - size.m_x;
					cell.m_z++;
				} while (cell.m_z < size.m_z);
			}

			voxel += (m_dims.m_z - size.m_z) * m_dims.m_x;
			cell.m_y++;
		} while (cell.m_y < size.m_y);
	}
}

// FUNCTION: LEGORACERS2 0x402b70
int cBrickManager::CheckBrickCollision(int p_brick, int p_rot, const sBCDGridVector& p_cell)
{
	int result = eBrickFit_Supported;
	sBrickBounds box;
	GetBrickBounds(p_brick, p_rot, p_cell, box);
	if (box.m_minX < 0 || box.m_minY < 0 || box.m_minZ < 0 || box.m_maxX >= m_dims.m_x || box.m_maxZ >= m_dims.m_z) {
		return eBrickFit_OutOfBounds;
	}

	if (box.m_maxY >= m_dims.m_y) {
		result = eBrickFit_AboveGrid;
		box.m_maxY = m_dims.m_y - 1;
	}

	sBCDGridVector size;
	size.m_x = (char) box.m_maxX - (char) box.m_minX + 1;
	size.m_y = (char) box.m_maxY - (char) box.m_minY + 1;
	size.m_z = (char) box.m_maxZ - (char) box.m_minZ + 1;
	cBrickCollisionData* collision = m_uniqueBricks->m_collision;
	unsigned char* voxel = m_voxels + ((m_dims.m_z * box.m_minY + box.m_minZ) * m_dims.m_x) + box.m_minX;
	sBCDGridVector cell;
	cell.m_x = 0;
	cell.m_z = 0;
	for (cell.m_y = 0; cell.m_y < size.m_y; cell.m_y++) {
		for (cell.m_z = 0; cell.m_z < size.m_z; cell.m_z++) {
			for (cell.m_x = 0; cell.m_x < size.m_x; cell.m_x++) {
				if (*voxel != 0) {
					if (collision->GetVoxelFlags(p_brick, p_rot, cell) != 0) {
						return eBrickFit_Blocked;
					}
				}

				voxel++;
			}

			voxel += m_dims.m_x - size.m_x;
		}

		voxel += (m_dims.m_z - size.m_z) * m_dims.m_x;
	}

	if (result == eBrickFit_Supported) {
		if (CheckBrickPins(p_brick, p_rot, p_cell) == 0) {
			result = eBrickFit_Unsupported;
		}
	}

	return result;
}

// Lowers the brick from the top of the voxel grid until it hits something; returns 0 (nothing
// fits), 2 (fits, but only at the top), 3, or 4 (fits and is supported). The cell is written back
// when p_commit is set, or when it reached the grid height.
// FUNCTION: LEGORACERS2 0x402d70
int cBrickManager::FindBestGridPos(int p_brick, int p_rot, sBCDGridVector& p_cell, int p_commit)
{
	int result = eBrickFit_OutOfBounds;
	sBrickCollisionHeader* header = m_uniqueBricks->m_collision->m_headers[p_brick];
	sBCDGridVector origin;
	if (p_rot & 1) {
		origin.m_y = header->m_origin.m_y;
	}
	else {
		origin = header->m_origin;
	}

	p_cell.m_y = m_dims.m_y + origin.m_y;
	unsigned char top = m_dims.m_y;
	sBCDGridVector cur = p_cell;
	cur.m_y--;
	int done = 0;
	while (1) {
		switch (CheckBrickCollision(p_brick, p_rot, cur)) {
		case eBrickFit_OutOfBounds:
			if (cur.m_y <= origin.m_y) {
				done = 1;
			}
			break;
		case eBrickFit_Blocked:
			if (result == eBrickFit_OutOfBounds) {
				result = eBrickFit_AboveGrid;
			}
			done = 1;
			break;
		case eBrickFit_AboveGrid:
			if (result <= eBrickFit_AboveGrid) {
				result = eBrickFit_AboveGrid;
				if (cur.m_y >= top || p_commit) {
					p_cell = cur;
				}
			}
			break;
		case eBrickFit_Unsupported:
			if (result <= eBrickFit_Unsupported) {
				result = eBrickFit_Unsupported;
				if (cur.m_y >= top || p_commit) {
					p_cell = cur;
				}
			}
			break;
		case eBrickFit_Supported:
			result = eBrickFit_Supported;
			if (cur.m_y >= top || p_commit) {
				p_cell = cur;
			}
			break;
		default:
			done = 1;
			break;
		}

		if (cur.m_y <= 0) {
			return result;
		}
		cur.m_y--;
		if (done) {
			return result;
		}
	}
}

// Counts the supported cells under the brick; returns 1 when there is at least one.
// FUNCTION: LEGORACERS2 0x402eb0
int cBrickManager::CheckBrickPins(int p_brick, int p_rot, const sBCDGridVector& p_cell)
{
	sBrickCollisionHeader* header = m_uniqueBricks->m_collision->m_headers[p_brick];
	sBrickBounds box;
	GetBrickBounds(p_brick, p_rot, p_cell, box);
	if (box.m_minY >= 0) {
		unsigned char first = 0;
		if (box.m_minY == 0) {
			first = 1;
		}
		unsigned char* voxels = m_voxels;
		cBrickCollisionData* collision = m_uniqueBricks->m_collision;
		sBCDGridVector size;
		unsigned char limit;
		if (p_rot & 1) {
			size.m_x = header->m_size.m_z;
			size.m_y = header->m_size.m_y;
			size.m_z = header->m_size.m_x;
			limit = size.m_y;
		}
		else {
			size = header->m_size;
			limit = size.m_y;
		}

		int count = 0;
		int layer = m_dims.m_z * m_dims.m_x;
		sBCDGridVector cell;
		unsigned char* column = voxels + box.m_minX + (first + box.m_minY - 1) * layer + m_dims.m_x * box.m_minZ;
		for (; cell.m_z < size.m_z; cell.m_z++) {
			for (cell.m_x = 0; cell.m_x < size.m_x; cell.m_x++) {
				unsigned char* voxel = column;
				for (cell.m_y = first; cell.m_y < limit; cell.m_y++) {
					unsigned char hit = collision->GetVoxelFlags(p_brick, p_rot, cell);
					if (hit & 1) {
						if ((hit & 4) && (*voxel & 2)) {
							count++;
						}
						break;
					}
					voxel += layer;
				}
				column++;
			}
			column += m_dims.m_x - size.m_x;
		}
		if (count > 0) {
			return 1;
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x403060
void cBrickManager::StoreOutCarCreationData(int p_save)
{
	cLegoBrickObject* last = m_car[m_carCount - 1];
	Vector first = *last->GetPos();
	m_saved.m_version = 0x13;
	m_saved.m_count = m_carCount;
	sBrickCreationInfo* saved = m_saved.m_bricks;
	for (int i = 0; i < m_carCount; i++, saved++) {
		cLegoBrickObject* brick = m_car[i];
		saved->m_pos = *brick->GetPos();
		saved->m_pos -= first;
		saved->m_brick = brick->m_brickId;
		saved->m_rot = brick->m_rotation;
	}

	tBrickType category;
	sBrickCreationInfo* lastBrick = m_saved.GetLastBrick();
	sFileName name = *m_uniqueBricks->GetName(lastBrick->m_brick, category);
	m_saved.m_chassis = gTheGameManager.m_pSecondaryManager->m_pCarBuilder->GetChassisIndexFromChassisName(name);
	CalcCarBounds(&m_saved);
	if (p_save != 0) {
		cFile file("Game Data\\Car Builder\\saved.ccd", tFileWrite, 0);
		file.Write(&m_saved, 0x2f4);
		file.CloseFile();
	}
}

// FUNCTION: LEGORACERS2 0x4031e0
void cBrickManager::CalcCarBounds(sBrickCreationWrapper* p_car)
{
	Vector lo;
	Vector hi;
	lo.m_x = 3.4028235e+38f;
	lo.m_y = 3.4028235e+38f;
	int n = p_car->m_count;
	lo.m_z = 3.4028235e+38f;
	hi.m_x = -3.4028235e+38f;
	hi.m_y = -3.4028235e+38f;
	hi.m_z = -3.4028235e+38f;
	for (int i = 0; i < n; i++) {
		sBrickCreationInfo& info = p_car->m_bricks[i]; // UNSURE-REF: reference local reproduces original order; author intent unverified
		Vector mn = m_uniqueBricks->m_bricks[info.m_brick].m_variants[info.m_rot].m_min;
		mn += info.m_pos;
		Vector mx = m_uniqueBricks->m_bricks[info.m_brick].m_variants[info.m_rot].m_max;
		mx += info.m_pos;
		if (mn.m_x < lo.m_x) {
			lo.m_x = mn.m_x;
		}

		if (mn.m_y < lo.m_y) {
			lo.m_y = mn.m_y;
		}

		if (mn.m_z < lo.m_z) {
			lo.m_z = mn.m_z;
		}

		if (mx.m_x > hi.m_x) {
			hi.m_x = mx.m_x;
		}

		if (mx.m_y > hi.m_y) {
			hi.m_y = mx.m_y;
		}

		if (mx.m_z > hi.m_z) {
			hi.m_z = mx.m_z;
		}
	}

	p_car->m_min = lo;
	p_car->m_max = hi;
}

// FUNCTION: LEGORACERS2 0x403380
void cBrickManager::LoadInCarCreationData(const sFileName& p_file, sBrickCreationWrapper* p_data)
{
	cFile file(p_file.m_name, tFileRead, 0);
	file.Read(p_data, 0x2f4, 1);
	file.CloseFile();
}

// FUNCTION: LEGORACERS2 0x4033c0
void cBrickManager::CreateEscapeList()
{
	m_carCount = m_numActive;
	for (int i = 0; i < m_carCount; i++) {
		CycleThruActiveBricks(-1);
		m_car[i] = m_currentBrick;
		RemoveCurrentBrick();
		DeactivateCurrentBrick();
	}

	m_hasCar = 1;
}


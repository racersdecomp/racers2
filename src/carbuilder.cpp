// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x52f2c0
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "speedconv.h"
#include "carbuilder.h"

#include "engineconsts.h"
#include "file.h"
#include "maths.h"
#include "carbuilderwheel.h"
#include "memmanager.h"
#include "objflags.h"

// ci-ui merge: views of other units forward inline to the real classes.
#include "carbuilderscreen.h"
#include "gamestatics.h"

// match-only: the wheel description's last placement field is stored as an INT zero. c2 gives an int 0 store the
// register that holds 0 (`mov [esp+0x54], ebp`) but emits a float 0.0f store as an immediate (res1, rule CR1);
// sPlacementDesc::m_unk0x24 stays float for its float readers elsewhere.
struct sPlacementDescCi : public sPlacementDesc {
	sPlacementDescCi(const Vector& p_pos, const Quaternion& p_rot, float p_a, float p_b, int p_c)
	{
		m_pos = p_pos;
		m_rot = p_rot;
		m_unk0x1c = p_a;
		m_unk0x20 = p_b;
		*(int*) &m_unk0x24 = p_c;
	}
};
inline int cCarBuilderChassis::GetChassisIndexFromChassisName(sFileName* p_name) { return ((cCarBuilderManager*) this)->GetChassisIndexFromChassisName((const char*) p_name); }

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
// GLOBAL: LEGORACERS2 0x553888
char g_unk0x553888[4];

// 0x4010f0 / 0x401100
// GLOBAL: LEGORACERS2 0x553140
sBrickFileList UniqueBrickNamesWorldSpecific;

// 0x401150 / 0x401160
// GLOBAL: LEGORACERS2 0x5533c0
sSpecialBrickFileList UniqueBrickNamesWorldSpecificSpecial;

// Shows a brick (cLegoBrickObject::FUN_inline_Show) through a reference to its flags.
inline void FUN_inline_ShowBrick(cLegoBrickObject* p_brick)
{
	unsigned int& flags = p_brick->m_flags;
	if ((flags & 8) != 8) {
		flags |= 8;
		if (!(flags & 8)) {
			flags |= 0x2000000;
		}
	}
}

// Swaps x and z of a cell for an odd rotation.
inline void FUN_inline_RotateCell(sBrickCell* p_out, const sBrickCell* p_in, int p_rot)
{
	if (p_rot & 1) {
		p_out->m_x = p_in->m_z;
		p_out->m_y = p_in->m_y;
		p_out->m_z = p_in->m_x;
	} else {
		*p_out = *p_in;
	}
}

// FUN_inline_FloatToInt: maths.h.

inline char FUN_inline_ToCell(float p_v, float p_inv)
{
	return (char) FUN_inline_FloatToInt(p_v * p_inv);
}

inline void FUN_inline_Negate(Vector* p_v)
{
	p_v->m_x *= -1.0f;
	p_v->m_y *= -1.0f;
	p_v->m_z *= -1.0f;
}

// The footprint scratch map of the collision test (14 x 30 bytes).
// GLOBAL: LEGORACERS2 0x553640
unsigned char g_unk0x553640[0x1a4];

// The 36 "peg" objects are plain static objects with the wheel models (legocar.cpp).
extern sFileName g_wheelModels[];

// One entry of the chassis table at 0x570e08 (0x28 bytes, indexed by the chassis id that
// GetChassisIndexFromChassisName returns): where the four pegs under a chassis are. The names are guesses.
struct sChassisInfo {
	int m_row;         // 0x00 which row of m_pegs belongs to the chassis (more than 8: none)
	float m_unk0x04;   // 0x04
	float m_unk0x08;   // 0x08
	float m_unk0x0c;   // 0x0c
	float m_unk0x10;   // 0x10
	float m_unk0x14;   // 0x14
	float m_unk0x18;   // 0x18
	char m_pad[0x0c];  // 0x1c
};
// ChassisTable: carbuilderentry.h (sCarBuilderEntry[41], the same 0x28-byte layout)

// The sound slots of the game object (0x554470 + 0x154); only the slot called here is typed.
class cBuilderSound {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual void VTable0x14();
	virtual void VTable0x18();
	virtual void VTable0x1c();
	virtual void VTable0x20();
	virtual void VTable0x24();
	virtual void VTable0x28();
	virtual void VTable0x2c();
	virtual void VTable0x30();
	virtual void VTable0x34(); // plays the sound
};

struct sSlWheelDesc {
	sSlWheelDesc(const sObjectDescHeader& p_head, const sPlacementDesc& p_placement)
		: m_head(p_head), m_placement(p_placement)
	{
	}

	sObjectDescHeader m_head;
	sPlacementDesc m_placement;
	char m_model[0x80]; // the model file name (an sFileName), set per wheel model
};

// A rotation from a vector part and w.
struct sSlQuat : public Quaternion {
	sSlQuat(const Vector& p_v, float p_w)
	{
		*(Vector*) this = p_v;
		m_w = p_w;
	}
};

// Sets bits in a flags word through its address.
inline void FUN_inline_SlOrFlags(unsigned int* p_flags, unsigned int p_bits)
{
	*p_flags |= p_bits;
}

// Creates the bricks and pegs of the builder.
// FUNCTION: LEGORACERS2 0x4011b0
void cBrickManager::InitialiseObject()
{
	m_uniqueBricks = *(cLegoUniqueBlocks**) ((char*) FUN_inline_Unk554470() + 0x74);
	for (int i = 0; i < 5; i++) {
		if (m_worlds & (1 << i)) {
			m_uniqueBricks->SetWorldMask(i, &g_uniqueBricksGeneric, &(&UniqueBrickNamesWorldSpecific.m_sandy)[i], &sFileName(g_unk0x553888));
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
		m_bricks[m_numBricks] = CreateALegoBrick();
		n--;
		m_numBricks++;
	} while (n != 0);

	sSlWheelDesc desc(sObjectDescHeader(0xe, String24("NoName"), String24(g_unk0x553888)),
		sPlacementDescCi(Vector(0.0f, 0.0f, 0.0f), sSlQuat(Vector(0.0f, 0.0f, 0.0f), 1.0f), 0.0f, 0.0f, 0));
	for (int wheel = 0; wheel < 9; wheel++) {
		*(sFileName*) desc.m_model = g_wheelModels[wheel];
		for (int corner = 0; corner < 4; corner++) {
			cGeneralStatic* object = new cGeneralStatic(9, (sObjectDesc*) &desc);
			m_pegs[wheel][corner] = (cLegoBrickObject*) object;
			object->InitialiseObject();
			FUN_inline_SlOrFlags(&m_pegs[wheel][corner]->m_flags, 0x400000);
		}
	}

	InitialiseGrid();
	cObject::InitialiseObject();
}

// FUNCTION: LEGORACERS2 0x401410
cTypeId::cTypeId(int p_category)
{
	m_id = p_category << 8;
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

	int offset = 0x8c;
	do {
		FUN_004042a0(*(cLegoBrickObject**) ((char*) m_bricks + offset));
		offset -= 4;
	} while (offset >= 0);

	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	mm->Free(m_bricks);
}

// Moves or rotates the brick being held by one step according to the controller.
// FUNCTION: LEGORACERS2 0x401490
void cBrickManager::Update(float p_time, sBrickInput* p_input)
{
	if (m_current < 0 || m_current == m_held) {
		return;
	}

	int dx = 0;
	int dz = 0;
	int rot = 0;
	unsigned int dpad = p_input->m_dpad;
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
	else if (p_input->m_buttons & 0x120) {
		rot = 1;
	}
	else if (p_input->m_buttons & 0x90) {
		rot = 3;
	}

	if ((rot | dz | dx) == 0) {
		return;
	}

	sBrickCell cur = m_cells[m_current];
	sBrickCell cand = cur;
	if ((dz | dx) != 0) {
		int x = cand.m_x + dx;
		int z = cand.m_z + dz;
		if (x >= 0 && z >= 0 && x < m_dims.m_x && z < m_dims.m_z) {
			cand.m_x = (unsigned char) x;
			cand.m_z = (unsigned char) z;
		}
	}

	int curZ = cur.m_z;
	int turned = m_currentBrick->m_unk0xd0 + rot;
	if (turned >= 4) {
		turned -= 4;
	}

	int result = 2;
	if (FindBestGridPos(m_currentBrick->m_unk0xcc, turned, &cand, 0) >= 2) {
		// the requested step becomes the step actually taken (one variable per meaning, A3)
		dx = cand.m_x - cur.m_x;
		int dy = cand.m_y - cur.m_y;
		dz = cand.m_z - curZ;
		MoveSelectedBrick(dx, dy, dz);
		if (rot != 0) {
			result = 1;
			RotateSelectedBrick(rot);
		}

		if ((dz | dx) != 0) {
			result = 3;
		}

		if ((rot | dz | dx) != 0) {
			sBrickCell placed = cand;
			int placedFit = FindBestGridPos(m_currentBrick->m_unk0xcc, m_currentBrick->m_unk0xd0, &placed, 1);
			Vector pos;
			GetWorldPosFromGridPos(&pos, &placed);
			m_currentBrick->SetNewWireframeEffectPos(((cUnk0x54*) ((char*) m_currentBrick + 0x58))->GetPos(), &pos, placedFit == 4);
		}

		if (result == -1) {
			return;
		}
	}

	cBuilderSound* sound = *(cBuilderSound**) ((char*) FUN_inline_Unk554470() + 0x154 + result * 4);
	if (sound) {
		sound->VTable0x34();
	}
}

// FUNCTION: LEGORACERS2 0x4016c0
int cBrickManager::ChangeBrickToNewUniqueBlock(int p_brick, int p_rot)
{
	if (p_brick >= m_uniqueBricks->m_unk0x27a0c) {
		return 0;
	}

	if (m_uniqueBricks->IsBlockActive(p_brick) == 0) {
		return 0;
	}

	cLegoBrickObject* brick = m_currentBrick;
	sUnk0x48Inner* model = m_uniqueBricks->GetUniqueModel(p_brick, p_rot);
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
	FUN_inline_Negate(&undo);
	brick->MoveThisBrick(&undo);
	undo = *(Vector*) ((char*) m_uniqueBricks + p_brick * 0x13c + p_rot * 0x28 + 0x2a4);
	brick->MoveThisBrick(&undo);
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
		int category;
		sFileName name = *m_uniqueBricks->GetName(p_brick, &category);
		int chassis = FUN_inline_Unk554470()->m_unk0x6c->GetChassisIndexFromChassisName(&name);
		sChassisInfo* info = (sChassisInfo*) ChassisTable + chassis;
		Vector base = *(Vector*) ((char*) m_uniqueBricks + p_brick * 0x13c + p_rot * 0x28 + 0x2a4);

		for (int row = 0; row < 9; row++) {
			for (int corner = 0; corner < 4; corner++) {
				FUN_inline_SetFlagNotify(&m_pegs[row][corner]->m_flags, 8);
			}
		}

		if (info->m_row <= 8) {
			Quaternion flipped;
			*(Vector*) &flipped = Vector(0.0f, 1.0f, 0.0f);
			flipped.m_w = 0.0f;
			Quaternion identity;
			*(Vector*) &identity = Vector(0.0f, 0.0f, 0.0f);
			identity.m_w = 1.0f;
			for (int j = 0; j < 4; j++) {
				Vector pos;
				if (info->m_row >= 2 && info->m_row <= 8) {
					switch (j) {
					case 0:
						pos.m_x = info->m_unk0x10 + info->m_unk0x04;
						pos.m_z = info->m_unk0x18 + info->m_unk0x0c;
						break;
					case 2:
						pos.m_x = info->m_unk0x10 + info->m_unk0x04;
						pos.m_z = info->m_unk0x0c - info->m_unk0x18;
						break;
					case 3:
						pos.m_x = info->m_unk0x04 - info->m_unk0x10;
						pos.m_z = info->m_unk0x0c - info->m_unk0x18;
						break;
					default:
						pos.m_x = info->m_unk0x04 - info->m_unk0x10;
						pos.m_z = info->m_unk0x18 + info->m_unk0x0c;
						break;
					}
				}
				else {
					switch (j) {
					case 1:
						pos.m_x = info->m_unk0x10 + info->m_unk0x04;
						pos.m_z = info->m_unk0x18 + info->m_unk0x0c;
						break;
					case 2:
						pos.m_x = info->m_unk0x04 - info->m_unk0x10;
						pos.m_z = info->m_unk0x0c - info->m_unk0x18;
						break;
					case 3:
						pos.m_x = info->m_unk0x10 + info->m_unk0x04;
						pos.m_z = info->m_unk0x0c - info->m_unk0x18;
						break;
					default:
						pos.m_x = info->m_unk0x04 - info->m_unk0x10;
						pos.m_z = info->m_unk0x18 + info->m_unk0x0c;
						break;
					}
				}

				pos.m_y = info->m_unk0x08;
				pos += m_origin;
				pos.m_x = base.m_x + pos.m_x;
				pos.m_y = base.m_y + pos.m_y;
				pos.m_z = base.m_z + pos.m_z;
				cLegoBrickObject* peg = m_pegs[info->m_row][j];
				cUnk0x54* pegBase = (cUnk0x54*) ((char*) peg + 0x58);
				pegBase->SetPos(&pos);
				if (j & 1) {
					pegBase->SetRot(&identity);
				}
				else {
					pegBase->SetRot(&flipped);
				}
				FUN_inline_ClearFlagNotify(&peg->m_flags, 8);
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
		if (p_brick >= m_uniqueBricks->m_unk0x27a0c) {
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
				FUN_inline_ShowBrick(m_pegs[i][j]);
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
	} while (!(m_currentBrick->m_state & 0x10) || m_currentBrick->m_unk0xdc > 0);

	m_current = cur;
	if (m_uniqueBricks->m_bricks[m_currentBrick->m_unk0xcc].m_category == 0) {
		m_held = cur;
		m_heldBrick = m_currentBrick;
	}
	else {
		Vector pos = *((cUnk0x54*) ((char*) m_currentBrick + 0x58))->GetPos();
		m_currentBrick->StartFadingWireframeEffect(&pos, &pos, 1);
	}

	m_currentBrick->SelectBrick();
}

// FUNCTION: LEGORACERS2 0x401db0
void cBrickManager::PositionSelectedBrick(const Vector* p_pos, int p_offset)
{
	if (m_current >= 0) {
		m_currentBrick->FUN_00403850(p_pos);
		if (p_offset) {
			m_currentBrick->MoveThisBrick(&m_currentBrick->m_offset);
		}

		GetGridPosFromWorldPos(p_pos, &m_cells[m_current]);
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
		m_currentBrick->MoveThisBrick(&delta);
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
		int id = brick->m_unk0xcc;
		int rot = brick->m_unk0xd0 + p_step;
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
			FUN_inline_ShowBrick(m_pegs[i][j]);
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
int cBrickManager::GetCurrentChassisSeatPos(Vector* p_out, int p_absolute)
{
	int id;
	int rot;
	if (m_hasCar != 0) {
		id = m_car[m_carCount - 1]->m_unk0xcc;
		rot = m_car[m_carCount - 1]->m_unk0xd0;
	} else {
		if (m_held < 0) {
			return 0;
		}

		id = m_heldBrick->m_unk0xcc;
		rot = m_heldBrick->m_unk0xd0;
	}

	int result = m_uniqueBricks->FindSeatPosition(id, rot, p_out, 0);
	if (p_absolute != 0 && result != 0) {
		Vector* offset = (Vector*) ((char*) &m_uniqueBricks->m_bricks[id].m_unk0x8c[rot] + 0x1c);
		Vector seatOffset = *offset;
		*p_out += seatOffset;
	}

	return result;
}

// FUNCTION: LEGORACERS2 0x402050
int cBrickManager::GetCurrentBrickUniqueID()
{
	if (m_current < 0) {
		return -1;
	}

	return m_currentBrick->m_unk0xcc;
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
	mm->Free(m_voxels);
}

// FUNCTION: LEGORACERS2 0x402110
int cBrickManager::PlaceCurrentBrick()
{
	if (m_current < 0) {
		return 0;
	}

	int brick = m_currentBrick->m_unk0xcc;
	int rot = m_currentBrick->m_unk0xd0;
	sBrickCell cell = m_cells[m_current];
	if (m_current != m_held) {
		if (FindBestGridPos(brick, rot, &cell, 1) != 4) {
			return 0;
		}

		m_cells[m_current] = cell;
		Vector pos;
		GetWorldPosFromGridPos(&pos, &cell);
		PositionCurrentBrickInBestPos(&pos, 1);
		m_currentBrick->EndFadingWireframeEffect();
	}

	AddBrickToGrid(brick, rot, &cell);
	FlagCoveredBricks(brick, rot, &cell, 1);
	return 1;
}

// FUNCTION: LEGORACERS2 0x4021d0
void cBrickManager::RemoveCurrentBrick()
{
	if (m_current >= 0) {
		int brick = m_currentBrick->m_unk0xcc;
		int rot = m_currentBrick->m_unk0xd0;
		sBrickCell cell = m_cells[m_current];
		RemoveBrickFromGrid(brick, rot, &cell);
		FlagCoveredBricks(brick, rot, &cell, 0);
	}
}

// FUNCTION: LEGORACERS2 0x402220
void cBrickManager::PositionCurrentBrickInBestPos(const Vector* p_pos, int p_flag)
{
	if (m_current >= 0) {
		Vector pos;
		if (m_current == m_held) {
			pos = *p_pos;
		} else {
			sBrickCell cell;
			GetGridPosFromWorldPos(p_pos, &cell);
			FindBestGridPos(m_currentBrick->m_unk0xcc, m_currentBrick->m_unk0xd0, &cell, p_flag);
			GetWorldPosFromGridPos(&pos, &cell);
		}

		PositionSelectedBrick(&pos, 1);
		if (m_currentBrick != m_heldBrick) {
			sBrickCell cell;
			GetGridPosFromWorldPos(p_pos, &cell);
			int rot = m_currentBrick->m_unk0xd0;
			int brick = m_currentBrick->m_unk0xcc;
			int result = FindBestGridPos(brick, rot, &cell, 1);
			Vector target;
			GetWorldPosFromGridPos(&target, &cell);
			m_currentBrick->StartFadingWireframeEffect(((cUnk0x54*) ((char*) m_currentBrick + 0x58))->GetPos(), &target, result == 4);
		}
	}
}

// FUNCTION: LEGORACERS2 0x402350
void cBrickManager::FlagCoveredBricks(int p_brick, int p_rot, sBrickCell* p_cell, int p_add)
{
	int step = (p_add != 0) ? 1 : -1;
	int box[6];
	GetBrickBounds(p_brick, p_rot, p_cell, box);
	cLegoBrickObject** bricks = m_bricks;
	int i = 0;
	if (i < m_numBricks) {
		sBrickCell* cell = m_cells;
		do {
			if (i != m_current) {
				cLegoBrickObject* other = *bricks;
				if (other->m_state & 0x10) {
					int id;
					id = other->m_unk0xcc;
					int rot = other->m_unk0xd0;
					int box2[6];
					GetBrickBounds(id, rot, cell, box2);
					if (box2[0] <= box[3] && box2[3] >= box[0] && box2[2] <= box[5] && box2[5] >= box[2]) {
						if (BricksCoincideInXZ(p_brick, p_rot, p_cell, id, rot, cell) != 0) {
							other->m_unk0xdc += step;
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
int cBrickManager::BricksCoincideInXZ(int p_brickA, int p_rotA, sBrickCell* p_cellA, int p_brickB, int p_rotB, sBrickCell* p_cellB)
{
	cBrickCollisionData* collision = m_uniqueBricks->m_collision;
	for (int n = 0; n < 0x69; n++) {
		((int*) g_unk0x553640)[n] = 0;
	}

	int box[6];
	GetBrickBounds(p_brickA, p_rotA, p_cellA, box);
	sBrickCell* size = (sBrickCell*) &p_cellA;
	size->m_x = (char) box[3] - (char) box[0] + 1;
	size->m_y = (char) box[4] - (char) box[1] + 1;
	size->m_z = (char) box[5] - (char) box[2] + 1;
	sBrickCell cell;
	for (cell.m_y = 0; cell.m_y < size->m_y; cell.m_y++) {
		for (cell.m_z = 0; cell.m_z < size->m_z; cell.m_z++) {
			for (cell.m_x = 0; cell.m_x < size->m_x; cell.m_x++) {
				if (collision->GetVoxelFlags(p_brickA, p_rotA, &cell) != 0) {
					g_unk0x553640[(cell.m_z + box[2]) * 14 + box[0] + cell.m_x] = 1;
				}
			}
		}
	}

	GetBrickBounds(p_brickB, p_rotB, p_cellB, box);
	size->m_x = (char) box[3] - (char) box[0] + 1;
	size->m_y = (char) box[4] - (char) box[1] + 1;
	size->m_z = (char) box[5] - (char) box[2] + 1;
	for (cell.m_y = 0; cell.m_y < size->m_y; cell.m_y++) {
		for (cell.m_z = 0; cell.m_z < size->m_z; cell.m_z++) {
			for (cell.m_x = 0; cell.m_x < size->m_x; cell.m_x++) {
				if (collision->GetVoxelFlags(p_brickB, p_rotB, &cell) != 0 && g_unk0x553640[(cell.m_z + box[2]) * 14 + box[0] + cell.m_x] != 0) {
					return 1;
				}
			}
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x402680
void cBrickManager::GetBrickBounds(int p_brick, int p_rot, sBrickCell* p_cell, int* p_out)
{
	sBrickCollisionHeader* header = m_uniqueBricks->m_collision->m_headers[p_brick];
	sBrickCell origin;
	FUN_inline_RotateCell(&origin, &header->m_origin, p_rot);
	sBrickCell size;
	FUN_inline_RotateCell(&size, &header->m_size, p_rot);
	p_out[0] = p_cell->m_x - origin.m_x;
	p_out[1] = p_cell->m_y - origin.m_y;
	p_out[2] = p_cell->m_z - origin.m_z;
	p_out[3] = (size.m_x - 1) + p_out[0];
	p_out[4] = (size.m_y - 1) + p_out[1];
	p_out[5] = (size.m_z - 1) + p_out[2];
}

// FUNCTION: LEGORACERS2 0x402770
void cBrickManager::GetGridPosFromWorldPos(const Vector* p_pos, sBrickCell* p_cell)
{
	Vector rel = *p_pos;
	rel -= m_origin;
	float invx = 1.0f / m_cellSize;
	float invy = 1.0f / m_cellHeight;
	char x = FUN_inline_ToCell(rel.m_x, invx);
	char y = FUN_inline_ToCell(rel.m_y, invy);
	char z = FUN_inline_ToCell(rel.m_z, invx);
	p_cell->m_x = m_originCell.m_x + x;
	p_cell->m_y = m_originCell.m_y + y;
	p_cell->m_z = m_originCell.m_z + z;
}

// FUNCTION: LEGORACERS2 0x402820
void cBrickManager::GetWorldPosFromGridPos(Vector* p_pos, sBrickCell* p_cell)
{
	int dx = p_cell->m_x - m_originCell.m_x;
	int dy = p_cell->m_y - m_originCell.m_y;
	int dz = p_cell->m_z - m_originCell.m_z;
	*p_pos = m_origin;
	p_pos->m_x = (float) dx * m_cellSize + p_pos->m_x;
	p_pos->m_y = (float) dy * m_cellHeight + p_pos->m_y;
	p_pos->m_z = (float) dz * m_cellSize + p_pos->m_z;
}

// FUNCTION: LEGORACERS2 0x4028b0
void cBrickManager::AddBrickToGrid(int p_brick, int p_rot, sBrickCell* p_cell)
{
	int box[6];
	GetBrickBounds(p_brick, p_rot, p_cell, box);
	sBrickCell size;
	size.m_x = (char) box[3] - (char) box[0] + 1;
	size.m_y = (char) box[4] - (char) box[1] + 1;
	size.m_z = (char) box[5] - (char) box[2] + 1;
	cBrickCollisionData* collision = m_uniqueBricks->m_collision;
	unsigned char* voxel = m_voxels + ((m_dims.m_z * box[1] + box[2]) * m_dims.m_x) + box[0];
	sBrickCell* cell = (sBrickCell*) &p_cell;
	cell->m_x = 0;
	cell->m_z = 0;
	cell->m_y = 0;
	if (size.m_y > 0) {
		do {
			cell->m_z = 0;
			if (size.m_z > 0) {
				do {
					cell->m_x = 0;
					if (size.m_x > 0) {
						do {
							*voxel |= collision->GetVoxelFlags(p_brick, p_rot, cell);
							voxel++;
							cell->m_x++;
						} while (cell->m_x < size.m_x);
					}

					voxel += m_dims.m_x - size.m_x;
					cell->m_z++;
				} while (cell->m_z < size.m_z);
			}

			voxel += (m_dims.m_z - size.m_z) * m_dims.m_x;
			cell->m_y++;
		} while (cell->m_y < size.m_y);
	}
}

// FUNCTION: LEGORACERS2 0x402a10
void cBrickManager::RemoveBrickFromGrid(int p_brick, int p_rot, sBrickCell* p_cell)
{
	int box[6];
	GetBrickBounds(p_brick, p_rot, p_cell, box);
	sBrickCell size;
	size.m_x = (char) box[3] - (char) box[0] + 1;
	size.m_y = (char) box[4] - (char) box[1] + 1;
	size.m_z = (char) box[5] - (char) box[2] + 1;
	cBrickCollisionData* collision = m_uniqueBricks->m_collision;
	unsigned char* voxel = m_voxels + ((m_dims.m_z * box[1] + box[2]) * m_dims.m_x) + box[0];
	sBrickCell* cell = (sBrickCell*) &p_cell;
	cell->m_x = 0;
	cell->m_z = 0;
	cell->m_y = 0;
	if (size.m_y > 0) {
		do {
			cell->m_z = 0;
			if (size.m_z > 0) {
				do {
					cell->m_x = 0;
					if (size.m_x > 0) {
						do {
							if (collision->GetVoxelFlags(p_brick, p_rot, cell) != 0) {
								*voxel = 0;
							}

							voxel++;
							cell->m_x++;
						} while (cell->m_x < size.m_x);
					}

					voxel += m_dims.m_x - size.m_x;
					cell->m_z++;
				} while (cell->m_z < size.m_z);
			}

			voxel += (m_dims.m_z - size.m_z) * m_dims.m_x;
			cell->m_y++;
		} while (cell->m_y < size.m_y);
	}
}

// FUNCTION: LEGORACERS2 0x402b70
int cBrickManager::CheckBrickCollision(int p_brick, int p_rot, sBrickCell* p_cell)
{
	int result = 4;
	int box[6];
	GetBrickBounds(p_brick, p_rot, p_cell, box);
	if (box[0] < 0 || box[1] < 0 || box[2] < 0 || box[3] >= m_dims.m_x || box[5] >= m_dims.m_z) {
		return 0;
	}

	if (box[4] >= m_dims.m_y) {
		result = 2;
		box[4] = m_dims.m_y - 1;
	}

	sBrickCell size;
	size.m_x = (char) box[3] - (char) box[0] + 1;
	size.m_y = (char) box[4] - (char) box[1] + 1;
	size.m_z = (char) box[5] - (char) box[2] + 1;
	cBrickCollisionData* collision = m_uniqueBricks->m_collision;
	unsigned char* voxel = m_voxels + ((m_dims.m_z * box[1] + box[2]) * m_dims.m_x) + box[0];
	sBrickCell cell;
	cell.m_x = 0;
	cell.m_z = 0;
	for (cell.m_y = 0; cell.m_y < size.m_y; cell.m_y++) {
		for (cell.m_z = 0; cell.m_z < size.m_z; cell.m_z++) {
			for (cell.m_x = 0; cell.m_x < size.m_x; cell.m_x++) {
				if (*voxel != 0) {
					if (collision->GetVoxelFlags(p_brick, p_rot, &cell) != 0) {
						return 1;
					}
				}

				voxel++;
			}

			voxel += m_dims.m_x - size.m_x;
		}

		voxel += (m_dims.m_z - size.m_z) * m_dims.m_x;
	}

	if (result == 4) {
		if (CheckBrickPins(p_brick, p_rot, p_cell) == 0) {
			result = 3;
		}
	}

	return result;
}

// Lowers the brick from the top of the voxel grid until it hits something; returns 0 (nothing
// fits), 2 (fits, but only at the top), 3, or 4 (fits and is supported). The cell is written back
// when p_commit is set, or when it reached the grid height.
// FUNCTION: LEGORACERS2 0x402d70
int cBrickManager::FindBestGridPos(int p_brick, int p_rot, sBrickCell* p_cell, int p_commit)
{
	int result = 0;
	sBrickCollisionHeader* header = m_uniqueBricks->m_collision->m_headers[p_brick];
	sBrickCell origin;
	if (p_rot & 1) {
		origin.m_y = header->m_origin.m_y;
	}
	else {
		origin = header->m_origin;
	}

	p_cell->m_y = m_dims.m_y + origin.m_y;
	unsigned char top = m_dims.m_y;
	sBrickCell cur = *p_cell;
	cur.m_y--;
	int done = 0;
	while (1) {
		switch (CheckBrickCollision(p_brick, p_rot, &cur)) {
		case 0:
			if (cur.m_y <= origin.m_y) {
				done = 1;
			}
			break;
		case 1:
			if (result == 0) {
				result = 2;
			}
			done = 1;
			break;
		case 2:
			if (result <= 2) {
				result = 2;
				if (cur.m_y >= top || p_commit) {
					*p_cell = cur;
				}
			}
			break;
		case 3:
			if (result <= 3) {
				result = 3;
				if (cur.m_y >= top || p_commit) {
					*p_cell = cur;
				}
			}
			break;
		case 4:
			result = 4;
			if (cur.m_y >= top || p_commit) {
				*p_cell = cur;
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
int cBrickManager::CheckBrickPins(int p_brick, int p_rot, sBrickCell* p_cell)
{
	sBrickCollisionHeader* header = m_uniqueBricks->m_collision->m_headers[p_brick];
	int box[6];
	GetBrickBounds(p_brick, p_rot, p_cell, box);
	if (box[1] >= 0) {
		unsigned char first = 0;
		if (box[1] == 0) {
			first = 1;
		}
		unsigned char* voxels = m_voxels;
		cBrickCollisionData* collision = m_uniqueBricks->m_collision;
		sBrickCell size;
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
		sBrickCell cell;
		unsigned char* column = voxels + box[0] + (first + box[1] - 1) * layer + m_dims.m_x * box[2];
		for (; cell.m_z < size.m_z; cell.m_z++) {
			for (cell.m_x = 0; cell.m_x < size.m_x; cell.m_x++) {
				unsigned char* voxel = column;
				for (cell.m_y = first; cell.m_y < limit; cell.m_y++) {
					unsigned char hit = collision->GetVoxelFlags(p_brick, p_rot, &cell);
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

static inline sBrickCreationInfo* FUN_inline_LastBrick(sBrickCreationWrapper* p_car)
{
	return &p_car->m_bricks[p_car->m_count - 1];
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
		saved->m_brick = brick->m_unk0xcc;
		saved->m_rot = brick->m_unk0xd0;
	}

	int category;
	sBrickCreationInfo* lastBrick = FUN_inline_LastBrick(&m_saved);
	sFileName name = *m_uniqueBricks->GetName(lastBrick->m_brick, &category);
	m_saved.m_chassis = FUN_inline_Unk554470()->m_unk0x6c->GetChassisIndexFromChassisName(&name);
	CalcCarBounds(&m_saved);
	if (p_save != 0) {
		cFile file("Game Data\\Car Builder\\saved.ccd", 1, 0);
		file.Write(&m_saved, 0x2f4);
		file.Size();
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
		sBrickCreationInfo& info = p_car->m_bricks[i];
		Vector mn = *(Vector*) ((char*) m_uniqueBricks + info.m_brick * 0x13c + info.m_rot * 0x28 + 0x28c);
		mn += info.m_pos;
		Vector mx = *(Vector*) ((char*) m_uniqueBricks + info.m_brick * 0x13c + info.m_rot * 0x28 + 0x298);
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
void FUN_00403380(const char* p_name, void* p_buf)
{
	cFile file(p_name, 0, 0);
	file.FUN_004a2290(p_buf, 0x2f4, 1);
	file.Size();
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


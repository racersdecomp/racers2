// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x532990
static const float c_carBrickPi = 3.1415927f;
#define LR2_UNIT_PI c_carBrickPi

#include "speedconv.h"
#include "carbrickdisplay.h"
#include "maths.h"
#include "carbuilderentry.h"
#include "generalstatic.h"
#include "uniquebricks.h"
#include "file.h"
#include "camera.h"

// Static initialisers (not reproduced): 0x46a240/0x46a250 (2 pi, from maths.h), 0x46a260/0x46a270
// (a "noname" String24 global at 0x571628), 0x46a280 - 0x46a2c0 (float globals computed at start-up,
// e.g. 0x571618 = 1.0 / the constant at 0x546f84).

extern sFileName g_wheelModels[]; // legocar.cpp

// The statics of a shared game header (the same as gamestatics.h, with this unit's addresses): a "noname" name,
// 0.5 in .data, 0.25 in .rdata and their inverses.
// GLOBAL: LEGORACERS2 0x571628
static String24 g_cbdNoname = String24("noname");
// GLOBAL: LEGORACERS2 0x546f84
static float g_cbdHalf = 0.5f;
// GLOBAL: LEGORACERS2 0x53299c
static const float g_cbdQuarter = 0.25f;
// GLOBAL: LEGORACERS2 0x571618
static float g_cbdInvHalf = 1.0f / g_cbdHalf;
// GLOBAL: LEGORACERS2 0x57161c
static float g_cbdInvQuarter = 1.0f / g_cbdQuarter;



// The description of a wheel peg, built in one expression (the same shape as cBrickManager's, carbuilder.cpp).
struct sCbdQuat : public Quaternion {
	sCbdQuat(const Vector& p_v, float p_w)
	{
		*(Vector*) this = p_v;
		m_w = p_w;
	}
};

// Sets bits in a flags word through its address.
inline void FUN_inline_CbdOrFlags(unsigned int* p_flags, unsigned int p_bits)
{
	*p_flags |= p_bits;
}

struct sCbdWheelDesc {
	sCbdWheelDesc(const sObjectDescHeader& p_head, const sPlacementDesc& p_placement)
		: m_head(p_head), m_placement(p_placement)
	{
	}

	sObjectDescHeader m_head;
	sPlacementDesc m_placement;
	char m_model[0x80]; // the model file name (an sFileName), set per wheel model
};

// FUNCTION: LEGORACERS2 0x46a2e0
void cCarDisplay::Initialise()
{
	m_bricks = (cObject**) cMemorySystem::GetMemorySys()->GetMemory(0x90, "lego brick array in Car Display in car builder");
	for (int i = 0; i < 36; i++) {
		m_bricks[i] = (cObject*) CreateALegoBrick();
	}

	sCbdWheelDesc desc(sObjectDescHeader(0xe, String24("NoName"), String24(g_unk0x553888)),
		sPlacementDescC(sVec3C(0.0f, 0.0f, 0.0f), sCbdQuat(sVec3C(0.0f, 0.0f, 0.0f), 1.0f), 0.0f, 0.0f, 0.0f));
	for (int w = 0; w < 9; w++) {
		*(sFileName*) desc.m_model = g_wheelModels[w];
		for (int k = 0; k < 4; k++) {
			cGeneralStatic* object = new cGeneralStatic(9, (sObjectDesc*) &desc);
			m_objs[w][k] = object;
			object->InitialiseObject();
			FUN_inline_CbdOrFlags(&m_objs[w][k]->m_flags, 0x400000);
		}
	}
}

// FUNCTION: LEGORACERS2 0x46a4a0
void cCarDisplay::ShutDown()
{
	int i;
	int j;
	cObject** p = &m_objs[8][3];
	for (i = 9; i != 0; i--) {
		for (j = 4; j != 0; j--, p--) {
			(*p)->ShutDownObject();
			if (*p) {
				delete *p;
			}
		}
	}

	for (i = 35; i >= 0; i--) {
		FUN_004042a0(((cObject**) m_bricks)[i]);
	}

	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	mm->Free(m_bricks);
}

// Places the bricks of a car (p_data) in the display: each brick object is given its model and
// moved to the entry's position (rotated by p_rot, offset so that the car's bounding box is
// centred on p_pos), then the four pegs under the chassis are shown at the chassis' wheel places.
// FUNCTION: LEGORACERS2 0x46a500
void cCarDisplay::BuildCar(sCarBrickData* p_data, Vector* p_pos, Quaternion* p_rot, int p_d)
{
	Vector off = *p_pos;
	if (p_d != 0) {
		Vector c = p_data->m_min;
		c.m_x += p_data->m_max.m_x;
		c.m_z += p_data->m_max.m_z;
		c.m_x *= 0.5f;
		c.m_z *= 0.5f;
		off.m_x -= c.m_x;
		off.m_y -= p_data->m_min.m_y;
		off.m_z -= c.m_z;
	}
	else {
		sCarBrickEntry* last = &p_data->m_entries[p_data->m_count - 1];
		Vector c = *(Vector*) (m_unk0x04 + last->m_brick * 0x13c + last->m_rot * 0x28 + 0x2a4);
		off.m_x = c.m_x + off.m_x;
		off.m_y = c.m_y + off.m_y;
		off.m_z = c.m_z + off.m_z;
	}

	int i;
	m_count = p_data->m_count;
	sCarBrickEntry* entry = p_data->m_entries;
	for (i = 0; i < m_count; i++, entry++) {
		cCarBrick* brick = (cCarBrick*) m_bricks[i];
		brick->ChangeBrickModel(entry->m_brick, entry->m_rot, ((cLegoUniqueBlocks*) m_unk0x04)->GetUniqueModel(entry->m_brick, entry->m_rot));
		Vector v = entry->m_pos;
		Matrix m;
		m.FUN_004a4d30(p_rot);
		v.FUN_004a4e00(m);
		v.m_x += off.m_x;
		v.m_y += off.m_y;
		v.m_z += off.m_z;
		cUnk0x54* base = (cUnk0x54*) ((char*) brick + 0x58);
		base->SetPos(&v);
		base->SetRot(p_rot);
		brick->Activate();
	}

	int chassis = p_data->m_chassis;
	if (p_data->m_numA < 3) {
		chassis = 0;
	}
	cObject** p = &m_objs[0][0];
	sCarBuilderEntry* info = &g_unk0x570e08[chassis];
	for (i = 9; i != 0; i--) {
		for (int j = 4; j != 0; j--, p++) {
			FUN_inline_SetFlagNotify(&(*p)->m_flags, 8);
		}
	}

	if (info->m_type <= 8) {
		Quaternion flipped;
		Vector v;
		v.FUN_inline_Set(0.0f, 1.0f, 0.0f);
		*(Vector*) &flipped = v;
		flipped.m_w = 0.0f;
		flipped.FUN_004a5500(*p_rot);
		for (int j = 0; j < 4; j++) {
			if (info->m_type >= 2 && info->m_type <= 8) {
				switch (j) {
				case 0:
					v.m_x = info->m_b.m_x + info->m_a.m_x;
					v.m_z = info->m_b.m_z + info->m_a.m_z;
					break;
				case 2:
					v.m_x = info->m_b.m_x + info->m_a.m_x;
					v.m_z = info->m_a.m_z - info->m_b.m_z;
					break;
				case 3:
					v.m_x = info->m_a.m_x - info->m_b.m_x;
					v.m_z = info->m_a.m_z - info->m_b.m_z;
					break;
				default:
					v.m_x = info->m_a.m_x - info->m_b.m_x;
					v.m_z = info->m_b.m_z + info->m_a.m_z;
					break;
				}
			}
			else {
				switch (j) {
				case 1:
					v.m_x = info->m_b.m_x + info->m_a.m_x;
					v.m_z = info->m_b.m_z + info->m_a.m_z;
					break;
				case 2:
					v.m_x = info->m_a.m_x - info->m_b.m_x;
					v.m_z = info->m_a.m_z - info->m_b.m_z;
					break;
				case 3:
					v.m_x = info->m_b.m_x + info->m_a.m_x;
					v.m_z = info->m_a.m_z - info->m_b.m_z;
					break;
				default:
					v.m_x = info->m_a.m_x - info->m_b.m_x;
					v.m_z = info->m_b.m_z + info->m_a.m_z;
					break;
				}
			}

			v.m_y = info->m_a.m_y;
			Matrix m;
			m.FUN_004a4d30(p_rot);
			v.FUN_004a4e00(m);
			v.m_x += off.m_x;
			v.m_y += off.m_y;
			v.m_z += off.m_z;
			cObject* peg = m_objs[info->m_type][j];
			cUnk0x54* pegBase = (cUnk0x54*) ((char*) peg + 0x58);
			pegBase->SetPos(&v);
			if (j & 1) {
				pegBase->SetRot(p_rot);
			}
			else {
				pegBase->SetRot(&flipped);
			}
			FUN_inline_ClearFlagNotify(&peg->m_flags, 8);
		}
	}
}

// FUNCTION: LEGORACERS2 0x46a880
void cCarDisplay::DestroyCar()
{
	int i;
	int j;
	cObject** p = &m_objs[0][0];
	for (i = 9; i != 0; i--) {
		for (j = 4; j != 0; j--, p++) {
			FUN_inline_SetFlagNotify(&(*p)->m_flags, 8);
		}
	}

	for (i = m_count - 1; i >= 0; i--) {
		((cCarBrick*) m_bricks[i])->Deactivate();
	}

	m_count = 0;
	m_unk0x0c = 0;
}

// FUNCTION: LEGORACERS2 0x46a8e0
void cCarDisplay::SetNewCar(sCarBrickData* p_data, Vector* p_pos, Quaternion* p_rot, int p_d)
{
	if (m_count > 0) {
		DestroyCar();
	}

	BuildCar(p_data, p_pos, p_rot, p_d);
	m_unk0x0c = p_data;
}

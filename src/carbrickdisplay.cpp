#include "speedconv.h"
#include "gamestatics.h"
#include "carbrickdisplay.h"
#include "maths.h"
#include "carbuilderentry.h"
#include "generalstatic.h"
#include "uniquebricks.h"
#include "file.h"
#include "camera.h"
#include "carbuilderwheel.h"
#include "memmanager.h"
#include "legocar.h"

// Static initialisers (not reproduced): 0x46a240/0x46a250 (2 pi, from maths.h), 0x46a260/0x46a270
// (a "noname" String24 global at 0x571628), 0x46a280 - 0x46a2c0 (float globals computed at start-up,
// e.g. 0x571618 = 1.0 / the constant at 0x546f84).


// The description of a wheel peg, built in one expression (the same shape as cBrickManager's, carbuilder.cpp).

// FUNCTION: LEGORACERS2 0x46a2e0
void cCarDisplay::Initialise()
{
	m_ppBricks = (cObject**) cMemorySystem::GetMemorySys()->GetMemory(0x90, "lego brick array in Car Display in car builder");
	for (int i = 0; i < 36; i++) {
		m_ppBricks[i] = (cObject*) cLegoBrickUtils::CreateALegoBrick();
	}

	sInitGeneralStatic desc(sInitCObject(cObjectControl(1, 1, 1, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_emptyName)),
		sPlacementDesc(Vector(0.0f, 0.0f, 0.0f), Quaternion(Vector(0.0f, 0.0f, 0.0f), 1.0f), 0.0f, 0.0f, 0));
	for (int wheel = 0; wheel < 9; wheel++) {
		AsFileName(desc.m_Model) = gLegoWheelModelFileNames[wheel];
		for (int corner = 0; corner < 4; corner++) {
			cGeneralStatic* object = new cGeneralStatic(9, &desc);
			m_Objs[wheel][corner] = object;
			object->InitialiseObject();
			m_Objs[wheel][corner]->GetControl().SetNoAutoDelete(1);
		}
	}
}

// FUNCTION: LEGORACERS2 0x46a4a0
void cCarDisplay::ShutDown()
{
	int i;
	int j;
	cObject** wheel = &m_Objs[8][3];
	for (i = 9; i != 0; i--) {
		for (j = 4; j != 0; j--, wheel--) {
			(*wheel)->ShutDownObject();
			if (*wheel) {
				delete *wheel;
			}
		}
	}

	for (i = 35; i >= 0; i--) {
		DestroyALegoBrick(((cObject**) m_ppBricks)[i]);
	}

	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	mm->FreeMemory(m_ppBricks);
}

// Places the bricks of a car (p_data) in the display: each brick object is given its model and
// moved to the entry's position (rotated by p_rot, offset so that the car's bounding box is
// centred on p_pos), then the four pegs under the chassis are shown at the chassis' wheel places.
// FUNCTION: LEGORACERS2 0x46a500
void cCarDisplay::BuildCar(sBrickCreationWrapper* p_data, const Vector& p_pos, const Quaternion& p_rot, int p_d)
{
	Vector off = p_pos;
	if (p_d != 0) {
		Vector centre = p_data->CarMinBound;
		centre.m_x += p_data->CarMaxBound.m_x;
		centre.m_z += p_data->CarMaxBound.m_z;
		centre.m_x *= 0.5f;
		centre.m_z *= 0.5f;
		off.m_x -= centre.m_x;
		off.m_y -= p_data->CarMinBound.m_y;
		off.m_z -= centre.m_z;
	}
	else {
		sBrickCreationInfo* last = &p_data->BrickData[p_data->ActiveBricks - 1];
		Vector centre = ((cLegoUniqueBlocks*) m_unk0x04)->m_Bricks[last->UniqueID].m_Variants[last->UniqueRotation].m_Offset;
		off.m_x = centre.m_x + off.m_x;
		off.m_y = centre.m_y + off.m_y;
		off.m_z = centre.m_z + off.m_z;
	}

	int i;
	m_Count = p_data->ActiveBricks;
	sBrickCreationInfo* entry = p_data->BrickData;
	for (i = 0; i < m_Count; i++, entry++) {
		cCarBrick* brick = (cCarBrick*) m_ppBricks[i];
		brick->ChangeBrickModel(entry->UniqueID, entry->UniqueRotation, ((cLegoUniqueBlocks*) m_unk0x04)->GetUniqueModel(entry->UniqueID, entry->UniqueRotation));
		Vector pos = entry->Position;
		Matrix matrix;
		matrix = p_rot;
		pos *= matrix;
		pos.m_x += off.m_x;
		pos.m_y += off.m_y;
		pos.m_z += off.m_z;
		brick->SetPos(pos);
		brick->SetRot(p_rot);
		brick->Activate();
	}

	int chassis = p_data->ChassisIndex;
	if (p_data->VersionNumber < 3) {
		chassis = 0;
	}
	cObject** wheel = &m_Objs[0][0];
	sCarBuilderEntry* info = &WheelData[chassis];
	for (i = 9; i != 0; i--) {
		for (int j = 4; j != 0; j--, wheel++) {
			(*wheel)->GetControl().SetRenderSleep(1);
		}
	}

	if (info->m_Type <= 8) {
		Quaternion flipped;
		Vector pos;
		pos.Set(0.0f, 1.0f, 0.0f);
		flipped.V = pos;
		flipped.R = 0.0f;
		flipped *= p_rot;
		for (int j = 0; j < 4; j++) {
			if (info->m_Type >= 2 && info->m_Type <= 8) {
				switch (j) {
				case 0:
					pos.m_x = info->m_B.m_x + info->m_A.m_x;
					pos.m_z = info->m_B.m_z + info->m_A.m_z;
					break;
				case 2:
					pos.m_x = info->m_B.m_x + info->m_A.m_x;
					pos.m_z = info->m_A.m_z - info->m_B.m_z;
					break;
				case 3:
					pos.m_x = info->m_A.m_x - info->m_B.m_x;
					pos.m_z = info->m_A.m_z - info->m_B.m_z;
					break;
				default:
					pos.m_x = info->m_A.m_x - info->m_B.m_x;
					pos.m_z = info->m_B.m_z + info->m_A.m_z;
					break;
				}
			}
			else {
				switch (j) {
				case 1:
					pos.m_x = info->m_B.m_x + info->m_A.m_x;
					pos.m_z = info->m_B.m_z + info->m_A.m_z;
					break;
				case 2:
					pos.m_x = info->m_A.m_x - info->m_B.m_x;
					pos.m_z = info->m_A.m_z - info->m_B.m_z;
					break;
				case 3:
					pos.m_x = info->m_B.m_x + info->m_A.m_x;
					pos.m_z = info->m_A.m_z - info->m_B.m_z;
					break;
				default:
					pos.m_x = info->m_A.m_x - info->m_B.m_x;
					pos.m_z = info->m_B.m_z + info->m_A.m_z;
					break;
				}
			}

			pos.m_y = info->m_A.m_y;
			Matrix matrix;
			matrix = p_rot;
			pos *= matrix;
			pos.m_x += off.m_x;
			pos.m_y += off.m_y;
			pos.m_z += off.m_z;
			cGeneralStatic* peg = (cGeneralStatic*) m_Objs[info->m_Type][j];
			peg->SetPos(pos);
			if (j & 1) {
				peg->SetRot(p_rot);
			}
			else {
				peg->SetRot(flipped);
			}
			peg->GetControl().SetRenderSleep(0);
		}
	}
}

// FUNCTION: LEGORACERS2 0x46a880
void cCarDisplay::DestroyCar()
{
	int i;
	int j;
	cObject** wheel = &m_Objs[0][0];
	for (i = 9; i != 0; i--) {
		for (j = 4; j != 0; j--, wheel++) {
			(*wheel)->GetControl().SetRenderSleep(1);
		}
	}

	for (i = m_Count - 1; i >= 0; i--) {
		((cCarBrick*) m_ppBricks[i])->Deactivate();
	}

	m_Count = 0;
	m_pNewCar = 0;
}

// FUNCTION: LEGORACERS2 0x46a8e0
void cCarDisplay::SetNewCar(sBrickCreationWrapper* p_data, const Vector& p_pos, const Quaternion& p_rot, int p_d)
{
	if (m_Count > 0) {
		DestroyCar();
	}

	BuildCar(p_data, p_pos, p_rot, p_d);
	m_pNewCar = p_data;
}

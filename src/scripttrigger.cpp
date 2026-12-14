#include "speedconv.h"
#include "gamestatics.h"
#include "startlights.h"
#include "gameprogress.h"
#include "scripttrigger.h"
#include "cutscene.h"
#include "event.h"
#include "unk554470.h"
#include "gameflow.h"

// Static initialisers: 0x47e7e0 (2 pi, maths.h), 0x47e800 (NoName), 0x47e820, 0x47e850,
// 0x47e880 and 0x47e8b0 (the derived floats below), 0x47ede0 (the factory).

// GLOBAL: LEGORACERS2 0x533258
const float g_unk0x533258 = 3.0f;

// GLOBAL: LEGORACERS2 0x53325c
const float g_unk0x53325c = 3.0f;

// FUNCTION: LEGORACERS2 0x47e8d0
cScriptTrigger::cScriptTrigger(sScriptTriggerDesc* p_desc)
	: cObject(tGeneralP2, (sObjectDesc*) p_desc, 0), m_pos(p_desc->m_pos), m_radiusSq(p_desc->m_radius * p_desc->m_radius),
	  m_name1(p_desc->m_name1), m_name2(p_desc->m_name2), m_active(0), m_state(tTriggerStateWaiting), m_unk0x178(p_desc->m_unk0x144),
	  m_unk0x17c(0)
{
	sFlagBits* flags = (sFlagBits*) &GetControl();
	unsigned int off = 0;
	if (flags->m_bit3 != off) {
		flags->m_bit3 = off;
		if (!flags->m_bit3) {
			GetControl().NoRenderInterp = 1;
		}
	}

	GetControl().SetPhysicsSleep(1);

	if (m_radiusSq < 0.1f) {
		m_unk0x178 = 0;
	}

	unsigned int on = m_unk0x178 == 0;
	if (flags->m_bit2 != on) {
		flags->m_bit2 = on;
	}
}

// FUNCTION: LEGORACERS2 0x47e9d0
void cScriptTrigger::InitialiseObject()
{
	if (!(GetControl().GetMemAlloced())) {
		m_cutscene1 = cEventList::Create(m_name1);
		if (!m_cutscene1->HasValidTriggerObject()) {
			m_unk0x178 = 0;
		}

		m_cutscene2 = cEventList::Create(m_name2);
	}

	cObject::InitialiseObject();
	GetControl().SetPhysicsSleep(1);

	sFlagBits* flags = (sFlagBits*) &GetControl();
	unsigned int off = 0;
	if (flags->m_bit3 != off) {
		flags->m_bit3 = off;
		if (!flags->m_bit3) {
			GetControl().NoRenderInterp = 1;
		}
	}

	unsigned int on = m_unk0x178 == 0;
	if (flags->m_bit2 != on) {
		flags->m_bit2 = on;
	}
}

// FUNCTION: LEGORACERS2 0x47ea80
void cScriptTrigger::ShutDownObject()
{
	cObject::ShutDownObject();
	cEventList::Destroy(m_name2);
	cEventList::Destroy(m_name1);
}

// FUNCTION: LEGORACERS2 0x47eab0
int cScriptTrigger::UpdateObject(float p_dt)
{
	int result = 0;
	cTriggerManager* marker = cTriggerManager::Instance();
	if (marker->m_unk0x58 != 0 && cEventList::m_bAnyScriptActive == 0 && FUN_inline_Unk554470()->m_secState == tSSSleep) {
		cTriggerPlayer* player = (cTriggerPlayer*) marker->m_unk0x5c;
		int inside = 1;
		if (player->m_unk0x68 != 1) {
			return 0;
		}

		if (player->m_unk0x64 != 1) {
			return 0;
		}

		cTriggerPlayerObj* object = player->m_unk0x1e8;
		Vector mine = m_pos;
		Vector* pos = object->m_unk0x58.GetPos();
		float dx = mine.m_x - pos->m_x;
		float dy = mine.m_y - pos->m_y;
		float dz = mine.m_z - pos->m_z;
		if (!((dx * dx) + (dy * dy) + (dz * dz) < m_radiusSq)) {
			inside = 0;
		}

		cObject* target;
		switch (m_state) {
		case tTriggerStateWaiting:
			m_unk0x17c = 0;
			target = (cObject*) m_cutscene1->GetTriggerObject();
			if (inside != 0 && target->IsVisible() != 0) {
				unsigned char* bytes = (unsigned char*) &p_dt;
				*(unsigned short*) (bytes + 2) = 0;
				bytes[0] = 0;
				bytes[1] = 0;
				((cUnk0x54a330Ext*) gpControlInterface)->ReadController(player, &p_dt, 0, 1);
				if (bytes[1] & 0x20) {
					Activate();
					result = 1;
				}
				else {
					m_unk0x17c = 1;
				}
			}

			break;
		case tTriggerStateRunning:
			if (m_active->IsRunning() == 0) {
				m_state = tTriggerStateCoolingDown;
				result = 1;
				m_timer = 0;
			}

			break;
		case tTriggerStateCoolingDown:
			m_timer = *(float*) &p_dt + m_timer;
			if (m_timer > g_unk0x533258) {
				m_state = tTriggerStateWaiting;
			}

			result = 1;
			break;
		}
	}

	return result;
}

// FUNCTION: LEGORACERS2 0x47ec70
void cScriptTrigger::Activate()
{
	cStoryManager* checker = gTheGameManager.m_pStoryManager;
	int arg = m_cutscene1->m_unk0xad8;
	void* player = cTriggerManager::Instance()->m_unk0x5c;
	if (arg != 0) {
		if (checker->PlayStoryContinuationScript(arg) != 0) {
			m_cutscene1->Activate((cLegoRacer*) player, 1);
			m_state = tTriggerStateRunning;
			m_active = m_cutscene1;
			return;
		}

		if (m_cutscene2 != 0) {
			m_cutscene2->Activate((cLegoRacer*) player, 1);
			m_state = tTriggerStateRunning;
			m_active = m_cutscene2;
			return;
		}
	} else {
		m_cutscene1->Activate((cLegoRacer*) player, 1);
		m_state = tTriggerStateRunning;
		m_active = m_cutscene1;
	}
}

// FUNCTION: LEGORACERS2 0x47ed20
void cScriptTrigger::Render()
{
	if (m_unk0x17c != 0) {
		cTriggerManager* marker = cTriggerManager::Instance();
		sFlagBits* flags = (sFlagBits*) &marker->GetControl();
		if ((flags->m_bit3 | flags->m_bit4) == 0) {
			cObject* object = (cObject*) m_cutscene1->GetTriggerObject();
			Vector pos = *object->m_pPhysicsObject->GetPos();
			pos.m_y = g_unk0x53325c + pos.m_y;
			cParticle* node = cTriggerManager::Instance()->m_node;
			node->GetPosition() = pos;
			cRenderer* renderer = gpRenderer;
			int light = renderer->GetZOrder(&pos);
			renderer = gpRenderer;
			renderer->m_caches[1]->Add(tParticle, 0, node, light);
		}
	}
}

// GLOBAL: LEGORACERS2 0x572d20
cRegisterScriptTrigger g_scriptTriggerFactory = cRegisterScriptTrigger("cScriptTrigger");

// GLOBAL: LEGORACERS2 0x54868c
cObjectFactory* g_unk0x54868c = &g_scriptTriggerFactory;


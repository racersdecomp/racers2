#include "speedconv.h"
#include "gameprogress.h"
#include "scripttrigger.h"

// Static initialisers: 0x47e7e0 (2 pi, maths.h), 0x47e800 (g_unk0x572d40), 0x47e820, 0x47e850,
// 0x47e880 and 0x47e8b0 (the derived floats below), 0x47ede0 (the factory).

// GLOBAL: LEGORACERS2 0x53324c
const float g_unk0x53324c = 0.25f;

// GLOBAL: LEGORACERS2 0x533250
const float g_unk0x533250 = 0.8f;

// GLOBAL: LEGORACERS2 0x533254
const float g_unk0x533254 = 0.25f;

// GLOBAL: LEGORACERS2 0x533258
const float g_unk0x533258 = 3.0f;

// GLOBAL: LEGORACERS2 0x53325c
const float g_unk0x53325c = 3.0f;

// GLOBAL: LEGORACERS2 0x548688
float g_unk0x548688 = 0.5f;

// GLOBAL: LEGORACERS2 0x572d40
String24 g_unk0x572d40 = String24("noname");

// GLOBAL: LEGORACERS2 0x572d14
float g_unk0x572d14
	= 1.0f / g_unk0x548688;

// GLOBAL: LEGORACERS2 0x572d1c
float g_unk0x572d1c
	= 1.0f / g_unk0x53324c;

// GLOBAL: LEGORACERS2 0x572d18
float g_unk0x572d18
	= g_unk0x533250 * 3.0f - g_unk0x533250;

// GLOBAL: LEGORACERS2 0x572d10
float g_unk0x572d10
	= 1.0f / g_unk0x533254;

// FUNCTION: LEGORACERS2 0x47e8d0
cScriptTrigger::cScriptTrigger(sScriptTriggerDesc* p_desc)
	: cObject(11, (sObjectDesc*) p_desc, 0), m_pos(p_desc->m_pos), m_radiusSq(p_desc->m_radius * p_desc->m_radius),
	  m_name1(p_desc->m_name1), m_name2(p_desc->m_name2), m_active(0), m_state(0), m_unk0x178(p_desc->m_unk0x144),
	  m_unk0x17c(0)
{
	sFlagBits* flags = (sFlagBits*) &m_flags;
	unsigned int off = 0;
	if (flags->m_bit3 != off) {
		flags->m_bit3 = off;
		if (!flags->m_bit3) {
			m_flags |= 0x2000000;
		}
	}

	if ((m_flags & 2) != 2) {
		m_flags |= 2;
	}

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
	if (!(m_flags & 0x800000)) {
		m_cutscene1 = FUN_0047f820((const char*) &m_name1);
		if (!m_cutscene1->FUN_00480200()) {
			m_unk0x178 = 0;
		}

		m_cutscene2 = FUN_0047f820((const char*) &m_name2);
	}

	cObject::InitialiseObject();
	if ((m_flags & 2) != 2) {
		m_flags |= 2;
	}

	sFlagBits* flags = (sFlagBits*) &m_flags;
	unsigned int off = 0;
	if (flags->m_bit3 != off) {
		flags->m_bit3 = off;
		if (!flags->m_bit3) {
			m_flags |= 0x2000000;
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
	FUN_0047f910((const char*) &m_name2);
	FUN_0047f910((const char*) &m_name1);
}

// FUNCTION: LEGORACERS2 0x47eab0
int cScriptTrigger::VTable0x18(float p_dt)
{
	volatile int result = 0;
	cTriggerManager* marker = FUN_0047e360();
	if (marker->m_unk0x58 != 0 && g_unk0x572f94 == 0 && FUN_inline_Unk554470()->m_unk0x58 == 9) {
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
		Vector* pos = object->m_unk0x58.VTable0x14();
		float dx = mine.m_x - pos->m_x;
		float dy = mine.m_y - pos->m_y;
		float dz = mine.m_z - pos->m_z;
		if (!((dx * dx) + (dy * dy) + (dz * dz) < m_radiusSq)) {
			inside = 0;
		}

		cObject* target;
		switch (m_state) {
		case 0:
			m_unk0x17c = 0;
			target = (cObject*) m_cutscene1->FUN_004801e0();
			if (inside != 0 && target->IsVisible() != 0) {
				unsigned char* bytes = (unsigned char*) &p_dt;
				*(unsigned short*) (bytes + 2) = 0;
				bytes[0] = 0;
				bytes[1] = 0;
				((cUnk0x54a330Ext*) gpControlInterface)->ReadController(player, &p_dt, 0, 1);
				if (bytes[1] & 0x20) {
					Activate();
					result = 1;
					return 1;
				}

				m_unk0x17c = 1;
			}

			break;
		case 1:
			if (m_active->IsRunning() == 0) {
				m_state = 2;
				m_timer = 0;
				result = 1;
				return result;
			}

			break;
		case 2:
			m_timer = *(float*) &p_dt + m_timer;
			if (m_timer > g_unk0x533258) {
				m_state = 0;
			}

			result = 1;
			return result;
		}
	}

	return result;
}

// FUNCTION: LEGORACERS2 0x47ec70
void cScriptTrigger::Activate()
{
	cStoryManager* checker = g_unk0x554484;
	int arg = m_cutscene1->m_unk0xad8;
	void* player = FUN_0047e360()->m_unk0x5c;
	if (arg != 0) {
		if (checker->PlayStoryContinuationScript(arg) != 0) {
			m_cutscene1->Activate((cCutsceneTarget*) player, 1);
			m_state = 1;
			m_active = m_cutscene1;
			return;
		}

		if (m_cutscene2 != 0) {
			m_cutscene2->Activate((cCutsceneTarget*) player, 1);
			m_state = 1;
			m_active = m_cutscene2;
			return;
		}
	} else {
		m_cutscene1->Activate((cCutsceneTarget*) player, 1);
		m_state = 1;
		m_active = m_cutscene1;
	}
}

// FUNCTION: LEGORACERS2 0x47ed20
void cScriptTrigger::Render()
{
	if (m_unk0x17c != 0) {
		cTriggerManager* marker = FUN_0047e360();
		sFlagBits* flags = (sFlagBits*) &marker->m_flags;
		if ((flags->m_bit3 | flags->m_bit4) == 0) {
			cObject* object = (cObject*) m_cutscene1->FUN_004801e0();
			Vector pos = *object->m_unk0x54->GetPos();
			pos.m_y = g_unk0x53325c + pos.m_y;
			cParticle* node = FUN_0047e360()->m_node;
			node->m_unk0x10 = pos;
			cUnk0x549dfcExt* renderer = (cUnk0x549dfcExt*) gpRenderer;
			int light = renderer->FUN_004bdf00(&pos);
			renderer = (cUnk0x549dfcExt*) gpRenderer;
			renderer->m_unk0x80->VTable0x00(2, 0, node, light);
		}
	}
}

// GLOBAL: LEGORACERS2 0x572d20
cRegisterScriptTrigger g_scriptTriggerFactory = cRegisterScriptTrigger("cScriptTrigger");

// GLOBAL: LEGORACERS2 0x54868c
cObjectFactory* g_unk0x54868c = &g_scriptTriggerFactory;

// FUNCTION: LEGORACERS2 0x47ee00
cObject* cRegisterScriptTrigger::MakeGameObj(int p_unused, sObjectDesc* p_desc)
{
	return new cScriptTrigger((sScriptTriggerDesc*) p_desc);
}

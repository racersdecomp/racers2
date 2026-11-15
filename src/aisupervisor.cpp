#include "aisupervisor.h"

#include "asmmem.h"
#include "camera.h"
#include "checkpoint.h"
#include "controller.h"
#include "factoryrefs.h"
#include "maths.h"
#include "model.h"
#include "stubs.h"

// Unit 0x4483b0 - 0x44b0d0. 0x4483b0 / 0x4483c0 are the maths.h initialiser; 0x4483d0 .. 0x448490
// are the dynamic initialisers of the globals below (a sName24, three divisions and 0.8 * 3 - 0.8),
// not reproduced here.

// GLOBAL: LEGORACERS2 0x531950
static const float k_unk0x531950 = 2.55f;

// GLOBAL: LEGORACERS2 0x531954
static const float k_unk0x531954 = 1.4f;

// GLOBAL: LEGORACERS2 0x531958
static const float k_unk0x531958 = 3.6f;

// GLOBAL: LEGORACERS2 0x53195c
static const float k_unk0x53195c = 3.9f;

// FUNCTION: LEGORACERS2 0x448750
void sUnk0x448750::FUN_00448750(int p_index, float p_value)
{
	if (p_value < -1.0f) {
		p_value = -1.0f;
	}
	else if (p_value > 1.0f) {
		p_value = 1.0f;
	}
	(&m_dx)[p_index] = (unsigned char) (int) (p_value * 127.0f);
}

// FUNCTION: LEGORACERS2 0x4487a0
int cAIObject::VTable0x50()
{
	return sizeof(*this);
}

// FUNCTION: LEGORACERS2 0x448f40
void cAIObject::FUN_004a2fe0()
{
	if (m_unk0x8c) {
		m_unk0x8c->FUN_004a2fe0();
	}
	FUN_0044ae80();
	cObject::FUN_004a2fe0();
	FUN_0044ab90();
	cControllerRecord* record = g_unk0x54a330->FUN_004b7f60(this, 0, 0, 1);
	if (record) {
		cAIDevice* device = (cAIDevice*) record->FUN_004b7dd0();
		if (device) {
			device->VTable0x44();
			device->VTable0x18(0);
		}
	}
	((cAIRegistry*) &g_unk0x5543f8)->FUN_00409fe0(this);
	if (m_unk0x8c) {
		delete m_unk0x8c;
	}
}

// FUNCTION: LEGORACERS2 0x449640
void cAIObject::FUN_00449640(int p_mode)
{
	if (m_unk0x68 != 2 && p_mode == 2) {
		cAIDriver* driver = (cAIDriver*) m_unk0x88->FUN_004b61f0(m_unk0x1e8);
		driver->VTable0x58();
	}
	m_unk0x68 = p_mode;
	if (g_unk0x554450 != 3) {
		m_unk0x88->FUN_00489970(m_unk0x1e8, 0);
	}
}

// FUNCTION: LEGORACERS2 0x4496a0
void cAIObject::FUN_004496a0(int p_flag)
{
	if (p_flag) {
		VTable0x78();
	}
	VTable0x7c(p_flag);
	VTable0x74(p_flag);
}

// FUNCTION: LEGORACERS2 0x4496d0
void cAIObject::FUN_004496d0(cGeneralMobile* p_a, cGeneralMobile* p_b)
{
	if (g_unk0x554450 != 3) {
		m_unk0x88->FUN_004b61b0(p_a, p_b);
		if (g_unk0x554450 == 4) {
			g_unk0x554474->m_unk0x64->FUN_004bc690(p_a, p_b);
		}
	}
	m_unk0x1e8 = p_b;
}

// FUNCTION: LEGORACERS2 0x449730
void cAIObject::FUN_00449730()
{
	cAIDriver* driver = (cAIDriver*) m_unk0x88->FUN_004b61f0(m_unk0x1e8);
	driver->VTable0x5c();
}

// FUNCTION: LEGORACERS2 0x44a160
void cAIObject::FUN_0044a160(float p_time)
{
	p_time = p_time + m_unk0x190;
	m_unk0x190 = p_time;
	if (p_time > 1.0f) {
		m_unk0x190 = 1.0f;
		return;
	}
	if (p_time < 0.0f) {
		m_unk0x190 = 0.0f;
	}
}

// FUNCTION: LEGORACERS2 0x44a1b0
void cAIObject::FUN_0044a1b0(float p_time)
{
	if (m_unk0x198 != 0.0f) {
		if (m_unk0x190 != 0.0f && m_unk0x194 == 0.0f) {
			if (*(int*) &m_unk0x190 == 0x3f800000) {
				m_unk0x194 = 0.5f;
			}
			else {
				m_unk0x194 = 0.25f;
			}
		}
		if (m_unk0x190 > 0.0f) {
			m_unk0x190 = m_unk0x190 - p_time * 0.2f;
			if (m_unk0x190 <= 0.0f) {
				m_unk0x190 = 0.0f;
				m_unk0x194 = 0.0f;
				m_unk0x198 = 0.0f;
				return;
			}
		}
	}
	else {
		m_unk0x194 = 0.0f;
		m_unk0x198 = 0.0f;
		return;
	}
	m_unk0x198 = 0.0f;
}

// FUNCTION: LEGORACERS2 0x44a280
void cAIObject::VTable0x3c(int p_name, int p_data)
{
	const sName24* name = (const sName24*) p_name;
	if (name->FUN_inline_Equals(&g_unk0x577078)) {
		if (m_unk0x11c == 0 || m_unk0x11c->m_unk0x46530 != 2) {
			sAIMessage message;
			message.m_unk0x00 = this;
			message.m_unk0x04 = (void*) p_data;
			g_unk0x5544a4->VTable0x3c(&g_unk0x576f80, &message);
		}
	}
	if (name->FUN_inline_Equals(&g_unk0x577030)) {
		if (g_unk0x554450 == 6) {
			g_unk0x5544b4->VTable0x6c();
			return;
		}
		cAIEntity* entity = g_unk0x5544a4->FUN_00490130(this);
		if (entity == 0) {
			return;
		}
		entity->VTable0x3c(&g_unk0x577030, (void*) p_data);
		return;
	}
	if (name->FUN_inline_Equals(&g_unk0x577060)) {
		if (m_unk0x68 == 1) {
			FUN_0044abd0(4);
			g_unk0x554484->FUN_00411260((void*) p_data);
		}
	}
	if (name->FUN_inline_Equals(&g_unk0x576f50)) {
		if (m_unk0x68 == 1) {
			g_unk0x554484->FUN_004113e0((void*) p_data);
		}
	}
	if (name->FUN_inline_Equals(&g_unk0x576fc8)) {
		VTable0x80(4, 255.0f, 0);
	}
	if (name->FUN_inline_Equals(&g_unk0x577048)) {
		VTable0x80(5, 0.0f, 0);
		((cAIDriver*) p_data)->VTable0x60();
	}
	if (name->FUN_inline_Equals(&g_unk0x576fe0)) {
		VTable0x80(3, 170.0f, 0);
	}
	if (name->FUN_inline_Equals(&g_unk0x576f98)) {
		VTable0x80(9, 200.0f, 0);
	}
	if (name->FUN_inline_Equals(&g_unk0x576f68)) {
		if (m_unk0x68 == 1) {
			g_unk0x5544b4->VTable0x68((void*) p_data);
		}
	}
}

// FUNCTION: LEGORACERS2 0x44a4c0
void cAIObject::FUN_0044a4c0()
{
	int old = m_unk0xdc;
	m_unk0xdc = 5;
	m_unk0xe0 = old;
}

// FUNCTION: LEGORACERS2 0x44a4e0
void cAIObject::FUN_0044a4e0()
{
	m_unk0xdc = m_unk0xe0;
}

// FUNCTION: LEGORACERS2 0x44a4f0
sAIInput* cAIObject::FUN_0044a4f0(int p_flag)
{
	if (p_flag || m_unk0x68 == 1 || m_unk0x68 == 3) {
		return (sAIInput*) &m_unk0xb0;
	}
	return (sAIInput*) &m_unk0xc4;
}

// FUNCTION: LEGORACERS2 0x44a520
sAIInput* cAIObject::FUN_0044a520(int p_flag)
{
	if (p_flag || m_unk0x68 == 1 || m_unk0x68 == 3) {
		return (sAIInput*) &m_unk0xb4;
	}
	return (sAIInput*) &m_unk0xc8;
}

// FUNCTION: LEGORACERS2 0x44a550
void cAIObject::FUN_0044a550(int p_flag)
{
	if (p_flag != 0) {
		m_unk0xd8 = m_unk0xd8 | 1;
	}
	else {
		m_unk0xd8 = m_unk0xd8 & 0xfffffffe;
	}
	if (g_unk0x554450 != 3) {
		m_unk0x88->FUN_00489970(m_unk0x1e8, p_flag);
	}
}

// FUNCTION: LEGORACERS2 0x44a590
cAIReplay* cAIReplay::FUN_0044a590(unsigned int p_flags)
{
	m_unk0x00 = 0;
	m_unk0x46530 = (p_flags >> 3) & 3;
	m_unk0x46534 = p_flags & 3;
	m_unk0x08 = 0;
	m_unk0x0c = 0;
	m_unk0x04 = 0;
	return this;
}

// FUNCTION: LEGORACERS2 0x44a5c0
void cAIReplay::FUN_0044a5c0(sAIReplayTarget* p_object)
{
	m_unk0x00 = 0;
	m_unk0x08 = 0;
	m_unk0x0c = 0;
	m_unk0x04 = 0;
	if (m_unk0x46530 == 2) {
		p_object->m_unk0x70 = 1.0f;
	}
}

// FUNCTION: LEGORACERS2 0x44a870
int cAIObject::FUN_0044a870()
{
	cAIEntity* entity = g_unk0x5544a4->FUN_00490130(this);
	if (entity != 0 && entity->m_unk0x180 == 7) {
		return 0;
	}
	if (m_unk0x19c > 0.0f) {
		return 10;
	}
	if (m_unk0x1a0 > 0.0f) {
		return 9;
	}
	if (m_unk0x198 != 0.0f) {
		return 6;
	}
	if (m_unk0x1a4 > 0.0f) {
		return 5;
	}
	if (m_unk0xdc != 2) {
		return m_unk0x120->m_unk0x3c != 1 ? 4 : 7;
	}
	return 3;
}

// FUNCTION: LEGORACERS2 0x44ab90
void cAIObject::FUN_0044ab90()
{
	cSoundManager* sound = FUN_004af2f0(1);
	cSoundVoice** voice = &m_unk0x1d0[5];
	int i = 6;
	do {
		if (*voice != 0) {
			sound->VTable0x3c(*voice);
			*voice = 0;
		}
		voice--;
		i--;
	} while (i != 0);
}

// FUNCTION: LEGORACERS2 0x44ace0
void cAIObject::FUN_0044ace0(sAIVoiceRecord* p_record)
{
	m_unk0x1c4 = p_record->m_unk0x00;
	m_unk0x1c8 = *(int*) &p_record->m_unk0x04;
}

// FUNCTION: LEGORACERS2 0x44ad00
void cAIObject::FUN_0044ad00(int p_value)
{
	m_unk0x1cc = p_value;
}

// FUNCTION: LEGORACERS2 0x44ad10
void cAIObject::FUN_0044ad10()
{
	m_unk0x1c4 = -1;
	*(short*) &m_unk0x1c8 = -1;
}

// FUNCTION: LEGORACERS2 0x44ad30
void cAIObject::FUN_0044ad30()
{
	m_unk0x1cc = -1;
}

// FUNCTION: LEGORACERS2 0x44ae80
void cAIObject::FUN_0044ae80()
{
	if (FUN_0044b060() == 1) {
		g_renderer->FUN_004c0ee0(m_unk0x1b4, 1);
		g_renderer->FUN_004c1050(m_unk0x1b8);
	}
}

// FUNCTION: LEGORACERS2 0x44b060
int cAIObject::FUN_0044b060()
{
	if (g_unk0x53e3c0->m_unk0x04 != 0) {
		if (m_unk0x64 == 2) {
			return 1;
		}
		if (m_unk0x78 > 0.0f) {
			return 1;
		}
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x44abd0
void cAIObject::FUN_0044abd0(int p_index)
{
	cSoundVoice* voice = m_unk0x1d0[p_index];
	if (voice != 0) {
		voice->VTable0x34();
	}
	float level;
	switch (p_index) {
	case 2:
		level = k_unk0x53195c;
		break;
	case 3:
		level = k_unk0x531958;
		break;
	case 1:
		level = k_unk0x531954;
		break;
	case 4:
		level = 5.0f;
		break;
	case 5:
		level = k_unk0x531950;
		break;
	default:
		return;
	}
	if (g_unk0x56ec44 == 0.0f) {
		g_unk0x56ec44 = level;
		cSoundManager* sound = FUN_004af2f0(1);
		float left;
		sound->VTable0x6c(&left, &left);
		float volume = 0.11f;
		g_unk0x56ec48 = left;
		if (left < 0.11f) {
			volume = left;
		}
		g_unk0x56ec4c = this;
		sound->VTable0x68(volume, volume);
		return;
	}
	if (level > g_unk0x56ec44) {
		g_unk0x56ec44 = level;
		g_unk0x56ec4c = this;
	}
}

// FUNCTION: LEGORACERS2 0x44aec0
void cAIObject::FUN_0044aec0()
{
	if (m_unk0x1b4 != -1 && m_unk0x1a8 > 0.0f) {
		if (m_unk0x1ac - 0.2f < m_unk0x1a8) {
			m_unk0x1b0 = 1.0f - (m_unk0x1ac - m_unk0x1a8) * 5.0f;
		}
		else {
			float limit = m_unk0x1ac - 2.0f;
			if (limit < m_unk0x1a8) {
				m_unk0x1b0 = 0.0f;
			}
			else {
				m_unk0x1b0 = (limit - m_unk0x1a8) / limit;
			}
		}
		((cAIRegistry*) &g_unk0x5543f8)->FUN_0045e9b0(m_unk0x48, *(int*) &m_unk0x1b0);
		m_unk0x1a8 = m_unk0x1a8 - g_unk0x5790d0;
		if (m_unk0x1a8 < 0.0f) {
			m_unk0x1a8 = 0.0f;
			FUN_0044ad10();
			FUN_0044ad30();
		}
	}
}

// FUNCTION: LEGORACERS2 0x44afb0
void cAIObject::FUN_0044afb0(int p_unused)
{
	if (m_unk0x1b4 != -1 && g_unk0x53e3c0->m_unk0x04 != 0) {
		if (m_unk0x64 != 2) {
			cAIHudSub* sub = (cAIHudSub*) ((char*) g_unk0x554484 + 0x1dfc);
			if (sub->FUN_00410e70(1) == 0) {
				return;
			}
		}
		if (m_unk0x1a8 <= 0.0f) {
			sAIVoiceRecord record;
			record.m_unk0x04 = (short) m_unk0x1b4;
			record.m_unk0x00 = 1;
			record.m_unk0x06 = 0;
			record.m_unk0x07 = 0;
			FUN_0044ace0(&record);
			FUN_0044ad00(m_unk0x1b8);
			FUN_0044aec0();
			m_unk0x1a8 = 2.5f;
			m_unk0x1ac = 2.5f;
		}
	}
}

// FUNCTION: LEGORACERS2 0x44b0a0
int __fastcall FUN_0044b0a0(cAIObject* p_object)
{
	cAIEntity* entity = g_unk0x5544a4->FUN_00490130(p_object);
	if (entity == 0) {
		return (int) entity;
	}
	if (entity->m_unk0x180 == 7) {
		return entity->m_unk0x184 == 5;
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x44a5f0
void cAIReplay::FUN_0044a5f0(sAIReplayTarget* p_object)
{
	unsigned int count = m_unk0x0c;
	if (count == m_unk0x04) {
		m_unk0x00 = 0;
		p_object->m_unk0x70 = 1.0f;
	}
	else {
		unsigned int step = count < m_unk0x04 - 1 ? 3 : m_unk0x10;
		if (m_unk0x08 % step == 0) {
			sVec3* position = (sVec3*) ((char*) this + count * 16 + 0x14);
			m_unk0x46514 = *position;
			m_unk0x46520.FUN_004a5440(*(sPackedQuat*) ((char*) this + (count + 2) * 16));
			m_unk0x0c = m_unk0x0c + 1;
			m_unk0x08 = m_unk0x08 + 1;
		}
		else {
			sQuat current;
			current.FUN_004a5440(m_unk0x14[count].m_rot);
			sQuat previous;
			previous.FUN_004a5440(m_unk0x14[m_unk0x0c - 1].m_rot);
			float t = (float) (int) (m_unk0x08 % step) / (float) (int) step;
			m_unk0x46514.FUN_004a4ce0(m_unk0x14[m_unk0x0c].m_pos, m_unk0x14[m_unk0x0c - 1].m_pos, t);
			m_unk0x46520.FUN_004a5780(current, previous, t);
			p_object->m_unk0x70 = 0.75f;
			m_unk0x08 = m_unk0x08 + 1;
		}
	}
}

// FUNCTION: LEGORACERS2 0x44a710
void cAIReplay::FUN_0044a710()
{
	if (g_unk0x554474->m_unk0x58 == 2 && m_unk0x0c < 18000) {
		if (m_unk0x08 % 3 == 0) {
			m_unk0x14[m_unk0x0c].m_pos = m_unk0x46514;
			sPackedQuat* packed = &m_unk0x14[m_unk0x0c].m_rot;
			m_unk0x0c = m_unk0x0c + 1;
			packed->FUN_004a5380(m_unk0x46520);
		}
		m_unk0x08 = m_unk0x08 + 1;
	}
}

// FUNCTION: LEGORACERS2 0x44a780
void cAIReplay::FUN_0044a780(int p_save)
{
	cAIReplay* target;
	char* copyDestination;
	if (m_unk0x46530 == 1) {
		m_unk0x10 = m_unk0x08 % 3;
		if (m_unk0x10 == 0) {
			m_unk0x10 = 3;
		}
		target = g_unk0x53e3c0->m_unk0x28[m_unk0x46534]->m_unk0x11c;
		if (m_unk0x0c < 18000) {
			m_unk0x04 = m_unk0x0c;
			m_unk0x14[m_unk0x0c].m_pos = m_unk0x46514;
			sPackedQuat* packed = &m_unk0x14[m_unk0x0c].m_rot;
			packed->FUN_004a5380(m_unk0x46520);
			if (p_save == 1) {
				p_save = (int) &m_unk0x14;
				copyDestination = (char*) &target->m_unk0x14;
				COPY_VARS(copyDestination, p_save, 0x46500, copyReplay);
				target->m_unk0x04 = m_unk0x04;
				target->m_unk0x10 = m_unk0x10;
			}
		}
		target->m_unk0x00 = 1;
		target->m_unk0x08 = 0;
		target->m_unk0x0c = 0;
		m_unk0x04 = 0;
		m_unk0x08 = 0;
		m_unk0x0c = 0;
	}
}

// Not matched yet (over 600 bytes, or too many unknown callees).

// STUB: LEGORACERS2 0x4484b0
cAIObject::cAIObject(sObjectDesc* p_desc) : cObject(9, p_desc, 0) {}

// STUB: LEGORACERS2 0x448980
void cAIObject::FUN_004a2f10() {}

// STUB: LEGORACERS2 0x448fc0
int cAIObject::VTable0x18(float p_time)
{
	return 0;
}

// STUB: LEGORACERS2 0x449750
int cAIObject::FUN_00449750(int p_a, int p_b, int p_c, int p_d)
{
	return 0;
}

// STUB: LEGORACERS2 0x44a920
void cAIObject::FUN_0044a920() {}

// STUB: LEGORACERS2 0x44ad40
void cAIObject::FUN_0044ad40() {}

// STUB: LEGORACERS2 0x4487b0
cAIObject* FUN_004487b0(int p_player)
{
	return 0;
}

#include "aisupervisor.h"
#include "inputstate.h"
inline void sAIAnalog::FUN_004b92b0(const sAIInput* p_state) { ((sInputDeviceRecord*) this)->FUN_004b92b0((const sRawInput*) p_state); }
#include "bergai.h"

#include <math.h>
#include <stdio.h>

#include "asmmem.h"
#include "camera.h"
#include "carai.h"
#include "checkpoint.h"
#include "controller.h"
#include "factoryrefs.h"
#include "maths.h"
#include "reverb.h"
#include "model.h"
#include "window.h"
#include "stubs.h"
#include "unk447190.h"

// ci-ui merge: views of other units forward inline to the real classes.
#include "gameprogress.h"
#include "gamemanager.h"
inline void cAIRegistry::FUN_00409fc0(cObject* p_object) { ((cGameManager*) this)->FUN_00409fc0((cGmPlayerObj*) p_object); }
inline void cAIRegistry::FUN_00409fe0(cObject* p_object) { ((cGameManager*) this)->FUN_00409fe0((cGmPlayerObj*) p_object); }

// The concrete class made for kinds 1, 3, 5, 6 (constructor 0x4472c0).
typedef cUnk0x53180c cAIObject0x4472c0;

// Raw access to the members that have no name yet.
#define AT(T, p, off) (*(T*) ((char*) (p) + (off)))
#define AF(T, off) AT(T, this, off)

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

// GLOBAL: LEGORACERS2 0x56ec44
float g_unk0x56ec44;

// GLOBAL: LEGORACERS2 0x56ec48
float g_unk0x56ec48;

// GLOBAL: LEGORACERS2 0x56ec4c
cAIObject* g_unk0x56ec4c;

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
			FUN_inline_AIMode()->m_unk0x64->FUN_004bc690(p_a, p_b);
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
void cAIObject::VTable0x3c(const sName24* p_name, void* p_data)
{
	const sName24* name = p_name;
	if (name->FUN_inline_Equals(&g_hitAPickup)) {
		if (m_unk0x11c == 0 || m_unk0x11c->m_unk0x46530 != 2) {
			sAIMessage message;
			message.m_unk0x00 = this;
			message.m_unk0x04 = (void*) p_data;
			FUN_inline_AIEvents()->VTable0x3c(&g_playerWantsWeapon, &message);
		}
	}
	if (name->FUN_inline_Equals(&g_hitARacer)) {
		if (g_unk0x554450 == 6) {
			FUN_inline_AIOverlay()->VTable0x6c();
			return;
		}
		cAIEntity* entity = FUN_inline_AIEvents()->FUN_00490130(this);
		if (entity == 0) {
			return;
		}
		entity->VTable0x3c(&g_hitARacer, (void*) p_data);
		return;
	}
	if (name->FUN_inline_Equals(&g_hitAGoldenBrick)) {
		if (m_unk0x68 == 1) {
			FUN_0044abd0(4);
			g_unk0x554484->FUN_00411260((cSaveTracked*) p_data);
		}
	}
	if (name->FUN_inline_Equals(&g_hitABonusVortex)) {
		if (m_unk0x68 == 1) {
			g_unk0x554484->FUN_004113e0((cSaveTracked*) p_data);
		}
	}
	if (name->FUN_inline_Equals(&g_hitByCorkScrew)) {
		VTable0x80(4, 255.0f, 0);
	}
	if (name->FUN_inline_Equals(&g_hitBySlizer)) {
		VTable0x80(5, 0.0f, 0);
		((cAIDriver*) p_data)->VTable0x60();
	}
	if (name->FUN_inline_Equals(&g_hitByBloodhound)) {
		VTable0x80(3, 170.0f, 0);
	}
	if (name->FUN_inline_Equals(&g_hitAnIceSpike)) {
		VTable0x80(9, 200.0f, 0);
	}
	if (name->FUN_inline_Equals(&g_hitABonusPickup)) {
		if (m_unk0x68 == 1) {
			FUN_inline_AIOverlay()->VTable0x68((void*) p_data);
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
sAIAnalog* cAIObject::FUN_0044a520(int p_flag)
{
	if (p_flag || m_unk0x68 == 1 || m_unk0x68 == 3) {
		return (sAIAnalog*) &m_unk0xb4;
	}
	return (sAIAnalog*) &m_unk0xc8;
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
	cAIEntity* entity = FUN_inline_AIEvents()->FUN_00490130(this);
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
	if (FUN_inline_AIGame()->m_unk0x04 != 0) {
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
		g_unk0x5543f8.FUN_0045e9b0(m_unk0x48, m_unk0x1b0);
		m_unk0x1a8 = m_unk0x1a8 - g_unk0x5790d0;
		if (m_unk0x1a8 < 0.0f) {
			m_unk0x1a8 = 0.0f;
			FUN_0044ad10();
			FUN_0044ad30();
		}
	}
}

// FUNCTION: LEGORACERS2 0x44afb0
void cAIObject::FUN_0044afb0(float p_unused)
{
	if (m_unk0x1b4 != -1 && FUN_inline_AIGame()->m_unk0x04 != 0) {
		if (m_unk0x64 != 2) {
			cSaveGame* save = g_unk0x554484;
			if (save->m_medals.FUN_00410e70(1) == 0) {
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
	cAIEntity* entity = FUN_inline_AIEvents()->FUN_00490130(p_object);
	if (entity == 0) {
		return 0;
	}
	if (entity->m_unk0x180 != 7) {
		return 0;
	}
	return entity->m_unk0x184 == 5;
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
		unsigned int step = count >= m_unk0x04 - 1 ? m_unk0x10 : 3;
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
	if (FUN_inline_AIMode()->m_unk0x58 == 2 && m_unk0x0c < 18000) {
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
		target = FUN_inline_AIGame()->m_unk0x28[m_unk0x46534]->m_unk0x11c;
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

// FUNCTION: LEGORACERS2 0x4484b0
cAIObject::cAIObject(sObjectDesc* p_desc) : cObject(9, p_desc, 0)
{
	sAIObjectDesc* desc = (sAIObjectDesc*) p_desc;
	AF(int, 0x58) = desc->m_unk0x34;
	AF(int, 0x5c) = desc->m_unk0x38;
	m_unk0x64 = desc->m_unk0x3c;
	m_unk0x68 = desc->m_unk0x40;
	AF(int, 0x6c) = desc->m_unk0x40;
	AF(int, 0x70) = 0;
	AF(float, 0x74) = desc->m_unk0x50;
	AF(float, 0x78) = desc->m_unk0x54;
	AF(float, 0x7c) = desc->m_unk0x58;
	AF(int, 0x80) = 1;
	AF(int, 0x84) = 0;
	m_unk0x88 = 0;
	m_unk0x8c = 0;
	m_unk0xa8 = (cObject*) desc->m_unk0x48;
	m_unk0xac = 0;
	int i;
	for (i = 0; i < 2; i++) {
		((sUnk0x448750*) &m_unk0xb0)->FUN_00448750(i, 0);
	}
	AF(unsigned char, 0xb0) = 0;
	AF(unsigned char, 0xb1) = 0;
	AF(int, 0xc0) = 0;
	AF(int, 0xbc) = 0;
	AF(int, 0xb8) = 0;
	AF(int, 0xb4) = 0;
	for (i = 0; i < 2; i++) {
		((sUnk0x448750*) &m_unk0xc4)->FUN_00448750(i, 0);
	}
	AF(unsigned char, 0xc4) = 0;
	AF(unsigned char, 0xc5) = 0;
	AF(int, 0xd4) = 0;
	AF(int, 0xd0) = 0;
	AF(int, 0xcc) = 0;
	AF(int, 0xc8) = 0;
	AF(int, 0xd8) = 0;
	AF(float, 0xe4) = 1.0f;
	AF(int, 0xe8) = 0;
	AF(int, 0xec) = 0;
	AF(unsigned char, 0xf0) = 0;
	AF(unsigned char, 0xf1) = 0;
	AF(unsigned char, 0xf2) = 0;
	AF(unsigned char, 0xf3) = 0;
	AF(short, 0xf4) = 0;
	AF(short, 0xf6) = 2;
	AF(cAITilt, 0xf8).FUN_0044cb80();
	AF(int, 0x110) = 0;
	AF(int, 0x120) = 0;
	AF(int, 0x124) = 0;
	AF(float, 0x128) = 1.0f;
	AF(int, 0x130) = 0;
	AF(int, 0x134) = 0;
	AF(int, 0x138) = 0;
	sQuat* first = &AF(sQuat, 0x13c);
	first->m_x = 0.0f;
	first->m_y = 0.0f;
	first->m_z = 0.0f;
	first->m_w = 1.0f;
	AF(int, 0x14c) = 0;
	AF(int, 0x150) = 0;
	AF(int, 0x154) = 0;
	sQuat* second = &AF(sQuat, 0x158);
	second->m_x = 0.0f;
	second->m_y = 0.0f;
	second->m_z = 0.0f;
	second->m_w = 1.0f;
	AF(int, 0x190) = 0;
	AF(int, 0x194) = 0;
	AF(int, 0x198) = 0;
	AF(int, 0x1b4) = -1;
	AF(int, 0x1bc) = 1;
	AF(int, 0x1c0) = 0;
	AF(int, 0x1c4) = -1;
	AF(short, 0x1c8) = -1;
	AF(unsigned char, 0x1ca) = 0xf;
	AF(unsigned char, 0x1cb) = 3;
	AF(int, 0x1ec) = 0;
	AF(int, 0x1f0) = 0;
	first->FUN_004a5310();
	AF(int, 0x60) = (AF(int, 0x58) + 8) * 0x80;
	m_unk0x90 = sName24("cINVALIDAIObject");
	for (i = 0; i < 6; i++) {
		m_unk0x1d0[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4487b0
cAIObject* FUN_004487b0(int p_player)
{
	char* slot = (char*) FUN_inline_AIGame() + p_player * 0x344 + 0x4c;
	char name[24];
	sprintf(name, "Player %d", p_player);
	cObject* player = 0;
	if (AT(int, slot, 0x10) != -1) {
		player = FUN_inline_AIPlayers()[AT(int, slot, 0x10)];
	}
	sAIObjectDesc* desc = (sAIObjectDesc*) g_unk0x554508[AT(int, slot, 0)];
	((sObjectDesc*) desc)->m_name = sName24(name);
	desc->m_unk0x48 = player;
	desc->m_unk0x40 = AT(int, slot, 0xc);
	desc->m_unk0x3c = AT(int, slot, 8);
	desc->m_unk0x34 = AT(int, slot, 0);
	desc->m_unk0x38 = AT(int, slot, 4);
	desc->m_unk0x44 = AT(int, slot, 0x18);
	desc->m_unk0x4c = AT(int, slot, 0x1c);
	*(int*) &desc->m_unk0x50 = AT(int, slot, 0x338);
	*(int*) &desc->m_unk0x54 = AT(int, slot, 0x33c);
	*(int*) &desc->m_unk0x58 = AT(int, slot, 0x340);
	cAIObject* object;
	switch (desc->m_unk0x3c) {
	case 1:
	case 3:
	case 5:
	case 6:
		object = new cAIObject0x4472c0((sObjectDesc*) desc);
		break;
	case 2:
		object = new cAIObject0x445ef0((sObjectDesc*) desc);
		break;
	case 4:
		object = new cBergAIObject((sObjectDesc*) desc);
		break;
	default:
		object = 0;
		break;
	}
	object->m_unk0x11c = 0;
	if (desc->m_unk0x44 != 0) {
		cAIReplay* replay = (cAIReplay*) operator new(sizeof(cAIReplay));
		if (replay != 0) {
			replay = replay->FUN_0044a590(desc->m_unk0x44);
		}
		object->m_unk0x11c = replay;
		if (replay != 0) {
			AT(int, object, 0x114) = replay->m_unk0x46534;
			AT(int, object, 0x118) = replay->m_unk0x46530;
			if ((desc->m_unk0x44 & 0x18) == 0x10) {
				int value = AT(int, FUN_inline_AIGame()->m_unk0x28[desc->m_unk0x44 & 3], 0x60);
				AT(float, object, 0x70) = 1.0f;
				AT(int, object, 0x60) = value;
			}
		}
	}
	object->FUN_004a2f10();
	return object;
}

// One player's set-up record in the game state (0x344 bytes from +0x4c, indexed by the player number at 0x58).
struct sAIPlayerSetup {
	char m_unk0x00[0x08];
	int m_unk0x08; // 0x08
	int m_unk0x0c; // 0x0c
	char m_unk0x10[0x14 - 0x10];
	int m_unk0x14; // 0x14 start position
	char m_unk0x18[0x20 - 0x18];
	int m_unk0x20; // 0x20 settings row
	char m_unk0x24[0x30 - 0x24];
	struct {
		char m_unk0x00[0x0c];
		int m_unk0x0c; // 0x0c
		int m_unk0x10; // 0x10
	} m_rows[(0x314 - 0x30) / 0x14]; // 0x30
	char m_unk0x314[0x344 - 0x314];  // 0x314
};

// Two bytes and a word, built in place (the original constructs a temporary and copies it as a dword).
struct sAIButtonState {
	sAIButtonState(unsigned char p_a, unsigned char p_b, short p_c)
	{
		m_c = p_c;
		m_a = p_a;
		m_b = p_b;
	}
	unsigned char m_a;
	unsigned char m_b;
	short m_c;
};

inline void FUN_inline_SetQuat(sQuat* p_quat, sVec3 p_v, float p_w)
{
	p_quat->m_x = p_v.m_x;
	p_quat->m_y = p_v.m_y;
	p_quat->m_z = p_v.m_z;
	p_quat->m_w = p_w;
}

// FUNCTION: LEGORACERS2 0x448980
void cAIObject::FUN_004a2f10()
{
	if ((m_flags & 0x800000) == 0) {
		m_unk0x88 = 0;
		if (g_unk0x554450 == 4) {
			m_unk0x88 = FUN_inline_AIMode()->m_unk0x68;
		}
		else if (g_unk0x554450 == 5) {
			m_unk0x88 = (cAIManager*) FUN_004a37f0(&sName24("AI Supervisor Battle"), 1, 0);
		}
		else if (g_unk0x554450 == 6) {
			m_unk0x88 = (cAIManager*) FUN_004a37f0(&sName24("AI Supervisor Bonus"), 1, 0);
		}
		else if (g_unk0x554450 == 3) {
			m_unk0x88 = (cAIManager*) FUN_004a37f0(&sName24("AI Supervisor Explore"), 0, 0);
			if (m_unk0x88 == 0) {
				m_unk0x88 = (cAIManager*) FUN_004a37f0(&sName24("AI Supervisor Foyer"), 1, 0);
			}
		}
		((cAIRegistry*) &g_unk0x5543f8)->FUN_00409fc0(this);
		cControllerRecord* record = g_unk0x54a330->FUN_004b7f60(this, 0, 0, 1);
		if (record) {
			cAIDevice* device = (cAIDevice*) record->FUN_004b7dd0();
			if (device) {
				device->VTable0x18(1);
			}
		}
		if (FUN_inline_AIModeHolder()->m_unk0x5c != 3) {
			g_unk0x549fbc->VTable0x6c(AF(int, 0x5c), g_unk0x54a330->FUN_004b7f60(this, 0, 0, 1));
		}
		if (m_unk0x88 != 0) {
			m_unk0x8c = m_unk0x88->FUN_004b60d0(m_unk0x1e8, m_unk0x90, 1);
		}
		FUN_0044a920();
		FUN_0044ad40();
	}
	cObject::FUN_004a2f10();
	m_unk0x1a8 = 0.0f;
	m_unk0x1ac = 0.0f;
	m_unk0x1b0 = 1.0f;
	FUN_0044ad10();
	FUN_0044ad30();
	if (m_unk0x88 != 0) {
		m_unk0x8c->FUN_004a2f10();
		unsigned int& flags = m_unk0x8c->m_flags;
		flags = flags | 0x400000;
		m_unk0x88->FUN_00489970(m_unk0x1e8, 1);
	}
	if (m_unk0xa8 != 0) {
		AT(int, m_unk0xa8, 0x180) = (int) m_unk0x1e8;
	}
	AF(int, 0xd8) = 0;
	AF(int, 0x12c) = 0x42b40000;
	AF(int, 0x124) = 0;
	sAIPlayerSetup* setup = &((sAIPlayerSetup*) ((char*) FUN_inline_AIGame() + 0x4c))[AF(int, 0x58)];
	AF(int, 0x64) = setup->m_unk0x08;
	FUN_00449640(setup->m_unk0x0c);
	AF(int, 0x6c) = setup->m_unk0x0c;
	AF(float, 0xe4) = 1.0f;
	AF(int, 0xe8) = 0;
	AF(int, 0xec) = 0;
	unsigned char zero = (unsigned char) FUN_inline_FloatToInt(0.0f);
	AF(unsigned char, 0xf0) = zero;
	AF(unsigned char, 0xf1) = zero;
	AF(unsigned char, 0xf2) = zero;
	AF(unsigned char, 0xf3) = zero;
	AF(short, 0xf4) = 0;
	AF(int, 0x110) = 0;
	AF(cAITilt, 0xf8).FUN_0044cb90();
	AF(cAIObject*, 0x100) = this;
	AF(int, 0x190) = 0;
	AF(float, 0x128) = 1.0f;
	AF(int, 0x194) = 0;
	AF(int, 0x198) = 0;
	AF(int, 0x19c) = 0;
	AF(int, 0x1a0) = 0;
	AF(int, 0x1a4) = 0;
	if (m_unk0x68 != 4) {
		AF(int, 0x70) = 0;
	}
	AF(int, 0x80) = 1;
	AF(sAIButtonState, 0xb0) = sAIButtonState(0, 0, 0);
	AF(sAIButtonState, 0xc4) = sAIButtonState(0, 0, 0);
	AF(int, 0xc0) = 0;
	AF(int, 0xbc) = 0;
	AF(int, 0xb8) = 0;
	AF(int, 0xb4) = 0;
	AF(int, 0xd4) = 0;
	AF(int, 0xd0) = 0;
	AF(int, 0xcc) = 0;
	AF(int, 0xc8) = 0;
	AF(sVec3, 0x130) = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	FUN_inline_SetQuat(&AF(sQuat, 0x13c), FUN_inline_Vec3(0.0f, 0.0f, 0.0f), 1.0f);
	int mode = g_unk0x554450;
	if (mode == 4) {
		FUN_004496a0(1);
	}
	if (mode != 3) {
		char name[24];
		if (g_unk0x554450 == 4) {
			sprintf(name, "Track %d Pos %d", FUN_inline_AIGame()->m_unk0x10, setup->m_unk0x14);
		}
		else if (g_unk0x554450 == 5) {
			sprintf(name, "Battle Pos %d", setup->m_unk0x14);
		}
		else if (AF(int, 0x58) == 0) {
			sprintf(name, "Bonus Start");
		}
		else {
			sprintf(name, "Guard Pos %i", AF(int, 0x58));
		}
		if (FUN_004b4a60("/startpos") != 0) {
			FUN_004b4a80("/startpos", name, 0x17);
		}
		sName24 key(name);
		cObject* start = FUN_004a37f0(&key, 1, 0);
		sVec3 position = *(sVec3*) ((char*) start + 0x58);
		if (AF(int, 0x64) == 2) {
			position.m_y = position.m_y + 10.0f;
		}
		VTable0x5c(&position, 1);
		VTable0x60((sQuat*) ((char*) start + 100), 1);
		if (mode == 4) {
			m_unk0x120 = (sAIState*) FUN_inline_AIMode()->m_unk0x64->FUN_004bc5a0((cGeneralMobile*) m_unk0x1e8, 1);
		}
	}
	else {
		FUN_00449640(1);
		if (m_unk0xa8 != 0) {
			m_unk0xac = 1;
		}
		FUN_004496a0(0);
	}
	int row = setup->m_unk0x20;
	g_unk0x554498->FUN_00405cf0(setup->m_rows[row].m_unk0x0c, setup->m_rows[row].m_unk0x10,
								setup->m_unk0x314, 0);
	AF(sVec3, 0x180) = FUN_inline_Vec3(0.0f, 200.0f, 0.0f);
	AF(int, 0x1c0) = 0;
	AF(int, 0x1bc) = 1;
	g_unk0x56ec44 = 0.0f;
	g_unk0x56ec48 = 0.0f;
	g_unk0x56ec4c = 0;
	if (m_unk0x11c != 0) {
		m_unk0x11c->FUN_0044a5c0((sAIReplayTarget*) this);
	}
	if (m_unk0x68 != 1) {
		AF(int, 0x1f0) = 0;
		return;
	}
	cControllerRecord* record = g_unk0x54a330->FUN_004b7f60(this, 0, 0, 1);
	if (record == 0) {
		AF(int, 0x1f0) = 0;
		return;
	}
	cAIDevice* device = (cAIDevice*) record->FUN_004b7dd0();
	if (device == 0) {
		AF(int, 0x1f0) = 0;
		return;
	}
	AF(cAIDevice*, 0x1f0) = device->VTable0x24() ? device : 0;
}

// Dot of a matrix column with a vector (file-local inline of 0x448fc0).
inline float FUN_inline_AIDot3(float p_x, float p_y, float p_z, const sVec3& p_v)
{
	return (p_z * p_v.m_z + p_y * p_v.m_y) + p_x * p_v.m_x;
}
// FUNCTION: LEGORACERS2 0x448fc0
int cAIObject::VTable0x18(float p_time)
{
	int i;
	sUnk0x448750 state;
	if (m_unk0x68 != 1 && m_unk0x68 != 3) {
		if (AF(int, 0x6c) == 1) {
			for (i = 0; i < 2; i++) {
				state.FUN_00448750(i, 0);
			}
			state.m_unk0x00 = 0;
			state.m_buttons = 0;
			g_unk0x54a330->FUN_004b8250(this, (sControllerState*) &state, 0, 1);
			AF(sAIAnalog, 0xb4).FUN_004b92b0((sAIInput*) &state);
			AF(int, 0xb0) = *(int*) &state;
		}
		else {
			AF(int, 0xc0) = 0;
			AF(int, 0xbc) = 0;
			AF(int, 0xb8) = 0;
			AF(int, 0xb4) = 0;
			for (i = 0; i < 2; i++) {
				state.FUN_00448750(i, 0);
			}
			state.m_unk0x00 = 0;
			state.m_buttons = 0;
			AF(int, 0xb0) = *(int*) &state;
		}
	}
	else {
		for (i = 0; i < 2; i++) {
			state.FUN_00448750(i, 0);
		}
		state.m_unk0x00 = 0;
		state.m_buttons = 0;
		g_unk0x54a330->FUN_004b8250(this, (sControllerState*) &state, 0, 0);
		AF(sAIAnalog, 0xb4).FUN_004b92b0((sAIInput*) &state);
		AF(int, 0xb0) = *(int*) &state;
	}
	int mode = m_unk0x68;
	if (mode != 1 && mode != 3 && mode != 4) {
		for (i = 0; i < 2; i++) {
			state.FUN_00448750(i, 0);
		}
		state.m_unk0x00 = 0;
		state.m_buttons = 0;
		cAIEntity* entity = m_unk0x88->FUN_004b61f0(m_unk0x1e8);
		*(int*) &state = AT(int, entity, 0x5c);
		AF(sAIAnalog, 0xc8).FUN_004b92b0((sAIInput*) &state);
		AF(int, 0xc4) = *(int*) &state;
	}
	else {
		AF(int, 0xd4) = 0;
		AF(int, 0xd0) = 0;
		AF(int, 0xcc) = 0;
		AF(int, 0xc8) = 0;
		for (i = 0; i < 2; i++) {
			state.FUN_00448750(i, 0);
		}
		state.m_unk0x00 = 0;
		state.m_buttons = 0;
		AF(int, 0xc4) = *(int*) &state;
		cAIReplay* replay = m_unk0x11c;
		if (replay != 0) {
			if (replay->m_unk0x46530 == 2) {
				if (replay->m_unk0x00 == 1) {
					replay->FUN_0044a5f0((sAIReplayTarget*) this);
					VTable0x5c(&m_unk0x11c->m_unk0x46514, 1);
					VTable0x60(&m_unk0x11c->m_unk0x46520, 1);
				}
			}
			else {
				sVec3* position = VTable0x54();
				m_unk0x11c->m_unk0x46514 = *position;
				sQuat* rotation = VTable0x58();
				m_unk0x11c->m_unk0x46520 = *rotation;
				m_unk0x11c->FUN_0044a710();
				unsigned int flags = m_unk0x120->m_unk0x38;
				if ((flags & 4) != 0) {
					m_unk0x11c->FUN_0044a780((((int) (char) flags) & 8U) >> 3);
				}
			}
		}
	}
	FUN_0044aec0();
	AF(cAITilt, 0xf8).FUN_0044cbe0();
	FUN_0044a1b0(p_time);
	if (AF(float, 0x19c) > 0.0f) {
		AF(float, 0x19c) = AF(float, 0x19c) - p_time;
		if (AF(float, 0x19c) < 0.0f) {
			AF(int, 0x19c) = 0;
			m_unk0xd8 = m_unk0xd8 & 0xfffffffd;
		}
	}
	if (AF(float, 0x1a0) > 0.0f) {
		AF(float, 0x1a0) = AF(float, 0x1a0) - p_time;
		if (AF(float, 0x1a0) < 0.0f) {
			AF(int, 0x1a0) = 0;
		}
	}
	if (AF(float, 0x1a4) > 0.0f) {
		AF(float, 0x1a4) = AF(float, 0x1a4) - p_time;
		if (AF(float, 0x1a4) < 0.0f) {
			AF(int, 0x1a4) = 0;
		}
	}
	if (AF(float, 0x110) > 0.0f) {
		AF(float, 0x110) -= p_time * 0.4f;
		if (AF(float, 0x110) < 0.0f) {
			AF(int, 0x110) = 0;
		}
	}
	unsigned int flags;
	if (m_unk0x68 == 1 && (FUN_0044a4f0(0)->m_flags & 0x40) != 0) {
		flags = m_unk0xd8 | 0x100;
	}
	else {
		flags = m_unk0xd8 & 0xfffffeff;
	}
	m_unk0xd8 = flags;
	if (g_unk0x56ec44 > 0.0f && this == g_unk0x56ec4c) {
		g_unk0x56ec44 = g_unk0x56ec44 - p_time;
		if (g_unk0x56ec44 <= 0.0f) {
			g_unk0x56ec44 = 0.0f;
			cSoundManager* sound = FUN_004af2f0(1);
			sound->VTable0x68(g_unk0x56ec48, g_unk0x56ec48);
			g_unk0x56ec48 = 0.0f;
			g_unk0x56ec4c = 0;
		}
	}
	unsigned int bits;
	if (m_unk0x120 != 0 && ((bits = m_unk0x120->m_unk0x38) & 1) != 0) {
		unsigned int bit2 = (((int) (char) bits) & 4U) >> 2;
		cCarAIObject* ai = (cCarAIObject*) m_unk0x88->FUN_004b61f0(m_unk0x1e8);
		cCarAICar* car = (cCarAICar*) m_unk0x1e8;
		sQuat* rotation = car->m_body.VTable0x1c();
		sVec3* position = car->m_body.VTable0x14();
		AT(sVec3, ai, 0x21c) = *position;
		AT(sQuat, ai, 0x228) = *rotation;
		sCarAITrack** track = &ai->m_unk0x68;
		if (*track != 0) {
			ai->m_unk0x270 = (int) *track;
			ai->m_unk0x274 = ai->m_unk0x6c;
			((cAISupervisor*) ai->m_unk0x60)->FUN_004b6930((cAISection**) track, &ai->m_unk0x6c, (float*) ai->m_unk0x58->m_body.VTable0x14());
			sMatrix33* matrix = ai->m_unk0x58->m_body.VTable0x18();
			sCarAINode* node = &(*track)->m_nodes[ai->m_unk0x6c];
			if (FUN_inline_AIDot3(matrix->m_m[0][2], matrix->m_m[1][2], matrix->m_m[2][2], node->m_dir) < 0.9f) {
				sVec3 none;
				sVec3 up;
				up.m_x = 0.0f;
				up.m_y = 1.0f;
				up.m_z = 0.0f;
				none.m_x = 0.0f;
				none.m_y = 0.0f;
				none.m_z = 0.0f;
				AT(sVec3, ai, 0x21c) = node->m_pos;
				AT(float, ai, 0x220) = AT(float, ai, 0x220) + 0.5f;
				AT(sQuat, ai, 0x228).FUN_004a5850(node->m_dir, none, up, 0);
			}
		}
		AT(int, ai, 0x238) = 0;
		AT(int, ai, 0x218) = 1;
		// match-only: one shared play call reached by gotos (the original copies `push kind; call` into each arm, S14).
		int kind;
		if (m_unk0x68 != 1) {
			if (AF(int, 0x6c) == 1 && m_unk0x120->m_unk0x2c > m_unk0x120->m_unk0x30 && bit2 != 0) {
				kind = (m_unk0x120->m_unk0x3c != 1) + 2;
				goto play;
			}
		}
		else {
			if (bit2 != 0) {
				sAIState* progress = m_unk0x120;
				if (progress->m_unk0x2c == progress->m_unk0x30) {
					kind = 1;
					goto play;
				}
				if (m_unk0x120->m_unk0x2c > m_unk0x120->m_unk0x30) {
					kind = (m_unk0x120->m_unk0x3c != 1) + 2;
					goto play;
				}
			}
			if ((m_unk0x120->m_unk0x38 & 2) == 0) {
				kind = 0;
play:
				FUN_0044abd0(kind);
			}
		}
	}
	return 1;
}

static inline float FUN_inline_AIAbsBits(float p_x)
{
	unsigned int bits = *(unsigned int*) &p_x & 0x7fffffff;
	return *(float*) &bits;
}
inline float FUN_inline_AILen3(float p_x, double p_y, double p_z)
{
	return (float) sqrt((p_x * p_x + p_y * p_y) + p_z * p_z);
}
inline float FUN_inline_AILen3d(double p_x, double p_y, double p_z)
{
	return (float) sqrt((p_x * p_x + p_y * p_y) + p_z * p_z);
}

// FUNCTION: LEGORACERS2 0x449750
int cAIObject::FUN_00449750(cCamera* p_camera, int* p_result, float p_distance, float p_height)
{
	if (cCinematicManager::FUN_0045ba20()->FUN_0045c210(AF(int, 0x58)) == 1) {
		return 0;
	}
	// The car (m_unk0x1e8) is re-read at every use in the original.
	if ((FUN_inline_AIView()->m_unk0x17c->m_unk0x178 & 0x400) != 0) {
		sVec3 position = *((cCarAICar*) m_unk0x1e8)->m_body.VTable0x14();
		int blocked = (int) g_unk0x5544bc->FUN_0043dc40(&position);
		int cond = (blocked == 0 && !(bool) (m_unk0xd8 & 4)) ? 1 : 0;
		if (cond != AF(int, 0x1bc)) {
			if (++AF(int, 0x1c0) >= 5) {
				AF(int, 0x1c0) = 0;
				AF(int, 0x1bc) = AF(int, 0x1bc) == 0;
				AF(int, 0xac) = 1;
			}
		}
		else if (0 < AF(int, 0x1c0)) {
			AF(int, 0x1c0) = AF(int, 0x1c0) - 1;
		}
		if (AF(int, 0x1bc) != 0) {
			sVec3 dir;
			dir.m_x = -1.0f;
			dir.m_y = 0.0f;
			dir.m_z = 0.0f;
			if (FUN_inline_AIGame()->m_unk0x08 != 4 && FUN_inline_AIGame()->m_unk0x08 != 3) {
				int track = FUN_inline_AIGame()->m_unk0x0c;
				if (track == 3) {
					dir.m_x = 1.0f;
				}
				else if (track == 1 || track == 2 || track == 4) {
					dir.m_x = 0.0f;
					dir.m_z = 1.0f;
				}
			}
			sVec3 target = position;
			sVec3* vel = &((cCarAICar*) m_unk0x1e8)->m_unk0x118;
			p_distance = (((float) sqrt(vel->FUN_00431ef0(*vel)) * 2.2374146f) * 0.4f) + 24.0f;
			if (FUN_inline_AIGame()->m_unk0x0c == 2 && p_distance > 32.0f) {
				p_distance = 32.0f;
			}
			target.m_y = target.m_y + p_distance;
			p_camera->FUN_004bb120(&target, &position, &dir);
			sMatrix33* matrix = ((cCarAICar*) m_unk0x1e8)->m_body.VTable0x18();
			sVec3 right;
			right.FUN_inline_Set(matrix->m_m[0][0], matrix->m_m[1][0], matrix->m_m[2][0]);
			float sideways = (right.m_z * p_distance) * 0.5f;
			right.m_x = (right.m_x * p_distance) * 0.66666f;
			if (FUN_inline_AIGame()->m_unk0x00 == 1) {
				sideways = sideways * 0.5f;
				right.m_x = right.m_x * 0.5f;
			}
			if ((m_unk0xd8 & 0x100) == 0) {
				target.m_x = target.m_x - sideways;
				target.m_z = target.m_z + right.m_x;
			}
			else {
				target.m_x = target.m_x + sideways;
				target.m_z = target.m_z - right.m_x;
			}
			if (AF(int, 0xac) != 0) {
				AF(int, 0xac) = 0;
			}
			else {
				target *= 0.1f;
				AF(sVec3, 0x180) *= 0.9f;
				target += AF(sVec3, 0x180);
			}
			cMobileBody* body = (cMobileBody*) ((char*) p_camera + 0x58);
			body->SetPos(&target);
			sVec3* prev = &AF(sVec3, 0x180);
			*prev = target;
			*prev = *body->GetPos();
			sVec3* delta = &AF(sVec3, 0x168);
			*delta = target;
			*delta -= position;
			*p_result = 1;
			return 1;
		}
	}
	if (FUN_inline_AIGame()->m_unk0x00 == 1) {
		p_height = p_height * 0.7f;
	}
	switch (g_unk0x554450) {
	case 4:
		if (FUN_inline_AIMode()->m_unk0x58 < 2) {
			p_distance = p_distance * 1.5f;
			p_height = 0.0f;
		}
		break;
	case 5:
		if (FUN_inline_AIBattle()->m_unk0x58 < 3) {
			p_distance = p_distance * 1.5f;
			p_height = 0.0f;
		}
		break;
	}
	sVec3 pos = *((cCarAICar*) m_unk0x1e8)->m_body.VTable0x14();
	sMatrix33* matrix = ((cCarAICar*) m_unk0x1e8)->m_body.VTable0x18();
	sVec3 forward;
	forward.FUN_inline_Set(matrix->m_m[0][2], matrix->m_m[1][2], matrix->m_m[2][2]);
	sVec3 up;
	up.FUN_inline_Set(matrix->m_m[0][1], matrix->m_m[1][1], matrix->m_m[2][1]);
	sVec3 lift;
	lift.m_x = 0.0f;
	lift.m_y = 1.0f;
	lift.m_z = 0.0f;
	if ((m_unk0xd8 & 4) != 0) {
		float s = AF(float, 0xfc);
		if (s == 1.0f) {
			lift = up;
		}
		else {
			lift *= 1.0f - s;
			lift.m_x = up.m_x * s + lift.m_x;
			lift.m_y = up.m_y * s + lift.m_y;
			lift.m_z = up.m_z * s + lift.m_z;
			lift.FUN_004a4c80();
		}
	}
	if (!(FUN_inline_AIAbsBits(lift.m_x - forward.m_x) > 0.0001f) && !(FUN_inline_AIAbsBits(lift.m_y - forward.m_y) > 0.0001f)
		&& !(FUN_inline_AIAbsBits(lift.m_z - forward.m_z) > 0.0001f)) {
		forward = FUN_inline_Vec3(0.0f, 0.0f, -1.0f);
	}
	else {
		AF(sVec3, 0x174) = forward;
	}
	pos.m_x = lift.m_x * 3.0f + pos.m_x;
	pos.m_y = lift.m_y * 3.0f + pos.m_y;
	pos.m_z = lift.m_z * 3.0f + pos.m_z;
	sVec3* prev = &AF(sVec3, 0x180);
	int snap = AF(int, 0xac);
	sVec3 current = *prev;
	float raise = (p_distance * p_height) * 0.5f;
	float back = -p_distance;
	sVec3 want;
	want.m_x = back * forward.m_x;
	want.m_y = forward.m_y * back;
	want.m_z = back * forward.m_z;
	want.m_x = up.m_x * raise + want.m_x;
	want.m_y = up.m_y * raise + want.m_y;
	want.m_z = up.m_z * raise + want.m_z;
	want += pos;
	sVec3 offset = want;
	if (snap != 0) {
		AF(int, 0xac) = 0;
	}
	else {
		offset -= current;
		sVec3* vel = &((cCarAICar*) m_unk0x1e8)->m_unk0x118;
		float blend = 0.04f;
		float along = ((forward.m_z * vel->m_z) + (forward.m_y * vel->m_y)) + (forward.m_x * vel->m_x);
		if (along < 0.0f) {
			blend = along * -0.01f;
			if (blend > 0.4f) {
				blend = 0.4f;
			}
			blend = blend + 0.04f;
		}
		offset *= blend;
		current += offset;
		offset = current;
		offset -= pos;
		float length = FUN_inline_AILen3(offset.m_x, offset.m_y, offset.m_z);
		if (length > p_distance * 1.5f) {
			offset *= (p_distance * 1.5f) / length;
		}
		current = pos;
		current += offset;
		offset = current;
	}
	want = offset;
	p_camera->FUN_004bb120(&want, &pos, &lift);
	*prev = *((cMobileBody*) ((char*) p_camera + 0x58))->GetPos();
	if ((m_unk0xd8 & 0x100) != 0) {
		// the original overwrites want with the eye and pos with the look-at point, and the final
		// offset below is taken from the overwritten values
		want = pos;
		pos = want;
		want.m_x = lift.m_x * 3.0f + want.m_x;
		want.m_y = lift.m_y * 3.0f + want.m_y;
		want.m_z = lift.m_z * 3.0f + want.m_z;
		pos.m_x = pos.m_x - forward.m_x * 10.0f;
		pos.m_y = pos.m_y - forward.m_y * 10.0f;
		pos.m_z = pos.m_z - forward.m_z * 10.0f;
		p_camera->FUN_004bb120(&want, &pos, &lift);
	}
	unsigned int cameraFlags = FUN_inline_AIView()->m_unk0x17c->m_unk0x178;
	if ((cameraFlags & 0x1000) != 0 && (cameraFlags & 0x400) == 0) {
		sVec3* v = &((cCarAICar*) m_unk0x1e8)->m_unk0x118;
		float speed = (FUN_inline_AILen3d(v->m_x, v->m_y, v->m_z) * 2.2374146f) * 0.0076923077f;
		if (1.0f < speed) {
			speed = 1.0f;
		}
		float fov = (speed * 50.0f + 90.0f) * 0.25f + AF(float, 300) * 0.75f;
		AF(float, 300) = fov;
		p_camera->m_fov = fov;
	}
	else {
		p_camera->m_fov = 90.0f;
	}
	sVec3* delta = &AF(sVec3, 0x168);
	*delta = want;
	*delta -= pos;
	*p_result = 1;
	return 1;
}

// FUNCTION: LEGORACERS2 0x44a920
void cAIObject::FUN_0044a920()
{
	static sName24 s_names[6] = {
		sName24("RacerSoundCheckPoint"), sName24("RacerSoundFinalLap"),    sName24("RacerSoundWin"),
		sName24("RacerSoundLose"),       sName24("RacerSoundGoldenBrick"), sName24("RacerSoundCarBonus"),
	};
	static const char* const s_files[6] = {
		"Game Data\\sounds\\common\\Checkpt.vag",
		"Game Data\\sounds\\fanfare\\ff_flap.vag",
		"Game Data\\sounds\\fanfare\\ff_win.vag",
		"Game Data\\sounds\\fanfare\\ff_lose.vag",
		"Game Data\\sounds\\fanfare\\ff_gold.vag",
		"Game Data\\sounds\\fanfare\\ff_carbo.vag",
	};
	cSoundManager* sound = FUN_004af2f0(1);
	for (int i = 0; i < 6; i++) {
		if (AF(int, 0x6c) != 1 || (i == 4 && FUN_inline_AIGame()->m_unk0x04 == 0)) {
			m_unk0x1d0[i] = 0;
		}
		else {
			sFileName file(s_files[i]);
			sSoundDesc desc(m_name, s_names[i], file);
			sound->VTable0x34(&desc, this, 0);
			cSoundVoice* voice = sound->VTable0x44(this, &s_names[i]);
			m_unk0x1d0[i] = voice;
			float volume = 0.75f;
			if (i != 0) {
				volume = 1.0f;
			}
			voice->VTable0x04(6);
			m_unk0x1d0[i]->VTable0x18(volume, volume);
			m_unk0x1d0[i]->VTable0x08(0x100);
		}
	}
}

// A colour value of the shield material, built as a temporary and copied as one block.
struct sAIShieldColour : public sMaterialColourValue {
	sAIShieldColour(float p_r, float p_g, float p_b, float p_a)
	{
		m_r = p_r;
		m_g = p_g;
		m_b = p_b;
		m_a = p_a;
	}
};

// FUNCTION: LEGORACERS2 0x44ad40
void cAIObject::FUN_0044ad40()
{
	if (FUN_0044b060() == 1) {
		sMaterialInfo desc;
		desc.m_diffuse = sAIShieldColour(0.0f, 0.0f, 0.0f, 0.0f);
		desc.m_ambient = sAIShieldColour(0.0f, 0.0f, 0.0f, 0.0f);
		desc.m_specular = sAIShieldColour(0.0f, 0.0f, 0.0f, 0.0f);
		desc.m_emissive = sAIShieldColour(2.0f, 2.0f, 0.0f, 1.0f);
		desc.m_power = 0.0f;
		desc.m_unk0x44 = 0.5f;
		desc.m_unk0x48 = 1;
		desc.FUN_004c04e0("MSHIELD");
		m_unk0x1b8 = ((cUnk0x549dfcView*) g_unk0x549dfc)->FUN_004c0770(&desc, 1);
		int texture = ((cAIRenderer*) g_unk0x549dfc)->FUN_004c0b70("game data\\common\\textures\\shield\\shield.tga", 1, -1, 1, 1);
		m_unk0x1a8 = 0.0f;
		m_unk0x1ac = 0.0f;
		m_unk0x1b4 = texture;
		m_unk0x1b0 = 1.0f;
		return;
	}
	m_unk0x1b4 = -1;
}

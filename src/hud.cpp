#include "hud.h"

#include "camera.h"
#include "maths.h"

// 0x42dd50 / 0x42dd60: g_twoPi initialiser from maths.h. The other compiler-generated initialiser
// thunks of this unit (0x42dd70 ... 0x42df70, each a 5-byte jmp followed by the initialiser) build
// the globals below in the order they are declared.

// GLOBAL: LEGORACERS2 0x56bc80
sName24 g_unk0x56bc80("noname");

// GLOBAL: LEGORACERS2 0x53fc48
const float g_unk0x53fc48 = 0.5f;

// GLOBAL: LEGORACERS2 0x56bbbc
float g_unk0x56bbbc = 1.0f / g_unk0x53fc48;

// GLOBAL: LEGORACERS2 0x530738
const float g_unk0x530738 = 0.25f;

// GLOBAL: LEGORACERS2 0x56bc6c
float g_unk0x56bc6c = 1.0f / g_unk0x530738;

// GLOBAL: LEGORACERS2 0x53073c
const float g_unk0x53073c = 0.8f;

// GLOBAL: LEGORACERS2 0x56bbcc
float g_unk0x56bbcc = g_unk0x53073c * 3.0f - g_unk0x53073c;

// GLOBAL: LEGORACERS2 0x530740
const float g_unk0x530740 = 0.25f;

// GLOBAL: LEGORACERS2 0x56bbb8
float g_unk0x56bbb8 = 1.0f / g_unk0x530740;

// GLOBAL: LEGORACERS2 0x56bb78
sVec3C g_unk0x56bb78(0.0f, 11.0f, 20.0f);

// GLOBAL: LEGORACERS2 0x56bbd0
sVec3C g_unk0x56bbd0(0.0f, 15.0f, 20.0f);

// GLOBAL: LEGORACERS2 0x56bbe0
sVec3C g_unk0x56bbe0(0.0f, 5.0f, 20.0f);

// GLOBAL: LEGORACERS2 0x56bd18
sVec3C g_unk0x56bd18(0.0f, 7.0f, -3.0f);

// GLOBAL: LEGORACERS2 0x56bbc0
sVec3C g_unk0x56bbc0(0.0f, 8.0f, 0.0f);

// GLOBAL: LEGORACERS2 0x530744
const float g_unk0x530744 = 80.0f;

// GLOBAL: LEGORACERS2 0x56bc70
float g_unk0x56bc70 = 1.0f / g_unk0x530744;

// GLOBAL: LEGORACERS2 0x530758
const float g_unk0x530758 = 1.0f;

// GLOBAL: LEGORACERS2 0x56bc78
float g_unk0x56bc78 = 1.0f / g_unk0x530758;

// FUNCTION: LEGORACERS2 0x42dfa0
cHud::cHud(sObjectDesc* p_desc)
	: cObject(9, p_desc, 0), m_unk0x58(7), m_unk0x5c(0), m_manager(*(cHudManager**) &p_desc->m_placement),
	  m_unk0x64(0), m_unk0x68(0), m_unk0x6c(0), m_arrow(0), m_unk0x1a4(0), m_unk0x1a8(0), m_unk0x1b8(0),
	  m_unk0x1bc(0), m_unk0x1c8(0), m_unk0x1cc(0), m_unk0x1e4(0), m_unk0x1fc(0), m_unk0x1d0(-1)
{
	int i;
	for (i = 0; i < 0x11; i++) {
		m_texts[i] = 0;
	}
	for (i = 0; i < 0x3b; i++) {
		m_sprites[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x42e060
cHud::~cHud()
{
}

// STUB: LEGORACERS2 0x42e070
void cHud::FUN_004a2f10()
{
}

// FUNCTION: LEGORACERS2 0x42f140
cHudArrow::cHudArrow(cTypeId p_type, sGeneralMobileDesc* p_desc)
	: cUnk0x5308d0(p_type, p_desc), m_unk0x190(0), m_unk0x18c(-1)
{
}

// FUNCTION: LEGORACERS2 0x42f3a0
cUnk0x5308d0::~cUnk0x5308d0()
{
}

// FUNCTION: LEGORACERS2 0x42f3f0
void cHud::FUN_004a2fe0()
{
	cSoundManager* sound = FUN_004af2f0(1);
	if (m_unk0x1fc) {
		sound->VTable0x3c(m_unk0x1fc);
		m_unk0x1fc = 0;
	}
	sOverlaySprite** sprite = &m_sprites[0x3a];
	int i = 0x3b;
	do {
		if (*sprite) {
			(*sprite)->FUN_004b2e00();
			*sprite = 0;
		}
		sprite--;
		i--;
	} while (i != 0);
	cOverlayText** text = &m_texts[0x10];
	i = 0x11;
	do {
		(*text)->FUN_004b3920();
		*text = 0;
		text--;
		i--;
	} while (i != 0);
	if (m_arrow) {
		m_arrow->FUN_004a2fe0();
		if (m_arrow) {
			delete m_arrow;
		}
	}
	cObject::FUN_004a2fe0();
}

// STUB: LEGORACERS2 0x42f490
void cHud::FUN_0042f490(cObject* p_car)
{
}

// FUNCTION: LEGORACERS2 0x42f600
void cHud::FUN_0042f600()
{
	FUN_00432d90();
	m_unk0x58 = 7;
}

// STUB: LEGORACERS2 0x430090
void cHud::FUN_00430090()
{
}

// FUNCTION: LEGORACERS2 0x4302c0
void cHud::FUN_004302c0(int p_value)
{
	int i;
	for (i = 0; i < 0x3b; i++) {
		if (m_sprites[i]) {
			m_sprites[i]->m_desc.m_viewport = p_value;
		}
	}
	for (i = 0; i < 0x11; i++) {
		if (m_texts[i]) {
			m_texts[i]->m_desc.m_viewport = p_value;
		}
	}
}

// STUB: LEGORACERS2 0x430300
int cHud::VTable0x18(float p_time)
{
	return 0;
}

// FUNCTION: LEGORACERS2 0x431ef0
float sVec3::FUN_00431ef0(const sVec3& p_other) const
{
	return (p_other.m_x * m_x) + (p_other.m_y * m_y) + (p_other.m_z * m_z);
}

// FUNCTION: LEGORACERS2 0x432d90
void cHud::FUN_00432d90()
{
	int i;
	for (i = 0; i < 0x11; i++) {
		if (m_texts[i]) {
			m_texts[i]->FUN_004b3b10(-1, 0, 0);
		}
	}
	for (i = 0; i < 0x3b; i++) {
		if (m_sprites[i]) {
			m_sprites[i]->FUN_004b2e20(0);
		}
	}
	if (m_arrow) {
		FUN_inline_SetHidden(m_arrow, 0);
	}
}

// FUNCTION: LEGORACERS2 0x432e00
int cHud::FUN_00432e00(int p_a)
{
	int result = -1;
	if (p_a > 3) {
		return 0x27;
	}
	if (p_a == 3) {
		return 0x2a;
	}
	if (p_a == 2) {
		return 0x29;
	}
	if (p_a == 1) {
		result = 0x28;
	}
	return result;
}

// FUNCTION: LEGORACERS2 0x432e40
cHudManager::cHudManager(sObjectDesc* p_desc)
	: cObject(9, p_desc, 0), m_unk0x3d0(*(void**) &p_desc->m_placement)
{
	for (int i = 0; i < 2; i++) {
		m_huds[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x432eb0
cHudManager::~cHudManager()
{
}

// STUB: LEGORACERS2 0x432ec0
void cHudManager::FUN_004a2f10()
{
}

// FUNCTION: LEGORACERS2 0x433000
void cHudManager::FUN_004a2fe0()
{
	for (int i = m_count - 1; i >= 0; i--) {
		m_huds[i]->FUN_004a2fe0();
		delete m_huds[i];
	}
	g_unk0x554488->FUN_00434b20(m_unk0x3d0);
	cObject::FUN_004a2fe0();
}

// FUNCTION: LEGORACERS2 0x433050
void cHudManager::FUN_00433050(cObject* p_car)
{
	for (int i = 0; i < m_count; i++) {
		if (m_huds[i]->m_unk0x58 == 7) {
			m_huds[i]->FUN_0042f490(p_car);
			return;
		}
	}
}

// FUNCTION: LEGORACERS2 0x433090
void cHudManager::FUN_00433090()
{
	for (int i = 0; i < m_count; i++) {
		if (m_huds[i]->m_unk0x58 != 7) {
			m_huds[i]->FUN_0042f600();
		}
	}
}

// FUNCTION: LEGORACERS2 0x4330c0
void cHudManager::FUN_004330c0(cObject* p_car, int p_flag)
{
	for (int i = 0; i < m_count; i++) {
		if (m_huds[i]->m_unk0x64 == p_car) {
			cHudArrow* arrow = m_huds[i]->m_arrow;
			if (arrow) {
				FUN_inline_SetHidden(arrow, p_flag);
			}
			return;
		}
	}
}

// FUNCTION: LEGORACERS2 0x433130
void cHudManager::FUN_00433130()
{
	for (int i = 0; i < m_count; i++) {
		if (m_huds[i]->m_unk0x58 != 7) {
			m_huds[i]->FUN_00430090();
		}
	}
}

// STUB: LEGORACERS2 0x433160
void cHudArrow::FUN_004a2f10()
{
}

// FUNCTION: LEGORACERS2 0x4332b0
void cHudArrow::FUN_004a2fe0()
{
	g_renderer->FUN_004c1050(m_unk0x18c);
	cGeneralMobile::FUN_004a2fe0();
}

// STUB: LEGORACERS2 0x4332d0
void cHudArrow::FUN_004aa790()
{
}

// FUNCTION: LEGORACERS2 0x433400
void cHudArrow::FUN_00433400(int p_a)
{
	cModel* model = m_unk0x48->m_unk0x08;
	int groups = model->m_numGroups;
	if (groups > 0) {
		int offset = 0;
		do {
			sModelGroup* group = (sModelGroup*) ((char*) model->m_groups + offset);
			int n = group->m_numMeshes;
			unsigned short* p = (unsigned short*) ((char*) group->m_meshes + 6);
			if (n > 0) {
				do {
					n--;
					*p = (*p & 0xfff7) | ((unsigned short) (p_a == 0) * 8);
					p[-1] = (unsigned short) m_unk0x18c;
					p += 0x1e;
				} while (n != 0);
			}
			offset += 0x14;
			groups--;
		} while (groups != 0);
	}
}

#include "hud.h"

#include "camera.h"
#include "maths.h"

#include <math.h>
#include <stdio.h>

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

// GLOBAL: LEGORACERS2 0x530730
const float g_unk0x530730 = 2.2374146f;

// GLOBAL: LEGORACERS2 0x53075c
const float g_unk0x53075c = 3.83f;

// GLOBAL: LEGORACERS2 0x53076c
const float g_unk0x53076c = 0.3f;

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

// 0x42f3a0: scalar deleting destructor of cUnk0x5308d0 (the inline destructor is part of it).

// FUNCTION: LEGORACERS2 0x42f1d0
int cMobileBody::VTable0x44(sVec3* p_pos, sQuat* p_rot)
{
	*p_pos = m_unk0x5c;
	*p_rot = m_unk0x68;
	return 1;
}

// FUNCTION: LEGORACERS2 0x42f210
int cMobileBody::VTable0x00(int p_a)
{
	if (!p_a) {
		return 1;
	}
	return ~m_unk0x0c & 1;
}

// FUNCTION: LEGORACERS2 0x42f230
int cMobileBody::VTable0x04()
{
	return m_unk0x9c;
}

// FUNCTION: LEGORACERS2 0x42f240
void cMobileBody::VTable0x4c()
{
	sVec3 zero;
	zero.m_x = 0.0f;
	zero.m_y = 0.0f;
	zero.m_z = 0.0f;
	m_unk0xa8 = m_unk0xb4 = m_unk0xc0 = m_unk0xcc = zero;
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

// FUNCTION: LEGORACERS2 0x42f490
void cHud::FUN_0042f490(cHudCar* p_car)
{
	int i;
	sHudRacer* racer;
	cCamera* camera;
	cHudArrow* arrow;
	sHudRacerTable* table;
	float height;
	int count;
	sHudBody* key;
	if (m_manager->m_unk0x3d0 == 0 && g_unk0x554450 == 4) {
		table = g_unk0x554474->m_unk0x64;
		if (!table) {
			return;
		}
		count = table->m_count;
		key = p_car->m_unk0x1e8;
		for (i = 0; i < count; i++) {
			if (table->m_racers[i].m_key == key) {
				goto found;
			}
		}
		racer = 0;
	store:
		m_unk0x68 = racer;
	}
	m_unk0x64 = p_car;
	camera = p_car->m_unk0xa8;
	m_unk0x6c = camera;
	FUN_004302c0(camera->m_unk0x1c8);
	arrow = m_arrow;
	if (arrow) {
		FUN_inline_SetArrowCamera(arrow, 0, m_unk0x6c);
	}
	m_unk0x1f4 = 0.0f;
	m_unk0x1f8 = 1.0f;
	m_unk0x200 = 0.5f / (float) tan(m_unk0x6c->m_unk0x1d0 * 0.5f);
	m_unk0x58 = 0;
	m_unk0x5c = 0;
	m_unk0x204 = 0.5f / (float) tan(m_unk0x6c->m_unk0x1d4 * 0.5f);
	height = m_unk0x64->m_unk0x190;
	m_unk0x1bc = height;
	m_unk0x1a4 = 0;
	m_unk0x1a8 = 0;
	if (g_unk0x53e3c0->m_mode == 5) {
		sHudRecord* record = g_unk0x53e3bc->m_unk0x244.FUN_0040afc0(g_unk0x53e3c0->m_unk0x0c, g_unk0x53e3c0->m_unk0x10);
		m_unk0x1c0 = record->m_unk0x14;
		m_unk0x1c4 = -1.0f;
	}
	m_unk0x1d0 = -1;
	if (m_flags & 4) {
		m_flags &= ~4;
	}
	return;
found:
	racer = &table->m_racers[i];
	goto store;
}

// FUNCTION: LEGORACERS2 0x42f600
void cHud::FUN_0042f600()
{
	FUN_00432d90();
	m_unk0x58 = 7;
}

// STUB: LEGORACERS2 0x42f620
void cHud::FUN_0042f620()
{
}

// FUNCTION: LEGORACERS2 0x430090
void cHud::FUN_00430090()
{
	if (g_unk0x53e3c0->m_unk0x04) {
		sHudCount count = g_unk0x554484->m_unk0x1dfc;
		sFont* font = g_unk0x5544c4->m_unk0x0c;
		m_texts[1]->FUN_004b3e40(font);
		m_texts[2]->FUN_004b3e40(font);
		m_texts[3]->FUN_004b3e40(font);
		m_texts[1]->FUN_004b3e10(4);
		m_texts[2]->FUN_004b3e10(4);
		m_texts[3]->FUN_004b3e10(4);
		int i;
		for (i = 0; i < 3; i++) {
			int index;
			int key;
			switch (i) {
			case 1:
				index = 2;
				key = 1;
				break;
			case 2:
				index = 3;
				key = 2;
				break;
			default:
				index = 1;
				key = 0;
				break;
			}
			char buffer[12];
			sprintf(buffer, "%d", count.FUN_00410f50(key));
			m_texts[index]->FUN_004b3b70(buffer, 4, 0);
		}
		sVec2 pos = *m_manager->m_layout.FUN_0042dd40(0);
		pos += *m_manager->m_layout.FUN_0042dd40(0x29);
		m_texts[1]->FUN_004b3d40(&pos, -1);
		pos = *m_manager->m_layout.FUN_0042dd40(2);
		pos += *m_manager->m_layout.FUN_0042dd40(0x2a);
		m_texts[2]->FUN_004b3d40(&pos, -1);
		pos = *m_manager->m_layout.FUN_0042dd40(4);
		pos += *m_manager->m_layout.FUN_0042dd40(0x2b);
		m_texts[3]->FUN_004b3d40(&pos, -1);
		for (int j = 0; j < 3; j++) {
			int sprite;
			int rect;
			int key;
			switch (j) {
			case 1:
				sprite = 1;
				rect = 2;
				key = 1;
				break;
			case 2:
				sprite = 2;
				rect = 4;
				key = 2;
				break;
			default:
				sprite = 0;
				rect = 0;
				key = 0;
				break;
			}
			if (count.FUN_00410e70(key) == 0) {
				rect++;
			}
			*(sHudTexRect*) &m_sprites[sprite]->m_desc.m_texture = *g_unk0x554488->FUN_inline_Rect(rect);
			m_sprites[sprite]->FUN_004b2e20(1);
		}
	}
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

// STUB: LEGORACERS2 0x4307a0
void FUN_004307a0()
{
}

// STUB: LEGORACERS2 0x4309c0
int cHud::FUN_004309c0()
{
	return 0;
}

// FUNCTION: LEGORACERS2 0x430ad0
void cHud::FUN_00430ad0()
{
	sHudStats* stats = m_unk0x68->m_unk0x40;
	sHudTimeText time(0.0f, 0x3a);
	m_manager->m_layout.FUN_0042dd40(0x1e);
	for (int i = 0; i < 3; i++) {
		float value;
		int index;
		switch (i) {
		case 1:
			value = stats->m_unk0x68 + stats->m_unk0x64;
			index = 7;
			break;
		case 2:
			if (stats->m_unk0x84 == 0) {
				value = 0.0f;
			}
			else {
				value = *stats->m_unk0x88;
			}
			index = 9;
			break;
		default:
			value = stats->m_unk0x60 + stats->m_unk0x5c;
			index = 5;
			break;
		}
		time.FUN_004c16a0(value);
		m_texts[index]->FUN_004b3b70(time.m_text, 0xc, 0);
	}
}

// FUNCTION: LEGORACERS2 0x430b80
void cHud::FUN_00430b80()
{
	sHudTimeText time(0.0f, 0x3a);
	time.FUN_004c16a0(FUN_inline_Float(g_unk0x5544b4->m_unk0x64));
	m_texts[5]->FUN_004b3b70(time.m_text, 4, 0);
	m_texts[5]->FUN_004b3e50(FUN_inline_Float(m_manager->m_layout.FUN_0042dd40(0x3e)->m_x));
}

// FUNCTION: LEGORACERS2 0x430bf0
void cHud::FUN_00430bf0(float p_time)
{
	if (g_unk0x53e3c0->m_mode == 5) {
		if (m_unk0x1c4 < 0.0f) {
			sHudRacer* racer = m_unk0x64->m_unk0x120;
			unsigned int flags = racer->m_flags;
			if ((flags & 4) && (flags & 8)) {
				float best = racer->m_unk0x40->m_unk0x6c;
				if (m_unk0x1c0 < 0.0f || best < m_unk0x1c0) {
					m_unk0x1c0 = best;
					m_unk0x1c4 = g_unk0x53075c;
					cOverlayText* text = m_texts[14];
					text->FUN_004b3e40(g_unk0x5544c4->m_unk0x0c);
					text->FUN_004b3e10(4);
					text->FUN_004b3e50(m_manager->m_layout.FUN_0042dd40(0x26)->m_x);
					text->FUN_004b3b10(0x140, 0x49, 0);
					text->FUN_004b3d40(m_manager->m_layout.FUN_0042dd40(0x25), -1);
				}
			}
		}
		else {
			p_time = m_unk0x1c4 - p_time;
			m_unk0x1c4 = p_time;
			if (p_time < 0.0f) {
				m_texts[14]->FUN_004b3b10(-1, 0, 0);
				FUN_00430d20();
				return;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x430d20
void cHud::FUN_00430d20()
{
	if (g_unk0x53e3c0->m_mode == 5) {
		sFont* font = g_unk0x5544c4->m_unk0x0c;
		m_texts[12]->FUN_004b3e40(font);
		m_texts[13]->FUN_004b3e40(font);
		m_texts[12]->FUN_004b3e10(4);
		m_texts[13]->FUN_004b3e10(4);
		sVec2 start = *m_manager->m_layout.FUN_0042dd40(0x23);
		sVec2 end = *m_manager->m_layout.FUN_0042dd40(0x24);
		m_texts[12]->FUN_004b3d40(&start, -1);
		m_texts[13]->FUN_004b3d40(&end, -1);
		float scale = m_manager->m_layout.FUN_0042dd40(0x1e)->m_x;
		m_texts[12]->FUN_004b3e50(scale);
		m_texts[13]->FUN_004b3e50(scale);
		sHudRecord record = *g_unk0x53e3bc->m_unk0x244.FUN_0040afc0(g_unk0x53e3c0->m_unk0x0c, g_unk0x53e3c0->m_unk0x10);
		sHudTimeText time(record.m_unk0x14, 0x3a);
		m_texts[13]->FUN_004b3b70(time.m_text, 0xc, 0);
		m_texts[12]->FUN_004b3980((const wchar_t*) &record, 8, 0);
		float width = m_texts[12]->m_width;
		float available = (end.m_x - start.m_x) - 0.01f;
		if (width > available) {
			scale = (available / width) * scale;
		}
		m_texts[12]->FUN_004b3e50(scale);
		m_texts[12]->FUN_004b3b10(-1, 0, 0);
		if (!(record.m_unk0x14 < 0.0f)) {
			m_texts[12]->FUN_004b3980((const wchar_t*) &record, 8, 0);
		}
	}
}

// FUNCTION: LEGORACERS2 0x430ee0
void cHud::FUN_00430ee0()
{
	if (g_unk0x53e3c0->m_mode != 5) {
		int index;
		if (g_unk0x53e3c0->m_mode == 3) {
			index = g_unk0x554478->FUN_00406980(m_unk0x64);
		}
		else {
			index = m_unk0x68->m_unk0x3c;
		}
		sHudTexRect* rect = g_unk0x554488->FUN_inline_Rect(30 + index);
		*(sHudTexRect*) &m_sprites[13]->m_desc.m_texture = *rect;
		m_sprites[13]->FUN_004b2e20(1);
		int id = FUN_00432e00(index);
		m_texts[11]->FUN_004b3b10(id, 8, 0);
	}
}

// FUNCTION: LEGORACERS2 0x430f60
void cHud::FUN_00430f60()
{
	sVec3* velocity = &m_unk0x64->m_unk0x1e8->m_unk0x118;
	float speed = (float) sqrt(velocity->FUN_inline_LengthSq()) * g_unk0x530730;
	if (speed < m_unk0x1f4) {
		m_unk0x1f8 = g_unk0x5790d4 + m_unk0x1f8;
	}
	else if (speed > m_unk0x1f4) {
		m_unk0x1f8 = g_unk0x5790d4 + m_unk0x1f8;
	}
	else {
		m_unk0x1f8 = 0;
	}
	if (m_unk0x1f8 > 0.15f) {
		m_unk0x1f4 = speed;
		m_unk0x1f8 = 0;
	}
	int value;
	if (m_unk0x64->m_unk0xdc < 4) {
		value = FUN_inline_FloatToInt(m_unk0x1f4);
	}
	else {
		value = 0;
	}
	cUnk0x554488* table = g_unk0x554488;
	int digit = 2;
	sOverlaySprite** sprite = &m_sprites[12];
	while (1) {
		*(sHudTexRect*) &(*sprite)->m_desc.m_texture = *table->FUN_inline_Rect(30 + value % 10);
		(*sprite)->FUN_004b2e20(1);
		if (digit < 1) {
			break;
		}
		sprite--;
		value /= 10;
		digit--;
		if (digit < 0) {
			break;
		}
	}
}

// STUB: LEGORACERS2 0x4310a0
void cHud::FUN_004310a0(float p_time)
{
}

// FUNCTION: LEGORACERS2 0x431ef0
float sVec3::FUN_00431ef0(const sVec3& p_other) const
{
	return (p_other.m_x * m_x) + (p_other.m_y * m_y) + (p_other.m_z * m_z);
}

// STUB: LEGORACERS2 0x431f10
void cHud::FUN_00431f10(float p_time)
{
}

// FUNCTION: LEGORACERS2 0x4321f0
void cHud::FUN_004321f0()
{
	if (g_unk0x53e3c0->m_unk0x04) {
		sHudPair pair = g_unk0x554484->m_unk0x1df4;
		int count = pair.FUN_00410cb0();
		sName24 buffer;
		sprintf(buffer.m_name, "%d/%d", count, 0x23);
		m_texts[0x10]->FUN_004b3b70(buffer.m_name, 0xc, 0);
	}
}

// FUNCTION: LEGORACERS2 0x432260
float cHud::FUN_00432260(cHudCar* p_car)
{
	float value = 0.0f;
	if (p_car) {
		value = p_car->VTable0x54();
	}
	if (value < g_unk0x53076c) {
		value = g_unk0x53076c;
	}
	return value * 0.16666667f;
}

// FUNCTION: LEGORACERS2 0x4322a0
float cHud::FUN_004322a0(cHudCar* p_car)
{
	float twice = g_unk0x53076c + g_unk0x53076c;
	float value = FUN_00432260(p_car);
	float count = (float) FUN_inline_FloatToInt((1.0f / twice) * value);
	if (count < 0.00001f) {
		return 0.0f;
	}
	return (((value - (count * twice)) / count) + twice) * 0.5f;
}

// STUB: LEGORACERS2 0x432310
void cHud::FUN_00432310(float p_time)
{
}

// STUB: LEGORACERS2 0x4328d0
void cHud::FUN_004328d0()
{
}

// STUB: LEGORACERS2 0x432ae0
void cHud::FUN_00432ae0()
{
}

// STUB: LEGORACERS2 0x432c30
int cHud::FUN_00432c30(cObject* p_object, sVec2* p_screen, float* p_distance)
{
	return 0;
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

// FUNCTION: LEGORACERS2 0x432ec0
void cHudManager::FUN_004a2f10()
{
	cObject::FUN_004a2f10();
	m_layout.FUN_0042d9c0();
	g_unk0x554488->FUN_004342a0(m_unk0x3d0);
	if (m_unk0x3d0 == 0) {
		FUN_0042d270();
	}

	sHudDescHead head(6, sName24("NoName"), sName24(g_unk0x553888));
	sHudDesc desc(head, this);
	if (g_unk0x53e3c0->m_unk0x00 == 1) {
		m_count = 2;
	}
	else {
		m_count = 1;
	}

	for (int i = 0; i < m_count; i++) {
		char name[0x10];
		sprintf(name, "HUD %d", i);
		*(sName24*) desc.m_head.m_name = sName24(name);
		cHud* hud = new cHud((sObjectDesc*) &desc);
		m_huds[i] = hud;
		hud->FUN_004a2f10();
		unsigned int& flags = m_huds[i]->m_flags;
		flags |= 0x400000;
	}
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
void cHudManager::FUN_00433050(cHudCar* p_car)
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

// Documented stubs: the bodies are not decompiled yet (see notes/workers/g40.md).

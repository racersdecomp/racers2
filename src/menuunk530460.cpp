#include "menuscreens.h"
#include "frontend.h"

#include "maths.h"

// Compilation unit 0x425820 - 0x426410. It starts with the maths.h 2 pi initialiser
// (0x425820 / 0x425830). The three dynamic initialisers 0x425850 / 0x425880 / 0x4258b0 set the
// sVec2 globals below.

// GLOBAL: LEGORACERS2 0x561a10
sVec2 g_unk0x561a10(0.18f, 0.1f);

// GLOBAL: LEGORACERS2 0x561a20
sVec2 g_unk0x561a20(0.18f, 0.17f);

// GLOBAL: LEGORACERS2 0x561a08
sVec2 g_unk0x561a08(0.18f, 0.0f);

// GLOBAL: LEGORACERS2 0x53042c
static const float k_unk0x53042c = 0.05f;

// GLOBAL: LEGORACERS2 0x530430
static const float k_unk0x530430 = 0.05f;

// GLOBAL: LEGORACERS2 0x530434
static const float k_unk0x530434 = 0.5f;

// GLOBAL: LEGORACERS2 0x53043c
static const float k_unk0x53043c = 0.05f;

// GLOBAL: LEGORACERS2 0x53044c
static const float k_unk0x53044c = 0.5f;

// GLOBAL: LEGORACERS2 0x530450
static const float k_unk0x530450 = 0.5f;

// GLOBAL: LEGORACERS2 0x530454
static const int k_unk0x530454[3] = {104, 120, 121};

// GLOBAL: LEGORACERS2 0x530478
static const float k_unk0x530478 = 8.0f;

// FUNCTION: LEGORACERS2 0x4258d0
cMenuUnk530460::cMenuUnk530460() : cMenuItem(-1)
{
	for (int i = 0; i < 12; i++) {
		m_texts[i] = 0;
	}
	m_sprite = 0;
}

// STUB: LEGORACERS2 0x425900
void cMenuUnk530460::FUN_00425900(int p_id, const sVec2* p_pos, int p_state)
{
}

// FUNCTION: LEGORACERS2 0x425d70
void cMenuUnk530460::VTable0x0c()
{
	if (m_sprite) {
		m_sprite->FUN_004b2e00();
		m_sprite = 0;
	}
	cOverlayText** text = &m_texts[11];
	int i = 12;
	do {
		if (*text) {
			(*text)->FUN_004b3920();
			*text = 0;
		}
		text--;
		i--;
	} while (i);
	cMenuItem::VTable0x0c();
}

// STUB: LEGORACERS2 0x425dc0
int cMenuUnk530460::VTable0x10(int* p_changed, sInputDeviceRecord* p_input)
{
	return 0;
}

static inline void GrowBounds(sPoint2* p_min, sPoint2* p_max, const sPoint2& p_tmin, const sPoint2& p_tmax)
{
	if (p_tmin.m_x < p_min->m_x) {
		p_min->m_x = p_tmin.m_x;
	}
	if (p_tmin.m_y < p_min->m_y) {
		p_min->m_y = p_tmin.m_y;
	}
	if (p_tmax.m_x > p_max->m_x) {
		p_max->m_x = p_tmax.m_x;
	}
	if (p_tmax.m_y > p_max->m_y) {
		p_max->m_y = p_tmax.m_y;
	}
}

// FUNCTION: LEGORACERS2 0x426130
void cMenuUnk530460::FUN_00426130(sVec2* p_min, sVec2* p_max)
{
	*p_min = sVec2(1.0f, 1.0f);
	*p_max = sVec2(0.0f, 0.0f);
	m_sprite->FUN_004b2fd0(p_min, p_max);

	cOverlayText* text = m_texts[8];
	sPoint2 tmin;
	sPoint2 tmax;
	const int* id = k_unk0x530454;
	do {
		text->FUN_004b3b10(*id, 9, 0);
		text->FUN_004b3f30((sVec2*) &tmin, (sVec2*) &tmax);
		GrowBounds((sPoint2*) p_min, (sPoint2*) p_max, tmin, tmax);
		id++;
	} while (id < &k_unk0x530454[3]);
	text->FUN_004b3b10(-1, 0, 0);

	text = m_texts[9];
	text->FUN_004b3b10(0x92, 9, 0);
	text->FUN_004b3f30((sVec2*) &tmin, (sVec2*) &tmax);
	GrowBounds((sPoint2*) p_min, (sPoint2*) p_max, tmin, tmax);

	float width = g_unk0x5544a8->FUN_00423100(-1, text) * k_unk0x530434;
	tmin = *(sPoint2*) &text->m_desc.m_x;
	tmax.m_y = tmin.m_y;
	tmin.m_x -= width * 0.5f;
	tmax.m_x = tmin.m_x + width;
	if (tmin.m_x < p_min->m_x) {
		p_min->m_x = tmin.m_x;
	}
	if (tmax.m_x > p_max->m_x) {
		p_max->m_x = tmax.m_x;
	}
	text->FUN_004b3b10(-1, 0, 0);
}

// FUNCTION: LEGORACERS2 0x426330
void cMenuUnk530460::VTable0x00()
{
	sPoint2 p;
	switch (m_state) {
	case 2:
		p = m_pos;
		m_boundsMin = p;
		m_boundsMax = p;
		m_boundsMax.m_x = k_unk0x530450 + m_boundsMax.m_x;
		m_boundsMax.m_y = 9.0f * k_unk0x53043c + m_boundsMax.m_y;
		m_boundsMax.m_y = m_texts[11]->FUN_004b3ec0() + m_boundsMax.m_y;
		break;
	case 1:
		p = m_pos;
		m_boundsMin = p;
		m_boundsMax = p;
		m_boundsMax.m_x = k_unk0x53044c + m_boundsMax.m_x;
		m_boundsMax.m_y = m_texts[0]->FUN_004b3ec0() + m_boundsMax.m_y;
		break;
	case 0:
		p = m_pos;
		m_boundsMin = p;
		m_boundsMax = p;
		m_boundsMax.m_x = (k_unk0x53042c + k_unk0x53042c) + m_boundsMax.m_x;
		m_boundsMax.m_y = k_unk0x530478 * k_unk0x530430 + m_boundsMax.m_y;
		FUN_00426130((sVec2*) &m_unk0x38, (sVec2*) &m_unk0x40);
		break;
	}
}

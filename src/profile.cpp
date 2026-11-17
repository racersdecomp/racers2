#include "profile.h"

#include "maths.h"

#include "memmanager.h"

// 0x4e71a0 / 0x4e71b0: compiler-generated dynamic initialiser (a float global at 0x6843a4 set to
// pi + pi, from a header shared by many units).

// Screen layout (fractions of the screen).
// GLOBAL: LEGORACERS2 0x536ccc
const float c_profileTop = 0.25f;

// GLOBAL: LEGORACERS2 0x536cd0
const float c_profileRowHeight = 0.07f;

// GLOBAL: LEGORACERS2 0x536cd4
const float c_profileLeft = 0.05f;

// GLOBAL: LEGORACERS2 0x536cd8
const float c_profileRight = 0.95f;

// Marker spacing in ms.
// GLOBAL: LEGORACERS2 0x536cdc
const float c_profile240Hz = 1000.0f / 240.0f;

// GLOBAL: LEGORACERS2 0x536ce0
const float c_profile120Hz = 1000.0f / 120.0f;

// GLOBAL: LEGORACERS2 0x536ce4
const float c_profile60Hz = 1000.0f / 60.0f;

static inline sProfileTimer& ProfTimer(sProfileTimer* p_timers, int p_index)
{
	return p_timers[p_index];
}

static inline cOverlayText* ProfCreateText(sUnk0x4b3470Desc* p_desc)
{
	return g_overlayManager.FUN_004b3470((const sOverlayTextDesc*) p_desc, -1);
}

static inline sOverlaySprite* ProfSprite(sOverlaySprite* p_sprite)
{
	return p_sprite;
}

static inline sOverlaySprite* ProfCreate(sUnk0x4b33b0Desc* p_desc)
{
	return g_overlayManager.FUN_004b33b0((const sOverlaySpriteDesc*) p_desc);
}

// FUNCTION: LEGORACERS2 0x4e74c0
cProfiler::cProfiler()
{
	sFileName fontName;
	float scale;
	int enabled;

	FUN_0049adc0(&scale, &enabled, &fontName);

	cUnk0x4c3540* font = new cUnk0x4c3540(0x62, (const char*) &fontName, 0, 0x2e, 0);
	m_font = font;
	font->m_unk0x14 = 0.3f / 640.0f;
	font->m_unk0x18 = 0.3f / 480.0f;

	sUnk0x4b33b0Desc spriteDesc;
	spriteDesc.m_unk0x28 = *(unsigned int*) &sColor(0x80, 0x80, 0xff, 0x10);
	spriteDesc.m_unk0x2c.m_unk0x00 = -1;
	spriteDesc.m_unk0x44 = 2;

	sUnk0x4b3470Desc textDesc;
	textDesc.m_font = m_font;
	textDesc.m_unk0x04 = -1;
	sVec2 clip0(0.0f, 0.0f);
	textDesc.m_unk0x10.m_x = clip0.m_x;
	textDesc.m_unk0x10.m_y = clip0.m_y;
	sVec2 clip1(1.0f, 1.0f);
	textDesc.m_unk0x18.m_x = clip1.m_x;
	textDesc.m_unk0x18.m_y = clip1.m_y;
	textDesc.m_unk0x20 = 0;
	textDesc.m_unk0x24 = 0;
	textDesc.m_unk0x28 = 1.0f;
	textDesc.m_unk0x2c = 0.0f;
	textDesc.m_unk0x30 = 0;

	float y = c_profileTop + 0.05f;
	int i;

	for (i = 0; i < 10; i++) {
		ProfTimer(m_timers, i).m_bar = ProfCreate(&spriteDesc);
		ProfSprite(ProfTimer(m_timers, i).m_bar)->FUN_004b2e20(0);

		sVec2 pos(c_profileLeft, y);
		ProfSprite(ProfTimer(m_timers, i).m_bar)->FUN_004b2e40(&pos);

		sVec2 size(0.0f, c_profileRowHeight * 0.5f);
		ProfSprite(ProfTimer(m_timers, i).m_bar)->FUN_004b2f30(&size);

		sVec2 labelPos(0.05f, y - c_profileRowHeight * 0.5f);
		textDesc.m_pos.m_x = labelPos.m_x;
		textDesc.m_pos.m_y = labelPos.m_y;
		ProfTimer(m_timers, i).m_label = ProfCreateText(&textDesc);

		y += c_profileRowHeight;
	}

	scale = 1000.0f / 30.0f;

	for (i = 0; i < 0x14; i++) {
		m_markers[i] = ProfCreate(&spriteDesc);
		ProfSprite(m_markers[i])->FUN_004b2e20(1);

		sVec2 pos(0.0f, c_profileTop);
		ProfSprite(m_markers[i])->FUN_004b2e40(&pos);

		sVec2 size(0.01f, 0.01f);
		ProfSprite(m_markers[i])->FUN_004b2f30(&size);
	}
}

// Set the bar scale and position the marker lines for it.
inline void cProfiler::FUN_inline_SetScale(float p_scale)
{
	m_scale = p_scale;

	int i;
	int j;
	float offset;

	for (i = 0; i < 4; i++) {
		sVec2 pos((c_profileRight - c_profileLeft) * ((float) i * c_profile60Hz / m_scale) + c_profileLeft, c_profileTop);
		m_markers[i]->FUN_004b2e40(&pos);

		sVec2 size(0.01f, 0.02f);
		m_markers[i]->FUN_004b2f30(&size);
	}

	for (i = 0; i < 4; i++) {
		sVec2 pos(
			(c_profileRight - c_profileLeft) * (((float) i * c_profile60Hz + c_profile120Hz) / m_scale) + c_profileLeft,
			c_profileTop
		);
		m_markers[4 + i]->FUN_004b2e40(&pos);

		sVec2 size(0.005f, 0.02f);
		m_markers[4 + i]->FUN_004b2f30(&size);
	}

	for (i = 0; i < 4; i++) {
		offset = (float) i * c_profile60Hz;

		for (j = 0; j < 2; j++) {
			sVec2 pos(
				(c_profileRight - c_profileLeft) * ((((float) j * c_profile120Hz + offset) + c_profile240Hz) / m_scale) +
					c_profileLeft,
				c_profileTop
			);
			m_markers[8 + i * 2 + j]->FUN_004b2e40(&pos);

			sVec2 size(0.005f, 0.01f);
			m_markers[8 + i * 2 + j]->FUN_004b2f30(&size);
		}
	}
}

inline cProfiler* FUN_inline_GetProfiler()
{
	sFileName fontName;
	float scale;
	int enabled;

	FUN_0049adc0(&scale, &enabled, &fontName);

	if (!enabled) {
		return NULL;
	}

	// The guard of s_profiler.
	// GLOBAL: LEGORACERS2 0x702594
	// ??_B?4??FUN_inline_GetProfiler@@YAPAVcProfiler@@XZ@54

	// GLOBAL: LEGORACERS2 0x7025a0
	// ?s_profiler@?4??FUN_inline_GetProfiler@@YAPAVcProfiler@@XZ@4V2@A
	static cProfiler s_profiler;

	s_profiler.FUN_inline_SetScale(scale);
	return &s_profiler;
}

// FUNCTION: LEGORACERS2 0x4e71c0
int FUN_004e71c0(const sName24& p_name)
{
	cProfiler* profiler = FUN_inline_GetProfiler();

	if (profiler) {
		sProfileTimer* timer = NULL;
		int i;

		for (i = 0; i < 10; i++) {
			if (profiler->m_timers[i].m_used && profiler->m_timers[i].m_name.FUN_inline_Equals(&p_name)) {
				timer = &profiler->m_timers[i];
				break;
			}
		}

		if (!timer) {
			for (i = 0; i < 10; i++) {
				if (!profiler->m_timers[i].m_used) {
					timer = &profiler->m_timers[i];
					timer->m_used = 1;
					timer->m_name = p_name;
					break;
				}
			}
		}

		if (timer->m_label) {
			timer->m_label->FUN_004b3b70(timer->m_name.m_name, 0, 0);
		}

		FUN_004b2960()->VTable0x0c(&timer->m_sec, &timer->m_usec);
		timer->m_running = 1;
		return (int) timer;
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4e77f0
void FUN_004e77f0(int p_handle)
{
	cProfiler* profiler = FUN_inline_GetProfiler();

	if (profiler) {
		sProfileTimer* timer = (sProfileTimer*) p_handle;
		unsigned int sec;
		unsigned int usec;

		FUN_004b2960()->VTable0x0c(&sec, &usec);

		int elapsed = (sec - timer->m_sec) * 1000000 - timer->m_usec + usec;
		timer->m_time = (float) elapsed / (profiler->m_scale * 1000.0f);
		timer->m_time = (c_profileRight - c_profileLeft) * timer->m_time;
		timer->m_running = 0;

		sVec2 size(timer->m_time, c_profileRowHeight * 0.5f);
		timer->m_bar->FUN_004b2f30(&size);
		timer->m_bar->FUN_004b2e20(1);
	}
}

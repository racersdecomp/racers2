#include "speedconv.h"
#include "profile.h"

#include "maths.h"

#include "memmanager.h"
#include "overlay.h"
#include "timer.h"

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

static inline cTextString* ProfCreateText(sTextStringProps* p_desc)
{
	return g_overlayManager.GetTextString(*(const sTextStringProps*) p_desc, -1);
}

static inline cOverlay* ProfCreate(sOverlayProps* p_desc)
{
	return g_overlayManager.GetOverlay(*(const sOverlayProps*) p_desc);
}


// Set the bar scale and position the marker lines for it.
inline void cTimeBar::SetScale(float p_scale)
{
	m_scale = p_scale;

	int i;
	int j;
	float offset;

	for (i = 0; i < 4; i++) {
		sVec2 pos((c_profileRight - c_profileLeft) * ((float) i * c_profile60Hz / m_scale) + c_profileLeft, c_profileTop);
		m_markers[i]->SetPosition(pos);

		sVec2 size(0.01f, 0.02f);
		m_markers[i]->SetSize(size);
	}

	for (i = 0; i < 4; i++) {
		sVec2 pos(
			(c_profileRight - c_profileLeft) * (((float) i * c_profile60Hz + c_profile120Hz) / m_scale) + c_profileLeft,
			c_profileTop
		);
		m_markers[4 + i]->SetPosition(pos);

		sVec2 size(0.005f, 0.02f);
		m_markers[4 + i]->SetSize(size);
	}

	for (i = 0; i < 4; i++) {
		offset = (float) i * c_profile60Hz;

		for (j = 0; j < 2; j++) {
			sVec2 pos(
				(c_profileRight - c_profileLeft) * ((((float) j * c_profile120Hz + offset) + c_profile240Hz) / m_scale) +
					c_profileLeft,
				c_profileTop
			);
			m_markers[8 + i * 2 + j]->SetPosition(pos);

			sVec2 size(0.005f, 0.01f);
			m_markers[8 + i * 2 + j]->SetSize(size);
		}
	}
}

inline cTimeBar* cTimeBar::GetTimeBar()
{
	sFileName fontName;
	float scale;
	int enabled;

	TimeBar_UserFunc_SetParams(scale, enabled, fontName);

	if (!enabled) {
		return NULL;
	}

	// The guard of TimeBar.
	// GLOBAL: LEGORACERS2 0x702594
	// ?$S7@?4??GetTimeBar@cTimeBar@@SAPAV2@XZ@4EA

	// GLOBAL: LEGORACERS2 0x7025a0
	// ?TimeBar@?4??GetTimeBar@cTimeBar@@SAPAV2@XZ@4V2@A
	static cTimeBar TimeBar;

	TimeBar.SetScale(scale);
	return &TimeBar;
}

// FUNCTION: LEGORACERS2 0x4e71c0
sTimeBarHandle* TimeBar_Start(const String24& p_name)
{
	cTimeBar* profiler = cTimeBar::GetTimeBar();

	if (profiler) {
		sTimeBarHandle* timer = NULL;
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
			timer->m_label->SetText((unsigned char*) timer->m_name.m_name, 0, 0);
		}

		gpTimer()->GetTimeInMicroSeconds(&timer->m_sec, &timer->m_usec);
		timer->m_running = 1;
		return timer;
	}

	return 0;
}
// FUNCTION: LEGORACERS2 0x4e74c0
cTimeBar::cTimeBar()
{
	sFileName fontName;
	float scale;
	int enabled;

	TimeBar_UserFunc_SetParams(scale, enabled, fontName);

	cUnk0x4c3540* font = new cUnk0x4c3540(0x62, (char*) &fontName, 0, 0x2e, 0);
	m_font = font;
	font->m_xScale = 0.3f / 640.0f;
	font->m_yScale = 0.3f / 480.0f;

	sOverlayProps spriteDesc;
	spriteDesc.m_color = cBGRA(0xff, 0x80, 0x80, 0x10);
	spriteDesc.m_texture.m_page = -1;
	spriteDesc.m_transparency = tAdditiveColour;

	sTextStringProps textDesc;
	textDesc.m_font = m_font;

	float y = c_profileTop + 0.05f;
	int i;
	sVec2 labelPos;
	labelPos.m_x = 0.05f;

	for (i = 0; i < 10; i++) {
		m_timers[i].m_bar = ProfCreate(&spriteDesc);
		m_timers[i].m_bar->SetVisibility(0);

		sVec2 pos(c_profileLeft, y);
		m_timers[i].m_bar->SetPosition(pos);

		sVec2 size(0.0f, c_profileRowHeight * 0.5f);
		m_timers[i].m_bar->SetSize(size);

		labelPos.m_y = y - c_profileRowHeight * 0.5f;
		textDesc.m_pos = labelPos;
		m_timers[i].m_label = ProfCreateText(&textDesc);

		y += c_profileRowHeight;
	}

	scale = 1000.0f / 30.0f;

	for (i = 0; i < 0x14; i++) {
		m_markers[i] = ProfCreate(&spriteDesc);
		m_markers[i]->SetVisibility(1);

		sVec2 pos(0.0f, c_profileTop);
		m_markers[i]->SetPosition(pos);

		sVec2 size(0.01f, 0.01f);
		m_markers[i]->SetSize(size);
	}
}

// FUNCTION: LEGORACERS2 0x4e77f0
void TimeBar_Stop(sTimeBarHandle* p_handle)
{
	cTimeBar* profiler = cTimeBar::GetTimeBar();

	if (profiler) {
		sTimeBarHandle* timer = p_handle;
		unsigned int sec;
		unsigned int usec;

		gpTimer()->GetTimeInMicroSeconds(&sec, &usec);

		int elapsed = (sec - timer->m_sec) * 1000000 - timer->m_usec + usec;
		timer->m_time = (float) elapsed / (profiler->m_scale * 1000.0f);
		timer->m_time = (c_profileRight - c_profileLeft) * timer->m_time;
		timer->m_running = 0;

		sVec2 size(timer->m_time, c_profileRowHeight * 0.5f);
		timer->m_bar->SetSize(size);
		timer->m_bar->SetVisibility(1);
	}
}

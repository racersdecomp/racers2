#include "Engine/Core/Speed Conversion.h"
#include "Engine/Core/Timer bars.h"

#include "Engine/Core/maths.h"

#include "Engine/Core/Memory.h"
#include "Engine/Render/Overlay.h"
#include "Engine/Core/Timing.h"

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
	return gOverlayManager.GetTextString(*(const sTextStringProps*) p_desc, -1);
}

// Set the bar scale and position the marker lines for it.
inline void cTimeBar::SetScale(float p_scale)
{
	m_Scale = p_scale;

	int i;
	int j;
	float offset;

	for (i = 0; i < 4; i++) {
		sPoint pos((c_profileRight - c_profileLeft) * ((float) i * c_profile60Hz / m_Scale) + c_profileLeft, c_profileTop);
		m_Markers[i]->SetPosition(pos);

		sPoint size(0.01f, 0.02f);
		m_Markers[i]->SetSize(size);
	}

	for (i = 0; i < 4; i++) {
		sPoint pos(
			(c_profileRight - c_profileLeft) * (((float) i * c_profile60Hz + c_profile120Hz) / m_Scale) + c_profileLeft,
			c_profileTop
		);
		m_Markers[4 + i]->SetPosition(pos);

		sPoint size(0.005f, 0.02f);
		m_Markers[4 + i]->SetSize(size);
	}

	for (i = 0; i < 4; i++) {
		offset = (float) i * c_profile60Hz;

		for (j = 0; j < 2; j++) {
			sPoint pos(
				(c_profileRight - c_profileLeft) * ((((float) j * c_profile120Hz + offset) + c_profile240Hz) / m_Scale) +
					c_profileLeft,
				c_profileTop
			);
			m_Markers[8 + i * 2 + j]->SetPosition(pos);

			sPoint size(0.005f, 0.01f);
			m_Markers[8 + i * 2 + j]->SetSize(size);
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
			if (profiler->m_Timers[i].m_Used && profiler->m_Timers[i].m_Name == p_name) {
				timer = &profiler->m_Timers[i];
				break;
			}
		}

		if (!timer) {
			for (i = 0; i < 10; i++) {
				if (!profiler->m_Timers[i].m_Used) {
					timer = &profiler->m_Timers[i];
					timer->m_Used = 1;
					timer->m_Name = p_name;
					break;
				}
			}
		}

		if (timer->m_pLabel) {
			timer->m_pLabel->SetText((unsigned char*) timer->m_Name.Name, 0, 0);
		}

		gpTimer()->GetTimeInMicroSeconds(&timer->m_Sec, &timer->m_Usec);
		timer->m_Running = 1;
		return timer;
	}

	return 0;
}
// FUNCTION: LEGORACERS2 0x4e74c0
inline cTimeBar::cTimeBar()
{
	sFileName fontName;
	float scale;
	int enabled;

	TimeBar_UserFunc_SetParams(scale, enabled, fontName);

	cFont* font = new cFont(0x62, fontName.Name, 0, 0x2e, 0);
	m_pFont = font;
	font->XScale = 0.3f / 640.0f;
	font->YScale = 0.3f / 480.0f;

	sOverlayProps spriteDesc;
	spriteDesc.Colour = cBGRA(0xff, 0x80, 0x80, 0x10);
	spriteDesc.Texture.Page = -1;
	spriteDesc.Transparency = tAdditiveColour;

	sTextStringProps textDesc;
	textDesc.m_font = m_pFont;

	float y = c_profileTop + 0.05f;
	int i;
	sPoint labelPos;
	labelPos.m_X = 0.05f;

	for (i = 0; i < 10; i++) {
		m_Timers[i].m_pBar = CreateOverlay(&spriteDesc);
		m_Timers[i].m_pBar->SetVisibility(0);

		sPoint pos(c_profileLeft, y);
		m_Timers[i].m_pBar->SetPosition(pos);

		sPoint size(0.0f, c_profileRowHeight * 0.5f);
		m_Timers[i].m_pBar->SetSize(size);

		labelPos.m_Y = y - c_profileRowHeight * 0.5f;
		textDesc.Position = labelPos;
		m_Timers[i].m_pLabel = ProfCreateText(&textDesc);

		y += c_profileRowHeight;
	}

	scale = 1000.0f / 30.0f;

	for (i = 0; i < 0x14; i++) {
		m_Markers[i] = CreateOverlay(&spriteDesc);
		m_Markers[i]->SetVisibility(1);

		sPoint pos(0.0f, c_profileTop);
		m_Markers[i]->SetPosition(pos);

		sPoint size(0.01f, 0.01f);
		m_Markers[i]->SetSize(size);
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

		int elapsed = (sec - timer->m_Sec) * 1000000 - timer->m_Usec + usec;
		timer->m_Time = (float) elapsed / (profiler->m_Scale * 1000.0f);
		timer->m_Time = (c_profileRight - c_profileLeft) * timer->m_Time;
		timer->m_Running = 0;

		sPoint size(timer->m_Time, c_profileRowHeight * 0.5f);
		timer->m_pBar->SetSize(size);
		timer->m_pBar->SetVisibility(1);
	}
}

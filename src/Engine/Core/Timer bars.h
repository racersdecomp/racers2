#ifndef PROFILE_H
#define PROFILE_H

#include "Engine/Core/Vec2.h"

#include "Engine/Core/Misc.h"

struct sPoint;

struct cFont;
struct cOverlay;
class cTextString;

// On-screen profiler (0x4e71a0 - 0x4e7abf): named timers drawn as bars, with marker lines at
// 1/60, 1/120 and 1/240 s. TimeBar_UserFunc_SetParams reports it as disabled in the shipped game.

// ---------------------------------------------------------------------------
// Placeholder declarations of what the profiler passes to the overlay manager (Overlay.h).
// sOverlayProps and sTextStringProps have the layouts of sOverlayProps and
// sTextStringProps, but the constructor shapes seen in 0x4e74c0 (a texture handle at 0x2c with the
// out-of-line constructor 0x40b840 = PS2 cTextureRect); Overlay.h's descriptions should adopt them,
// after which these go.
// The corners at 0x00 are an sPoint[2] array like PS2 sOverlayProps::Positions (rep2): the budget expands
// its (empty) vector constructor iterator and has too little left for the clip array's, which 0x4e74c0
// calls (0x401020) as the original does - no extra inline sites needed.
// ---------------------------------------------------------------------------

// Two floats without a constructor (members that the descriptions fill from sPoint temporaries).
// 4-byte colour: RGBA.h cRGBA (its twin sColor was folded into it, sic9).

// The font class (cFont, Overlay.h; unit 0x4c3450, Fonts.cpp).

void TimeBar_UserFunc_SetParams(float& p_scale, int& p_enabled, sFileName& p_fontName);

// ---------------------------------------------------------------------------
// Profiler
// ---------------------------------------------------------------------------

// SIZE 0x34
struct sTimeBarHandle {
	sTimeBarHandle() { m_Used = 0; }

	String24 m_Name;        // 0x00
	unsigned int m_Sec;    // 0x18 start time
	unsigned int m_Usec;   // 0x1c
	float m_Time;          // 0x20 last time, as a fraction of the bar width
	int m_Running;         // 0x24
	int m_Used;            // 0x28
	cOverlay* m_pBar; // 0x2c
	cTextString* m_pLabel; // 0x30
};

// SIZE 0x260
class cTimeBar {
public:
	cTimeBar();

	void SetScale(float p_scale);
	static cTimeBar* GetTimeBar(); // the timer bars (a local static), 0 when disabled

	sTimeBarHandle m_Timers[10];    // 0x000
	float m_Scale;                 // 0x208 bar width in ms
	cFont* m_pFont;          // 0x20c
	cOverlay* m_Markers[0x14]; // 0x210
};

struct sTimeBarHandle;
sTimeBarHandle* TimeBar_Start(const String24& p_name); // start a timer, returns a handle
void TimeBar_Stop(sTimeBarHandle* p_handle);         // stop a timer

#endif // PROFILE_H

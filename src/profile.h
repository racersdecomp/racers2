#ifndef PROFILE_H
#define PROFILE_H

#include "overlay.h" // sVec2, cOverlay, cTextString, g_overlayManager
#include "stubs.h"
#include "rgba.h"

// On-screen profiler (0x4e71a0 - 0x4e7abf): named timers drawn as bars, with marker lines at
// 1/60, 1/120 and 1/240 s. TimeBar_UserFunc_SetParams reports it as disabled in the shipped game.

// ---------------------------------------------------------------------------
// Placeholder declarations of what the profiler passes to the overlay manager (overlay.h).
// sOverlayProps and sTextStringProps have the layouts of sOverlayProps and
// sTextStringProps, but the constructor shapes seen in 0x4e74c0 (a texture handle at 0x2c with the
// out-of-line constructor 0x40b840 = PS2 cTextureRect); overlay.h's descriptions should adopt them,
// after which these go. cUnk0x4c3540 is probably overlay.h's cFont.
// The corners at 0x00 are an sVec2[2] array like PS2 sOverlayProps::Positions (rep2): the budget expands
// its (empty) vector constructor iterator and has too little left for the clip array's, which 0x4e74c0
// calls (0x401020) as the original does - no extra inline sites needed.
// ---------------------------------------------------------------------------

// Two floats without a constructor (members that the descriptions fill from sVec2 temporaries).
struct sUnkFloat2 {
	sUnkFloat2& operator=(const sVec2& p_v)
	{
		m_x = p_v.m_x;
		m_y = p_v.m_y;
		return *this;
	}

	float m_x; // 0x00
	float m_y; // 0x04
};

// 4-byte colour: rgba.h cRGBA (its twin sColor was folded into it, sic9).

// The font class (cFont, overlay.h; unit 0x4c3450, font.cpp).
typedef cFont cUnk0x4c3540;

void TimeBar_UserFunc_SetParams(float& p_scale, int& p_enabled, sFileName& p_fontName);

// ---------------------------------------------------------------------------
// Profiler
// ---------------------------------------------------------------------------

// SIZE 0x34
struct sTimeBarHandle {
	sTimeBarHandle() { m_used = 0; }

	String24 m_name;        // 0x00
	unsigned int m_sec;    // 0x18 start time
	unsigned int m_usec;   // 0x1c
	float m_time;          // 0x20 last time, as a fraction of the bar width
	int m_running;         // 0x24
	int m_used;            // 0x28
	cOverlay* m_bar; // 0x2c
	cTextString* m_label; // 0x30
};

// SIZE 0x260
class cTimeBar {
public:
	cTimeBar();
	~cTimeBar() {}

	void SetScale(float p_scale);
	static cTimeBar* GetTimeBar(); // the timer bars (a local static), 0 when disabled

	sTimeBarHandle m_timers[10];    // 0x000
	float m_scale;                 // 0x208 bar width in ms
	cUnk0x4c3540* m_font;          // 0x20c
	cOverlay* m_markers[0x14]; // 0x210
};

struct sTimeBarHandle;
sTimeBarHandle* TimeBar_Start(const String24& p_name); // start a timer, returns a handle
void TimeBar_Stop(sTimeBarHandle* p_handle);         // stop a timer

#endif // PROFILE_H

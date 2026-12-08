#ifndef PROFILE_H
#define PROFILE_H

#include "overlay.h" // sVec2, cOverlay, cTextString, g_overlayManager
#include "stubs.h"

// On-screen profiler (0x4e71a0 - 0x4e7abf): named timers drawn as bars, with marker lines at
// 1/60, 1/120 and 1/240 s. TimeBar_UserFunc_SetParams reports it as disabled in the shipped game.

// ---------------------------------------------------------------------------
// Placeholder declarations of what the profiler passes to the overlay manager (overlay.h).
// sUnk0x4b33b0Desc and sUnk0x4b3470Desc have the layouts of sOverlaySpriteDesc and
// sOverlayTextDesc, but the constructor shapes seen in 0x4e74c0 (a texture handle at 0x2c with the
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

// 4-byte colour.
struct sColor {
	sColor() {}
	sColor(unsigned char p_r, unsigned char p_g, unsigned char p_b, unsigned char p_a)
	{
		m_r = p_r;
		m_g = p_g;
		m_b = p_b;
		m_a = p_a;
	}

	unsigned char m_r; // 0x00
	unsigned char m_g; // 0x01
	unsigned char m_b; // 0x02
	unsigned char m_a; // 0x03
};

// Handle with an out-of-line constructor (0x40b840) that zeroes it.
class cUnk0x40b840 {
public:
	cUnk0x40b840();

	int m_unk0x00; // 0x00
};

// The font class (cFont, overlay.h; unit 0x4c3450, font.cpp).
typedef cFont cUnk0x4c3540;

// Sprite description (sOverlaySpriteDesc). Like sOverlaySpriteDesc's constructor, the two corners are
// set by one chained assignment from a single zero temporary (read back, stored twice).
// SIZE 0x54
struct sUnk0x4b33b0Desc {
	sUnk0x4b33b0Desc() : m_unk0x28(0xffffffff)
	{
		m_rect[0] = m_rect[1] = sVec2(0.0f, 0.0f);
		m_unk0x10[0] = sVec2(0.0f, 0.0f);
		m_unk0x10[1] = sVec2(1.0f, 1.0f);
		m_unk0x40 = 0;
		m_unk0x44 = 0;
		m_unk0x48 = 0;
		m_unk0x4c = 0;
		m_unk0x50 = 0;
	}

	sVec2 m_rect[2];         // 0x00 PS2 sOverlayProps::Positions (sPoint[2])
	sVec2 m_unk0x10[2];      // 0x10
	sUnkFloat2 m_unk0x20;    // 0x20
	unsigned int m_unk0x28;  // 0x28 colour
	cUnk0x40b840 m_unk0x2c;  // 0x2c
	char m_unk0x30[0x10];    // 0x30
	float m_unk0x40;         // 0x40
	int m_unk0x44;           // 0x44
	int m_unk0x48;           // 0x48
	int m_unk0x4c;           // 0x4c
	int m_unk0x50;           // 0x50
};

// Text description (sOverlayTextDesc): the constructor in sOverlayTextDesc's order (0x4e74c0 shows the
// first clip temporary, then the scalars, the second clip temporary last), without the sVec2 array.
// SIZE 0x34
struct sUnk0x4b3470Desc {
	sUnk0x4b3470Desc() : m_font(0), m_unk0x04(-1)
	{
		m_unk0x10 = *(sUnkFloat2*) &sVec2(0.0f, 0.0f);
		m_unk0x20 = 0;
		m_unk0x24 = 0;
		m_unk0x28 = 1.0f;
		m_unk0x2c = 0.0f;
		m_unk0x30 = 0;
		m_unk0x18 = *(sUnkFloat2*) &sVec2(1.0f, 1.0f);
	}

	cUnk0x4c3540* m_font; // 0x00
	int m_unk0x04;        // 0x04
	sVec2 m_pos;          // 0x08 PS2 sTextStringProps::Position (sPoint)
	sUnkFloat2 m_unk0x10; // 0x10
	sUnkFloat2 m_unk0x18; // 0x18
	int m_unk0x20;        // 0x20
	int m_unk0x24;        // 0x24
	float m_unk0x28;      // 0x28
	float m_unk0x2c;      // 0x2c
	int m_unk0x30;        // 0x30
};

void TimeBar_UserFunc_SetParams(float* p_scale, int* p_enabled, sFileName* p_fontName);

// ---------------------------------------------------------------------------
// Profiler
// ---------------------------------------------------------------------------

// SIZE 0x34
struct sProfileTimer {
	sProfileTimer() { m_used = 0; }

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

	sProfileTimer m_timers[10];    // 0x000
	float m_scale;                 // 0x208 bar width in ms
	cUnk0x4c3540* m_font;          // 0x20c
	cOverlay* m_markers[0x14]; // 0x210
};

int TimeBar_Start(const String24& p_name); // start a timer, returns a handle
void TimeBar_Stop(int p_handle);         // stop a timer

#endif // PROFILE_H

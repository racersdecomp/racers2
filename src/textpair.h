#ifndef TEXTPAIR_H
#define TEXTPAIR_H

#include "localisation.h"
#include "menuscreens.h"
#include "gmglobals.h"
#include "overlay.h"

// The font holder at 0x5544c4 (cLegoFontManager, fontset.h) and the localisation object at 0x55446c
// are Game Manager members (gmglobals.h).

// sOverlayTextDesc with the same inline constructor, but without sVec2's out-of-line default
// constructor for the clip rectangle (the layout is identical).
// SIZE 0x34
struct sTextPairDesc {
	sTextPairDesc() : m_font(0), m_color(0xffffffff)
	{
		m_clip[0] = sVec2(0.0f, 0.0f);
		m_clip[1] = sVec2(1.0f, 1.0f);
		m_flags = 0;
		m_layer = 0;
		m_scale = 1.0f;
		m_speed = 0;
		m_viewport = 0;
	}

	static void SetPoint(sPoint2* p_p, sVec2 p_v)
	{
		p_p->m_x = p_v.m_x;
		p_p->m_y = p_v.m_y;
	}

	cFont* m_font;         // 0x00
	unsigned int m_color;  // 0x04
	float m_x;             // 0x08
	float m_y;             // 0x0c
	sPoint2 m_clip[2];     // 0x10
	unsigned int m_flags;  // 0x20
	int m_layer;           // 0x24
	float m_scale;         // 0x28
	float m_speed;         // 0x2c
	int m_viewport;        // 0x30
};

// Compilation unit 0x4239d0 - 0x423e10: two overlay texts that show one localised string, split
// into two lines at a space near the middle when it is wider than a limit. No vtable.
// SIZE 0x08
class cMessageBox {
public:
	cMessageBox();
	void Initialise(); // PS2 name (no PC body; return type not attested)
	void ShutDown(); // PS2 name (no PC body; return type not attested)

	void End();                                                      // free
	void FUN_00423a30(int p_id, sVec2* p_pos, float p_maxWidth);              // show
	void SetClipWindow(const sVec2* p_min, const sVec2* p_max);                // clip rectangle
	void GetBounds(sVec2* p_min, sVec2* p_max);                            // bounds

	cTextString* m_texts[2]; // 0x00
};

#endif // TEXTPAIR_H

#ifndef MENUITEMS_H
#define MENUITEMS_H

#include "overlay.h"
#include "profile.h" // cUnk0x40b840
#include "gmglobals.h"
#include "inputstate.h"
#include "mousecursor.h"

// Menu / HUD widgets (0x4196d0 - 0x41c000): a base class with a six slot vtable (0x530200) and six
// subclasses, each built from overlay sprites and texts and driven by the input record of a
// device. All class names are guesses from behaviour; the vtable addresses are the evidence.

// sEdgeControlData: inputstate.h. sPoint2, sSpriteTexEntry, the sprite table sUnk0x554488 and
// cMouseControl: mousecursor.h. The globals 0x554470 (cHudResources, hudwidget.h), 0x554488 and
// 0x5544a8 (cUnk0x5544a8, gameview.h) are Game Manager members: gmglobals.h.
// Colours of the front-end unit (frontend.cpp statics; sFeColour, frontend.h): 0x561714 selected, 0x561238.
struct sFeColour;
extern sFeColour NiceRedColour;
extern sFeColour NiceBlueColour;

// Constants of other units, loaded from memory.

// The sound manager's volume slots, as used by the volume slider (FUN_004af2f0 returns it).
class cMenuSound {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual void VTable0x14();
	virtual void VTable0x18();
	virtual void VTable0x1c();
	virtual void VTable0x20(float p_left, float p_right); // music volume?
	virtual void VTable0x24();
	virtual void VTable0x28();
	virtual void VTable0x2c();
	virtual void VTable0x30();
	virtual void VTable0x34();
	virtual void VTable0x38();
	virtual void VTable0x3c();
	virtual void VTable0x40();
	virtual void VTable0x44();
	virtual void VTable0x48();
	virtual void VTable0x4c();
	virtual void VTable0x50();
	virtual void VTable0x54();
	virtual void VTable0x58();
	virtual void VTable0x5c();
	virtual void VTable0x60();
	virtual void VTable0x64();
	virtual void VTable0x68(float p_left, float p_right); // effects volume?
};

// Sprite description as the menu code builds it: plain floats for the rectangles, vector
// constructed uv pair, the texture handle at 0x2c built by the out-of-line constructor 0x40b840
// (cUnk0x40b840, profile.h). Same layout as sOverlaySpriteDesc.
// SIZE 0x54
struct sMenuSpriteDesc {
	sMenuSpriteDesc() : m_color(0xffffffff), m_unk0x40(0)
	{
		m_clip[0] = sVec2(0.0f, 0.0f);
		m_clip[1] = sVec2(1.0f, 1.0f);
		m_unk0x44 = 0;
		m_mode = 0;
		m_viewport = 0;
		m_layer = 0;
		m_rect[0] = sVec2(0.0f, 0.0f);
		m_rect[1] = sVec2(0.0f, 0.0f);
	}

	sPoint2 m_rect[2];       // 0x00
	sPoint2 m_clip[2];       // 0x10
	float m_tileW;           // 0x20
	float m_tileH;           // 0x24
	unsigned int m_color;    // 0x28
	cUnk0x40b840 m_texture;  // 0x2c
	sPoint2 m_uv[2];         // 0x30
	int m_unk0x40;           // 0x40
	int m_unk0x44;           // 0x44
	int m_mode;              // 0x48
	int m_viewport;          // 0x4c
	int m_layer;             // 0x50
};

// Text description as the menu code builds it (layout of sOverlayTextDesc).
// SIZE 0x34
struct sMenuTextDesc {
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

// Base class: two selection bracket sprites and the common state.
// SIZE 0x48
// VTABLE: LEGORACERS2 0x530200
class cMenuItem {
public:
	cMenuItem(int p_id);
	~cMenuItem();

	void FUN_00419740();                                                                   // begin init
	void SetUpArrowOverlays(const sVec2* p_pos, float p_width, int p_layer, float p_scale);     // create the brackets
	void RemoveArrowOverlays();                                                                   // free the brackets
	int UpdateArrows(sEdgeControlData* p_input, int p_axis);                             // -1 / 0 / 1 from input

	virtual void VTable0x00();                                              // 0x419a30: bounds
	// Initialise on the PS2, multidef there (an in-class definition); kept apart from the derived items'
	// out-of-line copies (0x416b80) because an inline COMDAT folds only with inline ones.
	// FUNCTION: LEGORACERS2 0x419720
	virtual void VTable0x04(cFont* p_font) { m_font = p_font; }
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void VTable0x08() {}                                            // 0x4038d0
	virtual void VTable0x0c();                                              // 0x419760: shut down
	// FUNCTION: LEGORACERS2 0x4038f0 FOLDED
	virtual int VTable0x10(int* p_changed, sEdgeControlData* p_input) { return 0; } // 0x4038f0
	virtual void VTable0x14(const sVec2* p_min, const sVec2* p_max);       // 0x419a00: clip

	cOverlay* m_brackets[2]; // 0x04
	int m_active;                  // 0x0c
	int m_id;                      // 0x10
	int m_wrap;                    // 0x14
	cFont* m_font;                 // 0x18
	int m_unk0x1c;                 // 0x1c
	int m_unk0x20;                 // 0x20
	int m_unk0x24;                 // 0x24
	sPoint2 m_boundsMin;           // 0x28
	sPoint2 m_boundsMax;           // 0x30
	sPoint2 m_unk0x38;             // 0x38
	sPoint2 m_unk0x40;             // 0x40
};

// Volume slider: a text, a bar and its markers.
// SIZE 0x70
// VTABLE: LEGORACERS2 0x530220
class cDial : public cMenuItem {
public:
	cDial();

	void Begin(int p_id, const sVec2* p_pos, float p_value, int p_flags, float p_step);
	void SetDotPosition();                                        // place the knob

	virtual void VTable0x00();                                   // 0x41a170
	virtual void VTable0x04(cFont* p_font); // out of line (menuitems.cpp), folds into 0x416b80
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void VTable0x08() {}                                 // 0x479030
	virtual void VTable0x0c();                                   // 0x419fa0
	virtual int VTable0x10(int* p_changed, sEdgeControlData* p_input); // 0x419ff0
	virtual void VTable0x14(const sVec2* p_min, const sVec2* p_max);     // 0x41a120

	float m_value;               // 0x48
	float m_step;                // 0x4c
	int m_flags;                 // 0x50 bit 0: effects volume, bit 1: music volume
	cTextString* m_text;        // 0x54
	float m_x;                   // 0x58
	float m_y;                   // 0x5c
	cOverlay* m_sprites[4]; // 0x60
};

// Slider with a thumb, a label per step and a text at each end.
// SIZE 0x88
// VTABLE: LEGORACERS2 0x530240
class cSlider : public cMenuItem {
public:
	cSlider();

	void FUN_0041a340(int p_id, const sVec2* p_pos, float p_value, float p_step, const void* p_labels,
		int p_leftText, int p_rightText, float p_width);
	void FUN_0041a7c0();                      // place the thumb
	float FindMouseSliderVal();                     // mouse position on the track, 0 - 1
	int FindNearestNotchValue(float p_value, float* p_out); // nearest step
	void SetMessageText();                      // set the label

	virtual void VTable0x00();                                   // 0x41aab0
	virtual void VTable0x04(cFont* p_font); // out of line (menuitems.cpp), folds into 0x416b80
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void VTable0x08() {}                                 // 0x479030
	virtual void VTable0x0c();                                   // 0x41a760
	virtual int VTable0x10(int* p_changed, sEdgeControlData* p_input); // 0x41a810
	virtual void VTable0x14(const sVec2* p_min, const sVec2* p_max);     // 0x41aa50

	sVec2 m_pos;                  // 0x48
	float m_width;                // 0x50
	float m_value;                // 0x54
	float m_step;                 // 0x58
	float m_shown;                // 0x5c
	float m_speed;                // 0x60
	int m_dragging;               // 0x64
	const char* m_labels;         // 0x68 0x18-byte names
	cTextString* m_texts[3];     // 0x6c
	cOverlay* m_sprites[4]; // 0x78
};

// Two state switch with a text.
// SIZE 0x50
// VTABLE: LEGORACERS2 0x530368
class cOnOff : public cMenuItem {
public:
	cOnOff() : cMenuItem(-1), m_text(0) {} // inline in the front-end (0x41c890)
	void Begin(int p_id, const sVec2* p_pos, int p_state, int p_noCentre, int p_wrap);
	void FindMaxOnOffStringBounds(sVec2* p_min, sVec2* p_max); // bounds over both states

	virtual void VTable0x00();                                   // 0x41b000
	virtual void VTable0x04(cFont* p_font); // out of line (menuitems.cpp), folds into 0x416b80
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void VTable0x08() {}                                 // 0x479030
	virtual void VTable0x0c();                                   // 0x41ae40
	virtual int VTable0x10(int* p_changed, sEdgeControlData* p_input); // 0x41ae70
	virtual void VTable0x14(const sVec2* p_min, const sVec2* p_max);     // 0x41afd0

	int m_state;          // 0x48
	cTextString* m_text; // 0x4c
};

// Choice between two options with the mouse (five texts).
// SIZE 0x6c
// VTABLE: LEGORACERS2 0x53025c
class cYesNo : public cMenuItem {
public:
	cYesNo();
	~cYesNo();

	void Begin(int p_id, const sVec2* p_pos, int p_selected, int p_a, int p_b, int p_textA,
		int p_textB, float p_width, int p_d, int p_wrap);
	void GetMouseActiveOption(int* p_out, cMouseControl* p_cursor); // which option the pointer is over

	virtual void VTable0x00();                                   // 0x41b780
	virtual void VTable0x04(cFont* p_font); // out of line (menuitems.cpp), folds into 0x416b80
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void VTable0x08() {}                                 // 0x479030
	virtual void VTable0x0c();                                   // 0x41b510
	virtual int VTable0x10(int* p_changed, sEdgeControlData* p_input); // 0x41b550
	virtual void VTable0x14(const sVec2* p_min, const sVec2* p_max);     // 0x41b740

	int m_selected;               // 0x48
	cTextString* m_texts[5];     // 0x4c
	sVec2 m_mouse;                // 0x60
	int m_hover;                  // 0x68
};

// Number spinner (0 - 99 / 0 - 999) with a text.
// SIZE 0x5c (vtable 0x530350; Ghidra split it at 0x530354)
// VTABLE: LEGORACERS2 0x530350
class cNumberSelect : public cMenuItem {
public:
	cNumberSelect() : cMenuItem(-1), m_text(0) {} // inline in the front-end (0x41c890)
	void FUN_0041b840();                                  // format m_value into m_digits
	void Begin(int p_id, const sVec2* p_pos, int p_value, int p_min, int p_max, int p_wrap);

	virtual void VTable0x00();                                   // 0x41bae0
	virtual void VTable0x04(cFont* p_font); // out of line (menuitems.cpp), folds into 0x416b80
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void VTable0x08() {}                                 // 0x479030
	virtual void VTable0x0c();                                   // 0x41ba00
	virtual int VTable0x10(int* p_changed, sEdgeControlData* p_input); // 0x41ba30
	virtual void VTable0x14(const sVec2* p_min, const sVec2* p_max);     // 0x41bab0

	int m_min;            // 0x48
	int m_max;            // 0x4c
	int m_value;          // 0x50
	char m_digits[4];     // 0x54
	cTextString* m_text; // 0x58
};

// Choice from a list of up to ten (label id, number) pairs.
// SIZE 0xac
// VTABLE: LEGORACERS2 0x52fafc
class cStringSelect : public cMenuItem {
public:
	cStringSelect() : cMenuItem(-1), m_count(0), m_selected(0), m_text(0) {} // inline in the front-end (0x41c890)
	~cStringSelect() {}
	void FUN_0041bbc0(int p_index);                      // show an entry
	void Begin(int p_id, const sVec2* p_pos, int* p_labels, int p_count, int p_selected,
		int* p_numbers, int p_noCentre, float p_scale, float p_width, int p_wrap);

	virtual void VTable0x00();                                   // 0x41bef0
	virtual void VTable0x04(cFont* p_font); // out of line (menuitems.cpp), folds into 0x416b80
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void VTable0x08() {}                                 // 0x479030
	virtual void VTable0x0c();                                   // 0x41be00
	virtual int VTable0x10(int* p_changed, sEdgeControlData* p_input); // 0x41be30
	virtual void VTable0x14(const sVec2* p_min, const sVec2* p_max);     // 0x41bec0

	int m_labels[10];     // 0x48
	int m_numbers[10];    // 0x70
	int m_count;          // 0x98
	int m_selected;       // 0x9c
	cTextString* m_text; // 0xa0
	float m_scale;        // 0xa4
	float m_width;        // 0xa8
};

#endif // MENUITEMS_H

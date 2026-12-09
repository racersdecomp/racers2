#ifndef HUDWIDGET_H
#define HUDWIDGET_H

#include "gmglobals.h"
#include "menuitems.h"

#include "camera.h"
#include "display.h"
#include "light.h"
#include "stubs.h"

// Base class of the widgets drawn by the two selector classes at 0x42b3a0 and 0x42c0a0
// (hudmodelselect.h, hudiconselect.h), and the engine pieces those units call. The class
// names are guesses: the code lives next to the HUD position data (cMapMarker follows) and every
// widget keeps an overlay sprite pair.

// 2D / 3D / 4D float vectors and the packed colour. None of them has an out-of-line constructor;
// the inline value constructors give the stores of the dynamic initialisers of the globals.
// SIZE 0x08
struct sHudVec2 {
	sHudVec2() {}
	sHudVec2(float p_x, float p_y) : m_x(p_x), m_y(p_y) {}

	sHudVec2& operator+=(const sHudVec2& p_other)
	{
		m_x += p_other.m_x;
		m_y += p_other.m_y;
		return *this;
	}
	sHudVec2& operator*=(float p_s)
	{
		m_x *= p_s;
		m_y *= p_s;
		return *this;
	}

	float m_x; // 0x00
	float m_y; // 0x04
};

// Pixel rectangle, passed by value to the camera.
// SIZE 0x10
struct sHudRect {
	sHudRect(int p_x, int p_y, int p_w, int p_h) : m_x(p_x), m_y(p_y), m_w(p_w), m_h(p_h) {}

	int m_x; // 0x00
	int m_y; // 0x04
	int m_w; // 0x08
	int m_h; // 0x0c
};

// ---------------------------------------------------------------------------
// Not decompiled yet.
// ---------------------------------------------------------------------------

// Camera (the resource at 0x4290b0). Its rectangle is set in pixels and it looks at a point.
// A view of cCamera (camera.h): the methods forward to the real ones.
class cHudCamera {
public:
	void SetDimensions(sHudRect p_rect) { ((cCamera*) this)->SetDimensions(*(sViewport*) &p_rect); } // set the viewport rectangle
	void SetCameraActive() { ((cCamera*) this)->SetCameraActive(); }
	void PointAtThereFromHere(const Vector& p_eye, const Vector& p_target, const Vector& p_up)
	{
		((cCamera*) this)->PointAtThereFromHere(p_eye, p_target, p_up);
	}

	char m_unk0x00[0x1a4];
	float m_unk0x1a4; // 0x1a4
	char m_unk0x1a8[0x08];
	int m_x;          // 0x1b0 viewport rectangle in pixels
	int m_y;          // 0x1b4
	int m_w;          // 0x1b8
	int m_h;          // 0x1bc
	int m_unk0x1c0;   // 0x1c0
};

// The select screen's figure (0x429180 hands it out) is a cLegoMiniFig (minifig.h).

// The manager at *0x554470 (the Game Manager's m_unk0x78; ctor 0x426f20, 0x4f8 bytes) is w/g38's
// cSecondaryManager (gameflow.h, included at the end of this header); cHudResources is its typedef (gmglobals.h).

// The object at +0x164 of the manager at 0x554470 (w/g11; slots 0x34 / 0x38 are called).
class cUnk0x554470Vtbl {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual void VTable0x14();
	virtual void VTable0x18();
	virtual void VTable0x1c();
	virtual void VTable0x20();
	virtual void VTable0x24();
	virtual void VTable0x28();
	virtual void VTable0x2c();
	virtual void VTable0x30();
	virtual void VTable0x34();
	virtual void VTable0x38();
};


// The 0xa0-byte scene that places a car's bricks (0x46a2e0 ...) is cCarDisplay.
#include "carbrickdisplay.h"


// The widget base class (vtable 0x530200) is w/g21's cMenuItem (menuitems.h). This is the view the
// HUD selectors (w/g3) were written against: no members or virtuals of its own, the bounds as
// sHudVec2.
class __declspec(novtable) cHudWidget : public cMenuItem {
public:
	cHudWidget(int p_id) : cMenuItem(p_id) {}

	sHudVec2& HudMin() { return *(sHudVec2*) &m_boundsMin; } // 0x28
	sHudVec2& HudMax() { return *(sHudVec2*) &m_boundsMax; } // 0x30
};

#include "gameflow.h" // cSecondaryManager (cHudResources), cCarDisplay::cCarDisplay

#endif // HUDWIDGET_H

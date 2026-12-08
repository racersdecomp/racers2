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

// SIZE 0x0c
struct sHudVec3 {
	sHudVec3() {}
	sHudVec3(float p_x, float p_y, float p_z) : m_x(p_x), m_y(p_y), m_z(p_z) {}

	sHudVec3& operator+=(const sHudVec3& p_other)
	{
		m_x += p_other.m_x;
		m_y += p_other.m_y;
		m_z += p_other.m_z;
		return *this;
	}

	float m_x; // 0x00
	float m_y; // 0x04
	float m_z; // 0x08
};

inline sHudVec3 FUN_inline_HudVec3(float p_x, float p_y, float p_z)
{
	sHudVec3 v;
	v.m_x = p_x;
	v.m_y = p_y;
	v.m_z = p_z;
	return v;
}

inline sHudVec3 FUN_inline_AddVec3(sHudVec3 p_a, const sHudVec3& p_b)
{
	p_a += p_b;
	return p_a;
}

// SIZE 0x10
struct sHudVec4 {
	sHudVec4() {}
	sHudVec4(float p_x, float p_y, float p_z, float p_w) : m_x(p_x), m_y(p_y), m_z(p_z), m_w(p_w) {}
	sHudVec4(const sHudVec3& p_v, float p_w) : m_x(p_v.m_x), m_y(p_v.m_y), m_z(p_v.m_z), m_w(p_w) {}

	float m_x; // 0x00
	float m_y; // 0x04
	float m_z; // 0x08
	float m_w; // 0x0c
};

// SIZE 0x04
struct sHudColour {
	sHudColour() {}
	sHudColour(unsigned char p_r, unsigned char p_g, unsigned char p_b, unsigned char p_a)
	{
		m_a = p_a;
		m_b = p_b;
		m_g = p_g;
		m_r = p_r;
	}

	unsigned char m_b; // 0x00
	unsigned char m_g; // 0x01
	unsigned char m_r; // 0x02
	unsigned char m_a; // 0x03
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
struct sHudModel {
	int m_unk0x00; // 0x00
};

// A view of cCamera (camera.h): the methods forward to the real ones.
class cHudCamera {
public:
	void SetDimensions(sHudRect p_rect) { ((cCamera*) this)->SetDimensions(*(sViewport*) &p_rect); } // set the viewport rectangle
	void SetCameraActive() { ((cCamera*) this)->SetCameraActive(); }
	void PointAtThereFromHere(const sHudVec3& p_eye, const sHudVec3& p_target, const sHudVec3& p_up)
	{
		((cCamera*) this)->PointAtThereFromHere((const Vector&) p_eye, (const Vector&) p_target, (const Vector&) p_up);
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

// Scene and its ambient colour (the resource at 0x429220).
// A view of cSceneAmbient (light.h).
class cHudScene {
public:
	void FUN_004bedb0() { ((cSceneAmbient*) this)->FUN_004bedb0(); }

	char m_unk0x00[0x8c];
	sHudColour m_ambient; // 0x8c
};

// The light description part of a light (like D3DLIGHT8 after the type).
// A view of cLightData (light.h).
struct sHudLightParams {
	void FUN_004bed30(int p_enable) { ((cLightData*) this)->FUN_004bed30(p_enable); }

	sHudVec4 m_ambient;   // 0x00 (names as cLightData, fixed by ci-engine g48)
	sHudVec4 m_diffuse;   // 0x10
	sHudVec4 m_specular;  // 0x20
	char m_unk0x30[0x0c];
	sHudVec3 m_direction; // 0x3c
};

// Directional light (the resource at 0x4292a0).
// A view of cDirectionalLight (light.h).
class cHudLight {
public:
	void FUN_004bef60() { ((cDirectionalLight*) this)->FUN_004bef60(); }

	char m_unk0x00[0x58];
	sHudLightParams m_params; // 0x58
};

// Resource of the unit at 0x42c0a0 (0x429180), drawn through the 0x44f5xx methods.
class cHudSprite {
public:
	inline void PickHead(int p_a); // = cLegoMiniFig (inline in hudiconselect.cpp)
	inline void PickTorso(int p_a, int p_b);
	inline void PickLegs(int p_a);
	inline void PickExpression(int p_a);
	inline void PickFace(int p_a);
	inline void ChangeMiniFigMode(int p_a);

	char m_unk0x00[0x64];
	struct sHudSpriteInner* m_unk0x64; // 0x64
};

struct sHudSpriteInnerBase {
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual void VTable0x14();
	virtual void VTable0x18();
	virtual void VTable0x1c();
	virtual void VTable0x20(sHudVec3* p_v);
};

struct sHudSpriteInner {
	char m_unk0x00[0x58];
	sHudSpriteInnerBase m_unk0x58;
};

// The manager at *0x554470 (the Game Manager's m_unk0x78; ctor 0x426f20, 0x4f8 bytes) is w/g38's
// cSecondaryManager (gameflow.h, included at the end of this header); cHudResources is its typedef (gmglobals.h).

struct sUnk0x554470Inner {
	char m_unk0x00[0x178];
	unsigned int m_unk0x178; // 0x178
};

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


// Scene of 0xa0 bytes that places models (0x46a2e0 ...).
class cHudView {
public:
	cHudView(); // inline, gameflow.h (needs the complete cSecondaryManager)
	cHudView(class cCarBuilderPart* p_bricks) : m_unk0x04((int) p_bricks), m_unk0x08(0), m_unk0x0c(0) {} // the car builder's view of its own bricks

	// = cCarDisplay (carbrickdisplay.h; inline in hudmodelselect.cpp)
	inline void Initialise();
	inline void ShutDown();
	inline void DestroyCar();
	inline void SetNewCar(sHudModel* p_model, const sHudVec3* p_pos, Quaternion* p_rot, int p_a);

	int m_unk0x00;       // 0x00
	int m_unk0x04;       // 0x04
	int m_unk0x08;       // 0x08
	int m_unk0x0c;       // 0x0c
	char m_unk0x10[0x90];
};


// The widget base class (vtable 0x530200) is w/g21's cMenuItem (menuitems.h). This is the view the
// HUD selectors (w/g3) were written against: no members or virtuals of its own, the bounds as
// sHudVec2.
class __declspec(novtable) cHudWidget : public cMenuItem {
public:
	cHudWidget(int p_id) : cMenuItem(p_id) {}

	sHudVec2& HudMin() { return *(sHudVec2*) &m_boundsMin; } // 0x28
	sHudVec2& HudMax() { return *(sHudVec2*) &m_boundsMax; } // 0x30
};

#include "gameflow.h" // cSecondaryManager (cHudResources), cHudView::cHudView

#endif // HUDWIDGET_H

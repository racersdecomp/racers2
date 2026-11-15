#ifndef HUDWIDGET_H
#define HUDWIDGET_H

#include "gmglobals.h"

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
	void FUN_004ba810(sHudRect p_rect) { ((cCamera*) this)->FUN_004ba810(*(sViewport*) &p_rect); } // set the viewport rectangle
	void FUN_004ba3b0() { ((cCamera*) this)->FUN_004ba3b0(); }
	void FUN_004bb120(sHudVec3* p_eye, sHudVec3* p_target, sHudVec3* p_up)
	{
		((cCamera*) this)->FUN_004bb120((const sVec3*) p_eye, (const sVec3*) p_target, (const sVec3*) p_up);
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
class cHudScene {
public:
	void FUN_004bedb0();

	char m_unk0x00[0x8c];
	sHudColour m_ambient; // 0x8c
};

// The light description part of a light (like D3DLIGHT8 after the type).
// A view of cLightData (light.h).
struct sHudLightParams {
	void FUN_004bed30(int p_enable) { ((cLightData*) this)->FUN_004bed30(p_enable); }

	sHudVec4 m_diffuse;   // 0x00
	sHudVec4 m_specular;  // 0x10
	sHudVec4 m_ambient;   // 0x20
	char m_unk0x30[0x0c];
	sHudVec3 m_direction; // 0x3c
};

// Directional light (the resource at 0x4292a0).
class cHudLight {
public:
	void FUN_004bef60();

	char m_unk0x00[0x58];
	sHudLightParams m_params; // 0x58
};

// Resource of the unit at 0x42c0a0 (0x429180), drawn through the 0x44f5xx methods.
class cHudSprite {
public:
	void FUN_0044f570(int p_a);
	void FUN_0044f5d0(int p_a, int p_b);
	void FUN_0044f610(int p_a);
	void FUN_0044f650(int p_a);
	void FUN_0044f690(int p_a);
	void FUN_0044f6e0(int p_a);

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

// The manager at *0x554470 (the Game Manager's m_unk0x78; ctor 0x426f20, 0x4f8 bytes; w/g38's
// cGameFlow is the real class).
// SIZE 0x4f8
class cHudResources : public cObject {
public:
	cHudResources(sObjectDescHeader* p_desc); // 0x426f20
	void FUN_004276e0(int p_a);
	void FUN_004278d0();
	void FUN_004279b0();
	int FUN_0042ac90(int p_a);
	void FUN_0042a380(int p_a);
	void FUN_00428650();

	int FUN_004290b0(cHudCamera** p_slot);
	void FUN_00429130(cHudCamera** p_slot, int p_handle);
	int FUN_00429180(cHudSprite** p_slot);
	void FUN_004291e0(cHudSprite** p_slot, int p_handle);
	int FUN_00429220(cHudScene** p_slot);
	void FUN_00429280(cHudScene** p_slot, int p_handle);
	int FUN_004292a0(cHudLight** p_slot);
	void FUN_00429320(cHudLight** p_slot, int p_handle);

	// Used by the attract mode / pause screen (0x4069c0 - 0x40b8c0); the object is the Game
	// Manager's m_unk0x78 (gamemanager.h), so these classes still have to be merged.
	void FUN_00427910();
	void FUN_00427970();
	void FUN_0042a770(int p_a);
	void FUN_00427d90(int p_a);
	void FUN_00427eb0(int p_a, float p_dt);
	void FUN_00428270(float p_dt);

	int m_state;                      // 0x58
	char m_unk0x5c[0x64 - 0x5c];
	int m_unk0x64;                    // 0x64
	char m_unk0x68[0x74 - 0x68];
	int m_unk0x74;                    // 0x74
	class cInputState* m_input;       // 0x78 (inputstate.h)
	class cMouseCursor* m_cursor;     // 0x7c (mousecursor.h)
	char m_unk0x80[0x164 - 0x80];
	class cUnk0x554470Vtbl* m_unk0x164; // 0x164
	char m_unk0x168[0x17c - 0x168];
	struct sUnk0x554470Inner* m_unk0x17c; // 0x17c
	char m_unk0x180[0x4f8 - 0x180];
};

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
	cHudView() : m_unk0x04(g_unk0x554470->m_unk0x74), m_unk0x08(0), m_unk0x0c(0) {}

	void FUN_0046a2e0();
	void FUN_0046a4a0();
	void FUN_0046a880();
	void FUN_0046a8e0(sHudModel* p_model, sHudVec3* p_pos, sQuat* p_rot, int p_a);

	int m_unk0x00;       // 0x00
	int m_unk0x04;       // 0x04
	int m_unk0x08;       // 0x08
	int m_unk0x0c;       // 0x0c
	char m_unk0x10[0x90];
};


// The widget base class (vtable 0x530200). Slots 1 and 3 and the bounds slots are overridden by
// the selectors.
class cHudWidget {
public:
	cHudWidget(int p_id); // 0x4196f0

	virtual void FUN_00419a30();                              // 0x00 bounds of the sprites
	virtual void FUN_00419720(int p_a);                       // 0x04 m_unk0x18 = p_a
	virtual void FUN_004038d0() {}                            // 0x08
	virtual void FUN_00419760();                              // 0x0c reset
	virtual int FUN_004038f0(int* p_out, int p_a) { return 0; } // 0x10 input
	virtual void FUN_00419a00(float* p_a, float* p_b);        // 0x14 clip

	void FUN_00419740();
	void FUN_00419780(sHudVec2* p_pos, float p_a, int p_b, float p_c);
	void FUN_00419910();
	int FUN_00419940(int p_a, int p_b);

	int m_unk0x04[2];   // 0x04 sprite pointers
	int m_unk0x0c;      // 0x0c
	int m_unk0x10;      // 0x10
	int m_unk0x14;      // 0x14
	int m_unk0x18;      // 0x18
	int m_unk0x1c;      // 0x1c
	int m_unk0x20;      // 0x20
	int m_unk0x24;      // 0x24
	sHudVec2 m_min;     // 0x28 bounds of the sprites
	sHudVec2 m_max;     // 0x30
	float m_unk0x38[4]; // 0x38
};

#endif // HUDWIDGET_H

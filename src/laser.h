#ifndef LASER_H
#define LASER_H

#include "objectlist.h"

// Unit 0x4780f0 - 0x478bc0: cLaser, a beam drawn as a chain of 8-sided tubes ("bolts") between
// two points, its factory and a few helpers.

// Converts with the FPU's current rounding mode (hand-written fistp, which is why the callers
// have an ebp frame).
inline int FUN_inline_FloatToInt(float p_f)
{
	int i;
	__asm fld p_f
	__asm fistp i
	return i;
}

// Texture coordinates (an empty constructor: 0x409190 in the original, a shared COMDAT).
struct sLaserUV {
	sLaserUV() {}

	float m_u; // 0x00
	float m_v; // 0x04
};

// Colour as stored in a Direct3D colour dword (b, g, r, a in memory order).
// SIZE 0x04
struct sLaserColor {
	sLaserColor() {}
	sLaserColor(const unsigned char* p_rgba)
	{
		m_r = p_rgba[0];
		m_g = p_rgba[1];
		m_b = p_rgba[2];
		m_a = p_rgba[3];
	}

	unsigned char m_b; // 0x00
	unsigned char m_g; // 0x01
	unsigned char m_r; // 0x02
	unsigned char m_a; // 0x03
};

// SIZE 0x18
struct sLaserVert {
	sVec3 m_pos;        // 0x00
	sLaserColor m_color; // 0x0c
	sLaserUV m_uv;      // 0x10
};

// One drawable quad. The constructor (0x46ae60) is in another unit; it sets m_type to 2.
// SIZE 0x70
struct sLaserQuad {
	sLaserQuad(); // 0x46ae60

	int m_type;            // 0x00
	int m_unk0x04;         // 0x04
	short m_unk0x08;       // 0x08
	int m_unk0x0c;         // 0x0c
	sLaserVert m_verts[4]; // 0x10
};

// The 8 quads that wrap one segment of the beam, plus one spare dword.
// SIZE 0x384
struct sLaserBolt {
	sLaserBolt() {}

	void FUN_004787b0(unsigned char p_alpha);
	void FUN_00478890(const sVec3* p_ringA, const sVec3* p_ringB, const sLaserColor* p_color);
	void FUN_004787e0();

	sLaserQuad m_quads[8]; // 0x00
	unsigned char m_unk0x380; // 0x380
};

// Eight points around a circle (a ring of the tube).
// SIZE 0x60
struct sLaserRing {
	void FUN_004789b0(const sVec3* p_centre, const sVec3* p_axis, float p_radius);

	sVec3 m_pts[8]; // 0x00
};

void FUN_00478a70(sVec3* p_out, const sVec3* p_axis);

// Parameters of the animation curve object made by FUN_0047ad80 (unit 0x47ad60).
struct sLaserCurve {
	int m_type;    // 0x00
	float m_unk0x04; // 0x04
	float m_unk0x08; // 0x08
	float m_unk0x0c; // 0x0c
	float m_unk0x10; // 0x10
};

// The curve object: slot 0 destroys, slot 1 evaluates.
class cLaserCurveObj {
public:
	virtual void VTable0x00(int p_flags) = 0;
	virtual float VTable0x04(float p_t) = 0;
};

cLaserCurveObj* FUN_0047ad80(sLaserCurve* p_params);

// The part of the renderer g_unk0x549dfc used here (vptr, then members).
class cLaserDrawer {
public:
	virtual void VTable0x00(int p_type, int p_a, sLaserQuad* p_quad, int p_b) = 0;
};
class cLaserRenderer {
public:
	virtual void VTable0x00() {}
	int FUN_004bdf00(sLaserVert* p_vert);

	char m_unk0x04[0x78]; // 0x04
	cLaserDrawer* m_unk0x7c; // 0x7c
};

// Description of a cLaser: the common head, then the placement (start in the position, end in the
// rotation xyz) and class-specific fields.
struct sLaserDesc : public sObjectDesc {
	float m_unk0x60;  // 0x60 (read as a dword)
	float m_unk0x64;  // 0x64
	int m_unk0x68;    // 0x68
	float m_unk0x6c;  // 0x6c
	float m_unk0x70;  // 0x70
	float m_unk0x74;  // 0x74
};

// SIZE 0xc8
// VTABLE: LEGORACERS2 0x532fa8
class cLaser : public cObject {
public:
	cLaser(sLaserDesc* p_desc);
	~cLaser();

	void FUN_004a2f10();
	int VTable0x14() { return 1; }
	int VTable0x18(float p_time);
	void FUN_004a2fe0();
	void VTable0x30();

	char m_unk0x58[0x10];     // 0x58
	sVec3 m_start;            // 0x68
	sVec3 m_end;              // 0x74
	sVec3 m_dir;              // 0x80
	float m_unk0x8c;          // 0x8c
	sLaserColor m_color;      // 0x90
	sLaserCurve m_curve;      // 0x94
	cLaserCurveObj* m_curveObj; // 0xa8
	int m_unk0xac;            // 0xac
	int m_count;              // 0xb0
	float m_unk0xb4;          // 0xb4
	float m_unk0xb8;          // 0xb8
	float m_unk0xbc;          // 0xbc
	sLaserBolt* m_bolts;      // 0xc0
	float m_time;             // 0xc4
};

// VTABLE: LEGORACERS2 0x532ff8
class cLaserFactory : public cObjectFactory {
public:
	cLaserFactory(const char* p_name) : cObjectFactory(p_name) {}

	cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc);
};

#endif // LASER_H

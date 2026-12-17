#ifndef LASER_H
#define LASER_H

#include "objectlist.h"
#include "maths.h"
#include "wave.h"
#include "clouds.h"
#include "objectfactory.h"
#include "textureuv.h"

// Unit 0x4780f0 - 0x478bc0: cLaserEffect, a beam drawn as a chain of 8-sided tubes ("bolts") between
// two points, its factory and a few helpers.

// FloatToInt (hand-written fistp): maths.h.

// Texture coordinates (an empty constructor: 0x409190 in the original, a shared COMDAT).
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
	Vector m_pos;        // 0x00
	sLaserColor m_color; // 0x0c
	cTextureUV m_uv;      // 0x10
};

// One drawable quad, as the laser code sees it. The storage is sCloudMesh (clouds.h): the original uses one quad type
// for both units, so the quads of cQuadRing are built by sCloudMesh::sCloudMesh (0x46ae60), which sets m_type to 2.
// SIZE 0x70
struct sLaserQuad {
	int m_type;            // 0x00
	int m_unk0x04;         // 0x04
	short m_unk0x08;       // 0x08
	int m_unk0x0c;         // 0x0c
	sLaserVert m_verts[4]; // 0x10
};

// The 8 quads that wrap one segment of the beam, plus one spare dword.
// SIZE 0x384
struct cQuadRing {
	cQuadRing() {}

	void SetAlpha(unsigned char p_alpha);
	void Build(const Vector& p_ringA, const Vector& p_ringB, const sLaserColor& p_color);
	void Render();

	sCloudMesh m_quads[8]; // 0x00 (viewed as sLaserQuad)
	sLaserQuad* Quad(int p_i) { return (sLaserQuad*) &m_quads[p_i]; }
	unsigned char m_alpha; // 0x380
};

// Eight points around a circle (a ring of the tube).
// SIZE 0x60
struct sLaserRing {
	void Build(const Vector& p_centre, const Vector& p_axis, float p_radius);

	Vector m_pts[8]; // 0x00
};

void PerpendicularVector(Vector& p_out, const Vector& p_axis);

// The animation curve object made by FUN_0047ad80 (unit 0x47ad60): cWave / sWaveDesc (wave.h).
typedef sWaveDesc sLaserCurve;
typedef cWave cLaserCurveObj;

// Description of a cLaserEffect (PS2 sInitLaser): the common head, then the laser's own fields - it is not a
// placement, so it derives from sInitCObject and not from sObjectDesc. Field names are UNSURE-NAME.
struct sInitLaser : public sInitCObject {
	Vector m_start;          // 0x34
	Vector m_end;            // 0x40
	int m_curveType;         // 0x4c sWaveDesc::m_type; the same dword is copied to cLaserEffect::m_unk0x8c
	unsigned char m_rgba[4]; // 0x50
	float m_offset;          // 0x54
	float m_amplitude;       // 0x58
	float m_phase;           // 0x5c
	float m_frequency;       // 0x60
	float m_unk0x64;  // 0x64
	int m_unk0x68;    // 0x68
	float m_unk0x6c;  // 0x6c
	float m_unk0x70;  // 0x70
	float m_unk0x74;  // 0x74
};

// SIZE 0xc8
// VTABLE: LEGORACERS2 0x532fa8
class cLaserEffect : public cObject {
public:
	cLaserEffect(sInitLaser* p_desc);
	~cLaserEffect();

	void InitialiseObject();
	// FUNCTION: LEGORACERS2 0x403920 FOLDED
	int ReInitialisable() { return 1; } // VTable0x14
	int UpdateObject(float p_time); // VTable0x18
	void ShutDownObject();
	void Render();

	char m_unk0x58[0x10];     // 0x58
	Vector m_start;            // 0x68
	Vector m_end;              // 0x74
	Vector m_dir;              // 0x80
	int m_unk0x8c;            // 0x8c
	sLaserColor m_color;      // 0x90
	sLaserCurve m_curve;      // 0x94
	cLaserCurveObj* m_curveObj; // 0xa8
	int m_unk0xac;            // 0xac
	int m_count;              // 0xb0
	float m_unk0xb4;          // 0xb4
	float m_unk0xb8;          // 0xb8
	float m_unk0xbc;          // 0xbc
	cQuadRing* m_bolts;      // 0xc0
	float m_time;             // 0xc4
};

// VTABLE: LEGORACERS2 0x532ff8
class cRegisterLaser : public cObjectFactory {
public:
	cRegisterLaser(const char* p_name) : cObjectFactory(p_name) {}

	cObject* MakeGameObj(int p_unused, void* p_desc);
};

extern cObjectFactory* g_unk0x5478ec;

#endif // LASER_H

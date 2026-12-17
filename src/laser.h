#ifndef LASER_H
#define LASER_H

#include "objectlist.h"
#include "maths.h"
#include "wave.h"
#include "clouds.h"
#include "objectfactory.h"

// Unit 0x4780f0 - 0x478bc0: cLaserEffect, a beam drawn as a chain of 8-sided tubes ("bolts") between
// two points, its factory and a few helpers.

// Eight points around a circle (a ring of the tube).
// SIZE 0x60
struct cVectorRing {
	void Build(const Vector& p_centre, const Vector& p_axis, float p_radius);

	Vector m_pts[8]; // 0x00
};

// The 8 quads that wrap one segment of the beam, plus one spare dword.
// SIZE 0x384
struct cQuadRing {
	cQuadRing() {}

	void SetAlpha(unsigned char p_alpha);
	void Build(const cVectorRing& p_ringA, const cVectorRing& p_ringB, const cBGRA& p_color);
	void Render();

	cPolygon m_quads[8]; // 0x00
	unsigned char m_alpha; // 0x380
};

void PerpendicularVector(Vector& p_out, const Vector& p_axis);

// The animation curve object made by CreateWave (unit 0x47ad60): cWave / sWaveDesc (wave.h).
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
	float m_tailFraction;    // 0x64 UNSURE-NAME
	int m_segmentCount;      // 0x68 UNSURE-NAME
	float m_tubeRadius;      // 0x6c UNSURE-NAME
	float m_spiralRadius;    // 0x70 UNSURE-NAME
	float m_spiralTurns;     // 0x74 UNSURE-NAME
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
	cBGRA m_color;            // 0x90
	sLaserCurve m_curve;      // 0x94
	cLaserCurveObj* m_curveObj; // 0xa8
	int m_tailAlphaStep;      // 0xac alpha drop per bolt behind the head; 0 = whole beam fades together. UNSURE-NAME
	int m_count;              // 0xb0
	float m_tubeRadius;       // 0xb4 UNSURE-NAME
	float m_spiralRadius;     // 0xb8 distance of the bolt from the beam axis. UNSURE-NAME
	float m_spiralTurns;      // 0xbc turns about the axis over the whole beam. UNSURE-NAME
	cQuadRing* m_bolts;      // 0xc0
	float m_time;             // 0xc4
};

// VTABLE: LEGORACERS2 0x532ff8
class cRegisterLaser : public cObjectFactory {
public:
	cRegisterLaser(const char* p_name) : cObjectFactory(p_name) {}

	cObject* MakeGameObj(int p_unused, void* p_desc);
};

extern cObjectFactory* pRegisterLaser;

#endif // LASER_H

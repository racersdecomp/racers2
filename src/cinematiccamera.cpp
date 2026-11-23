#include "speedconv.h"
#include "cinematiccamera.h"

#include "cinematicmanager.h"
#include "maths.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Unit 0x45b1d0 - 0x45b890. Static initialisers in order: 2 pi (0x45b1d0/0x45b1e0), the camera
// factory (0x45b1f0/0x45b200), the target factory (0x45b250/0x45b260) and g_unk0x56f888
// (0x45b850..0x45b880: constructor wrapper, atexit registration and destructor wrapper).

// GLOBAL: LEGORACERS2 0x5322e8
extern const float g_unk0x5322e8 = 12000.0f;

// GLOBAL: LEGORACERS2 0x5322ec
const float g_unk0x5322ec = 40.0f;

// VTABLE: LEGORACERS2 0x5322f0
class cRegisterCinematicCamera : public cObjectFactory {
public:
	cRegisterCinematicCamera() : cObjectFactory("cCinematicCamera") {}
	virtual cObject* MakeGameObj(int p_unused, sObjectDesc* p_desc);
};

// GLOBAL: LEGORACERS2 0x56f868
cRegisterCinematicCamera g_cinematicCameraFactory;

// GLOBAL: LEGORACERS2 0x5435bc
cObjectFactory* g_unk0x5435bc = &g_cinematicCameraFactory;

// FUNCTION: LEGORACERS2 0x45b220
cObject* cRegisterCinematicCamera::MakeGameObj(int p_unused, sObjectDesc* p_desc)
{
	return new cCinematicCamera(p_desc);
}

// VTABLE: LEGORACERS2 0x532300
class cRegisterCinematicTarget : public cObjectFactory {
public:
	cRegisterCinematicTarget() : cObjectFactory("cCinematicTarget") {}
	virtual cObject* MakeGameObj(int p_unused, sObjectDesc* p_desc);
};

// GLOBAL: LEGORACERS2 0x56f930
cRegisterCinematicTarget g_cinematicTargetFactory;

// GLOBAL: LEGORACERS2 0x5435c0
cObjectFactory* g_unk0x5435c0 = &g_cinematicTargetFactory;

// FUNCTION: LEGORACERS2 0x45b280
cObject* cRegisterCinematicTarget::MakeGameObj(int p_unused, sObjectDesc* p_desc)
{
	return new cCinematicTarget(p_desc);
}

// FUNCTION: LEGORACERS2 0x45b2b0
cCinematicCamera::cCinematicCamera(sObjectDesc* p_desc)
	: cObject(9, p_desc, 0), m_unk0x7c(0), m_unk0x80(0), m_unk0xa0(*(int*) &p_desc->m_placement.m_unk0x1c)
{
	Matrix matrix;
	const Quaternion& rot = p_desc->m_placement.m_rot;
	matrix.FUN_004a4d30(&rot);
	m_unk0x64.FUN_inline_Set(matrix.m_m[0][2], matrix.m_m[1][2], matrix.m_m[2][2]);
	const Vector& pos = p_desc->m_placement.m_pos;
	m_unk0x58 = pos;
	m_unk0x70 = pos;
	m_unk0x70 += m_unk0x64;
	m_unk0x64.m_y = 0;
	m_unk0x64.FUN_004a4c80();
	if ((m_flags & 4) != 4) {
		m_flags |= 4;
	}
	if ((m_flags & 8) != 8) {
		m_flags |= 8;
		if (!(m_flags & 8)) {
			m_flags |= 0x2000000;
		}
	}
	if ((m_flags & 2) != 2) {
		m_flags |= 2;
	}
}

// FUNCTION: LEGORACERS2 0x45b3c0
int cCinematicCamera::VTable0x54()
{
	return m_unk0x80 != 0;
}

// FUNCTION: LEGORACERS2 0x45b3d0
void cCinematicCamera::InitialiseObject()
{
	if (!(m_flags & 0x800000)) {
		if (m_unk0xa0 == 0) {
			cCinematicDirector* manager = cCinematicDirector::Instance();
			manager->FUN_0045bb60(this);
		}

		char* space = strrchr(m_name.m_name, ' ');
		int index = space ? atoi(space + 1) : 0;
		char buffer[64];

		sprintf(buffer, "cine_spline%i", index);
		cObject* spline = FUN_004a37f0(&String24(buffer), 0, 0);
		if (spline) {
			SetSpline(spline);
		}

		sprintf(buffer, "cine_track%i", index);
		cObject* track = FUN_004a37f0(&String24(buffer), 0, 0);
		if (track) {
			FUN_0045b5d0((cUnk0x45b5d0Obj*) track);
		}
	}

	cObject::InitialiseObject();
}

// FUNCTION: LEGORACERS2 0x45b4a0
void cCinematicCamera::ShutDownObject()
{
	cObject::ShutDownObject();
	delete m_unk0x7c;
}

// FUNCTION: LEGORACERS2 0x45b4c0
int cCinematicCamera::VTable0x50(const Vector* p_pos)
{
	Vector delta = *p_pos;
	delta -= m_unk0x58;
	float lengthSq = delta.FUN_inline_LengthSq();
	if (lengthSq <= g_unk0x5322e8 && lengthSq >= g_unk0x5322ec) {
		delta.m_y = 0;
		delta.FUN_004a4c80();
		if (delta.FUN_inline_Dot(m_unk0x64) >= 0) {
			return 1;
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x45b580
void cCinematicCamera::SetSpline(cObject* p_spline)
{
	m_unk0x7c = new cCinematicSpline;
	m_unk0x7c->SetSpline(p_spline);
}

// FUNCTION: LEGORACERS2 0x45b5c0
cCinematicSpline* cCinematicCamera::FUN_0045b5c0()
{
	return m_unk0x7c;
}

// FUNCTION: LEGORACERS2 0x45b5d0
void cCinematicCamera::FUN_0045b5d0(cUnk0x45b5d0Obj* p_target)
{
	m_unk0x80 = p_target;
	m_unk0x84 = p_target->m_unk0x58->m_unk0x00;
	m_unk0x90 = p_target->m_unk0x58->m_unk0x20;
	m_unk0x90 -= m_unk0x84;
	m_unk0x9c = 1.0f / m_unk0x90.FUN_inline_LengthSq();
}

// FUNCTION: LEGORACERS2 0x45b660
float cCinematicCamera::FUN_0045b660(const Vector* p_pos)
{
	Vector delta = *p_pos;
	delta -= m_unk0x84;
	float t = delta.FUN_inline_Dot(m_unk0x90) * m_unk0x9c;
	if (t < 0) {
		return 0;
	}

	if (t > 1.0f) {
		return 1.0f;
	}

	return t;
}

// FUNCTION: LEGORACERS2 0x45b6f0
cCinematicTarget::cCinematicTarget(sObjectDesc* p_desc)
	: cObject(9, p_desc, 0), m_unk0x58(p_desc->m_placement.m_pos)
{
	if ((m_flags & 4) != 4) {
		m_flags |= 4;
	}
	if ((m_flags & 8) != 8) {
		m_flags |= 8;
		if (!(m_flags & 8)) {
			m_flags |= 0x2000000;
		}
	}
	if ((m_flags & 2) != 2) {
		m_flags |= 2;
	}
}

extern char g_unk0x553888[]; // empty name

struct sCinNullVec3 : public Vector {
	sCinNullVec3(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
};

// The null camera's description: name "NoName", parent "", identity placement, m_unk0x1c = 1 (an
// int, read back as such by cCinematicCamera). Raw name arrays, so nothing is default-constructed:
// the original fills the frame directly (two String24 temporaries copied in). One expression: the two
// name temporaries are arguments (both slots live at once, parent built first); the rotation's
// vector part goes through its own zero temporary (b49 a); the frame object is 0x54 bytes.
struct sCinematicNullDesc {
	sCinematicNullDesc(const String24& p_name, const String24& p_parent)
	{
		m_flags = 0;
		*(String24*) m_name = p_name;
		*(String24*) m_parentName = p_parent;
		m_pos.m_x = 0;
		m_pos.m_y = 0;
		m_pos.m_z = 0;
		*(Vector*) &m_rot = sCinNullVec3(0.0f, 0.0f, 0.0f);
		m_rot.m_w = 1.0f;
		m_unk0x50 = 1;
	}

	sObjectDesc* Get() { return (sObjectDesc*) this; }

	unsigned int m_flags;       // 0x00
	char m_name[0x18];          // 0x04
	char m_parentName[0x18];    // 0x1c
	Vector m_pos;                // 0x34
	Quaternion m_rot;                // 0x40
	int m_unk0x50;              // 0x50
};

// FUNCTION: LEGORACERS2 0x45b780
cCinematicNullCamera::cCinematicNullCamera()
	: cCinematicCamera(sCinematicNullDesc(String24("NoName"), String24(g_unk0x553888)).Get())
{
}

// GLOBAL: LEGORACERS2 0x56f888
cCinematicNullCamera g_unk0x56f888;

// GLOBAL: LEGORACERS2 0x5435c4
void* gpNULLCamera = &g_unk0x56f888;

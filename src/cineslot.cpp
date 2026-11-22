// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x5324b8
static const float c_cinePi = 3.1415927f;
#define LR2_UNIT_PI c_cinePi

#include "cineslot.h"

#include "maths.h"
#include "collision.h"
#include "descinit.h"
#include "vec3init.h"

#include <math.h>

// 0x45c490 (jmp thunk) / 0x45c4a0: dynamic initialiser of this unit's copy of g_twoPi, from
// maths.h. Not annotated. The jmp thunk + initialiser pairs that follow (0x45c4b0 ... 0x45c820)
// initialise the globals below, in order.

extern float g_unk0x543638;
extern void* gpNULLCamera; // stubs_game.cpp

// GLOBAL: LEGORACERS2 0x5324c4
const float c_cineA = 0.25f;
// GLOBAL: LEGORACERS2 0x5324c8
const float c_cineB = 0.8f;
// GLOBAL: LEGORACERS2 0x5324cc
const float c_cineC = 0.25f;
// GLOBAL: LEGORACERS2 0x5324d0
const float c_cineD = 6.0f;
// GLOBAL: LEGORACERS2 0x5324d4
const float c_cineE = 20.0f;
// GLOBAL: LEGORACERS2 0x5324d8
const float c_cineF = 14.0f;
// GLOBAL: LEGORACERS2 0x5324dc
const float c_cineG = 0.5f;
// GLOBAL: LEGORACERS2 0x532554
const float c_cineTwo = 2.0f;
// GLOBAL: LEGORACERS2 0x532558
const float c_cineDegrees = 180.0f;

// GLOBAL: LEGORACERS2 0x56faa0
String24 g_unk0x56faa0 = String24("noname");
// GLOBAL: LEGORACERS2 0x56fa24
const float g_unk0x56fa24 = 1.0f / g_unk0x543638;
// GLOBAL: LEGORACERS2 0x56fa8c
const float g_unk0x56fa8c = 1.0f / c_cineA;
// GLOBAL: LEGORACERS2 0x56fa84
const float g_unk0x56fa84 = c_cineB * 3.0f - c_cineB;
// GLOBAL: LEGORACERS2 0x56fa20
const float g_unk0x56fa20 = 1.0f / c_cineC;
// GLOBAL: LEGORACERS2 0x56fb18
sVec3Init g_unk0x56fb18 = sVec3Init(0.0f, 0.0f, 1.0f);
// GLOBAL: LEGORACERS2 0x56fa90
sVec3Init g_unk0x56fa90 = sVec3Init(1.0f, 0.0f, 0.0f);
// GLOBAL: LEGORACERS2 0x56fb28
sVec3Init g_unk0x56fb28 = sVec3Init(0.0f, 1.0f, 0.0f);
// GLOBAL: LEGORACERS2 0x56fa28
sCineEntry g_unk0x56fa28;
// GLOBAL: LEGORACERS2 0x56fa88
cCinematicCamera* g_unk0x56fa88 = (cCinematicCamera*) gpNULLCamera;

// FUNCTION: LEGORACERS2 0x45c660
sCineEntry::sCineEntry()
{
	m_unk0x00 = 0;
	m_unk0x08 = 0;
	m_unk0x0c = 0;
	m_unk0x14 = 0;
	m_unk0x18 = 10;
	m_unk0x1c.m_x = 0;
	m_unk0x1c.m_y = 0;
	m_unk0x1c.m_z = 0;
	m_unk0x28.m_x = 0;
	m_unk0x28.m_y = 0;
	m_unk0x28.m_z = 0;
	m_unk0x34 = 0;
	m_unk0x38 = 16.0f;
	m_unk0x3c.m_x = 0;
	m_unk0x3c.m_y = 0;
	m_unk0x3c.m_z = 0;
	m_unk0x48 = 0;
	m_unk0x4c = 0;
	m_unk0x50 = 0;
}

// FUNCTION: LEGORACERS2 0x45c6b0
cCinematicOperator::cCinematicOperator() : m_unk0x04(0), m_unk0x08(0)
{
	m_unk0x8c = 1.0f;
	m_unk0xdc.FUN_inline_Set(0, 0, 1.0f);
	m_unk0xe8.m_x = 0;
	m_unk0xe8.m_y = 0;
	m_unk0xe8.m_z = 1.0f;
}

// Behaviour tables indexed by the entry's mode (0x1c) and field of view mode (0x24).
typedef void (cCinematicOperator::*tCineInit)();
typedef int (cCinematicOperator::*tCineUpdate)(float);
typedef float (cCinematicOperator::*tCineFov)(float);

// GLOBAL: LEGORACERS2 0x5324e0
const tCineInit g_cineInitTable[10] = { &cCinematicOperator::FUN_00479030, &cCinematicOperator::FUN_00479030, &cCinematicOperator::FUN_00479030,
	&cCinematicOperator::FUN_00479030, &cCinematicOperator::FUN_0045c920, &cCinematicOperator::FUN_0045c990, &cCinematicOperator::FUN_00479030,
	&cCinematicOperator::FUN_00479030, &cCinematicOperator::FUN_0045c9e0, &cCinematicOperator::FUN_00479030 };
// GLOBAL: LEGORACERS2 0x532508
const tCineUpdate g_cineUpdateTable[10] = { &cCinematicOperator::FUN_0045d270, &cCinematicOperator::UpdateShotFixedStatic, &cCinematicOperator::UpdateShotFixedObject,
	&cCinematicOperator::UpdateShotFixedPath, &cCinematicOperator::UpdateShotObjectStatic, &cCinematicOperator::UpdateShotObjectObject, &cCinematicOperator::UpdateShotObjectPath,
	&cCinematicOperator::FUN_0045d270, &cCinematicOperator::UpdateShotPathObject, &cCinematicOperator::UpdateShotPathPath };
// GLOBAL: LEGORACERS2 0x532530
const tCineFov g_cineFovTable[9] = { &cCinematicOperator::FUN_0045cbe0, &cCinematicOperator::FUN_0045cbf0, &cCinematicOperator::ZoomInHold,
	&cCinematicOperator::ZoomIn, &cCinematicOperator::HoldZoomOut, &cCinematicOperator::ZoomOut, &cCinematicOperator::FUN_0045cdb0,
	&cCinematicOperator::FixedSizeZoom, &cCinematicOperator::FUN_0045cd90 };

// Eight points on a ring (x, y, z), built by the initialisers 0x45c710 / 0x45c820.
// GLOBAL: LEGORACERS2 0x56f9c0
sDescVec3 g_unk0x56f9c0[8] = { sDescVec3(0.0f, 2.0f, 8.0f), sDescVec3(8.0f, 2.0f, 8.0f), sDescVec3(8.0f, 2.0f, 0.0f),
	sDescVec3(8.0f, 2.0f, -8.0f), sDescVec3(0.0f, 2.0f, -8.0f), sDescVec3(-8.0f, 2.0f, -8.0f),
	sDescVec3(-8.0f, 2.0f, 0.0f), sDescVec3(-8.0f, 2.0f, 8.0f) };
// GLOBAL: LEGORACERS2 0x56fab8
sDescVec3 g_unk0x56fab8[8] = { sDescVec3(0.0f, 1.7f, 5.0f), sDescVec3(-8.0f, 1.7f, 5.0f), sDescVec3(5.0f, 1.7f, 0.0f),
	sDescVec3(-8.0f, 1.7f, -5.0f), sDescVec3(0.0f, 1.7f, -5.0f), sDescVec3(8.0f, 1.7f, -5.0f),
	sDescVec3(-5.0f, 1.7f, 0.0f), sDescVec3(8.0f, 1.7f, 5.0f) };

// FUNCTION: LEGORACERS2 0x45c920
void cCinematicOperator::FUN_0045c920()
{
	m_entry.m_unk0x50 = g_unk0x56fa88;
	m_entry.m_unk0x34 = m_entry.m_unk0x14;
	if (m_entry.m_unk0x18 == 10) {
		m_entry.m_unk0x18 = 8;
	}
	else if (m_entry.m_unk0x18 == 9) {
		m_unk0xc0 = m_entry.m_unk0x1c;
		m_unk0xcc = m_entry.m_unk0x28;
		m_unk0xd8 = 0.25f;
		return;
	}
	m_unk0xd8 = 0.25f;
}

// FUNCTION: LEGORACERS2 0x45c990
void cCinematicOperator::FUN_0045c990()
{
	m_entry.m_unk0x50 = g_unk0x56fa88;
	m_unk0xc0 = m_entry.m_unk0x1c;
	m_unk0xcc = m_entry.m_unk0x28;
	m_unk0xd8 = 0.25f;
}

// FUNCTION: LEGORACERS2 0x45c9e0
void cCinematicOperator::FUN_0045c9e0()
{
	if (m_entry.m_unk0x50->VTable0x54()) {
		m_unk0xf8 = m_entry.m_unk0x50->FUN_0045b660(m_entry.m_unk0x34->VTable0x14());
		m_unk0xfc = m_entry.m_unk0x48->FUN_0045dc60();
		m_unk0xf4 = m_unk0xf8 = m_unk0xfc * m_unk0xf8;
	}
}

// FUNCTION: LEGORACERS2 0x45ca30
void cCinematicOperator::InitializeShot()
{
	(this->*g_cineInitTable[m_entry.m_unk0x00])();
	m_unk0x14 = FUN_0045d460(m_entry.m_unk0x34);
	m_unk0x18 = FUN_0045d460(m_entry.m_unk0x14);
	float f = m_entry.m_unk0x54 * 0.5f;
	m_unk0x78 = 0;
	m_unk0x90 = 1;
	m_unk0x84 = f;
	m_unk0x88 = 1.0f / f;
	m_unk0x7c = 1.0f / m_entry.m_unk0x54;
	m_unk0x80 = 1.0f / m_entry.m_unk0x58;
	FUN_0045d5c0();
}

// FUNCTION: LEGORACERS2 0x45cab0
int cCinematicOperator::FUN_0045cab0(float p_dt)
{
	p_dt = p_dt * m_unk0x8c;
	return (this->*g_cineUpdateTable[m_entry.m_unk0x00])(p_dt);
}

// FUNCTION: LEGORACERS2 0x45cad0
int cCinematicOperator::TimeCondition(float p_dt)
{
	if (m_unk0x90 != 0) {
		cCineSlotObject* object = m_unk0x04;
		m_unk0x90 = 0;
		object->FUN_inline_Sub()->VTable0x40();
		object->m_unk0x348 = 2;
		g_unk0x5544bc->FUN_0043dc30();
	}
	m_unk0x04->FUN_004ba9f0();
	if (m_entry.m_unk0x00 == 3 || m_entry.m_unk0x50->VTable0x50(&m_unk0x94) != 0 || m_unk0x78 <= 1.5f) {
		p_dt = p_dt + m_unk0x78;
		m_unk0x78 = p_dt;
		if (p_dt < m_entry.m_unk0x54) {
			return 0;
		}
		if (p_dt < m_entry.m_unk0x58) {
			return 1;
		}
	}
	return 2;
}

// Passing the value through a float parameter makes the copy go through the FPU.
inline void FUN_inline_SetFov(cCineSlotObject* p_object, float p_value)
{
	p_object->m_unk0x1a4 = p_value;
}

// FUNCTION: LEGORACERS2 0x45cb70
void cCinematicOperator::FUN_0045cb70(float p_dist)
{
	float f = (this->*g_cineFovTable[m_entry.m_unk0x08])(p_dist);
	if (f < 20.0f) {
		f = 20.0f;
	}
	else if (f > 100.0f) {
		f = 100.0f;
	}
	if (m_unk0x90 == 0) {
		f = (f - m_unk0x10) * 0.01f + m_unk0x10;
	}
	volatile float& fov = m_unk0x10;
	fov = f;
	m_unk0x04->m_unk0x1a4 = fov;
}

// FUNCTION: LEGORACERS2 0x45cbe0
float cCinematicOperator::FUN_0045cbe0(float p_unused)
{
	return 0.0f;
}

// FUNCTION: LEGORACERS2 0x45cbf0
float cCinematicOperator::FUN_0045cbf0(float p_unused)
{
	return m_unk0x0c;
}

inline float FUN_inline_ToDegrees(float p_radians)
{
	return p_radians * (c_cineDegrees / c_cinePi);
}

// FUNCTION: LEGORACERS2 0x45cc00
float cCinematicOperator::ZoomInHold(float p_dist)
{
	float t;
	if (m_unk0x78 > m_unk0x84) {
		t = 1.0f;
	}
	else {
		t = m_unk0x88 * m_unk0x78;
	}
	float angle = atan(m_unk0x14 / p_dist);
	return FUN_inline_ToDegrees(angle * (c_cineE - c_cineF * t));
}

// FUNCTION: LEGORACERS2 0x45cc50
float cCinematicOperator::ZoomIn(float p_dist)
{
	float t;
	if (m_unk0x78 > m_entry.m_unk0x54) {
		t = 1.0f;
	}
	else {
		t = m_unk0x7c * m_unk0x78;
	}
	float angle = atan(m_unk0x14 / p_dist);
	return FUN_inline_ToDegrees(angle * (c_cineE - c_cineF * t));
}

// FUNCTION: LEGORACERS2 0x45cca0
float cCinematicOperator::HoldZoomOut(float p_dist)
{
	float t;
	if (m_unk0x78 < m_unk0x84) {
		t = 1.0f;
	}
	else if (m_unk0x78 < m_entry.m_unk0x54) {
		t = (m_entry.m_unk0x54 - m_unk0x78) * m_unk0x88;
	}
	else {
		t = 0.0f;
	}
	float angle = atan(m_unk0x14 / p_dist);
	return FUN_inline_ToDegrees(angle * (c_cineE - c_cineF * t));
}

// FUNCTION: LEGORACERS2 0x45cd10
float cCinematicOperator::ZoomOut(float p_dist)
{
	float t;
	if (m_unk0x78 < m_entry.m_unk0x54) {
		t = (m_entry.m_unk0x54 - m_unk0x78) * m_unk0x7c;
	}
	else {
		t = 0.0f;
	}
	float angle = atan(m_unk0x14 / p_dist);
	return FUN_inline_ToDegrees(angle * (c_cineE - c_cineF * t));
}

// FUNCTION: LEGORACERS2 0x45cd60
float cCinematicOperator::FixedSizeZoom(float p_dist)
{
	return FUN_inline_ToDegrees(atan(m_unk0x14 / p_dist)) * c_cineD;
}

// FUNCTION: LEGORACERS2 0x45cd90
float cCinematicOperator::FUN_0045cd90(float p_dist)
{
	return FUN_inline_ToDegrees(atan(m_unk0x14 / p_dist)) * m_entry.m_unk0x0c;
}

// FUNCTION: LEGORACERS2 0x45cdb0
float cCinematicOperator::FUN_0045cdb0(float p_unused)
{
	return m_entry.m_unk0x0c;
}

// FUNCTION: LEGORACERS2 0x45cdc0
int cCinematicOperator::UpdateShotFixedStatic(float p_dt)
{
	Vector up;
	up.m_x = 0;
	up.m_y = 1.0f;
	up.m_z = 0;
	m_unk0x04->PointAtThereFromHere(&m_entry.m_unk0x50->m_unk0x58, &m_entry.m_unk0x50->m_unk0x70, &up);
	FUN_inline_SetFov(m_unk0x04, m_unk0x0c);
	return TimeCondition(p_dt);
}

// FUNCTION: LEGORACERS2 0x45ce20
int cCinematicOperator::UpdateShotFixedObject(float p_dt)
{
	Vector* camPos = &m_entry.m_unk0x50->m_unk0x58;
	UpdateCamTargetPosition(p_dt);
	Vector v;
	v.m_x = 0;
	v.m_y = 1.0f;
	v.m_z = 0;
	m_unk0x04->PointAtThereFromHere(camPos, &m_unk0xac, &v);
	v = m_unk0xac;
	float dx = v.m_x - camPos->m_x;
	float dy = v.m_y - camPos->m_y;
	float dz = v.m_z - camPos->m_z;
	v.m_z = dz;
	FUN_0045cb70(sqrt(dx * dx + dy * dy + dz * dz));
	return TimeCondition(p_dt);
}

// FUNCTION: LEGORACERS2 0x45ced0
int cCinematicOperator::UpdateShotFixedPath(float p_dt)
{
	Vector from = m_entry.m_unk0x50->m_unk0x58;
	Vector* p = m_entry.m_unk0x4c->GetPoint(m_unk0x80 * m_unk0x78);
	Vector to;
	to.m_x = p->m_x;
	Vector up;
	up.m_x = 0;
	to.m_y = p->m_y;
	to.m_z = p->m_z;
	up.m_y = 1.0f;
	up.m_z = 0;
	m_unk0x04->PointAtThereFromHere(&from, &to, &up);
	FUN_inline_SetFov(m_unk0x04, m_unk0x0c);
	return TimeCondition(p_dt);
}

// FUNCTION: LEGORACERS2 0x45cf70
int cCinematicOperator::UpdateShotObjectStatic(float p_dt)
{
	if (m_entry.m_unk0x18 == 8) {
		DoFirstPersonView();
	}
	else {
		UpdateCamTargetPosition(p_dt);
		Vector pos;
		GetObjectBoundCameraPosition(&pos, p_dt);
		if (cCinematicDirector::Instance()->GetViewportState(0) == 1 && FUN_0045da90(&pos)) {
			m_entry.m_unk0x58 = m_entry.m_unk0x58 + 2.0f;
			m_entry.m_unk0x18 = 8;
			m_unk0x90 = 1;
			DoFirstPersonView();
		}
		else {
			Vector v;
			v.m_x = 0;
			v.m_y = 1.0f;
			v.m_z = 0;
			m_unk0x04->PointAtThereFromHere(&pos, &m_unk0xac, &v);
			v = m_unk0xac;
			float dx = v.m_x - pos.m_x;
			float dy = v.m_y - pos.m_y;
			float dz = v.m_z - pos.m_z;
			v.m_z = dz;
			FUN_0045cb70(sqrt(dx * dx + dy * dy + dz * dz));
		}
	}
	return TimeCondition(p_dt);
}

// FUNCTION: LEGORACERS2 0x45d0a0
int cCinematicOperator::UpdateShotObjectObject(float p_dt)
{
	UpdateCamTargetPosition(p_dt);
	Vector pos;
	GetObjectBoundCameraPosition(&pos, p_dt);
	Vector v;
	v.m_x = 0;
	v.m_y = 1.0f;
	v.m_z = 0;
	m_unk0x04->PointAtThereFromHere(&pos, &m_unk0xac, &v);
	v = m_unk0xac;
	float dx = v.m_x - pos.m_x;
	float dy = v.m_y - pos.m_y;
	float dz = v.m_z - pos.m_z;
	v.m_z = dz;
	FUN_0045cb70(sqrt(dx * dx + dy * dy + dz * dz));
	return TimeCondition(p_dt);
}

// FUNCTION: LEGORACERS2 0x45d160
int cCinematicOperator::UpdateShotObjectPath(float p_dt)
{
	Vector a = *m_entry.m_unk0x14->VTable0x14();
	Vector b = *m_entry.m_unk0x4c->GetPoint(m_unk0x80 * m_unk0x78);
	Vector d = b;
	d -= a;
	d.FUN_004a4c80();
	// match-only: f is first referenced after d.m_x, so the x product loads f first and y / z load d first (X16).
	float f;
	a.m_x = d.m_x * (f = m_unk0x18) + a.m_x;
	a.m_y = d.m_y * f + a.m_y;
	a.m_z = d.m_z * f + a.m_z;
	m_unk0x04->PointAtThereFromHere(&a, &b, &sVec3C(0.0f, 1.0f, 0.0f));
	FUN_inline_SetFov(m_unk0x04, m_unk0x0c);
	return TimeCondition(p_dt);
}

// FUNCTION: LEGORACERS2 0x45d270
int cCinematicOperator::FUN_0045d270(float p_dt)
{
	return 2;
}

// FUNCTION: LEGORACERS2 0x45d280
int cCinematicOperator::UpdateShotPathObject(float p_dt)
{
	UpdateCamTargetPosition(p_dt);
	Vector pos;
	if (m_entry.m_unk0x50->VTable0x54() != 0) {
		m_unk0xf4 = m_entry.m_unk0x50->FUN_0045b660(&m_unk0x94) * m_unk0xfc;
		float t = (m_unk0xf4 - m_unk0xf8) * p_dt;
		t = t + t + m_unk0xf8;
		m_unk0xf8 = t;
		int unused;
		m_entry.m_unk0x48->FUN_0045dc70(&pos, t, &unused);
	}
	else {
		Vector* p = m_entry.m_unk0x48->GetPoint(m_unk0x80 * m_unk0x78);
		pos = *p;
	}
	m_unk0x04->PointAtThereFromHere(&pos, &m_unk0xac, &sVec3C(0.0f, 1.0f, 0.0f));
	Vector v = m_unk0xac;
	v -= pos;
	float distSq = v.FUN_inline_LengthSqZyx();
	FUN_0045cb70(sqrt(distSq));
	return TimeCondition(p_dt);
}

// FUNCTION: LEGORACERS2 0x45d3b0
int cCinematicOperator::UpdateShotPathPath(float p_dt)
{
	Vector* p = m_entry.m_unk0x48->GetPoint(m_unk0x78 * m_unk0x80);
	Vector from = *p;
	p = m_entry.m_unk0x4c->GetPoint(m_unk0x78 * m_unk0x80);
	Vector to = *p;
	m_unk0x04->PointAtThereFromHere(&from, &to, &sVec3C(0.0f, 1.0f, 0.0f));
	FUN_inline_SetFov(m_unk0x04, m_unk0x0c);
	return TimeCondition(p_dt);
}

// FUNCTION: LEGORACERS2 0x45d460
float cCinematicOperator::FUN_0045d460(cCineTarget* p_target)
{
	if (p_target != 0) {
		return p_target->m_unk0x04->m_unk0x50;
	}
	return 0.0f;
}

// FUNCTION: LEGORACERS2 0x45d480
void cCinematicOperator::UpdateCamTargetPosition(float p_dt)
{
	cCineTarget* target = m_entry.m_unk0x34;
	Vector* p = target->VTable0x14();
	m_unk0x94 = *p;
	Vector* smooth = &m_unk0xa0;
	Vector v = *p;
	v -= *smooth;
	float rate = m_unk0xb8;
	v *= rate;
	smooth->m_x = v.m_x * p_dt + smooth->m_x;
	smooth->m_y = v.m_y * p_dt + smooth->m_y;
	smooth->m_z = v.m_z * p_dt + smooth->m_z;
	if (m_unk0xbc != 0) {
		Vector offset = m_entry.m_unk0x3c;
		offset.FUN_004a4e00(*target->VTable0x18());
		m_unk0xac = *smooth;
		m_unk0xac += offset;
	}
	else {
		m_unk0xac = m_unk0xa0;
	}
}

// Absolute value by clearing the sign bit.
inline float FUN_inline_CineAbs(float p_x)
{
	unsigned int bits = *(unsigned int*) &p_x & 0x7fffffff;
	return *(float*) &bits;
}

// Nonzero when the offset is not (near) zero.
static inline int FUN_inline_CineMoving(const Vector& p_v)
{
	if (FUN_inline_CineAbs(-p_v.m_x) <= 0.0001f) {
		if (FUN_inline_CineAbs(-p_v.m_y) <= 0.0001f) {
			if (FUN_inline_CineAbs(-p_v.m_z) <= 0.0001f) {
				return 0;
			}
		}
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x45d5c0
void cCinematicOperator::FUN_0045d5c0()
{
	if (m_entry.m_unk0x34 != 0) {
		m_unk0xa0 = *m_entry.m_unk0x34->VTable0x14();
		m_unk0xb8 = m_entry.m_unk0x38;
		m_unk0xbc = FUN_inline_CineMoving(m_entry.m_unk0x3c);
	}
}

// out = fwd * z + up * y + side * x, accumulated in that order (the original's x87 grouping).
static inline void FUN_inline_CineBasis(Vector& p_out, const Vector& p_side, const Vector& p_up, const Vector& p_fwd, float p_x, float p_y, float p_z)
{
	p_out.m_x = p_z * p_fwd.m_x;
	p_out.m_y = p_z * p_fwd.m_y;
	p_out.m_z = p_z * p_fwd.m_z;
	p_out.m_x = p_y * p_up.m_x + p_out.m_x;
	p_out.m_y = p_y * p_up.m_y + p_out.m_y;
	p_out.m_z = p_y * p_up.m_z + p_out.m_z;
	p_out.m_x = p_x * p_side.m_x + p_out.m_x;
	p_out.m_y = p_x * p_side.m_y + p_out.m_y;
	p_out.m_z = p_x * p_side.m_z + p_out.m_z;
}

// FUNCTION: LEGORACERS2 0x45d690
void cCinematicOperator::GetObjectBoundCameraPosition(Vector* p_out, float p_dt)
{
	*p_out = *m_entry.m_unk0x14->VTable0x14();
	sMatrix33* m = m_entry.m_unk0x14->VTable0x18();
	sVec3C fwd(m->m_m[0][2], m->m_m[1][2], m->m_m[2][2]);
	if (fwd.m_y < 0.8f) {
		m_unk0xe8 = fwd;
	}
	if (m_unk0x90 != 0) {
		m_unk0xdc = fwd;
		m_unk0xe8 = fwd;
	}
	Vector* v = &m_unk0xdc;
	v->m_x = (m_unk0xe8.m_x - m_unk0xdc.m_x) * c_cineTwo * p_dt + v->m_x;
	m_unk0xdc.m_y = (m_unk0xe8.m_y - m_unk0xdc.m_y) * c_cineTwo * p_dt + m_unk0xdc.m_y;
	m_unk0xdc.m_z = (m_unk0xe8.m_z - m_unk0xdc.m_z) * c_cineTwo * p_dt + m_unk0xdc.m_z;
	v->FUN_004a4c80();
	m_unk0xc0.m_x = p_dt * ((m_unk0xcc.m_x - m_unk0xc0.m_x) * m_unk0xd8) + m_unk0xc0.m_x;
	m_unk0xc0.m_y = p_dt * ((m_unk0xcc.m_y - m_unk0xc0.m_y) * m_unk0xd8) + m_unk0xc0.m_y;
	m_unk0xc0.m_z = p_dt * ((m_unk0xcc.m_z - m_unk0xc0.m_z) * m_unk0xd8) + m_unk0xc0.m_z;
	if (g_unk0x554450 != 6) {
		Vector t;
		sVec3C side(m_unk0xdc.m_z, 0.0f, -v->m_x);
		t.m_x = m_unk0xc0.m_z * v->m_x;
		t.m_y = m_unk0xc0.m_y;
		t.m_z = m_unk0xc0.m_z * v->m_z;
		t.m_x = m_unk0xc0.m_x * side.m_x + t.m_x;
		t.m_z = m_unk0xc0.m_x * side.m_z + t.m_z;
		p_out->m_x = t.m_x + p_out->m_x;
		p_out->m_y = t.m_y + p_out->m_y;
		p_out->m_z = t.m_z + p_out->m_z;
	}
	else {
		Vector t;
		sVec3C side(m->m_m[0][0], m->m_m[1][0], m->m_m[2][0]);
		sVec3C up(m->m_m[0][1], m->m_m[1][1], m->m_m[2][1]);
		FUN_inline_CineBasis(t, side, up, *v, m_unk0xc0.m_x, m_unk0xc0.m_y, m_unk0xc0.m_z);
		p_out->m_x = t.m_x + p_out->m_x;
		p_out->m_y = t.m_y + p_out->m_y;
		p_out->m_z = t.m_z + p_out->m_z;
	}
}

// FUNCTION: LEGORACERS2 0x45d920
void cCinematicOperator::DoFirstPersonView()
{
	cCineTarget* target = m_entry.m_unk0x34;
	sCineTargetQ* q = &(*target->m_unk0x08)->m_unk0x04;
	float len;
	if (q->m_unk0x14 != 0) {
		len = q->m_unk0x0c->m_unk0x38;
	}
	else {
		len = 2.0f;
	}
	Vector a = *target->VTable0x14();
	sMatrix33* m = m_entry.m_unk0x14->VTable0x18();
	sVec3C fwd(m->m_m[0][2], m->m_m[1][2], m->m_m[2][2]);
	sVec3C up(m->m_m[0][1], m->m_m[1][1], m->m_m[2][1]);
	a.m_x = up.m_x * 3.0f + a.m_x;
	a.m_y = up.m_y * 3.0f + a.m_y;
	a.m_z = up.m_z * 3.0f + a.m_z;
	len = len * 1.25f;
	a.m_x = fwd.m_x * len + a.m_x;
	a.m_y = fwd.m_y * len + a.m_y;
	a.m_z = fwd.m_z * len + a.m_z;
	Vector b = a;
	b.m_x = fwd.m_x * 10.0f + b.m_x;
	b.m_y = fwd.m_y * 10.0f + b.m_y;
	b.m_z = fwd.m_z * 10.0f + b.m_z;
	// The world up is a temporary (PS2: const Vector& parameters); its slot is the dead column's.
	m_unk0x04->PointAtThereFromHere(&a, &b, &sVec3C(0.0f, 1.0f, 0.0f));
	FUN_inline_SetFov(m_unk0x04, m_unk0x0c);
}

// Result of a segment query (0x4c bytes); the object that was hit is at 0x28.
struct sCineHit {
	char m_unk0x00[0x28];
	cCineTarget* m_unk0x28;
	char m_unk0x2c[0x4c - 0x2c];
};

// FUNCTION: LEGORACERS2 0x45da90
int cCinematicOperator::FUN_0045da90(const Vector* p_pos)
{
	Vector end = *m_entry.m_unk0x34->VTable0x14();
	sCineHit hit;
	ciCollisionSystem* collision = pCollisionSystem;
	if (collision->VTable0x0c(const_cast<Vector*>(p_pos), &end, reinterpret_cast<sUnk0x4f53e0*>(&hit)) != 0) {
		return hit.m_unk0x28 != m_entry.m_unk0x34;
	}
	return 0;
}

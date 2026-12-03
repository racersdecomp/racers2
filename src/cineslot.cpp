// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x5324b8
static const float c_cinePi = 3.1415927f;
#define LR2_UNIT_PI c_cinePi

#include "speedconv.h"
#include "gamestatics.h"
#include "racestart.h"
#include "cineslot.h"

#include "maths.h"
#include "collision.h"
#include "descinit.h"
#include "vec3init.h"

#include <math.h>

// 0x45c490 (jmp thunk) / 0x45c4a0: dynamic initialiser of this unit's copy of DOUBLE_PI, from
// maths.h. Not annotated. The jmp thunk + initialiser pairs that follow (0x45c4b0 ... 0x45c820)
// initialise the globals below, in order.

extern void* gpNULLCamera; // stubs_game.cpp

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

// GLOBAL: LEGORACERS2 0x56fb18
sVec3Init g_unk0x56fb18 = sVec3Init(0.0f, 0.0f, 1.0f);
// GLOBAL: LEGORACERS2 0x56fa90
sVec3Init g_unk0x56fa90 = sVec3Init(1.0f, 0.0f, 0.0f);
// GLOBAL: LEGORACERS2 0x56fb28
sVec3Init g_unk0x56fb28 = sVec3Init(0.0f, 1.0f, 0.0f);

// The game's cinematic interface (cinematicmanager.cpp creates it).
// GLOBAL: LEGORACERS2 0x56fb34
cCinematicGameInterfaceLR2* g_unk0x56fb34;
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
	&cCinematicOperator::FUN_00479030, &cCinematicOperator::InitShotPathObject, &cCinematicOperator::FUN_00479030 };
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
void cCinematicOperator::InitShotPathObject()
{
	if (m_entry.m_unk0x50->HasTrackSpline()) {
		m_unk0xf8 = m_entry.m_unk0x50->FUN_0045b660(m_entry.m_unk0x34->VTable0x14());
		m_unk0xfc = m_entry.m_unk0x48->FUN_0045dc60();
		m_unk0xf4 = m_unk0xf8 = m_unk0xfc * m_unk0xf8;
	}
}

// FUNCTION: LEGORACERS2 0x45ca30
void cCinematicOperator::InitializeShot()
{
	(this->*g_cineInitTable[m_entry.m_unk0x00])();
	m_unk0x14 = GetBoundingRadius(m_entry.m_unk0x34);
	m_unk0x18 = GetBoundingRadius(m_entry.m_unk0x14);
	float halfTime = m_entry.m_unk0x54 * 0.5f;
	m_unk0x78 = 0;
	m_unk0x90 = 1;
	m_unk0x84 = halfTime;
	m_unk0x88 = 1.0f / halfTime;
	m_unk0x7c = 1.0f / m_entry.m_unk0x54;
	m_unk0x80 = 1.0f / m_entry.m_unk0x58;
	InitializeCamTargetPosition();
}

// FUNCTION: LEGORACERS2 0x45cab0
int cCinematicOperator::UpdateShot(float p_dt)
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
		g_unk0x5544bc->ListenerHasCutToNewPosition();
	}
	m_unk0x04->FUN_004ba9f0();
	if (m_entry.m_unk0x00 == 3 || m_entry.m_unk0x50->CanFilmPosition(&m_unk0x94) != 0 || m_unk0x78 <= 1.5f) {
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
void cCinematicOperator::SetZoom(float p_dist)
{
	float zoom = (this->*g_cineFovTable[m_entry.m_unk0x08])(p_dist);
	if (zoom < 20.0f) {
		zoom = 20.0f;
	}
	else if (zoom > 100.0f) {
		zoom = 100.0f;
	}
	if (m_unk0x90 == 0) {
		zoom = (zoom - m_unk0x10) * 0.01f + m_unk0x10;
	}
	volatile float& fov = m_unk0x10;
	fov = zoom;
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
	float frac;
	if (m_unk0x78 > m_unk0x84) {
		frac = 1.0f;
	}
	else {
		frac = m_unk0x88 * m_unk0x78;
	}
	float angle = atan(m_unk0x14 / p_dist);
	return FUN_inline_ToDegrees(angle * (c_cineE - c_cineF * frac));
}

// FUNCTION: LEGORACERS2 0x45cc50
float cCinematicOperator::ZoomIn(float p_dist)
{
	float frac;
	if (m_unk0x78 > m_entry.m_unk0x54) {
		frac = 1.0f;
	}
	else {
		frac = m_unk0x7c * m_unk0x78;
	}
	float angle = atan(m_unk0x14 / p_dist);
	return FUN_inline_ToDegrees(angle * (c_cineE - c_cineF * frac));
}

// FUNCTION: LEGORACERS2 0x45cca0
float cCinematicOperator::HoldZoomOut(float p_dist)
{
	float frac;
	if (m_unk0x78 < m_unk0x84) {
		frac = 1.0f;
	}
	else if (m_unk0x78 < m_entry.m_unk0x54) {
		frac = (m_entry.m_unk0x54 - m_unk0x78) * m_unk0x88;
	}
	else {
		frac = 0.0f;
	}
	float angle = atan(m_unk0x14 / p_dist);
	return FUN_inline_ToDegrees(angle * (c_cineE - c_cineF * frac));
}

// FUNCTION: LEGORACERS2 0x45cd10
float cCinematicOperator::ZoomOut(float p_dist)
{
	float frac;
	if (m_unk0x78 < m_entry.m_unk0x54) {
		frac = (m_entry.m_unk0x54 - m_unk0x78) * m_unk0x7c;
	}
	else {
		frac = 0.0f;
	}
	float angle = atan(m_unk0x14 / p_dist);
	return FUN_inline_ToDegrees(angle * (c_cineE - c_cineF * frac));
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
	m_unk0x04->PointAtThereFromHere(m_entry.m_unk0x50->m_unk0x58, m_entry.m_unk0x50->m_unk0x70, up);
	FUN_inline_SetFov(m_unk0x04, m_unk0x0c);
	return TimeCondition(p_dt);
}

// Aims the camera from p_from at the shot target (up = +y) and updates the zoom for the distance.
inline void FUN_inline_AimAtTarget(cCinematicOperator* p_op, const Vector& p_from)
{
	Vector v;
	v.m_x = 0;
	v.m_y = 1.0f;
	v.m_z = 0;
	p_op->m_unk0x04->PointAtThereFromHere(p_from, p_op->m_unk0xac, v);
	v = p_op->m_unk0xac;
	float dx = v.m_x - p_from.m_x;
	float dy = v.m_y - p_from.m_y;
	float dz = v.m_z - p_from.m_z;
	v.m_z = dz;
	p_op->SetZoom(sqrt(dx * dx + dy * dy + dz * dz));
}

// FUNCTION: LEGORACERS2 0x45ce20
int cCinematicOperator::UpdateShotFixedObject(float p_dt)
{
	Vector* camPos = &m_entry.m_unk0x50->m_unk0x58;
	UpdateCamTargetPosition(p_dt);
	FUN_inline_AimAtTarget(this, *camPos);
	return TimeCondition(p_dt);
}

// FUNCTION: LEGORACERS2 0x45ced0
int cCinematicOperator::UpdateShotFixedPath(float p_dt)
{
	Vector from = m_entry.m_unk0x50->m_unk0x58;
	Vector to = *m_entry.m_unk0x4c->GetPoint(m_unk0x80 * m_unk0x78);
	m_unk0x04->PointAtThereFromHere(from, to, sVec3C(0.0f, 1.0f, 0.0f));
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
		if (cCinematicDirector::Instance()->GetViewportState(0) == 1 && ObjectStaticRayCast(&pos)) {
			m_entry.m_unk0x58 = m_entry.m_unk0x58 + 2.0f;
			m_entry.m_unk0x18 = 8;
			m_unk0x90 = 1;
			DoFirstPersonView();
		}
		else {
			FUN_inline_AimAtTarget(this, pos);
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
	FUN_inline_AimAtTarget(this, pos);
	return TimeCondition(p_dt);
}

// FUNCTION: LEGORACERS2 0x45d160
int cCinematicOperator::UpdateShotObjectPath(float p_dt)
{
	Vector eye = *m_entry.m_unk0x14->VTable0x14();
	Vector target = *m_entry.m_unk0x4c->GetPoint(m_unk0x80 * m_unk0x78);
	Vector dir = target;
	dir -= eye;
	dir.Normalise();
	// match-only: back is first referenced after dir.m_x, so the x product loads back first and y / z load dir first (X16).
	float back;
	eye.m_x = dir.m_x * (back = m_unk0x18) + eye.m_x;
	eye.m_y = dir.m_y * back + eye.m_y;
	eye.m_z = dir.m_z * back + eye.m_z;
	m_unk0x04->PointAtThereFromHere(eye, target, sVec3C(0.0f, 1.0f, 0.0f));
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
	if (m_entry.m_unk0x50->HasTrackSpline() != 0) {
		m_unk0xf4 = m_entry.m_unk0x50->FUN_0045b660(&m_unk0x94) * m_unk0xfc;
		float param = (m_unk0xf4 - m_unk0xf8) * p_dt;
		param = param + param + m_unk0xf8;
		m_unk0xf8 = param;
		int unused;
		m_entry.m_unk0x48->GetDirection(&pos, param, &unused);
	}
	else {
		Vector* point = m_entry.m_unk0x48->GetPoint(m_unk0x80 * m_unk0x78);
		pos = *point;
	}
	m_unk0x04->PointAtThereFromHere(pos, m_unk0xac, sVec3C(0.0f, 1.0f, 0.0f));
	Vector delta = m_unk0xac;
	delta -= pos;
	float distSq = delta.FUN_inline_LengthSqZyx();
	SetZoom(sqrt(distSq));
	return TimeCondition(p_dt);
}

// FUNCTION: LEGORACERS2 0x45d3b0
int cCinematicOperator::UpdateShotPathPath(float p_dt)
{
	Vector from = *m_entry.m_unk0x48->GetPoint(m_unk0x78 * m_unk0x80);
	Vector to = *m_entry.m_unk0x4c->GetPoint(m_unk0x78 * m_unk0x80);
	m_unk0x04->PointAtThereFromHere(from, to, sVec3C(0.0f, 1.0f, 0.0f));
	FUN_inline_SetFov(m_unk0x04, m_unk0x0c);
	return TimeCondition(p_dt);
}

// FUNCTION: LEGORACERS2 0x45d460
float cCinematicOperator::GetBoundingRadius(cCineTarget* p_target)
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
	Vector* targetPos = target->VTable0x14();
	m_unk0x94 = *targetPos;
	Vector* smooth = &m_unk0xa0;
	Vector delta = *targetPos;
	delta -= *smooth;
	float rate = m_unk0xb8;
	delta *= rate;
	smooth->m_x = delta.m_x * p_dt + smooth->m_x;
	smooth->m_y = delta.m_y * p_dt + smooth->m_y;
	smooth->m_z = delta.m_z * p_dt + smooth->m_z;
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
void cCinematicOperator::InitializeCamTargetPosition()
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
	Matrix* m = m_entry.m_unk0x14->VTable0x18();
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
	v->Normalise();
	m_unk0xc0.m_x = p_dt * ((m_unk0xcc.m_x - m_unk0xc0.m_x) * m_unk0xd8) + m_unk0xc0.m_x;
	m_unk0xc0.m_y = p_dt * ((m_unk0xcc.m_y - m_unk0xc0.m_y) * m_unk0xd8) + m_unk0xc0.m_y;
	m_unk0xc0.m_z = p_dt * ((m_unk0xcc.m_z - m_unk0xc0.m_z) * m_unk0xd8) + m_unk0xc0.m_z;
	if (g_unk0x554450 != 6) {
		Vector t;
		sVec3C side(m_unk0xdc.m_z, 0.0f, -v->m_x);
		t.m_x = m_unk0xc0.m_z * v->m_x;
		t.m_z = m_unk0xc0.m_z * v->m_z;
		t.m_y = m_unk0xc0.m_y;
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
	sCineTargetQ* info = &(*target->m_unk0x08)->m_unk0x04;
	float len;
	if (info->m_unk0x14 != 0) {
		len = info->m_unk0x0c->m_unk0x38;
	}
	else {
		len = 2.0f;
	}
	Vector eye = *target->VTable0x14();
	Matrix* mat = m_entry.m_unk0x14->VTable0x18();
	sVec3C fwd(mat->m_m[0][2], mat->m_m[1][2], mat->m_m[2][2]);
	sVec3C up(mat->m_m[0][1], mat->m_m[1][1], mat->m_m[2][1]);
	eye.m_x = up.m_x * 3.0f + eye.m_x;
	eye.m_y = up.m_y * 3.0f + eye.m_y;
	eye.m_z = up.m_z * 3.0f + eye.m_z;
	len = len * 1.25f;
	eye.m_x = fwd.m_x * len + eye.m_x;
	eye.m_y = fwd.m_y * len + eye.m_y;
	eye.m_z = fwd.m_z * len + eye.m_z;
	Vector lookAt = eye;
	lookAt.m_x = fwd.m_x * 10.0f + lookAt.m_x;
	lookAt.m_y = fwd.m_y * 10.0f + lookAt.m_y;
	lookAt.m_z = fwd.m_z * 10.0f + lookAt.m_z;
	// The world up is eye temporary (PS2: const Vector& parameters); its slot is the dead column's.
	m_unk0x04->PointAtThereFromHere(eye, lookAt, sVec3C(0.0f, 1.0f, 0.0f));
	FUN_inline_SetFov(m_unk0x04, m_unk0x0c);
}

// Result of a segment query (0x4c bytes); the object that was hit is at 0x28.
struct sCineHit {
	char m_unk0x00[0x28];
	cCineTarget* m_unk0x28;
	char m_unk0x2c[0x4c - 0x2c];
};

// FUNCTION: LEGORACERS2 0x45da90
int cCinematicOperator::ObjectStaticRayCast(const Vector* p_pos)
{
	Vector end = *m_entry.m_unk0x34->VTable0x14();
	sCineHit hit;
	ciCollisionSystem* collision = pCollisionSystem;
	if (collision->RayIntersect(const_cast<Vector*>(p_pos), &end, reinterpret_cast<sUnk0x4f53e0*>(&hit)) != 0) {
		return hit.m_unk0x28 != m_entry.m_unk0x34;
	}
	return 0;
}

// Out of line and not annotated: the original's copy is folded into the shared function named in the comment
// (an inline body folds into a different shared group in our link).
// The shared empty function 0x479030 (entries of g_cineInitTable).
// FUNCTION: LEGORACERS2 0x479030 FOLDED
void cCinematicOperator::FUN_00479030()
{
}

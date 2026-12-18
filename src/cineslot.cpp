#include "speedconv.h"
#include "gamestatics.h"
#include "startlights.h"
#include "cineslot.h"

#include "maths.h"
#include "collision.h"
#include "collisionbody.h"
#include "descinit.h"

#include <math.h>
#include "cinematicmanager.h"
#include "cinematiccamera.h"
#include "gamemanager.h"
#include "reverb.h"

// 0x45c490 (jmp thunk) / 0x45c4a0: dynamic initialiser of this unit's copy of DOUBLE_PI, from
// maths.h. Not annotated. The jmp thunk + initialiser pairs that follow (0x45c4b0 ... 0x45c820)
// initialise the globals below, in order.


// GLOBAL: LEGORACERS2 0x5324d0
const float cCinematicOperator::MIN_ZOOM_FACTOR = 6.0f;
// GLOBAL: LEGORACERS2 0x5324d4
const float cCinematicOperator::MAX_ZOOM_FACTOR = 20.0f;
// GLOBAL: LEGORACERS2 0x5324d8
const float cCinematicOperator::ZOOM_FACTOR_RANGE = 14.0f;
// GLOBAL: LEGORACERS2 0x5324dc
const float c_cineG = 0.5f;
// GLOBAL: LEGORACERS2 0x532554
const float c_cineTwo = 2.0f;
// GLOBAL: LEGORACERS2 0x532558
const float c_cineDegrees = 180.0f;

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x56fb18
extern const Vector g_cineForward = Vector(0.0f, 0.0f, 1.0f);
// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x56fa90
extern const Vector g_cineRight = Vector(1.0f, 0.0f, 0.0f);
// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x56fb28
extern const Vector g_cineUp = Vector(0.0f, 1.0f, 0.0f);

// The game's cinematic interface (created in cCinematicDirector::InitialiseObject, cinematicmanager.cpp;
// PS2 cCinematicOperator::m_pGame, CinematicOperator.cpp).
// GLOBAL: LEGORACERS2 0x56fa28
sCinematicShot cCinematicOperator::m_ClearShot;
// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x56fa88
cCinematicCamera* g_cineNullCamera = (cCinematicCamera*) gpNULLCamera;

// FUNCTION: LEGORACERS2 0x45c660
sCinematicShot::sCinematicShot()
{
	m_Kind = 0;
	m_ZoomMode = 0;
	m_ZoomValue = 0;
	m_pLookAtTarget = 0;
	m_StartMode = tShotStartDefault;
	m_StartOffset.m_x = 0;
	m_StartOffset.m_y = 0;
	m_StartOffset.m_z = 0;
	m_EndOffset.m_x = 0;
	m_EndOffset.m_y = 0;
	m_EndOffset.m_z = 0;
	m_pFollowTarget = 0;
	m_TrackingRate = 16.0f;
	m_Offset.m_x = 0;
	m_Offset.m_y = 0;
	m_Offset.m_z = 0;
	m_pSpline = 0;
	m_pLookAtSpline = 0;
	m_pCamera = 0;
}

// FUNCTION: LEGORACERS2 0x45c6b0
cCinematicOperator::cCinematicOperator() : m_pCamera(0), m_unk0x08(0)
{
	m_ReplaySpeed = 1.0f;
	m_Forward.Set(0, 0, 1.0f);
	m_TargetForward.m_x = 0;
	m_TargetForward.m_y = 0;
	m_TargetForward.m_z = 1.0f;
}

// Behaviour tables indexed by the entry's mode (0x1c) and field of view mode (0x24).
typedef void (cCinematicOperator::*tCineInit)();
typedef int (cCinematicOperator::*tCineUpdate)(float);
typedef float (cCinematicOperator::*tCineFov)(float);

// GLOBAL: LEGORACERS2 0x5324e0
const tCineInit g_cineInitTable[10] = { &cCinematicOperator::InitShotNULL, &cCinematicOperator::InitShotNULL, &cCinematicOperator::InitShotNULL,
	&cCinematicOperator::InitShotNULL, &cCinematicOperator::InitShotObjectStatic, &cCinematicOperator::InitShotObjectObject, &cCinematicOperator::InitShotNULL,
	&cCinematicOperator::InitShotNULL, &cCinematicOperator::InitShotPathObject, &cCinematicOperator::InitShotNULL };
// GLOBAL: LEGORACERS2 0x532508
const tCineUpdate g_cineUpdateTable[10] = { &cCinematicOperator::UpdateShotNULL, &cCinematicOperator::UpdateShotFixedStatic, &cCinematicOperator::UpdateShotFixedObject,
	&cCinematicOperator::UpdateShotFixedPath, &cCinematicOperator::UpdateShotObjectStatic, &cCinematicOperator::UpdateShotObjectObject, &cCinematicOperator::UpdateShotObjectPath,
	&cCinematicOperator::UpdateShotNULL, &cCinematicOperator::UpdateShotPathObject, &cCinematicOperator::UpdateShotPathPath };
// GLOBAL: LEGORACERS2 0x532530
const tCineFov g_cineFovTable[9] = { &cCinematicOperator::NoZoom, &cCinematicOperator::DefaultZoom, &cCinematicOperator::ZoomInHold,
	&cCinematicOperator::ZoomIn, &cCinematicOperator::HoldZoomOut, &cCinematicOperator::ZoomOut, &cCinematicOperator::FixedValueZoom,
	&cCinematicOperator::FixedSizeZoom, &cCinematicOperator::CustomSizeZoom };

// Eight points on a ring (x, y, z), built by the initialisers 0x45c710 / 0x45c820.
// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x56f9c0
Vector g_cineFarOffsets[8] = { Vector(0.0f, 2.0f, 8.0f), Vector(8.0f, 2.0f, 8.0f), Vector(8.0f, 2.0f, 0.0f),
	Vector(8.0f, 2.0f, -8.0f), Vector(0.0f, 2.0f, -8.0f), Vector(-8.0f, 2.0f, -8.0f),
	Vector(-8.0f, 2.0f, 0.0f), Vector(-8.0f, 2.0f, 8.0f) };
// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x56fab8
Vector g_cineNearOffsets[8] = { Vector(0.0f, 1.7f, 5.0f), Vector(-8.0f, 1.7f, 5.0f), Vector(5.0f, 1.7f, 0.0f),
	Vector(-8.0f, 1.7f, -5.0f), Vector(0.0f, 1.7f, -5.0f), Vector(8.0f, 1.7f, -5.0f),
	Vector(-5.0f, 1.7f, 0.0f), Vector(8.0f, 1.7f, 5.0f) };

// FUNCTION: LEGORACERS2 0x45c920
void cCinematicOperator::InitShotObjectStatic()
{
	m_Entry.m_pCamera = g_cineNullCamera;
	m_Entry.m_pFollowTarget = m_Entry.m_pLookAtTarget;
	if (m_Entry.m_StartMode == tShotStartDefault) {
		m_Entry.m_StartMode = tShotStartFirstPerson;
	}
	else if (m_Entry.m_StartMode == tShotStartRelative) {
		m_CamOffset = m_Entry.m_StartOffset;
		m_CamEndOffset = m_Entry.m_EndOffset;
		m_CamOffsetRate = 0.25f;
		return;
	}
	m_CamOffsetRate = 0.25f;
}

// FUNCTION: LEGORACERS2 0x45c990
void cCinematicOperator::InitShotObjectObject()
{
	m_Entry.m_pCamera = g_cineNullCamera;
	m_CamOffset = m_Entry.m_StartOffset;
	m_CamEndOffset = m_Entry.m_EndOffset;
	m_CamOffsetRate = 0.25f;
}

// FUNCTION: LEGORACERS2 0x45c9e0
void cCinematicOperator::InitShotPathObject()
{
	if (m_Entry.m_pCamera->HasTrackSpline()) {
		m_PathDist = m_Entry.m_pCamera->GetTrackPosition(m_Entry.m_pFollowTarget->GetPos());
		m_PathLength = m_Entry.m_pSpline->GetLength();
		m_PathTargetDist = m_PathDist = m_PathLength * m_PathDist;
	}
}

// FUNCTION: LEGORACERS2 0x45ca30
void cCinematicOperator::InitializeShot()
{
	(this->*g_cineInitTable[m_Entry.m_Kind])();
	m_FollowRadius = GetBoundingRadius(m_Entry.m_pFollowTarget);
	m_LookAtRadius = GetBoundingRadius(m_Entry.m_pLookAtTarget);
	float halfTime = m_Entry.m_minDuration * 0.5f;
	m_Time = 0;
	m_FirstUpdate = 1;
	m_HalfMinDuration = halfTime;
	m_invHalfMinDuration = 1.0f / halfTime;
	m_invMinDuration = 1.0f / m_Entry.m_minDuration;
	m_invMaxDuration = 1.0f / m_Entry.m_maxDuration;
	InitializeCamTargetPosition();
}

// FUNCTION: LEGORACERS2 0x45cab0
int cCinematicOperator::UpdateShot(float p_dt)
{
	p_dt = p_dt * m_ReplaySpeed;
	return (this->*g_cineUpdateTable[m_Entry.m_Kind])(p_dt);
}

// FUNCTION: LEGORACERS2 0x45cad0
int cCinematicOperator::TimeCondition(float p_dt)
{
	if (m_FirstUpdate != 0) {
		cCamera* object = m_pCamera;
		m_FirstUpdate = 0;
		object->StoreOldPQ();
		object->JustTeleported = 2;
		gTheGameManager.pReverbAreaManager->ListenerHasCutToNewPosition();
	}
	m_pCamera->StoreCamVel();
	if (m_Entry.m_Kind == tShotFixedPath || m_Entry.m_pCamera->CanFilmPosition(m_FollowPos) != 0 || m_Time <= 1.5f) {
		p_dt = p_dt + m_Time;
		m_Time = p_dt;
		if (p_dt < m_Entry.m_minDuration) {
			return tShotKeep;
		}
		if (p_dt < m_Entry.m_maxDuration) {
			return tShotMayChange;
		}
	}
	return tShotMustChange;
}

// FUNCTION: LEGORACERS2 0x45cb70
void cCinematicOperator::SetZoom(float p_dist)
{
	float zoom = (this->*g_cineFovTable[m_Entry.m_ZoomMode])(p_dist);
	if (zoom < 20.0f) {
		zoom = 20.0f;
	}
	else if (zoom > 100.0f) {
		zoom = 100.0f;
	}
	if (m_FirstUpdate == 0) {
		m_Fov = (zoom - m_Fov) * 0.01f + m_Fov;
	}
	else {
		m_Fov = zoom;
	}
	SetCameraFov(m_pCamera, m_Fov);
}

// FUNCTION: LEGORACERS2 0x45cbe0
float cCinematicOperator::NoZoom(float p_unused)
{
	return 0.0f;
}

// FUNCTION: LEGORACERS2 0x45cbf0
float cCinematicOperator::DefaultZoom(float p_unused)
{
	return m_BaseFov;
}

inline float RadiansToDegrees(float p_radians)
{
	return p_radians * (c_cineDegrees / g_pi);
}

// FUNCTION: LEGORACERS2 0x45cc00
float cCinematicOperator::ZoomInHold(float p_dist)
{
	float frac;
	if (m_Time > m_HalfMinDuration) {
		frac = 1.0f;
	}
	else {
		frac = m_invHalfMinDuration * m_Time;
	}
	float angle = atanf(m_FollowRadius / p_dist);
	return RadiansToDegrees(angle * (cCinematicOperator::MAX_ZOOM_FACTOR - cCinematicOperator::ZOOM_FACTOR_RANGE * frac));
}

// FUNCTION: LEGORACERS2 0x45cc50
float cCinematicOperator::ZoomIn(float p_dist)
{
	float frac;
	if (m_Time > m_Entry.m_minDuration) {
		frac = 1.0f;
	}
	else {
		frac = m_invMinDuration * m_Time;
	}
	float angle = atanf(m_FollowRadius / p_dist);
	return RadiansToDegrees(angle * (cCinematicOperator::MAX_ZOOM_FACTOR - cCinematicOperator::ZOOM_FACTOR_RANGE * frac));
}

// FUNCTION: LEGORACERS2 0x45cca0
float cCinematicOperator::HoldZoomOut(float p_dist)
{
	float frac;
	if (m_Time < m_HalfMinDuration) {
		frac = 1.0f;
	}
	else if (m_Time < m_Entry.m_minDuration) {
		frac = (m_Entry.m_minDuration - m_Time) * m_invHalfMinDuration;
	}
	else {
		frac = 0.0f;
	}
	float angle = atanf(m_FollowRadius / p_dist);
	return RadiansToDegrees(angle * (cCinematicOperator::MAX_ZOOM_FACTOR - cCinematicOperator::ZOOM_FACTOR_RANGE * frac));
}

// FUNCTION: LEGORACERS2 0x45cd10
float cCinematicOperator::ZoomOut(float p_dist)
{
	float frac;
	if (m_Time < m_Entry.m_minDuration) {
		frac = (m_Entry.m_minDuration - m_Time) * m_invMinDuration;
	}
	else {
		frac = 0.0f;
	}
	float angle = atanf(m_FollowRadius / p_dist);
	return RadiansToDegrees(angle * (cCinematicOperator::MAX_ZOOM_FACTOR - cCinematicOperator::ZOOM_FACTOR_RANGE * frac));
}

// FUNCTION: LEGORACERS2 0x45cd60
float cCinematicOperator::FixedSizeZoom(float p_dist)
{
	return RadiansToDegrees(atanf(m_FollowRadius / p_dist)) * cCinematicOperator::MIN_ZOOM_FACTOR;
}

// FUNCTION: LEGORACERS2 0x45cd90
float cCinematicOperator::CustomSizeZoom(float p_dist)
{
	return RadiansToDegrees(atan(m_FollowRadius / p_dist)) * m_Entry.m_ZoomValue;
}

// FUNCTION: LEGORACERS2 0x45cdb0
float cCinematicOperator::FixedValueZoom(float p_unused)
{
	return m_Entry.m_ZoomValue;
}

// FUNCTION: LEGORACERS2 0x45cdc0
int cCinematicOperator::UpdateShotFixedStatic(float p_dt)
{
	Vector up;
	up.m_x = 0;
	up.m_y = 1.0f;
	up.m_z = 0;
	m_pCamera->PointAtThereFromHere(m_Entry.m_pCamera->m_Position, m_Entry.m_pCamera->m_LookAtPos, up);
	SetCameraFov(m_pCamera, m_BaseFov);
	return TimeCondition(p_dt);
}

// Aims the camera from p_from at the shot target (up = +y) and updates the zoom for the distance.
inline void AimAtTarget(cCinematicOperator* p_op, const Vector& p_from)
{
	Vector v;
	v.m_x = 0;
	v.m_y = 1.0f;
	v.m_z = 0;
	p_op->m_pCamera->PointAtThereFromHere(p_from, p_op->m_LookAtPos, v);
	v = p_op->m_LookAtPos;
	float dx = v.m_x - p_from.m_x;
	float dy = v.m_y - p_from.m_y;
	float dz = v.m_z - p_from.m_z;
	v.m_z = dz;
	p_op->SetZoom(sqrtf(dx * dx + dy * dy + dz * dz));
}

// FUNCTION: LEGORACERS2 0x45ce20
int cCinematicOperator::UpdateShotFixedObject(float p_dt)
{
	Vector* camPos = &m_Entry.m_pCamera->m_Position;
	UpdateCamTargetPosition(p_dt);
	AimAtTarget(this, *camPos);
	return TimeCondition(p_dt);
}

// FUNCTION: LEGORACERS2 0x45ced0
int cCinematicOperator::UpdateShotFixedPath(float p_dt)
{
	Vector from = m_Entry.m_pCamera->m_Position;
	Vector to = *m_Entry.m_pLookAtSpline->GetPoint(m_invMaxDuration * m_Time);
	m_pCamera->PointAtThereFromHere(from, to, Vector(0.0f, 1.0f, 0.0f));
	SetCameraFov(m_pCamera, m_BaseFov);
	return TimeCondition(p_dt);
}

// FUNCTION: LEGORACERS2 0x45cf70
int cCinematicOperator::UpdateShotObjectStatic(float p_dt)
{
	if (m_Entry.m_StartMode == tShotStartFirstPerson) {
		DoFirstPersonView();
	}
	else {
		UpdateCamTargetPosition(p_dt);
		Vector pos;
		GetObjectBoundCameraPosition(pos, p_dt);
		if (cCinematicDirector::Instance()->GetViewportState(0) == tViewportDirected && ObjectStaticRayCast(pos)) {
			m_Entry.m_maxDuration = m_Entry.m_maxDuration + 2.0f;
			m_Entry.m_StartMode = tShotStartFirstPerson;
			m_FirstUpdate = 1;
			DoFirstPersonView();
		}
		else {
			AimAtTarget(this, pos);
		}
	}
	return TimeCondition(p_dt);
}

// FUNCTION: LEGORACERS2 0x45d0a0
int cCinematicOperator::UpdateShotObjectObject(float p_dt)
{
	UpdateCamTargetPosition(p_dt);
	Vector pos;
	GetObjectBoundCameraPosition(pos, p_dt);
	AimAtTarget(this, pos);
	return TimeCondition(p_dt);
}

// FUNCTION: LEGORACERS2 0x45d160
int cCinematicOperator::UpdateShotObjectPath(float p_dt)
{
	Vector eye = *m_Entry.m_pLookAtTarget->GetPos();
	Vector target = *m_Entry.m_pLookAtSpline->GetPoint(m_invMaxDuration * m_Time);
	Vector dir = target;
	dir -= eye;
	dir.Normalise();
	float back;
	eye.m_x += dir.m_x * (back = m_LookAtRadius);
	eye.m_y += dir.m_y * back;
	eye.m_z += dir.m_z * back;
	m_pCamera->PointAtThereFromHere(eye, target, Vector(0.0f, 1.0f, 0.0f));
	SetCameraFov(m_pCamera, m_BaseFov);
	return TimeCondition(p_dt);
}

// FUNCTION: LEGORACERS2 0x45d270
int cCinematicOperator::UpdateShotNULL(float p_dt)
{
	return tShotMustChange;
}

// FUNCTION: LEGORACERS2 0x45d280
int cCinematicOperator::UpdateShotPathObject(float p_dt)
{
	UpdateCamTargetPosition(p_dt);
	Vector pos;
	if (m_Entry.m_pCamera->HasTrackSpline() != 0) {
		m_PathTargetDist = m_Entry.m_pCamera->GetTrackPosition(&m_FollowPos) * m_PathLength;
		float param = (m_PathTargetDist - m_PathDist) * p_dt;
		param = param + param + m_PathDist;
		m_PathDist = param;
		int unused;
		m_Entry.m_pSpline->GetDirection(&pos, param, &unused);
	}
	else {
		Vector* point = m_Entry.m_pSpline->GetPoint(m_invMaxDuration * m_Time);
		pos = *point;
	}
	m_pCamera->PointAtThereFromHere(pos, m_LookAtPos, Vector(0.0f, 1.0f, 0.0f));
	Vector delta = m_LookAtPos;
	delta -= pos;
	float distSq = delta.GetLengthSquared();
	SetZoom(sqrtf(distSq));
	return TimeCondition(p_dt);
}

// FUNCTION: LEGORACERS2 0x45d3b0
int cCinematicOperator::UpdateShotPathPath(float p_dt)
{
	Vector from = *m_Entry.m_pSpline->GetPoint(m_Time * m_invMaxDuration);
	Vector to = *m_Entry.m_pLookAtSpline->GetPoint(m_Time * m_invMaxDuration);
	m_pCamera->PointAtThereFromHere(from, to, Vector(0.0f, 1.0f, 0.0f));
	SetCameraFov(m_pCamera, m_BaseFov);
	return TimeCondition(p_dt);
}

// FUNCTION: LEGORACERS2 0x45d460
float cCinematicOperator::GetBoundingRadius(const cAtomPhysics* p_target)
{
	if (p_target != 0) {
		return p_target->pOwner->Radius;
	}
	return 0.0f;
}

// FUNCTION: LEGORACERS2 0x45d480
void cCinematicOperator::UpdateCamTargetPosition(float p_dt)
{
	cAtomPhysics* target = m_Entry.m_pFollowTarget;
	Vector* targetPos = target->GetPos();
	m_FollowPos = *targetPos;
	Vector* smooth = &m_SmoothPos;
	Vector delta = *targetPos;
	delta -= *smooth;
	float rate = m_SmoothRate;
	delta *= rate;
	smooth->m_x = delta.m_x * p_dt + smooth->m_x;
	smooth->m_y = delta.m_y * p_dt + smooth->m_y;
	smooth->m_z = delta.m_z * p_dt + smooth->m_z;
	if (m_HasOffset != 0) {
		Vector offset = m_Entry.m_Offset;
		offset *= *target->GetMatrix();
		m_LookAtPos = *smooth;
		m_LookAtPos += offset;
	}
	else {
		m_LookAtPos = m_SmoothPos;
	}
}

// Nonzero when the offset is not (near) zero.
static inline int CineMoving(const Vector& p_v)
{
	if (AbsBits(-p_v.m_x) <= 0.0001f) {
		if (AbsBits(-p_v.m_y) <= 0.0001f) {
			if (AbsBits(-p_v.m_z) <= 0.0001f) {
				return 0;
			}
		}
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x45d5c0
void cCinematicOperator::InitializeCamTargetPosition()
{
	if (m_Entry.m_pFollowTarget != 0) {
		m_SmoothPos = *m_Entry.m_pFollowTarget->GetPos();
		m_SmoothRate = m_Entry.m_TrackingRate;
		m_HasOffset = CineMoving(m_Entry.m_Offset);
	}
}

// FUNCTION: LEGORACERS2 0x45d690
void cCinematicOperator::GetObjectBoundCameraPosition(Vector& p_out, float p_dt)
{
	p_out = *m_Entry.m_pLookAtTarget->GetPos();
	Matrix* m = m_Entry.m_pLookAtTarget->GetMatrix();
	Vector fwd(m->Get(2), m->Get(5), m->Get(8));
	if (fwd.m_y < 0.8f) {
		m_TargetForward = fwd;
	}
	if (m_FirstUpdate != 0) {
		m_Forward = fwd;
		m_TargetForward = fwd;
	}
	m_Forward.m_x = (m_TargetForward.m_x - m_Forward.m_x) * c_cineTwo * p_dt + m_Forward.m_x;
	m_Forward.m_y = (m_TargetForward.m_y - m_Forward.m_y) * c_cineTwo * p_dt + m_Forward.m_y;
	m_Forward.m_z = (m_TargetForward.m_z - m_Forward.m_z) * c_cineTwo * p_dt + m_Forward.m_z;
	m_Forward.Normalise();
	m_CamOffset.m_x = p_dt * ((m_CamEndOffset.m_x - m_CamOffset.m_x) * m_CamOffsetRate) + m_CamOffset.m_x;
	m_CamOffset.m_y = p_dt * ((m_CamEndOffset.m_y - m_CamOffset.m_y) * m_CamOffsetRate) + m_CamOffset.m_y;
	m_CamOffset.m_z = p_dt * ((m_CamEndOffset.m_z - m_CamOffset.m_z) * m_CamOffsetRate) + m_CamOffset.m_z;
	if (gTheGameManager.GameState != tGSBonus) {
		Vector side(m_Forward.m_z, 0.0f, -m_Forward.m_x);
		Vector t;
		t.SetScaled(m_Forward, m_CamOffset.m_z);
		t.AddScaled(side, m_CamOffset.m_x);
		t.m_y = m_CamOffset.m_y;
		p_out += t;
	}
	else {
		Vector side(m->Get(0), m->Get(3), m->Get(6));
		Vector up(m->Get(1), m->Get(4), m->Get(7));
		Vector t;
		t.SetScaled(m_Forward, m_CamOffset.m_z);
		t.AddScaled(up, m_CamOffset.m_y);
		t.AddScaled(side, m_CamOffset.m_x);
		p_out += t;
	}
}

// FUNCTION: LEGORACERS2 0x45d920
void cCinematicOperator::DoFirstPersonView()
{
	cAtomPhysics* target = m_Entry.m_pFollowTarget;
	// The first collision box of the car's shell (scShape::m_boxes): its half length.
	scShape& shape = target->pCollObject->m_pModel->m_Shape; // UNSURE-REF: reference local reproduces original order; author intent unverified
	float len;
	if (shape.m_numBoxes != 0) {
		len = shape.m_pBoxes->m_Half.m_z;
	}
	else {
		len = 2.0f;
	}
	Vector eye = *target->GetPos();
	Matrix* mat = m_Entry.m_pLookAtTarget->GetMatrix();
	Vector fwd(mat->m[0][2], mat->m[1][2], mat->m[2][2]);
	Vector up(mat->m[0][1], mat->m[1][1], mat->m[2][1]);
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
	m_pCamera->PointAtThereFromHere(eye, lookAt, Vector(0.0f, 1.0f, 0.0f));
	SetCameraFov(m_pCamera, m_BaseFov);
}

// FUNCTION: LEGORACERS2 0x45da90
int cCinematicOperator::ObjectStaticRayCast(Vector& p_pos)
{
	Vector end = *m_Entry.m_pFollowTarget->GetPos();
	cCollisionInfo hit;
	ciCollisionSystem* collision = pCollisionSystem;
	if (collision->RayIntersect(p_pos, end, hit) != 0) {
		return hit.m_Objects[0] != m_Entry.m_pFollowTarget;
	}
	return 0;
}

// Out of line and not annotated: the original's copy is folded into the shared function named in the comment
// (an inline body folds into a different shared group in our link).
// The shared empty function 0x479030 (entries of g_cineInitTable).
// FUNCTION: LEGORACERS2 0x479030 FOLDED
void cCinematicOperator::InitShotNULL()
{
}

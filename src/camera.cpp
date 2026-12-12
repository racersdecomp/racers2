#include "speedconv.h"
#include "camera.h"

#include "descinit.h"
#include "display.h"
#include "modelinstance.h"

#include <math.h>
#include <string.h>
#include "occlusion.h"
#include "inputstate.h"

// 0x4b9a20 / 0x4b9a30: DOUBLE_PI initialiser from maths.h (compiler-generated).
// 0x4b9a40 / 0x4b9a50: initialiser of g_cameraFactory (compiler-generated).
// 0x4b9d40 / 0x4b9d50: initialiser of g_unk0x679eb8 (compiler-generated).


// GLOBAL: LEGORACERS2 0x679e98
cRegisterCamera g_cameraFactory;

// The camera last made current by Use.
// GLOBAL: LEGORACERS2 0x679ef0
cCamera* gpCurrentCamera = 0;

// Description of the camera's physical body.
// GLOBAL: LEGORACERS2 0x679eb8
sInitMobilePhysics g_unk0x679eb8 = sInitMobilePhysics(sPlacementDesc(Vector(0.0f, 0.0f, 0.0f),
	sDescQuat(Vector(0.0f, 0.0f, 0.0f), 1.0f), 0.5f, 0.5f, 0), 1.0f, MatDiag(1.0f, 1.0f, 1.0f));

// FUNCTION: LEGORACERS2 0x4b9e40
cCamera::cCamera(sCameraDesc* p_desc)
	: cObject(3, (sObjectDesc*) p_desc, (cAtomPhysics*) (cMobilePhysics*) this), cMobilePhysics(this, (sInitMobilePhysics*) &g_unk0x679eb8),
	  m_pTarget(0), m_pos(p_desc->m_pos), m_rot(p_desc->m_rot), m_viewOverlaysType(0), m_bViewObjects(1), m_variableAspect(1),
	  m_hasListenerAttached(0)
{
	m_fov = 90.0f;
	m_near = 0.1f;
	m_far = 8192.0f;
	m_windowCoords = p_desc->m_viewport;
	SetPos(&p_desc->m_pos);
	SetRot(&p_desc->m_rot);
	StoreOldPQ();
	m_cameraIsActive = 1;
	m_perspective = (p_desc->m_unk0x60 >> 7) & 1;
	m_orthogonalZoom = p_desc->m_unk0x64;
	m_shakeDelta = Vector(0.0f, 0.0f, 0.0f);
	m_hostOffset = Vector(0.0f, 0.0f, 0.0f);
	m_rotAngles = Vector(0.0f, -1.0f, 0.0f);
	m_motionSpeed = 0.0f;
}

// FUNCTION: LEGORACERS2 0x4ba100
int cCamera::GetObjectSize()
{
	return sizeof(cCamera);
}

// FUNCTION: LEGORACERS2 0x4ba120
int cCamera::GetTargetCameraMode()
{
	return m_pTarget->GetCameraMode();
}

// FUNCTION: LEGORACERS2 0x4ba130 FOLDED
float cCamera::GetTargetInterpolant() const
{
	return 0.0f;
}

// 0x4ba140: scalar deleting destructor (compiler-generated).

// SYNTHETIC: LEGORACERS2 0x4ba140
// cCamera::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x4ba160
cCamera::~cCamera()
{
	if (!(m_flags.FUN_inline_Bits() & 1)) {
		cRenderer::Instance()->DeleteViewport(m_viewport);
	}

	if (gpCurrentCamera == this) {
		gpCurrentCamera = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4ba1c0
void cCamera::InitialiseObject()
{
	if (!(m_flags.FUN_inline_Bits() & 0x800000)) {
		if (!m_windowCoords.m_width) {
			m_windowCoords.m_y = 0;
			m_windowCoords.m_x = 0;
			m_windowCoords.m_width = gpDisplayChars->m_width;
			m_windowCoords.m_height = gpDisplayChars->m_height;
		}

		m_viewport = cRenderer::Instance()->CreateViewport(m_windowCoords);
	}

	cObject::InitialiseObject();
	m_justTeleported = 0;

	if (m_cameraIsActive) {
		SetCameraActive();
	}
}

// FUNCTION: LEGORACERS2 0x4ba270
void cCamera::ShutDownObject()
{
	cObject::ShutDownObject();
}

// FUNCTION: LEGORACERS2 0x4ba280
void cCamera::Use()
{
	gpCurrentCamera = this;
	SetCameraActive();

	Matrix matrix;
	matrix.FUN_004a4d30(m_rot);
	Vector pos = m_pos;
	cRenderer::Instance()->SetViewMatrix(&matrix, &pos);

	float fov;
	if (m_perspective) {
		fov = m_fov;
	}
	else {
		fov = m_orthogonalZoom;
	}

	cRenderer::Instance()->SetProjectionMatrix(fov, m_horizFOV, m_vertFOV, m_near, m_far, m_perspective);

	if (m_bViewObjects) {
		if (cOcclusionDeterminer::pOcclusionDeter) {
			cOcclusionDeterminer::pOcclusionDeter->SetViewpoint(*this);
		}

		if (m_perspective == 1) {
			fov = 90.0f;
		}
		else {
			fov = m_fov;
		}

		cRenderObject::SetDistanceScalar(fov, 90.0f);
	}
}

// FUNCTION: LEGORACERS2 0x4ba370
float cCamera::GetZOrder(const Vector* p_point)
{
	const Vector* pos = GetPos();
	return (p_point->m_z - pos->m_z) * m_zDirection.m_z + (p_point->m_y - pos->m_y) * m_zDirection.m_y +
		   (p_point->m_x - pos->m_x) * m_zDirection.m_x;
}

// FUNCTION: LEGORACERS2 0x4ba3b0
void cCamera::SetCameraActive()
{
	m_cameraIsActive = 1;
	int height = m_windowCoords.m_height;
	int width = m_windowCoords.m_width;

	if (height >= width && m_variableAspect) {
		m_vertFOV = g_pi * m_fov * (1.0f / 180.0f);
		m_horizFOV = atanf(tanf(m_vertFOV * 0.5f) * ((float) width / height)) * 2.0f;
	}
	else {
		m_horizFOV = g_pi * m_fov * (1.0f / 180.0f);
		m_vertFOV = atanf(tanf(m_horizFOV * 0.5f) * ((float) height / width)) * 2.0f;
	}

	float halfX = m_horizFOV * 0.5f;
	float halfY = m_vertFOV * 0.5f;
	cRenderer::Instance()->SetCurrentViewport(m_viewport);

	Matrix unused;
	unused.FUN_004a4d30(m_rot);

	int i;
	if (m_perspective) {
		float c = cosf(halfX);
		m_cullingPlanes.m_normals[1] = Vector(c, 0.0f, sinf(halfX));
		m_cullingPlanes.m_normals[2] = Vector(-c, 0.0f, sinf(halfX));
		c = cosf(halfY);
		m_cullingPlanes.m_normals[3] = Vector(0.0f, c, sinf(halfY));
		m_cullingPlanes.m_normals[4] = Vector(0.0f, -c, sinf(halfY));

		for (i = 1; i < 5; i++) {
			m_cullingPlanes.m_points[i] = Vector(0.0f, 0.0f, 0.0f);
		}
	}
	else {
		for (i = 1; i < 5; i++) {
			m_cullingPlanes.m_normals[i] = Vector(0.0f, 0.0f, 1.0f);
			m_cullingPlanes.m_points[i] = Vector(0.0f, 0.0f, m_near);
		}
	}

	cCullingPlanes* local = &m_cullingPlanes;
	local->m_normals[0] = Vector(0.0f, 0.0f, 1.0f);
	m_cullingPlanes.m_points[0] = Vector(0.0f, 0.0f, m_near);
	Vector& farNormal = m_cullingPlanes.m_normals[5]; // UNSURE-REF: reference local reproduces original order; author intent unverified
	Vector& farPoint = m_cullingPlanes.m_points[5]; // UNSURE-REF: reference local reproduces original order; author intent unverified
	farNormal = Vector(0.0f, 0.0f, -1.0f);
	farPoint = Vector(0.0f, 0.0f, m_far);

	cCullingPlanes* world = &m_transCullingPlanes;
	world->m_normalsEnd = &world->m_normals[5];
	world->m_count = 5;

	Matrix matrix;
	matrix.FUN_004a4d30(m_rot);

	for (i = 0; i < world->m_count; i++) {
		Vector normal = local->m_normals[i];
		Vector point = local->m_points[i];
		normal.FUN_004a4e00(matrix);
		point.FUN_004a4e00(matrix);
		point.m_x += m_pos.m_x;
		point.m_y += m_pos.m_y;
		point.m_z += m_pos.m_z;
		world->m_normals[i] = normal;
		(Vector&) world->m_points[i] = point;
	}
}

// FUNCTION: LEGORACERS2 0x4ba810
void cCamera::SetDimensions(sViewport p_viewport)
{
	cRenderer::Instance()->SetViewport(m_viewport, p_viewport);
	m_windowCoords = p_viewport;
}

// FUNCTION: LEGORACERS2 0x4ba870
void cCamera::StoreSubFrameState(const Vector& p_pos, const Quaternion& p_rot)
{
	const Quaternion* rot = &p_rot;
	Vector pos = p_pos;
	pos.m_x += m_shakeDelta.m_x;
	pos.m_y += m_shakeDelta.m_y;
	pos.m_z += m_shakeDelta.m_z;

	Matrix matrix;
	matrix.FUN_004a4d30(*rot);
	m_rot = *rot;
	m_pos = pos;
	FUN_inline_Set(m_zDirection, matrix.m_m[0][2], matrix.m_m[1][2], matrix.m_m[2][2]);
}

// FUNCTION: LEGORACERS2 0x4ba930
int cCamera::UpdatePhysics()
{
	if (m_pTarget) {
		int result = 0;
		if (m_pTarget->SpecialCameraControl(this, result)) {
			return result;
		}

		cMobilePhysics* target = (cMobilePhysics*) m_pTarget->m_pPhysicsObject;
		if (target) {
			switch (GetTargetCameraMode()) {
			case 0:
				return LookFromObjectCentre(target);
			case 1:
				return CameraOnPole(target);
			case 3:
				return FlyCamera();
			case 2:
				return CameraBackAbove(target);
			case 4: {
				cMobilePhysics* other = (cMobilePhysics*) m_pHost->m_pPhysicsObject;
				return PointAtObjectFromHost(other, target);
			}
			}
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4ba9f0
void cCamera::StoreCamVel()
{
	if (m_justTeleported) {
		m_justTeleported--;
		return;
	}

	Vector delta = cMobilePhysics::m_pos;
	delta -= m_oldPosition;
	delta *= 1.0f / cMobilePhysics::DeltaTime;
	m_vel = delta;
}

// FUNCTION: LEGORACERS2 0x4baa90
int cCamera::LookFromObjectCentre(cMobilePhysics* p_target)
{
	Quaternion* other = GetRequiredQuat();
	Quaternion rot;

	if (other) {
		rot = *GetRot();
		rot.LinearInterpolatation(*other, rot, GetRequiredQuatInterpolant());
	}
	else {
		rot = *p_target->GetRot();
	}

	SetRot(&rot);
	SetPos(p_target->GetPos());
	return 1;
}

// FUNCTION: LEGORACERS2 0x4bab40
void cCamera::GetPoleParams(float* p_back, float* p_up)
{
	*p_back = -4.0f;
	*p_up = 1.5f;
}

// FUNCTION: LEGORACERS2 0x4bab60
int cCamera::CameraOnPole(cMobilePhysics* p_target)
{
	Matrix* matrix = p_target->GetMatrix();
	Vector dir(matrix->m_m[0][2], matrix->m_m[1][2], matrix->m_m[2][2]);
	Vector up(matrix->m_m[0][1], matrix->m_m[1][1], matrix->m_m[2][1]);

	float back;
	float height;
	GetPoleParams(&back, &height);

	// Written per component like the lines below (the Mul helper's three no-code float entries moved the
	// 81-entry scheduling window cut, Q25).
	Vector pos;
	pos.m_x = dir.m_x * back;
	pos.m_y = dir.m_y * back;
	pos.m_z = dir.m_z * back;
	pos.m_x += up.m_x * height;
	pos.m_y += up.m_y * height;
	pos.m_z += up.m_z * height;
	FUN_inline_AddTo(pos, *p_target->GetPos());
	SetPos(&pos);
	SetRot(p_target->GetRot());
	return 1;
}

// FUNCTION: LEGORACERS2 0x4bac60
void cCamera::GetBackAndAboveParams(float* p_back, float* p_up)
{
	*p_back = -7.0f;
	*p_up = 2.5f;
}


// FUNCTION: LEGORACERS2 0x4bac80
int cCamera::CameraBackAbove(cMobilePhysics* p_target)
{
	Matrix* matrix = p_target->GetMatrix();
	Vector dir(matrix->m_m[0][2], matrix->m_m[1][2], matrix->m_m[2][2]);

	float back;
	float height;
	GetBackAndAboveParams(&back, &height);

	Vector pos = FUN_inline_Mul(dir, back);
	pos.AddScaled(Vector(0.0f, 1.0f, 0.0f), height);
	pos += *p_target->GetPos();
	SetPos(&pos);

	Vector look = *p_target->GetPos();
	look.m_y += 0.8f;
	const Quaternion& current = *GetRot(); // UNSURE-REF: reference local reproduces original order; author intent unverified
	Quaternion rot = current;
	rot.CreateLineOfSightOri(look, *GetPos(), Vector(0.0f, 1.0f, 0.0f), 0);
	SetRot(&rot);
	return 1;
}

// FUNCTION: LEGORACERS2 0x4bade0
int cCamera::FlyCamera()
{
	sRawInput input;
	gpControlInterface->ReadController(this, input, 0, 0);

	float yaw = input.GetAxis(0) * (1.0f / 64.0f);
	float pitch = input.GetAxis(1) * (1.0f / 64.0f);
	int forward = input.GetLowButton(0);
	int backward = input.GetLowButton(1);

	Matrix* matrix = GetMatrix();
	Vector dir = matrix->FUN_inline_GetColumn(2);

	float speed = 0.0f;
	if (forward) {
		speed = 1.0f;
	}
	if (backward) {
		speed -= 1.0f;
	}

	if (speed != 0.0f) {
		m_motionSpeed += 0.002f;
	}
	else {
		m_motionSpeed = 0.0f;
	}

	speed *= m_motionSpeed;

	Vector pos = *GetPos();
	pos.AddScaled(dir, speed);
	SetPos(&pos);

	m_rotAngles.m_y -= yaw;
	m_rotAngles.m_x += pitch;

	Matrix euler;
	euler.RotAnglesToMatrix(m_rotAngles);
	Matrix transposed;
	transposed.Transpose(euler);
	Quaternion rot;
	rot = transposed;
	SetRot(&rot);
	return 1;
}

// FUNCTION: LEGORACERS2 0x4baf90
int cCamera::PointAtObjectFromHost(cMobilePhysics* p_other, cMobilePhysics* p_target)
{
	Vector pos = *p_other->GetPos();
	((cMobilePhysics*) m_pHost->m_pPhysicsObject)->GetPos();

	if (p_other != (cMobilePhysics*) this) {
		Vector offset = m_hostOffset;
		Matrix matrix;
		matrix.FUN_004a4d30(*p_other->GetRot());
		offset.FUN_004a4e00(matrix);
		pos.m_x = pos.m_x + offset.m_x;
		pos.m_y += offset.m_y;
		pos.m_z += offset.m_z;
	}

	SetPos(&pos);

	Vector look = *p_target->GetPos();
	Quaternion rot = *GetRot();
	Quaternion current = *GetRot();
	rot.CreateLineOfSightOri(look, pos, Vector(0.0f, 1.0f, 0.0f), 0);
	float t = GetTargetInterpolant();
	rot.LinearInterpolatation(rot, current, t);
	SetRot(&rot);
	return 1;
}

// FUNCTION: LEGORACERS2 0x4bb120
int cCamera::PointAtThereFromHere(const Vector& p_a, const Vector& p_b, const Vector& p_c)
{
	SetPos(&p_a);
	Quaternion rot = *GetRot();
	rot.CreateLineOfSightOri(p_b, p_a, p_c, 0);
	SetRot(&rot);
	return 1;
}

// 0x4bb190, 0x4bb1a0: this-adjustor thunks (body slot 0x2c -> VTable0x20, slot 0x48 -> deleting
// destructor), compiler-generated.

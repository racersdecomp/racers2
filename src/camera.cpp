// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x535fe4
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "camera.h"

#include "descinit.h"
#include "display.h"
#include "modelinstance.h"

#include <math.h>
#include <string.h>

// 0x4b9a20 / 0x4b9a30: g_twoPi initialiser from maths.h (compiler-generated).
// 0x4b9a40 / 0x4b9a50: initialiser of g_cameraFactory (compiler-generated).
// 0x4b9d40 / 0x4b9d50: initialiser of g_unk0x679eb8 (compiler-generated).


// GLOBAL: LEGORACERS2 0x679e98
cRegisterCamera g_cameraFactory;

// The camera last made current by Use.
// GLOBAL: LEGORACERS2 0x679ef0
cCamera* gpCurrentCamera = 0;

// Set when the first camera has been created without the editor (GetApp()->VTable0x14()).
// GLOBAL: LEGORACERS2 0x679ef4
int g_unk0x679ef4 = 0;


// FUNCTION: LEGORACERS2 0x4b9a70
cObject* cRegisterCamera::MakeGameObj(int p_unused, sObjectDesc* p_desc)
{
	sCameraDesc* desc = (sCameraDesc*) p_desc;

	if (!GetApp()->VTable0x14()) {
		if (g_unk0x679ef4) {
			return 0;
		}

		g_unk0x679ef4 = 1;
		desc->m_viewport = sViewport(0, 0, 0, 0);
		desc->m_unk0x60 &= ~0x1f;
	}

	return new cCamera(desc);
}

// FUNCTION: LEGORACERS2 0x4b9ae0
int cRegisterCamera::VTable0x0c(void* p_descV, int* p_bV, int p_c, unsigned int p_dV)
{
	int p_desc = (int) p_descV;
	int p_b = (int) p_bV;
	int p_d = (int) p_dV;
	if (p_c) {
		return 0;
	}

	String24* name = &((sObjectDesc*) p_desc)->m_name;

	if (!strcmp(name->m_name, "Camera")) {
		*name = String24("Camera 1");
		return 1;
	}

	if (!strcmp(name->m_name, "Camera (2)")) {
		*name = String24("Camera 2");
		return 1;
	}

	if (!strcmp(name->m_name, "Camera (3)")) {
		*name = String24("Camera 3");
		return 1;
	}

	if (!strcmp(name->m_name, "Camera (4)")) {
		*name = String24("Camera 4");
		return 1;
	}

	if (!strcmp(name->m_name, "Camera 1") || !strcmp(name->m_name, "Camera 2") ||
		!strcmp(name->m_name, "Camera 3")) {
		return 1;
	}

	return strcmp(name->m_name, "Camera 4") == 0;
}

// Description of the camera's physical body.
// GLOBAL: LEGORACERS2 0x679eb8
sMobilePlaceInit g_unk0x679eb8 = sMobilePlaceInit(sDescPlacement(sDescVec3(0.0f, 0.0f, 0.0f),
	sDescQuat(sDescVec3(0.0f, 0.0f, 0.0f), 1.0f), 0.5f, 0.5f, 0.0f), 1.0f, sDescVec3(1.0f, 1.0f, 1.0f));

// FUNCTION: LEGORACERS2 0x4b9e40
cCamera::cCamera(sCameraDesc* p_desc)
	: cObject(3, (sObjectDesc*) p_desc, (cUnk0x54*) (cMobilePhysics*) this), cMobilePhysics(this, (sUnk0x535398Desc*) &g_unk0x679eb8),
	  m_unk0x180(0), m_pos(p_desc->m_pos), m_rot(p_desc->m_rot), m_unk0x1c8(0), m_unk0x1cc(1), m_unk0x318(1),
	  m_unk0x34c(0)
{
	m_fov = 90.0f;
	m_near = 0.1f;
	m_far = 8192.0f;
	m_viewport = p_desc->m_viewport;
	SetPos(&p_desc->m_pos);
	SetRot(&p_desc->m_rot);
	FUN_0042f190();
	m_unk0x1c0 = 1;
	m_unk0x314 = (p_desc->m_unk0x60 >> 7) & 1;
	m_unk0x31c = p_desc->m_unk0x64;
	m_unk0x330 = sVec3C(0.0f, 0.0f, 0.0f);
	m_unk0x33c = sVec3C(0.0f, 0.0f, 0.0f);
	m_unk0x324 = sVec3C(0.0f, -1.0f, 0.0f);
	m_unk0x320 = 0.0f;
}

// FUNCTION: LEGORACERS2 0x4ba100
int cCamera::VTable0x50()
{
	return sizeof(cCamera);
}

// FUNCTION: LEGORACERS2 0x4ba120
int cCamera::VTable0x54()
{
	return m_unk0x180->VTable0x40();
}

// FUNCTION: LEGORACERS2 0x4ba130
float cCamera::VTable0x58()
{
	return 0.0f;
}

// 0x4ba140: scalar deleting destructor (compiler-generated).

// SYNTHETIC: LEGORACERS2 0x4ba140
// cCamera::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x4ba160
cCamera::~cCamera()
{
	if (!(m_flags & 1)) {
		FUN_inline_CameraDisplay()->VTable0xbc(m_unk0x1c4);
	}

	if (gpCurrentCamera == this) {
		gpCurrentCamera = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4ba1c0
void cCamera::InitialiseObject()
{
	if (!(m_flags & 0x800000)) {
		if (!m_viewport.m_width) {
			m_viewport.m_y = 0;
			m_viewport.m_x = 0;
			m_viewport.m_width = gpDisplayChars->m_width;
			m_viewport.m_height = gpDisplayChars->m_height;
		}

		m_unk0x1c4 = FUN_inline_CameraDisplay()->VTable0xb0(m_viewport);
	}

	cObject::InitialiseObject();
	m_unk0x348 = 0;

	if (m_unk0x1c0) {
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

	sMatrix33 matrix;
	matrix.FUN_004a4d30(&m_rot);
	Vector pos = m_pos;
	FUN_inline_CameraDisplay()->VTable0x38(&matrix, &pos);

	float fov;
	if (m_unk0x314) {
		fov = m_fov;
	}
	else {
		fov = m_unk0x31c;
	}

	FUN_inline_CameraDisplay()->VTable0x28(fov, m_unk0x1d0, m_unk0x1d4, m_near, m_far, m_unk0x314);

	if (m_unk0x1cc) {
		if (g_unk0x67bafc) {
			g_unk0x67bafc->SetViewpoint(this);
		}

		if (m_unk0x314 == 1) {
			fov = 90.0f;
		}
		else {
			fov = m_fov;
		}

		cRenderObject::FUN_004aa3c0(fov, 90.0f);
	}
}

// FUNCTION: LEGORACERS2 0x4ba370
float cCamera::GetZOrder(const Vector* p_point)
{
	const Vector* pos = GetPos();
	return (p_point->m_z - pos->m_z) * m_unk0x308.m_z + (p_point->m_y - pos->m_y) * m_unk0x308.m_y +
		   (p_point->m_x - pos->m_x) * m_unk0x308.m_x;
}

// FUNCTION: LEGORACERS2 0x4ba3b0
void cCamera::SetCameraActive()
{
	m_unk0x1c0 = 1;
	int height = m_viewport.m_height;
	int width = m_viewport.m_width;

	if (height >= width && m_unk0x318) {
		m_unk0x1d4 = c_pi * m_fov * (1.0f / 180.0f);
		m_unk0x1d0 = atan(tan(m_unk0x1d4 * 0.5f) * ((float) width / height)) * 2.0f;
	}
	else {
		m_unk0x1d0 = c_pi * m_fov * (1.0f / 180.0f);
		m_unk0x1d4 = atan(tan(m_unk0x1d0 * 0.5f) * ((float) height / width)) * 2.0f;
	}

	float halfX = m_unk0x1d0 * 0.5f;
	float halfY = m_unk0x1d4 * 0.5f;
	FUN_inline_CameraDisplay()->VTable0xb8(m_unk0x1c4);

	sMatrix33 unused;
	unused.FUN_004a4d30(&m_rot);

	int i;
	if (m_unk0x314) {
		float c = cos(halfX);
		m_unk0x1d8[0].m_normals[1] = sVec3C(c, 0.0f, sin(halfX));
		m_unk0x1d8[0].m_normals[2] = sVec3C(-c, 0.0f, sin(halfX));
		c = cos(halfY);
		m_unk0x1d8[0].m_normals[3] = sVec3C(0.0f, c, sin(halfY));
		m_unk0x1d8[0].m_normals[4] = sVec3C(0.0f, -c, sin(halfY));

		for (i = 1; i < 5; i++) {
			m_unk0x1d8[0].m_points[i] = sVec3C(0.0f, 0.0f, 0.0f);
		}
	}
	else {
		for (i = 1; i < 5; i++) {
			m_unk0x1d8[0].m_normals[i] = sVec3C(0.0f, 0.0f, 1.0f);
			m_unk0x1d8[0].m_points[i] = sVec3C(0.0f, 0.0f, m_near);
		}
	}

	sCameraFrustum* local = &m_unk0x1d8[0];
	local->m_normals[0] = sVec3C(0.0f, 0.0f, 1.0f);
	m_unk0x1d8[0].m_points[0] = sVec3C(0.0f, 0.0f, m_near);
	m_unk0x1d8[0].m_normals[5] = sVec3C(0.0f, 0.0f, -1.0f);
	m_unk0x1d8[0].m_points[5] = sVec3C(0.0f, 0.0f, m_far);

	sCameraFrustum* world = &m_unk0x270[0];
	world->m_normalsEnd = &world->m_normals[5];
	world->m_count = 5;

	sMatrix33 matrix;
	matrix.FUN_004a4d30(&m_rot);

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
	FUN_inline_CameraDisplay()->VTable0xb4(m_unk0x1c4, p_viewport);
	m_viewport = p_viewport;
}

// FUNCTION: LEGORACERS2 0x4ba870
void cCamera::StoreSubFrameState(int p_pos, int p_rot)
{
	const Quaternion* rot = (const Quaternion*) p_rot;
	Vector pos = *(const Vector*) p_pos;
	pos.m_x += m_unk0x330.m_x;
	pos.m_y += m_unk0x330.m_y;
	pos.m_z += m_unk0x330.m_z;

	sMatrix33 matrix;
	matrix.FUN_004a4d30(rot);
	m_rot = *rot;
	m_pos = pos;
	FUN_inline_Set(m_unk0x308, matrix.m_m[0][2], matrix.m_m[1][2], matrix.m_m[2][2]);
}

// FUNCTION: LEGORACERS2 0x4ba930
int cCamera::VTable0x20()
{
	if (m_unk0x180) {
		int result = 0;
		if (m_unk0x180->VTable0x44((int) this, (int) &result)) {
			return result;
		}

		cMobilePhysics* target = (cMobilePhysics*) m_unk0x180->m_unk0x54;
		if (target) {
			switch (VTable0x54()) {
			case 0:
				return LookFromObjectCentre(target);
			case 1:
				return FUN_004bab60(target);
			case 3:
				return FlyCamera();
			case 2:
				return CameraBackAbove(target);
			case 4: {
				cMobilePhysics* other = (cMobilePhysics*) m_unk0x184->m_unk0x54;
				return PointAtObjectFromHost(other, target);
			}
			}
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4ba9f0
void cCamera::FUN_004ba9f0()
{
	if (m_unk0x348) {
		m_unk0x348--;
		return;
	}

	Vector delta = cMobilePhysics::m_pos;
	delta -= m_unk0x5c;
	delta *= 1.0f / g_unk0x5790d4;
	m_unk0xc0 = delta;
}

// FUNCTION: LEGORACERS2 0x4baa90
int cCamera::LookFromObjectCentre(cMobilePhysics* p_target)
{
	Quaternion* other = VTable0x5c();
	Quaternion rot;

	if (other) {
		rot = *GetRot();
		rot.LinearInterpolatation(*other, rot, VTable0x60());
	}
	else {
		rot = *p_target->GetRot();
	}

	SetRot(&rot);
	SetPos(p_target->GetPos());
	return 1;
}

// FUNCTION: LEGORACERS2 0x4bab40
void cCamera::VTable0x68(float* p_back, float* p_up)
{
	*p_back = -4.0f;
	*p_up = 1.5f;
}

// FUNCTION: LEGORACERS2 0x4bab60
int cCamera::FUN_004bab60(cMobilePhysics* p_target)
{
	sMatrix33* matrix = p_target->GetMatrix();
	sVec3C dir(matrix->m_m[0][2], matrix->m_m[1][2], matrix->m_m[2][2]);
	sVec3C up(matrix->m_m[0][1], matrix->m_m[1][1], matrix->m_m[2][1]);

	float back;
	float height;
	VTable0x68(&back, &height);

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
void cCamera::VTable0x64(float* p_back, float* p_up)
{
	*p_back = -7.0f;
	*p_up = 2.5f;
}

// FUNCTION: LEGORACERS2 0x4bac80
int cCamera::CameraBackAbove(cMobilePhysics* p_target)
{
	sMatrix33* matrix = p_target->GetMatrix();
	sVec3C dir(matrix->m_m[0][2], matrix->m_m[1][2], matrix->m_m[2][2]);

	float back;
	float height;
	VTable0x64(&back, &height);

	sVec3C pos = FUN_inline_Mul(dir, back);
	// match-only: the original stores the 0 as an integer into a stack float and adds it to x and z unfolded
	// (a zero-filled value of unknown type); memset keeps it in memory.
	float zero;
	memset(&zero, 0, sizeof(zero));
	pos.m_x = zero + pos.m_x;
	pos.m_y += height;
	pos.m_z = zero + pos.m_z;
	FUN_inline_AddTo(pos, *p_target->GetPos());
	SetPos(&pos);

	Vector look = *p_target->GetPos();
	look.m_y += 0.8f;
	Quaternion rot = *GetRot();
	rot.CreateLineOfSightOri(look, *GetPos(), sVec3C(0.0f, 1.0f, 0.0f), 0);
	SetRot(&rot);
	return 1;
}

// FUNCTION: LEGORACERS2 0x4bade0
int cCamera::FlyCamera()
{
	sUnk0x448750 input;
	for (int i = 0; i < 2; i++) {
		input.SetAxis(i, 0);
	}

	input.m_unk0x00 = 0;
	input.m_buttons = 0;
	gpControlInterface->ReadController(this, (sControllerState*) &input, 0, 0);

	float yaw = input.m_dx * 0.00012303150f;
	float pitch = input.m_dy * 0.00012303150f;
	int forward = input.m_forward;
	int backward = input.m_back;

	sMatrix33* matrix = GetMatrix();
	sVec3C dir(matrix->m_m[0][2], matrix->m_m[1][2], matrix->m_m[2][2]);

	float speed = 0.0f;
	if (forward) {
		speed = 1.0f;
	}
	if (backward) {
		speed -= 1.0f;
	}

	if (speed != 0.0f) {
		m_unk0x320 += 0.002f;
	}
	else {
		m_unk0x320 = 0.0f;
	}

	speed *= m_unk0x320;

	Vector pos = *GetPos();
	pos.m_x += dir.m_x * speed;
	pos.m_y += dir.m_y * speed;
	pos.m_z += dir.m_z * speed;
	SetPos(&pos);

	m_unk0x324.m_y -= yaw;
	m_unk0x324.m_x += pitch;

	sMatrix33 euler;
	euler.RotAnglesToMatrix(m_unk0x324);
	sMatrix33 transposed;
	transposed.Transpose(euler);
	Quaternion rot;
	rot.FUN_004a55f0(transposed);
	SetRot(&rot);
	return 1;
}

// FUNCTION: LEGORACERS2 0x4baf90
int cCamera::PointAtObjectFromHost(cMobilePhysics* p_other, cMobilePhysics* p_target)
{
	Vector pos = *p_other->GetPos();
	((cMobilePhysics*) m_unk0x184->m_unk0x54)->GetPos();

	if (p_other != (cMobilePhysics*) this) {
		Vector offset = m_unk0x33c;
		sMatrix33 matrix;
		matrix.FUN_004a4d30(p_other->GetRot());
		offset.FUN_004a4e00(matrix);
		pos.m_x = pos.m_x + offset.m_x;
		pos.m_y += offset.m_y;
		pos.m_z += offset.m_z;
	}

	SetPos(&pos);

	Vector look = *p_target->GetPos();
	Quaternion rot = *GetRot();
	Quaternion current = *GetRot();
	rot.CreateLineOfSightOri(look, pos, sVec3C(0.0f, 1.0f, 0.0f), 0);
	float t = VTable0x58();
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

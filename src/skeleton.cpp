#include "speedconv.h"
#include "skeleton.h"
#include "descinit.h"
#include "unk5370a4.h"
#include "camera.h" // eCameraMode
#include "animmaster.h"
#include "file.h"
#include "memmanager.h"

#include <math.h>

#ifndef FUN_INLINE_QUAT4
#define FUN_INLINE_QUAT4 // also in sharedchars.h / unk447190.h
#endif

// A rotation from a vector part and w (file-local; 0x4c1f50 builds the identity with it): the vector
// part is copied as one Vector into the quaternion temporary, then w.

// Static initialisers: 0x4c1d80/0x4c1d90 (2 pi, from maths.h); 0x4c2d60/0x4c2d70 build the factory.
// 0x4c1ee0 is the constructor, called (not inlined) from the factory's create function 0x4c2d90.


// Defined further down, where the original has its initialiser 0x4c2d70: its name string follows the
// strings of the functions before it.

// GLOBAL: LEGORACERS2 0x54a620
cObjectFactory* pRegisterSkeleton = &g_skeletonFactory;

// FUNCTION: LEGORACERS2 0x4c1da0
int cSkeleton::UpdateObject(float p_time)
{
	if ((m_skeletonDisplayOff & 1) == 0) {
		return 0;
	}

	RefreshSkeletonForNewFrame();
	if (m_headLookAtEnabled == 1) {
		CalculateHeadPoint(p_time);
	}

	m_skeletonDisplayOff |= 2;
	if (m_pRenderSkin) {
		m_pRenderSkin->m_blendDirty = 1;
		m_skeletonDisplayOff |= 0x2000;
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4c1e10
void cSkeleton::SetSkeletonDisplayOff(int p_on)
{
	if (p_on) {
		GetControl().SetRenderSleep(1);
		m_skeletonDisplayOff |= 4;
	}
	else {
		GetControl().SetRenderSleep(0);
		m_skeletonDisplayOff &= ~4;
	}
}

// FUNCTION: LEGORACERS2 0x4c1e70
void cSkeleton::PreRenderFunc()
{
	unsigned int flags = (m_skeletonDisplayOff |= 0x4000);
	if ((flags & 0x2000) && (flags & 0x1000) && (flags & 4) != 1) {
		if (m_pRenderSkin) {
			if (!GetPlatformSpecificAccelerator()->SkeletalPreRender(m_pRenderSkin)) {
				m_pRenderSkin->ProcessBlendVertices();
				m_pRenderSkin->UpdateModel();
			}
		}
		m_skeletonDisplayOff &= ~0x2000;
	}
}

// FUNCTION: LEGORACERS2 0x4c1ee0
cSkeleton::cSkeleton(sInitSkeleton& p_desc)
	: cGeneralMobileFadable(9, &p_desc), m_pAnimMaster(0), m_bsb(p_desc.m_bsb)
{
	m_skeletonDisplayOff = 0;
}

// FUNCTION: LEGORACERS2 0x4c1f40
int cSkeleton::GetObjectSize()
{
	return sizeof(cSkeleton);
}

// PS2 cSkeleton::GetCameraMode (global): out of line, so it folds with cCar's into 0x4c8150 (car unit).
// FUNCTION: LEGORACERS2 0x4c8150 FOLDED
int cSkeleton::GetCameraMode()
{
	return tCameraModeBackAbove;
}

// FUNCTION: LEGORACERS2 0x4c1f50
void cSkeleton::InitialiseObject()
{
	cBone* bones;

	if (!GetControl().GetMemAlloced()) {
		cFile file(m_bsb.m_name, tFileRead, 0);
		int size = file.Size();
		sSkelFileHeader* header = (sSkelFileHeader*) cMemorySystem::GetMemorySys()->GetMemoryHigh(size, "skeleton buffer space");
		file.Read(header, size, 1);

		m_numBones = header->m_numBones;
		m_headBoneIndex = header->m_root;
		bones = new cBone[m_numBones];
		m_bones = bones;

		const short* entry = (const short*) ((char*) header + header->m_boneOffset);
		for (int i = m_numBones; i > 0; i--) {
			bones->Initialise((sInitBone*) entry, this);
			bones++;
			entry += 0x10;
		}

		m_pAnimMaster = new cAnimMaster(this, (unsigned char*) header);
		m_pAnimMaster->InitialiseObject();
		cObjectControl* flags = &m_pAnimMaster->GetControl();
		flags->SetNoAutoDelete(1);

		cMemorySystem::GetMemorySys()->FreeMemory(header);
	}

	cGeneralMobile::InitialiseObject();
	m_skeletonDisplayOff &= ~1;
	m_rootBoneOffset = Vector(0, 0, 0);
	m_velocity = Vector(0, 0, 0);
	RefreshSkeletonForNewFrame();

	m_pRenderSkin = m_pRenderObject->m_pModel->m_pRenderSkin;
	if (m_pRenderSkin) {
		m_pRenderSkin->m_pSkeleton = this;
		m_pRenderSkin->m_blendDirty = 1;
		m_skeletonDisplayOff |= 0x1000;
	}

	if (m_headBoneIndex > 0) {
		cBone* root = &m_bones[m_headBoneIndex];
		Matrix matrix;
		matrix = root->m_worldRot;
		Vector axis(matrix.m_m[0][0], matrix.m_m[1][0], matrix.m_m[2][0]);

		Quaternion parentInv = root->m_parent->m_worldRot;
		parentInv.V.m_x = -parentInv.V.m_x;
		parentInv.V.m_y = -parentInv.V.m_y;
		parentInv.V.m_z = -parentInv.V.m_z;
		Matrix parentMatrix;
		parentMatrix = parentInv;
		axis *= parentMatrix;

		m_headUp = axis;
		m_headBlendTime = 0.0f;
		m_headMaxViewCos = 0.0f;
		m_headLookAtEnabled = 0;
		m_unk0x1d0 = 0;
		m_headTarget = Vector(0, 0, 0);
		m_lastHeadRot = Quaternion(Vector(0, 0, 0), 1.0f);
	}
}

// FUNCTION: LEGORACERS2 0x4c2280
void cSkeleton::ShutDownObject()
{
	cGeneralMobile::ShutDownObject();
	m_pAnimMaster->ShutDownObject();
	delete m_pAnimMaster;
	delete m_bones;
}

// FUNCTION: LEGORACERS2 0x4c22c0
void cSkeleton::RefreshSkeletonForNewFrame()
{
	cBone* bones = m_bones;
	Vector offset = bones[0].m_offset;
	Quaternion rot = bones[0].m_rot;
	offset += m_rootBoneOffset;
	bones[0].m_worldRot = rot;
	bones[0].m_worldPos = offset;
	Vector pos = offset;

	int i = 1;
	if (m_numBones > i) {
		cBone* bone = bones;
		do {
			bone++;
			offset = bone->m_offset;
			if (bone->m_parentIndex != i - 1) {
				cBone* parent = &m_bones[bone->m_parentIndex];
				rot = parent->m_worldRot;
				pos = parent->m_worldPos;
			}
			Matrix matrix;
			matrix = rot;
			offset *= matrix;
			offset += pos;
			rot *= bone->m_rot;
			i++;
			bone->m_worldRot = rot;
			bone->m_worldPos = offset;
			pos = offset;
		} while (i < m_numBones);
	}
}

// FUNCTION: LEGORACERS2 0x4c24b0
void cSkeleton::SetExternalForce(Vector& p_vec)
{
	m_externalForce = p_vec;
	m_skeletonDisplayOff |= 0x20000;
}

// FUNCTION: LEGORACERS2 0x4c24e0
int cSkeleton::UpdatePhysics()
{
	if (!(m_skeletonDisplayOff & 0x400)) {
		if (m_skeletonDisplayOff & 0x40000) {
			m_skeletonDisplayOff &= ~0x40000;
			FUN_inline_GetForce() = Vector(0, 0, 0);
		}

		if (m_skeletonDisplayOff & 0x20000) {
			Vector sum = FUN_inline_GetForce();
			sum += m_externalForce;
			FUN_inline_GetForce() = sum;
			m_skeletonDisplayOff &= ~0x20000;
		}

		return cMobilePhysics::StandardUpdatePhysics();
	}

	if (!(m_skeletonDisplayOff & 0x10000)) {
		m_skeletonDisplayOff |= 0x10000;
		Vector* bodyPos = cObject::m_pPhysicsObject->GetPos();
		m_unk0x298 = *bodyPos;
		m_unk0x294 = 0;
	}

	cMobilePhysics* body = FUN_inline_MobileBody();
	Vector pos = *body->GetPos();
	Vector vel = m_velocity;
	Matrix matrix;
	matrix = *body->GetRot();
	vel *= matrix;
	float scale = cMobilePhysics::DeltaTime;
	vel *= scale;
	pos.m_x += vel.m_x;
	pos.m_y += vel.m_y;
	pos.m_z += vel.m_z;
	cObject::m_pPhysicsObject->SetPos(pos);
	return 1;
}

// FUNCTION: LEGORACERS2 0x4c26c0
int cSkeleton::PreparePhysics()
{
	if (!(m_skeletonDisplayOff & 0x400)) {
		return StandardPreparePhysics();
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4c26e0
void cSkeleton::HeadOverride(int p_enable)
{
	if (m_headBoneIndex >= 0) {
		if (p_enable) {
			Quaternion identity(Vector(0.0f, 0.0f, 0.0f), 1.0f);
			m_lastHeadRot = identity;
			m_headLookAtEnabled = 1;
			m_headBlendTime = 1.0f;
			return;
		}
		m_headLookAtEnabled = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4c2770
void cSkeleton::SetHeadMaxViewAngle(float p_angle)
{
	m_headMaxViewCos = (float) cos((g_pi * p_angle) * 0.0055555557f);
}

// FUNCTION: LEGORACERS2 0x4c2790
void cSkeleton::CalculateHeadPoint(float p_time)
{
	if (m_headBoneIndex < 0) {
		return;
	}

	cBone* root = &m_bones[m_headBoneIndex];
	cBone* parent = &m_bones[root->m_parentIndex];

	Vector target = m_headTarget;
	target -= *GetPos();

	Quaternion inv = *GetRot();
	inv.V.m_x = -inv.V.m_x;
	inv.V.m_y = -inv.V.m_y;
	inv.V.m_z = -inv.V.m_z;
	Matrix matrix;
	matrix = inv;
	target *= matrix;

	Quaternion result(Vector(0, 0, 0), 1.0f);

	Quaternion parentInv = parent->m_worldRot;
	parentInv.V.m_x = -parentInv.V.m_x;
	parentInv.V.m_y = -parentInv.V.m_y;
	parentInv.V.m_z = -parentInv.V.m_z;
	matrix = parentInv;
	target *= matrix;
	target.Normalise();

	result.CreateLineOfSightOri(target, Vector(0.0f, 0.0f, 0.0f), m_headUp, 1);

	Vector forward(0.0f, 0.0f, 1.0f);
	matrix = parentInv;
	forward *= matrix;

	float dot = target.Dot(forward);
	if (dot < m_headMaxViewCos) {
		if (m_unk0x1d0 & 1) {
			m_headBlendTime = 0.0f;
			m_unk0x1d0 &= ~1;
		}

		float blend = m_headBlendTime;
		if (blend < 1.0f) {
			Quaternion from = root->m_rot;
			Quaternion last = m_lastHeadRot;
			result.LinearInterpolatation(from, last, blend);
			m_headBlendTime = p_time + m_headBlendTime;
		}
		else {
			result = root->m_rot;
		}
	}
	else if (m_headBlendTime > 0.0f) {
		m_headBlendTime = m_headBlendTime - p_time;
		if (m_headBlendTime < 0.0f) {
			m_headBlendTime = 0.0f;
		}
		Quaternion last = m_lastHeadRot;
		Quaternion current = result;
		result.LinearInterpolatation(last, current, m_headBlendTime);
	}

	root->m_rot = result;
	root->CalcBonePos();
	m_lastHeadRot = result;
	m_unk0x1d4 = result;
}

// A matrix column as a vector, and back (file-local: the original copies the columns through vector temporaries).


// FUNCTION: LEGORACERS2 0x4c2b60
void cSkeleton::GetHeadPosAndOrient(Vector& p_pos, Quaternion& p_rot)
{

	Quaternion bodyRot = *GetRot();
	cBone* root = &m_bones[m_headBoneIndex];
	Quaternion boneRot = root->m_worldRot;
	Quaternion combined = bodyRot;
	combined *= boneRot;

	Vector offset = root->m_worldPos;
	Matrix matrix;
	matrix = bodyRot;
	offset *= matrix;
	Vector* pos = GetPos();
	offset.m_x += pos->m_x;
	offset.m_y += pos->m_y;
	offset.m_z += pos->m_z;

	Matrix headMatrix;
	headMatrix = combined;
	Vector column0(headMatrix.m_m[0][0], headMatrix.m_m[1][0], headMatrix.m_m[2][0]);
	Vector column1(headMatrix.m_m[0][1], headMatrix.m_m[1][1], headMatrix.m_m[2][1]);
	Vector column2(headMatrix.m_m[0][2], headMatrix.m_m[1][2], headMatrix.m_m[2][2]);
	column2 *= -1.0f;
	headMatrix.SetColumn(0, column1);
	headMatrix.SetColumn(1, column0);
	headMatrix.SetColumn(2, column2);
	Quaternion orientation;
	orientation = headMatrix;

	p_pos = offset;
	p_rot = headMatrix;
}

// GLOBAL: LEGORACERS2 0x67a3f8
cRegisterSkeleton g_skeletonFactory = cRegisterSkeleton("cSkeleton");


// Out of line and not annotated: the original's copy is folded into the shared function named in the comment
// (an inline body folds into a different shared group in our link).
// The shared empty constructor 0x409190.
// FUNCTION: LEGORACERS2 0x460680 FOLDED
cBone::cBone()
{
}

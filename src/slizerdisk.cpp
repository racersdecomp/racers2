#include "speedconv.h"
#include "gamestatics.h"
#include "slizerdisk.h"
#include "mathmacros.h"

#include "maths.h"
#include "descinit.h"
#include "aisupervisor.h"
#include "unk679e34.h"
#include "eventnames.h"
#include "effectsmanager.h"
#include "soundmanager.h"
#include "aicontroller.h"

#include <math.h>


// Unit 0x48b490 - 0x48da50: the slizer disk weapon and its sensor. The 2 pi initialiser is
// 0x48b490/0x48b4a0; every global initialiser below has its own jmp thunk (0x48b4b0, 0x48b4d0,
// ...). 0x48d9f0 - 0x48da40 are the compiler's this-adjusting thunks for the cMobilePhysics vtables.

// The two particle textures, loaded by InitialiseObject and released by ShutDownObject.
// The texture paths (0x548c78, 0x548c7c) are pointers to strings at 0x547a74 and 0x548c88.
// The unit's own names below are UNSURE-NAME (from behaviour).
// GLOBAL: LEGORACERS2 0x548c78
const char* g_slizerParticleTextureName = "game data\\common\\effects\\common\\textures\\star.tga";
// GLOBAL: LEGORACERS2 0x548c7c
const char* g_slizerTrailTextureName = "game data\\common\\effects\\common\\textures\\disc trail\\trail01.tga";
// GLOBAL: LEGORACERS2 0x548c80
int cWeaponSlizer::m_ParticleTextureIndex = -1;
// GLOBAL: LEGORACERS2 0x548c84
int cWeaponSlizer::m_PolygonTextureIndex = -1;

// GLOBAL: LEGORACERS2 0x533bb0
const float g_slizerSpinPeriod = 0.6f;
// GLOBAL: LEGORACERS2 0x533bd4
const float g_slizerMaxSpeed = 80.0f;
// GLOBAL: LEGORACERS2 0x533bd8
const float g_slizerMinSpeed = 70.0f;
// GLOBAL: LEGORACERS2 0x533bdc
const float g_slizerLifeTime = 5.0f;
// GLOBAL: LEGORACERS2 0x533bb4
const float g_slizerParticleSize = 0.0125f;
// GLOBAL: LEGORACERS2 0x533bb8
const float g_slizerParticleGrowRate = 0.8f;
// GLOBAL: LEGORACERS2 0x533bbc
const float g_slizerParticleFadeRate = 1.5f;
// GLOBAL: LEGORACERS2 0x533bc0
const float g_slizerTrailFadeRate = 1.0f;
// GLOBAL: LEGORACERS2 0x533bc4
const float g_slizerTrailWidenRate = -0.35f;
// 0x533bc8 (1.8f, the trail's half width) is a literal in UpdateTrail.
// GLOBAL: LEGORACERS2 0x533bcc
const float g_slizerHoverHeight = 1.2f;
// GLOBAL: LEGORACERS2 0x533be0
const float g_slizerMaxHoldTime = 1.0f;
// 0x533ca0 (0.81525f, upward drift of the spark) is a literal in UpdateTrail.
// GLOBAL: LEGORACERS2 0x533bd0
const float g_slizerSensorRayLength = 10.0f;

// Description of the disk object ("Weapon slizer", model "slizer disk.md2"), 0xf0 bytes; built by
// 0x48b540 (descinit.h). The same shape as the pickup descs except for the two placement floats.
// GLOBAL: LEGORACERS2 0x576490
sInitWeaponSlizer DefaultLWSlizerInit = sInitLegoWeapon(sInitGeneralMobile(sInitCObject(cObjectControl(1, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_emptyName)),
	sInitMobilePhysics(sPlacementDesc(Vector(0.0f, 0.0f, 0.0f), sDescQuat(Vector(0.0f, 0.0f, 0.0f), 1.0f),
		0.0f, 1.0f, 0), 1.0f, MatDiag(1.0f, 1.0f, 1.0f)),
	sFileName("game data\\common\\weapons\\slizer disk\\slizer disk.md2"), 0), "Weapon slizer");

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x576218
float g_slizerSpinRate = 1.0f / g_slizerSpinPeriod;

// GLOBAL: LEGORACERS2 0x576360
const Vector SLIZER_CARRIED_OFFSET(0.0f, 1.5f, 0.0f);

// An ARGB colour packed from its channels (the original stores it at start-up, 0x48b780, so it lives in
// .bss: built by a function call rather than a constant, D15).
inline unsigned int PackArgb(unsigned int p_a, unsigned int p_r, unsigned int p_g, unsigned int p_b)
{
	return (p_a << 24) | (p_r << 16) | (p_g << 8) | p_b;
}

// GLOBAL: LEGORACERS2 0x576220
unsigned int SLIZER_PARTICLE_COLOUR = PackArgb(0xff, 0xf0, 0xe0, 0x20);

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x576358
float g_slizerSpeedRange = g_slizerMaxSpeed - g_slizerMinSpeed;

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x57621c
float g_slizerRampTime = 0.8f * g_slizerLifeTime;

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x576488
float g_slizerRampRate = 1.0f / g_slizerRampTime;

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x576210
float g_slizerDragRate = g_slizerMaxSpeed * 30.0f;

// FUNCTION: LEGORACERS2 0x48b850
cWeaponSlizer::cWeaponSlizer(sInitWeaponSlizer* p_desc) : cWeapon(p_desc)
{
	m_Kind = tWeaponSlizerDisk;
}

// FUNCTION: LEGORACERS2 0x48b8d0
void cWeaponSlizer::InitialiseObject()
{
	if (!(GetControl().GetMemAlloced())) {
		if (cWeaponSlizer::m_ParticleTextureIndex == -1) {
			cWeaponSlizer::m_ParticleTextureIndex = gpRenderer->LoadTexture(g_slizerParticleTextureName, tMapTypeBase, -1, 1, 1);
		}
		if (cWeaponSlizer::m_PolygonTextureIndex == -1) {
			cWeaponSlizer::m_PolygonTextureIndex = gpRenderer->LoadTexture(g_slizerTrailTextureName, tMapTypeBase, -1, 1, 1);
		}
		LoadSounds();
		cWeaponSensor* sensor = new cWeaponSensor;
		m_pSensor = sensor;
		sensor->GetControl().SetNoAutoDelete(1);
	}
	cWeapon::InitialiseObject();
	m_pSensor->InitialiseObject();
	GetControl().SetRenderSleep(1);
	GetControl().SetUpdateSleep(1);
	GetControl().SetPhysicsSleep(1);
	GetControl().SetAIData(tAIDataWeapon);
	sSlizerVertex* vert = m_Polys;
	int handle = cWeaponSlizer::m_PolygonTextureIndex;
	int i;
	for (i = 0x40; i != 0; i--, vert++) {
		vert->m_Texture = handle;
		vert->m_Corners[0].m_U = 0.0f;
		vert->m_Corners[1].m_U = 1.0f;
		vert->m_Corners[2].m_U = 0.0f;
		vert->m_Corners[3].m_U = 1.0f;
		vert->m_Corners[0].m_V = 1.0f;
		vert->m_Corners[1].m_V = 1.0f;
		vert->m_Corners[2].m_V = 0.0f;
		vert->m_Corners[3].m_V = 0.0f;
		vert->m_Blend = 2;
	}
	for (i = 0; i < 0x30; i++) {
		m_Particles[i] = 0;
	}
	m_Launched = 0;
}

// FUNCTION: LEGORACERS2 0x48ba20
void cWeaponSlizer::ShutDownObject()
{
	m_pSensor->ShutDownObject();
	FreeSounds();
	FreeTrailParticles();
	if (cWeaponSlizer::m_ParticleTextureIndex != -1) {
		gpRenderer->UnloadTexture(cWeaponSlizer::m_ParticleTextureIndex, 1);
		cWeaponSlizer::m_ParticleTextureIndex = -1;
	}
	if (cWeaponSlizer::m_PolygonTextureIndex != -1) {
		gpRenderer->UnloadTexture(cWeaponSlizer::m_PolygonTextureIndex, 1);
		cWeaponSlizer::m_PolygonTextureIndex = -1;
	}
	cWeapon::ShutDownObject();
	if (m_pSensor) {
		delete m_pSensor;
	}
}

// FUNCTION: LEGORACERS2 0x48baa0
void cWeaponSlizer::ActivateWeapon(cLegoRacer* p_a)
{
	cWeapon::ActivateWeapon(p_a);
	cCollisionSystem::DisableCollisions((cCollisionObject*) GetCollisionObject());
	cCollisionSystem::DisableCollisions((cCollisionObject*) m_pSensor->GetCollisionObject());
	InitTrailParticles();
	InitTrailPolys();
}

// FUNCTION: LEGORACERS2 0x48bae0
void cWeaponSlizer::UseWeapon()
{
	m_State = tWeaponStateInUse;
	m_Time = 0.0f;
	m_SpinPhase = 0.0f;
	m_SpinAngle = 0.0f;
}


// Column p_c of a matrix (file-local inline; 0x48bb00).
// UNSURE-NAME file-local helper (writing it out at the site does not reproduce the code).
static inline void GetMatrixColumn(Vector& p_out, const Matrix* p_m, int p_c) // HELPER-FIT
{
	p_out.m_x = p_m->Get(p_c);
	p_out.m_y = p_m->Get(p_c + 3);
	p_out.m_z = p_m->Get(p_c + 6);
}

// FUNCTION: LEGORACERS2 0x48bb00
void cWeaponSlizer::Launch()
{
	Matrix* kartMat = m_pOwnerRacer->GetCurrentMobile()->GetMatrix();
	GetMatrixColumn(m_LaunchDir, kartMat, 2);
	GetMatrixColumn(m_Up, kartMat, 1);
	Vel = m_LaunchDir;
	float angle = GetLaunchRotation();
	if (angle != 0.0f) {
		RotVectorAroundAnAxis(m_LaunchDir, m_Up, angle, 0);
	}
	m_LaunchDir *= g_slizerDragRate * cMobilePhysics::DeltaTime;
	Vector* kartVel = &m_pOwnerRacer->GetCurrentMobile()->GetVel();
	*kartVel *= Mass;
	P = *kartVel;
	P += m_LaunchDir;
	Vel = P;
	m_TargetVel = P;
	Pos = *m_pOwnerRacer->GetPosition();
	Vector offset = SLIZER_CARRIED_OFFSET;
	Matrix ownerMat;
	ownerMat = *m_pOwnerRacer->GetOrientation();
	offset *= ownerMat;
	Pos += offset;
	SetRot(*m_pOwnerRacer->GetOrientation());
	m_TargetUp = m_Up;
	GetControl().SetRenderSleep(0);
	GetControl().SetPhysicsSleep(0);
	cObjectControl& sensorFlags = m_pSensor->GetControl(); // UNSURE-REF: reference local reproduces original order; author intent unverified
	sensorFlags.SetPhysicsSleep(0);
	m_Launched = 1;
	m_State = tWeaponStateReleased;
	cCollisionSystem::EnableCollisions(GetCollisionObject());
	cCollisionSystem::EnableCollisions(m_pSensor->cMobilePhysics::GetCollisionObject());
	int& group = PhysicsGroup; // UNSURE-REF: reference local reproduces original order; author intent unverified
	group = m_pOwnerRacer->m_PhysicsGroup;
	m_pSensor->PhysicsGroup = m_pOwnerRacer->m_PhysicsGroup;
	Vector next = Pos;
	next.AddScaled(Vel, cMobilePhysics::DeltaTime);
	m_pSensor->SetSensorPosition(next, m_Up, Vel);
	m_BounceCount = 0;
	m_Time = 0.0f;
	m_Speed = g_slizerMaxSpeed;
	m_pFireSound->StartSound();
	m_pFlySound->StartSound();
}

// Fifteen angle constants built by 0x48be10; nothing reads them. The factors are float literals
// (pooled; both -0.25 factors are the constant at 0x52f7a4). The two diagonal angles are one and three
// quarter-pi steps, (pi * n) * k: the parentheses stop n * k folding.
struct sSlizerAngles {
	sSlizerAngles()
	{
		m_f[2] = 0.0f;
		m_f[3] = 0.0f;
		m_f[6] = 0.0f;
		m_f[10] = 0.0f;
		m_f[11] = 0.0f;
		m_f[12] = 0.0f;
		m_f[0] = g_pi * -0.5f;
		m_f[13] = 0.0f;
		m_f[14] = 0.0f;
		m_f[1] = g_pi * 0.5f;
		m_f[4] = (g_pi * 1.0f) * -0.25f; // UNSURE: * 1.0f mirrors m_f[8]'s * 3.0f
		m_f[5] = 0.25f * g_pi;
		m_f[7] = -g_pi;
		m_f[8] = (g_pi * 3.0f) * -0.25f;
		m_f[9] = m_f[8];
	}
	float m_f[15];
};

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x57669c
sSlizerAngles g_slizerAngles;

// FUNCTION: LEGORACERS2 0x48bee0
float cWeaponSlizer::GetLaunchRotation()
{
	if (m_pOwnerRacer->GetControlData(1)->m_Buttons[1] & 0x40) {
		return -g_pi;
	}
	return 0.0f;
}


// FUNCTION: LEGORACERS2 0x48bf10
void cWeaponSlizer::DeactivateWeapon()
{
	Vector* ownerPos = m_pOwnerRacer->GetPosition();
	Vector* pos = GetPos();
	if (pos->DistanceSquared(*ownerPos) < 1000000.0f) {
		Vector* at = &FUN_inline_MobileBody()->Pos;
		gTheGameManager.pEffectsManager->m_pExplosionManager->InitiateFireball(*at, 1.0f);
		cBGRA colour;
		colour.Blue = 0x40;
		colour.Green = 0x40;
		colour.Red = 0xff;
		colour.Alpha = 0;
		gTheGameManager.pEffectsManager->m_pExplosionManager->InitiateHotFragments(*at, 1.5f, 3.0f, 0x100, colour, 1.0f);
		m_pExplodeSound->StartSound();
	}
	GetControl().SetRenderSleep(1);
	GetControl().SetPhysicsSleep(1);
	cObjectControl& sensorFlags = m_pSensor->GetControl(); // UNSURE-REF: reference local reproduces original order; author intent unverified
	sensorFlags.SetPhysicsSleep(1);
	cCollisionSystem::DisableCollisions((cCollisionObject*) GetCollisionObject());
	cCollisionSystem::DisableCollisions((cCollisionObject*) m_pSensor->GetCollisionObject());
	cWeapon::DeactivateWeapon();
	FreeTrailParticles();
	m_pFlySound->StopSound();
}


// FUNCTION: LEGORACERS2 0x48c060
int cWeaponSlizer::UpdateObject(float p_time)
{
	int result = cWeapon::UpdateObject(p_time);
	switch (m_State) {
	case tWeaponStateInUse:
		m_Time = p_time + m_Time;
		if (!(m_pOwnerRacer->GetControlData(0)->m_Buttons[1] & 8) || m_Time > g_slizerMaxHoldTime) {
			Launch();
		}
		return 1;
	case tWeaponStateReleased:
		m_SpinPhase = p_time + m_SpinPhase;
		if (m_SpinPhase > g_slizerSpinPeriod) {
			m_SpinPhase = m_SpinPhase - g_slizerSpinPeriod;
		}
		m_SpinAngle = (g_slizerSpinRate * g_pi * m_SpinPhase) * 2.0f;
		Vector* dir = &m_Up;
		m_Up.m_x = MADD((m_TargetUp.m_x - m_Up.m_x) * p_time, 10.0f, m_Up.m_x);
		m_Up.m_y = MADD((m_TargetUp.m_y - m_Up.m_y) * p_time, 10.0f, m_Up.m_y);
		m_Up.m_z = MADD((m_TargetUp.m_z - m_Up.m_z) * p_time, 10.0f, m_Up.m_z);
		dir->Normalise();
		float s = (float) sin(m_SpinAngle);
		float c = (float) cos(m_SpinAngle);
		Vector w;
		w.m_z = -(s * dir->m_y);
		w.m_x = c * dir->m_y;
		w.m_y = (s * dir->m_z) - (c * dir->m_x);
		w.Normalise();
		Matrix mat;
		Vector side;
		side.Cross(w, *dir);
		mat.SetColumn(0, w);
		mat.SetColumn(1, *dir);
		mat.SetColumn(2, side);
		Quaternion rot;
		rot = mat;
		SetRot(rot);
		UpdateTrail(p_time);
		m_Time = p_time + m_Time;
		if (m_Time > g_slizerLifeTime) {
			DeactivateWeapon();
		}
		cGeneralMobile* kart = m_pOwnerRacer->GetCurrentMobile();
		Vector* kartPos = kart->GetPos();
		Vector* pos = GetPos();
		Vector d = *pos;
		d -= *kartPos;
		float distSq = d.GetLengthSquared();
		if (distSq > 1000000.0f) {
			DeactivateWeapon();
		}
		float t = m_Time < g_slizerRampTime ? m_Time : g_slizerRampTime;
		m_Speed = g_slizerMaxSpeed - (g_slizerRampRate * g_slizerSpeedRange) * t;
		return 1;
	}
	return result;
}

// FUNCTION: LEGORACERS2 0x48c340
void cWeaponSlizer::Render()
{
	cObject::Render();
	cParticle** slot = m_Particles;
	int i;
	for (i = 0x30; i != 0; i--, slot++) {
		cParticle* node = *slot;
		if (node && node->m_userInts[3]) {
			int key = gpRenderer->GetZOrder(&node->GetPosition());
			gpRenderer->Caches[0]->Add(tParticle, 0, node, key);
		}
	}
	sSlizerVertex* vert = m_Polys;
	sSlizerTrail* trail = m_Trail;
	for (i = 0; i < 0x40; i++, vert++, trail++) {
		sSlizerVecPair* pair = vert->m_Corners;
		if (trail->m_Life > 0.0f) {
			unsigned char alpha = (unsigned char) (int) (trail->m_Life * 255.0f);
			unsigned char bytes[4];
			bytes[0] = alpha;
			bytes[1] = alpha;
			bytes[2] = alpha;
			bytes[3] = alpha;
			unsigned int colour = *(unsigned int*) bytes;
			pair[0].m_Pos = trail->m_Left;
			pair[1].m_Pos = trail->m_Right;
			pair[0].m_Colour = colour;
			pair[1].m_Colour = colour;
			int prevIndex = i != 0 ? i - 1 : 0x3f;
			sSlizerTrail* prev = &m_Trail[prevIndex];
			if (prev->m_Life == 0.0f || prevIndex == m_TrailHead) {
				pair[2].m_Pos = trail->m_Left;
				pair[3].m_Pos = trail->m_Right;
				pair[2].m_Colour = colour;
				pair[3].m_Colour = colour;
			} else {
				unsigned char c2 = (unsigned char) (int) (trail->m_Life * 255.0f);
				unsigned char bytes2[4];
				bytes2[0] = c2;
				bytes2[1] = c2;
				bytes2[2] = c2;
				bytes2[3] = c2;
				unsigned int colour2 = *(unsigned int*) bytes2;
				pair[2].m_Pos = prev->m_Left;
				pair[3].m_Pos = prev->m_Right;
				pair[2].m_Colour = colour2;
				pair[3].m_Colour = colour2;
			}
			int key = gpRenderer->GetZOrder(&pair[0].m_Pos);
			gpRenderer->Caches[0]->Add(tPolygon, 0, vert, key);
		}
	}
}

// FUNCTION: LEGORACERS2 0x48c540
int cWeaponSlizer::PreparePhysics()
{
	if (m_State == tWeaponStateReleased) {
		T = Vector(0.0f, 0.0f, 0.0f);
		w = Vector(0.0f, 0.0f, 0.0f);
		L = Vector(0.0f, 0.0f, 0.0f);
		F = Vector(0.0f, 0.0f, 0.0f);
		cCollisionInfo contact;
		if (m_pSensor->GetSensorInfo(&contact)) {
			m_TargetUp = contact.m_Normal;
			float depth = contact.m_Depth - g_slizerHoverHeight;
			Vector bodyPos = *m_pSensor->GetPos();
			float push = -depth;
			bodyPos.AddScaled(m_pSensor->m_SweepDir, push);
			bodyPos -= Pos;
			bodyPos.Normalise();
			// The scale is assigned inside its first use: c2 keeps the assignment'push value on the FPU stack
			// (`fld [m]; fld st(0); fmul [bodyPos.x]`) instead of reading the local back (res1, x87 rule FP-A1).
			m_TargetVel.m_x = bodyPos.m_x * (push = m_Speed);
			m_TargetVel.m_y = bodyPos.m_y * push;
			m_TargetVel.m_z = bodyPos.m_z * push;
			return 1;
		}
		m_TargetVel = Vel;
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x48c740
int cWeaponSlizer::UpdatePhysics()
{
	if (m_State == tWeaponStateReleased) {
		Vector diff = m_TargetVel;
		diff -= Vel;
		Vel.AddScaled(diff, cMobilePhysics::DeltaTime * 10.0f);
		Pos.AddScaled(Vel, cMobilePhysics::DeltaTime);
		P = Vel;
		Vector next = Pos;
		next.AddScaled(Vel, cMobilePhysics::DeltaTime);
		m_pSensor->SetSensorPosition(next, m_Up, Vel);
		return 1;
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x48c880
void cWeaponSlizer::CollisionCallBack(cCollisionInfo* contact, cPhysicsCollInfo& p_phys)
{
	if (m_State == tWeaponStateReleased) {
		cObject* other = contact->m_Objects[0]->pOwner;
		if (other == this) {
			other = contact->m_Objects[1]->pOwner;
		}
		other->ProcessMessage(g_hitBySlizer, this);
	}
	if (m_State == tWeaponStateReleased) {
		if (++m_BounceCount == 0x32) {
			DeactivateWeapon();
		} else {
			m_pBounceSound->StartSound();
		}
	}
}

// FUNCTION: LEGORACERS2 0x48c8f0
int cWeaponSlizer::PreventCollisionImpulse(cCollisionInfo* p_contact)
{
	return m_State != tWeaponStateReleased;
}

// FUNCTION: LEGORACERS2 0x48c910
void cWeaponSlizer::InitTrailParticles()
{
	cTextureRect tex(cWeaponSlizer::m_ParticleTextureIndex, cTextureUV(0.0f, 1.0f), cTextureUV(1.0f, 0.0f));
	cParticle** slot = m_Particles;
	for (int i = 0x30; i != 0; i--) {
		cParticle* node = gParticleManager.GetParticle();
		if (node) {
			node->ColourStore = cBGRA(SLIZER_PARTICLE_COLOUR);
			node->Transparency = tAdditiveColour;
			node->FUN_inline_SetSize(g_slizerParticleSize, g_slizerParticleSize);
			node->Texture = tex;
			node->m_userInts[3] = 0;
			node->UserFloats[1] = 1.0f;
		}
		*slot = node;
		slot++;
	}
	m_ParticleIndex = 0;
}

// FUNCTION: LEGORACERS2 0x48c9f0
void cWeaponSlizer::InitTrailPolys()
{
	for (int i = 0; i < 0x40; i++) {
		m_Trail[i].m_Life = 0;
	}
	m_TrailHead = 0;
}

// FUNCTION: LEGORACERS2 0x48ca20
void cWeaponSlizer::FreeTrailParticles()
{
	for (int i = 0; i < 0x30; i++) {
		gParticleManager.FreeParticle(m_Particles[i]);
		m_Particles[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x48ca50
void cWeaponSlizer::UpdateTrail(float p_time)
{
	m_TrailHead = (m_TrailHead + 1) % 0x40;
	sSlizerTrail* trail = &m_Trail[m_TrailHead];
	m_ParticleIndex++;
	cParticle* node = m_Particles[m_ParticleIndex % 0x30];
	Matrix mat;
	mat = Rot;
	Vector up;
	up.Set(mat.m[0][1], mat.m[1][1], mat.m[2][1]);
	if (node) {
		Vector fwd;
		fwd.Set(mat.m[0][2], mat.m[1][2], mat.m[2][2]);
		Vector pos = Pos;
		node->m_userInts[3] = 1;
		pos.m_y -= 0.5f;
		pos += fwd;
		node->GetPosition() = pos;
		fwd.m_y += 0.81525f;
		node->GetVelocity() = fwd;
		node->UserFloats[0] = g_slizerParticleSize;
		node->UserFloats[1] = 1.0f;
	}
	Vector side;
	side.m_z = up.m_x * Vel.m_y - up.m_y * Vel.m_x;
	side.m_x = up.m_y * Vel.m_z - up.m_z * Vel.m_y;
	side.m_y = up.m_z * Vel.m_x - up.m_x * Vel.m_z;
	side.Normalise();
	side *= 1.8f;
	trail->m_Pos = Pos;
	trail->m_Side = side;
	trail->m_Width = 1.0f;
	trail->m_Life = 1.0f;
	int i;
	for (i = 0; i < 0x30; i++) {
		node = m_Particles[i];
		if (node) {
			node->UserFloats[1] = node->UserFloats[1] - g_slizerParticleFadeRate * p_time;
			if (node->UserFloats[1] < 0.0f) {
				node->UserFloats[1] = 0.0f;
			}
			float fade = node->UserFloats[1];
			cBGRA colour(SLIZER_PARTICLE_COLOUR);
			colour *= fade;
			node->Colour = colour;
			float size = g_slizerParticleGrowRate * p_time + node->UserFloats[0];
			node->UserFloats[0] = size;
			node->XSize = size;
			// copied as an integer (a float assignment does not give the same code)
			*(int*) &node->YSize = *(int*) &size;
			float step = p_time * 4.0f;
			Vector move = node->GetVelocity();
			move *= step;
			node->GetPosition().m_x = move.m_x + node->GetPosition().m_x;
			node->GetPosition().m_y = move.m_y + node->GetPosition().m_y;
			node->GetPosition().m_z = move.m_z + node->GetPosition().m_z;
			node->Angle = FloatToInt((256.0f / (g_pi + g_pi)) * (m_SpinAngle * 0.2f)) & 0xff;
		}
	}
	sSlizerTrail* t = m_Trail;
	for (i = 0; i < 0x40; i++, t++) {
		t->m_Life = t->m_Life - g_slizerTrailFadeRate * p_time;
		if (t->m_Life < 0.0f) {
			t->m_Life = 0.0f;
		} else {
			t->m_Width = t->m_Width - g_slizerTrailWidenRate * p_time;
			if (t->m_Width < 0.0f) {
				t->m_Width = 0.0f;
			}
			Vector offset = t->m_Side;
			float width = t->m_Width;
			offset *= width;
			t->m_Left = t->m_Pos;
			t->m_Left -= offset;
			t->m_Right = t->m_Pos;
			t->m_Right.m_x = offset.m_x + t->m_Right.m_x;
			t->m_Right.m_y = offset.m_y + t->m_Right.m_y;
			t->m_Right.m_z = offset.m_z + t->m_Right.m_z;
		}
	}
}

// The weapon sound descriptions: the original constructs the arguments right to left (owner name, file, name)
// and copies them in member order.

// GLOBAL: LEGORACERS2 0x576228
sInitSoundEffect FlyInit = sInitSoundEffect("SL_FLY", "game data\\sounds\\weapons\\loops\\slfly.vag", "noname");

// GLOBAL: LEGORACERS2 0x576370
sInitSoundEffect BounceInit = sInitSoundEffect("SL_BOUNCE", "game data\\sounds\\weapons\\slbounce.vag", "noname");

// GLOBAL: LEGORACERS2 0x5760f8
sInitSoundEffect FireInit = sInitSoundEffect("SL_FIRE", "game data\\sounds\\weapons\\slfire.vag", "noname");

// GLOBAL: LEGORACERS2 0x576580
sInitSoundEffect ExplodeInit = sInitSoundEffect("SL_EXPLODE", "game data\\sounds\\weapons\\slhit.vag", "noname");

// FUNCTION: LEGORACERS2 0x48d310
void cWeaponSlizer::LoadSounds()
{
	cPS2SoundInterface* sm = cSoundInterface::GetSoundSystem(1);
	sm->SfxAddSound(&FlyInit, this, 0);
	sm->SfxAddSound(&BounceInit, this, 0);
	sm->SfxAddSound(&FireInit, this, 0);
	sm->SfxAddSound(&ExplodeInit, this, 0);
	m_pFlySound = sm->SfxGetSound(this, &String24("SL_FLY"));
	m_pBounceSound = sm->SfxGetSound(this, &String24("SL_BOUNCE"));
	m_pFireSound = sm->SfxGetSound(this, &String24("SL_FIRE"));
	m_pExplodeSound = sm->SfxGetSound(this, &String24("SL_EXPLODE"));
}

// FUNCTION: LEGORACERS2 0x48d3e0
void cWeaponSlizer::FreeSounds()
{
	cSoundInterface::GetSoundSystem(1)->SfxRemoveAllFromObj(this);
}

// Description of the sensor object ("disk sensor.md2"), built by 0x48d410: a mobile description stored
// straight into the global (descinit.h), plain sFileName model (built after the names), no name override.
// GLOBAL: LEGORACERS2 0x576000
sInitGeneralMobile DefaultSensorInit = sInitGeneralMobile(sInitCObject(cObjectControl(1, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_emptyName)),
	sInitMobilePhysics(sPlacementDesc(Vector(0.0f, 0.0f, 0.0f), sDescQuat(Vector(0.0f, 0.0f, 0.0f), 1.0f),
		0.5f, 0.5f, 0), 1.0f, MatDiag(1.0f, 1.0f, 1.0f)),
	sFileName("game data\\common\\weapons\\slizer disk\\disk sensor.md2"), 0, 0, 0);

// FUNCTION: LEGORACERS2 0x48d590
cWeaponSensor::cWeaponSensor() : cGeneralMobile(11, &DefaultSensorInit)
{
}

// SYNTHETIC: LEGORACERS2 0x48d5c0
// cWeaponSensor::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x48d5e0 (the scalar deleting destructor 0x48d5c0 is generated)
cWeaponSensor::~cWeaponSensor()
{
}

// FUNCTION: LEGORACERS2 0x48d600
void cWeaponSensor::InitialiseObject()
{
	cGeneralMobile::InitialiseObject();
	GetControl().SetPhysicsSleep(1);
	GetControl().SetRenderSleep(1);
	GetControl().SetUpdateSleep(1);
	cCollisionSystem::DisableCollisions((cCollisionObject*) GetCollisionObject());
	Vector up(0.0f, -1.0f, 0.0f);
	Vector zero(0.0f, 0.0f, 0.0f);
	((cCollisionObject*) GetCollisionObject())->SetupAsRay(zero, up, g_slizerSensorRayLength);
	GetControl().SetAIData(tAIDataIgnored);
}

// the original shares one thunk (0x451be0) with cThePits and cLegoWeapon
// FUNCTION: LEGORACERS2 0x451be0 FOLDED
void cWeaponSensor::ShutDownObject()
{
	cGeneralMobile::ShutDownObject();
}

// FUNCTION: LEGORACERS2 0x48d6c0
int cWeaponSensor::PreventCollisionImpulse(cCollisionInfo* p_contact)
{
	if (p_contact->m_Objects[0]->pOwner == this) {
		cGeneralMobile* other = (cGeneralMobile*) p_contact->m_Objects[1]->pOwner;
		if (!other->pPhysicsObject->IsMobile(0)) {
			if (other->PreventCollisionImpulse(p_contact) != 1) {
				m_HitCount++;
				Vector dir = p_contact->m_PointA;
				Quaternion inv;
				inv = Rot;
				inv.SetConjugate(Rot);
				Matrix rot;
				rot = inv;
				dir *= rot;
				float dist = AbsBits(dir.m_y);
				if (m_HitDistance > dist) {
					m_HitDistance = dist;
					Vector* n = &m_HitNormal;
					*n = p_contact->m_Normal;
					if ((m_SweepDir.m_z * n->m_z) + (m_SweepDir.m_y * n->m_y) + (m_SweepDir.m_x * n->m_x) < 0.0f) {
						*n *= (-1.0f);
					}
				}
			}
		}
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x48d830
void cWeaponSensor::Reset()
{
	m_HitNormal = Vector(0.0f, 0.0f, 0.0f);
	m_HitDistance = 3.4028235e38f;
	m_HitCount = 0;
}

// FUNCTION: LEGORACERS2 0x48d880
int cWeaponSensor::GetSensorInfo(cCollisionInfo* p_out)
{
	if (m_HitCount) {
		p_out->m_Normal = m_HitNormal;
		p_out->m_Depth = m_HitDistance;
		return 1;
	}
	return 0;
}

// Dot product as a macro: the PS2 link map has no Vector dot inline in any translation unit (only GetLength /
// GetLengthSquared), so dot products were written out or done through a macro. The extra outer parentheses change the
// x87 scheduling here (DOUBLE-PAREN).
#define VDOT(a, b) (((a).m_x * (b).m_x) + ((a).m_y * (b).m_y) + ((a).m_z * (b).m_z))

// FUNCTION: LEGORACERS2 0x48d8d0
void cWeaponSensor::SetSensorPosition(const Vector& p_pos, const Vector& p_dir, const Vector& p_vel)
{
	Vector up(0.0f, 1.0f, 0.0f);
	Vector side;
	side.Cross(p_vel, up); // vel x up: the pooled 0.0 the original subtracts (X14 / L3n)
	side.Normalise();
	float facing = VDOT(p_dir, side); // PS2 operand order
	m_SweepDir = p_dir;
	Vector drift;
	drift.SetScaled(side, facing);
	m_SweepDir -= drift;
	m_SweepDir.Normalise();
	Pos = p_pos;
	Pos.AddScaled(m_SweepDir, 2.0f); // the file's add-scaled (PS2: scalar first)
	Rot.CreateReorientationQuat(up, m_SweepDir);
	Reset();
}


// FUNCTION: LEGORACERS2 0x473140 FOLDED
int cWeaponSensor::UpdatePhysics()
{
	return 0;
}

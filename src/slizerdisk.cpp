#include "speedconv.h"
#include "gamestatics.h"
#include "slizerdisk.h"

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
	m_unk0x180 = tWeaponSlizerDisk;
}

// FUNCTION: LEGORACERS2 0x48b8d0
void cWeaponSlizer::InitialiseObject()
{
	if (!(GetControl().GetMemAlloced())) {
		if (cWeaponSlizer::m_ParticleTextureIndex == -1) {
			cWeaponSlizer::m_ParticleTextureIndex = gpRenderer->LoadTexture(g_slizerParticleTextureName, 0, -1, 1, 1);
		}
		if (cWeaponSlizer::m_PolygonTextureIndex == -1) {
			cWeaponSlizer::m_PolygonTextureIndex = gpRenderer->LoadTexture(g_slizerTrailTextureName, 0, -1, 1, 1);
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
	GetControl().SetAIData(4);
	sSlizerVertex* vert = m_polys;
	int handle = cWeaponSlizer::m_PolygonTextureIndex;
	int i;
	for (i = 0x40; i != 0; i--, vert++) {
		vert->m_texture = handle;
		vert->m_corners[0].m_u = 0.0f;
		vert->m_corners[1].m_u = 1.0f;
		vert->m_corners[2].m_u = 0.0f;
		vert->m_corners[3].m_u = 1.0f;
		vert->m_corners[0].m_v = 1.0f;
		vert->m_corners[1].m_v = 1.0f;
		vert->m_corners[2].m_v = 0.0f;
		vert->m_corners[3].m_v = 0.0f;
		vert->m_unk0x04 = 2;
	}
	for (i = 0; i < 0x30; i++) {
		m_particles[i] = 0;
	}
	m_launched = 0;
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
	m_state = tWeaponStateInUse;
	m_time = 0.0f;
	m_spinPhase = 0.0f;
	m_spinAngle = 0.0f;
}


// Column p_c of a matrix (file-local inline; 0x48bb00).
// UNSURE-NAME file-local helper (R2, restored from history: writing it out at the site does not reproduce it).
static inline void GetMatrixColumn(Vector& p_out, const Matrix* p_m, int p_c) // HELPER-FIT
{
	p_out.m_x = p_m->Get(p_c);
	p_out.m_y = p_m->Get(p_c + 3);
	p_out.m_z = p_m->Get(p_c + 6);
}

// FUNCTION: LEGORACERS2 0x48bb00
void cWeaponSlizer::Launch()
{
	Matrix* kartMat = m_unk0x190->GetCurrentMobile()->GetMatrix();
	GetMatrixColumn(m_launchDir, kartMat, 2);
	GetMatrixColumn(m_up, kartMat, 1);
	m_vel = m_launchDir;
	float angle = GetLaunchRotation();
	if (angle != 0.0f) {
		RotVectorAroundAnAxis(m_launchDir, m_up, angle, 0);
	}
	m_launchDir *= g_slizerDragRate * cMobilePhysics::DeltaTime;
	Vector* kartVel = &m_unk0x190->GetCurrentMobile()->GetVel();
	*kartVel *= m_mass;
	m_p = *kartVel;
	m_p += m_launchDir;
	m_vel = m_p;
	m_targetVel = m_p;
	m_pos = *m_unk0x190->GetPosition();
	Vector offset = SLIZER_CARRIED_OFFSET;
	Matrix ownerMat;
	ownerMat = *m_unk0x190->GetOrientation();
	offset *= ownerMat;
	m_pos += offset;
	SetRot(*m_unk0x190->GetOrientation());
	m_targetUp = m_up;
	GetControl().SetRenderSleep(0);
	GetControl().SetPhysicsSleep(0);
	cObjectControl& sensorFlags = m_pSensor->GetControl(); // UNSURE-REF: reference local reproduces original order; author intent unverified
	sensorFlags.SetPhysicsSleep(0);
	m_launched = 1;
	m_state = tWeaponStateReleased;
	cCollisionSystem::EnableCollisions(GetCollisionObject());
	cCollisionSystem::EnableCollisions(m_pSensor->cMobilePhysics::GetCollisionObject());
	int& group = m_physicsGroup; // UNSURE-REF: reference local reproduces original order; author intent unverified
	group = m_unk0x190->m_unk0x60;
	m_pSensor->m_physicsGroup = m_unk0x190->m_unk0x60;
	Vector next = m_pos;
	next.AddScaled(m_vel, cMobilePhysics::DeltaTime);
	m_pSensor->SetSensorPosition(next, m_up, m_vel);
	m_bounceCount = 0;
	m_time = 0.0f;
	m_speed = g_slizerMaxSpeed;
	m_pFireSound->StartSound();
	m_pFlySound->StartSound();
}

// Fifteen angle constants built by 0x48be10; nothing reads them. The factors are float literals
// (pooled constants, X2). The original loads both -0.25 factors from 0x52f7a4 (racemanager.cpp's
// constant): the two diagonal angles are one and three quarter-pi steps, (pi * n) * k (a literal k
// there would fold n * k; the parenthesised n also gives the load order for n = 1).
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
	if (m_unk0x190->GetControlData(1)->m_flags & 0x40) {
		return -g_pi;
	}
	return 0.0f;
}


// FUNCTION: LEGORACERS2 0x48bf10
void cWeaponSlizer::DeactivateWeapon()
{
	Vector* ownerPos = m_unk0x190->GetPosition();
	Vector* pos = GetPos();
	if (pos->DistanceSquared(*ownerPos) < 1000000.0f) {
		Vector* at = &FUN_inline_MobileBody()->m_pos;
		gTheGameManager.m_pEffectsManager->m_pExplosionManager->InitiateFireball(*at, 1.0f);
		cBGRA colour;
		colour.m_blue = 0x40;
		colour.m_green = 0x40;
		colour.m_red = 0xff;
		colour.m_alpha = 0;
		gTheGameManager.m_pEffectsManager->m_pExplosionManager->InitiateHotFragments(*at, 1.5f, 3.0f, 0x100, colour, 1.0f);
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
	switch (m_state) {
	case tWeaponStateInUse:
		m_time = p_time + m_time;
		if (!(m_unk0x190->GetControlData(0)->m_flags & 8) || m_time > g_slizerMaxHoldTime) {
			Launch();
		}
		return 1;
	case tWeaponStateReleased:
		m_spinPhase = p_time + m_spinPhase;
		if (m_spinPhase > g_slizerSpinPeriod) {
			m_spinPhase = m_spinPhase - g_slizerSpinPeriod;
		}
		m_spinAngle = (g_slizerSpinRate * g_pi * m_spinPhase) * 2.0f;
		Vector* dir = &m_up;
		m_up.m_x = (((m_targetUp.m_x - m_up.m_x) * p_time) * 1e+01f) + m_up.m_x;
		m_up.m_y = (((m_targetUp.m_y - m_up.m_y) * p_time) * 1e+01f) + m_up.m_y;
		m_up.m_z = (((m_targetUp.m_z - m_up.m_z) * p_time) * 1e+01f) + m_up.m_z;
		dir->Normalise();
		float s = (float) sin(m_spinAngle);
		float c = (float) cos(m_spinAngle);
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
		m_time = p_time + m_time;
		if (m_time > g_slizerLifeTime) {
			DeactivateWeapon();
		}
		cGeneralMobile* kart = m_unk0x190->GetCurrentMobile();
		Vector* kartPos = kart->GetPos();
		Vector* pos = GetPos();
		Vector d = *pos;
		d -= *kartPos;
		float distSq = d.GetLengthSquared();
		if (distSq > 1000000.0f) {
			DeactivateWeapon();
		}
		float t = m_time < g_slizerRampTime ? m_time : g_slizerRampTime;
		m_speed = g_slizerMaxSpeed - (g_slizerRampRate * g_slizerSpeedRange) * t;
		return 1;
	}
	return result;
}

// FUNCTION: LEGORACERS2 0x48c340
void cWeaponSlizer::Render()
{
	cObject::Render();
	cParticle** slot = m_particles;
	int i;
	for (i = 0x30; i != 0; i--, slot++) {
		cParticle* node = *slot;
		if (node && node->m_userInts[3]) {
			int key = gpRenderer->GetZOrder(&node->GetPosition());
			gpRenderer->m_caches[0]->Add(tParticle, 0, node, key);
		}
	}
	sSlizerVertex* vert = m_polys;
	sSlizerTrail* trail = m_trail;
	for (i = 0; i < 0x40; i++, vert++, trail++) {
		sSlizerVecPair* pair = vert->m_corners;
		if (trail->m_life > 0.0f) {
			unsigned char alpha = (unsigned char) (int) (trail->m_life * 255.0f);
			unsigned char bytes[4];
			bytes[0] = alpha;
			bytes[1] = alpha;
			bytes[2] = alpha;
			bytes[3] = alpha;
			unsigned int colour = *(unsigned int*) bytes;
			pair[0].m_pos = trail->m_left;
			pair[1].m_pos = trail->m_right;
			pair[0].m_colour = colour;
			pair[1].m_colour = colour;
			int prevIndex = i != 0 ? i - 1 : 0x3f;
			sSlizerTrail* prev = &m_trail[prevIndex];
			if (prev->m_life == 0.0f || prevIndex == m_trailHead) {
				pair[2].m_pos = trail->m_left;
				pair[3].m_pos = trail->m_right;
				pair[2].m_colour = colour;
				pair[3].m_colour = colour;
			} else {
				unsigned char c2 = (unsigned char) (int) (trail->m_life * 255.0f);
				unsigned char bytes2[4];
				bytes2[0] = c2;
				bytes2[1] = c2;
				bytes2[2] = c2;
				bytes2[3] = c2;
				unsigned int colour2 = *(unsigned int*) bytes2;
				pair[2].m_pos = prev->m_left;
				pair[3].m_pos = prev->m_right;
				pair[2].m_colour = colour2;
				pair[3].m_colour = colour2;
			}
			int key = gpRenderer->GetZOrder(&pair[0].m_pos);
			gpRenderer->m_caches[0]->Add(tPolygon, 0, vert, key);
		}
	}
}

// FUNCTION: LEGORACERS2 0x48c540
int cWeaponSlizer::PreparePhysics()
{
	if (m_state == tWeaponStateReleased) {
		m_t = Vector(0.0f, 0.0f, 0.0f);
		m_w = Vector(0.0f, 0.0f, 0.0f);
		m_l = Vector(0.0f, 0.0f, 0.0f);
		m_f = Vector(0.0f, 0.0f, 0.0f);
		sContact contact;
		if (m_pSensor->GetSensorInfo(&contact)) {
			m_targetUp = contact.m_unk0x0c;
			float depth = contact.m_unk0x24 - g_slizerHoverHeight;
			Vector bodyPos = *m_pSensor->GetPos();
			float push = -depth;
			bodyPos.AddScaled(m_pSensor->m_sweepDir, push);
			bodyPos -= m_pos;
			bodyPos.Normalise();
			// The scale is assigned inside its first use: c2 keeps the assignment'push value on the FPU stack
			// (`fld [m]; fld st(0); fmul [bodyPos.x]`) instead of reading the local back (res1, x87 rule FP-A1).
			m_targetVel.m_x = bodyPos.m_x * (push = m_speed);
			m_targetVel.m_y = bodyPos.m_y * push;
			m_targetVel.m_z = bodyPos.m_z * push;
			return 1;
		}
		m_targetVel = m_vel;
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x48c740
int cWeaponSlizer::UpdatePhysics()
{
	if (m_state == tWeaponStateReleased) {
		Vector diff = m_targetVel;
		diff -= m_vel;
		m_vel.AddScaled(diff, cMobilePhysics::DeltaTime * 10.0f);
		m_pos.AddScaled(m_vel, cMobilePhysics::DeltaTime);
		m_p = m_vel;
		Vector next = m_pos;
		next.AddScaled(m_vel, cMobilePhysics::DeltaTime);
		m_pSensor->SetSensorPosition(next, m_up, m_vel);
		return 1;
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x48c880
void cWeaponSlizer::CollisionCallBack(cCollisionInfo* p_info, cPhysicsCollInfo& p_phys)
{
	sContact* contact = (sContact*) p_info; // PS2 cCollisionInfo is our sContact
	if (m_state == tWeaponStateReleased) {
		cObject* other = contact->m_shapeA->m_owner;
		if (other == this) {
			other = contact->m_shapeB->m_owner;
		}
		other->ProcessMessage(g_hitBySlizer, this);
	}
	if (m_state == tWeaponStateReleased) {
		if (++m_bounceCount == 0x32) {
			DeactivateWeapon();
		} else {
			m_pBounceSound->StartSound();
		}
	}
}

// FUNCTION: LEGORACERS2 0x48c8f0
int cWeaponSlizer::PreventCollisionImpulse(sContact* p_contact)
{
	return m_state != tWeaponStateReleased;
}

// FUNCTION: LEGORACERS2 0x48c910
void cWeaponSlizer::InitTrailParticles()
{
	cTextureRect tex(cWeaponSlizer::m_ParticleTextureIndex, sVec2(0.0f, 1.0f), sVec2(1.0f, 0.0f));
	cParticle** slot = m_particles;
	for (int i = 0x30; i != 0; i--) {
		cParticle* node = gParticleManager.GetParticle();
		if (node) {
			node->m_colourStore = cBGRA(SLIZER_PARTICLE_COLOUR);
			node->m_transparency = tAdditiveColour;
			node->FUN_inline_SetSize(g_slizerParticleSize, g_slizerParticleSize);
			node->m_texture = tex;
			node->m_userInts[3] = 0;
			node->m_userFloats[1] = 1.0f;
		}
		*slot = node;
		slot++;
	}
	m_particleIndex = 0;
}

// FUNCTION: LEGORACERS2 0x48c9f0
void cWeaponSlizer::InitTrailPolys()
{
	for (int i = 0; i < 0x40; i++) {
		m_trail[i].m_life = 0;
	}
	m_trailHead = 0;
}

// FUNCTION: LEGORACERS2 0x48ca20
void cWeaponSlizer::FreeTrailParticles()
{
	for (int i = 0; i < 0x30; i++) {
		gParticleManager.FreeParticle(m_particles[i]);
		m_particles[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x48ca50
void cWeaponSlizer::UpdateTrail(float p_time)
{
	m_trailHead = (m_trailHead + 1) % 0x40;
	sSlizerTrail* trail = &m_trail[m_trailHead];
	m_particleIndex++;
	cParticle* node = m_particles[m_particleIndex % 0x30];
	Matrix mat;
	mat = m_rot;
	Vector up;
	up.Set(mat.m_m[0][1], mat.m_m[1][1], mat.m_m[2][1]);
	if (node) {
		Vector fwd;
		fwd.Set(mat.m_m[0][2], mat.m_m[1][2], mat.m_m[2][2]);
		Vector pos = m_pos;
		node->m_userInts[3] = 1;
		pos.m_y -= 0.5f;
		pos += fwd;
		node->GetPosition() = pos;
		fwd.m_y += 0.81525f;
		node->GetVelocity() = fwd;
		node->m_userFloats[0] = g_slizerParticleSize;
		node->m_userFloats[1] = 1.0f;
	}
	Vector side;
	side.m_z = up.m_x * m_vel.m_y - up.m_y * m_vel.m_x;
	side.m_x = up.m_y * m_vel.m_z - up.m_z * m_vel.m_y;
	side.m_y = up.m_z * m_vel.m_x - up.m_x * m_vel.m_z;
	side.Normalise();
	side *= 1.8f;
	trail->m_pos = m_pos;
	trail->m_side = side;
	trail->m_width = 1.0f;
	trail->m_life = 1.0f;
	int i;
	for (i = 0; i < 0x30; i++) {
		node = m_particles[i];
		if (node) {
			node->m_userFloats[1] = node->m_userFloats[1] - g_slizerParticleFadeRate * p_time;
			if (node->m_userFloats[1] < 0.0f) {
				node->m_userFloats[1] = 0.0f;
			}
			float fade = node->m_userFloats[1];
			cBGRA colour(SLIZER_PARTICLE_COLOUR);
			unsigned int alpha = FloatToInt(fade * 255.0f);
			if (alpha & 0x80000000) {
				alpha = 0;
			} else if (alpha > 0xff) {
				alpha = 0xff;
			}
			colour.FUN_inline_Scale(alpha);
			node->m_colour = colour;
			float size = g_slizerParticleGrowRate * p_time + node->m_userFloats[0];
			node->m_userFloats[0] = size;
			node->m_xSize = size;
			// integer copy of the float, as the original; float member / SetSize / chained forms give 96.10-96.43
			// (no source lever found, UNVERIFIED)
			*(int*) &node->m_ySize = *(int*) &size;
			float step = p_time * 4.0f;
			Vector move = node->GetVelocity();
			move *= step;
			node->GetPosition().m_x = move.m_x + node->GetPosition().m_x;
			node->GetPosition().m_y = move.m_y + node->GetPosition().m_y;
			node->GetPosition().m_z = move.m_z + node->GetPosition().m_z;
			node->m_angle = FloatToInt((256.0f / (g_pi + g_pi)) * (m_spinAngle * 0.2f)) & 0xff;
		}
	}
	sSlizerTrail* t = m_trail;
	for (i = 0; i < 0x40; i++, t++) {
		t->m_life = t->m_life - g_slizerTrailFadeRate * p_time;
		if (t->m_life < 0.0f) {
			t->m_life = 0.0f;
		} else {
			t->m_width = t->m_width - g_slizerTrailWidenRate * p_time;
			if (t->m_width < 0.0f) {
				t->m_width = 0.0f;
			}
			Vector offset = t->m_side;
			float width = t->m_width;
			offset *= width;
			t->m_left = t->m_pos;
			t->m_left -= offset;
			t->m_right = t->m_pos;
			t->m_right.m_x = offset.m_x + t->m_right.m_x;
			t->m_right.m_y = offset.m_y + t->m_right.m_y;
			t->m_right.m_z = offset.m_z + t->m_right.m_z;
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

// FUNCTION: LEGORACERS2 0x48d6c0
int cWeaponSensor::PreventCollisionImpulse(sContact* p_contact)
{
	if (p_contact->m_shapeA->m_owner == this) {
		cGeneralMobile* other = (cGeneralMobile*) p_contact->m_shapeB->m_owner;
		if (!other->m_pPhysicsObject->IsMobile(0)) {
			if (other->PreventCollisionImpulse(p_contact) != 1) {
				m_hitCount++;
				Vector dir = p_contact->m_unk0x00;
				Quaternion inv;
				inv = m_rot;
				inv.SetConjugate(m_rot);
				Matrix rot;
				rot = inv;
				dir *= rot;
				float dist = AbsBits(dir.m_y);
				if (m_hitDistance > dist) {
					m_hitDistance = dist;
					Vector* n = &m_hitNormal;
					*n = p_contact->m_unk0x0c;
					if ((m_sweepDir.m_z * n->m_z) + (m_sweepDir.m_y * n->m_y) + (m_sweepDir.m_x * n->m_x) < 0.0f) {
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
	m_hitNormal = Vector(0.0f, 0.0f, 0.0f);
	m_hitDistance = 3.4028235e38f;
	m_hitCount = 0;
}

// FUNCTION: LEGORACERS2 0x48d880
int cWeaponSensor::GetSensorInfo(sContact* p_out)
{
	if (m_hitCount) {
		p_out->m_unk0x0c = m_hitNormal;
		p_out->m_unk0x24 = m_hitDistance;
		return 1;
	}
	return 0;
}

// Dot product as a macro: the PS2 link map has no Vector dot inline in any translation unit (only GetLength /
// GetLengthSquared), so the original spelled dot products out or through a macro. The macro's outer layer is the
// fp-pseudo the original's scheduling window shows here (psv1/psv2 DOUBLE-PAREN lead; 0x48d8d0 -> 100).
#define VDOT(a, b) (((a).m_x * (b).m_x) + ((a).m_y * (b).m_y) + ((a).m_z * (b).m_z))

// FUNCTION: LEGORACERS2 0x48d8d0
void cWeaponSensor::SetSensorPosition(const Vector& p_pos, const Vector& p_dir, const Vector& p_vel)
{
	Vector up(0.0f, 1.0f, 0.0f);
	Vector side;
	side.Cross(p_vel, up); // vel x up: the pooled 0.0 the original subtracts (X14 / L3n)
	side.Normalise();
	float facing = VDOT(p_dir, side); // PS2 operand order
	m_sweepDir = p_dir;
	Vector drift;
	drift.SetScaled(side, facing);
	m_sweepDir -= drift;
	m_sweepDir.Normalise();
	m_pos = p_pos;
	m_pos.AddScaled(m_sweepDir, 2.0f); // the file's add-scaled (PS2: scalar first)
	m_rot.CreateReorientationQuat(up, m_sweepDir);
	Reset();
}


// FUNCTION: LEGORACERS2 0x473140 FOLDED
int cWeaponSensor::UpdatePhysics()
{
	return 0;
}

#include "speedconv.h"
#include "gamestatics.h"
#include "startlights.h"
#include "skelmobile.h"

#include "maths.h"

#include <math.h>

#include "gamemanager.h" // gTheGameManager.m_tools.m_pScreenPrinter
#include "screenprinter.h"
#include "bonusai.h"
#include "aisupervisor.h"
#include "collisiongrid.h"
#include "hullmodel.h"
#include "surfacemanager.h"
#include "terrain2.h"
#include "terrain.h"
#include "soundmanager.h"
// (0x452360 / 0x452370).

static const float k_unk0x52f2d0 = 1.0f;

static const float k_unk0x52f440 = 3.0f;

static const float k_unk0x52f2f0 = 0.0f;

static inline Vector Add(Vector p_a, const Vector& p_b)
{
	p_a.m_x = p_a.m_x + p_b.m_x;
	p_a.m_y = p_a.m_y + p_b.m_y;
	p_a.m_z = p_a.m_z + p_b.m_z;
	return p_a;
}

// Adds through the vector's address (the store through the pointer makes the caller reload its members).
static inline void AddTo(Vector* p_v, const Vector& p_o)
{
	*p_v = Add(*p_v, p_o);
}

static inline void Scale(Vector* p_dest, float p_s, const Vector& p_v)
{
	p_dest->m_x = p_s * p_v.m_x;
	p_dest->m_y = p_s * p_v.m_y;
	p_dest->m_z = p_s * p_v.m_z;
}

// FUNCTION: LEGORACERS2 0x452460
cWalkerSkeleton::cWalkerSkeleton(sInitSkeleton& p_desc)
	: cSkeleton(p_desc), m_alignRotation(1), m_racer(0)
{
	m_footsteps.m_on = 0;
	m_footsteps.m_next = 0;
	m_footsteps.m_wrapped = 0;
	m_footsteps.m_numVoices = 0;
}

// FUNCTION: LEGORACERS2 0x4524b0
int cWalkerSkeleton::GetObjectSize()
{
	return sizeof(cWalkerSkeleton);
}

// FUNCTION: LEGORACERS2 0x4524c0
void cWalkerSkeleton::InitialiseWalkingValues(cLegoRacer* p_owner, int p_a)
{
	// Statement order is load-bearing: the int zero store first gives the original's zero
	// register, and m_targetUpDir is a copy of m_upDir (five vectors, four temporaries).
	m_contactFlags = 0;
	m_surfaceNormal = Vector(0.0f, 1.0f, 0.0f);
	m_upDir = Vector(0.0f, 1.0f, 0.0f);
	m_noDriveTimer = 0;
	m_blendTime = 0.0f;
	m_forwardDir = Vector(0.0f, 0.0f, 0.0f);
	m_traction = 1.0f;
	m_targetUpDir = m_upDir;
	m_racer = p_owner;
	m_unk0x2ec = p_a;
	m_lastGroundContact = Vector(0.0f, 0.0f, 0.0f);
	m_contactTimer = 0;
}

// Per-frame update. Rotates the racer's requested movement (m_velocity at 0x1f8) into the body's
// frame, turns it into a force that cancels the part of the velocity change along m_surfaceNormal
// and applies it to the skeleton (not while m_noDriveTimer runs or when the "may drive" bit is
// clear), then turns m_forwardDir towards m_upDir and the body's rotation to match.
// UNSURE-NAME file-local helper: writing the scale out at the site does not reproduce the original.
static inline void ScaleNeg(Vector& p_v, float p_len) // HELPER-FIT
{
	p_v *= -1.0f / p_len;
}

// FUNCTION: LEGORACERS2 0x4525b0
void cWalkerSkeleton::MoveWalkerSkeleton(float p_time, int p_a)
{
	Vector v = m_velocity;
	Matrix mat;
	mat = *GetRot();
	v *= mat;
	m_contactFlags &= 0xfffffff7;
	const Vector& self = v; // UNSURE-REF: reference local reproduces the original x87 term order (100); author intent unverified
	if (v.Dot(self) < 0.001f) {
		m_contactFlags |= 8;
	}

	v *= p_time;
	v *= m_traction;
	Vector d = v;
	d -= m_vel;
	float dot = d.Dot(m_surfaceNormal);
	Vector e = d;
	if (dot != 0.0f && e.GetLength() != 0.0f) {
		e.Normalise();
		e *= dot;
		d -= e;
	}

	Vector w = d;
	w *= 1.0f / cMobilePhysics::DeltaTime;
	w *= m_mass * 0.4f;
	if (p_a == 0) {
		m_noDriveTimer = 0;
	}

	if (m_noDriveTimer > 0.0f || !(m_contactFlags & 4)) {
		w = Vector(0.0f, 0.0f, 0.0f);
	}

	SetExternalForce(w);
	m_contactFlags |= 0x10;
	{
	Vector a = m_forwardDir;
	Vector b = m_upDir;
	Vector c;
	c.Cross(b, a);
	float len = c.GetLength();
	if (len != 0.0f) {
		ScaleNeg(c, len);
		Vector n;
		n.Cross(b, c);
		float nlen = n.GetLengthSquared(); // one level, so Dot inlines here (the GetLength sites above call it)
		nlen = sqrtf(nlen);
		if (nlen != 0.0f) {
			n /= nlen;
			m_forwardDir = n;
		}
	}
	}

	if (m_alignRotation != 0) {
		Vector zero;
		zero.m_x = 0.0f;
		zero.m_y = 0.0f;
		zero.m_z = 0.0f;
		Quaternion q;
		q.CreateLineOfSightOri(m_forwardDir, zero, m_upDir, 0);
		SetRot(q);
	}

	m_noDriveTimer -= cMobilePhysics::DeltaTime;
	if (m_noDriveTimer < 0.0f) {
		m_noDriveTimer = 0;
	}
}

// FUNCTION: LEGORACERS2 0x452a40
void cWalkerSkeleton::SetForwardDirFromQuat(const Quaternion& p_rot)
{
	Matrix matrix;
	matrix = p_rot;
	float x = matrix.m_m[0][2];
	m_forwardDir.m_x = x;
	float y = matrix.m_m[1][2];
	m_forwardDir.m_y = y;
	float z = matrix.m_m[2][2];
	m_forwardDir.m_z = z;
}

// FUNCTION: LEGORACERS2 0x452a80
void cWalkerSkeleton::SteerWalkerSkeletonByAngle(float p_time)
{
	// the angle in degrees to radians, per frame and halved: pi / 180 * angle * dt * 0.5
	p_time = (((g_pi * 0.0055555557f) * p_time) * cMobilePhysics::DeltaTime) * 0.5f;
	// the angle is reused for its sine; that pins the cosine before it
	float c = cosf(p_time);
	p_time = sinf(p_time);
	Vector v = m_upDir;
	v *= p_time;
	Quaternion q;
	q.Vector::operator=(v);
	q.m_w = c;
	Matrix m;
	m = q;
	m_forwardDir *= m;
}


// FUNCTION: LEGORACERS2 0x452b30
int cWalkerSkeleton::PreventCollisionImpulse(cCollisionInfo* p_contact)
{
	cAtomPhysics* side = p_contact->m_objects[0];
	// Compare the contact shape with this object's own physics shape (not with the shape's owner).
	if (side == cObject::m_pPhysicsObject) {
		side = p_contact->m_objects[1];
	}
	cObject* other = side->m_owner;
	m_contactObject = (int) other;
	m_contactFlags |= 1;
	m_surfaceNormal = Vector(0.0f, 1.0f, 0.0f);
	if (m_racer) {
		sPhysicalSurfaceProps* record = &m_racer->m_surface;
		gTheGameManager.m_tools.m_pScreenPrinter->PrintSpec(0, g_emptyName);
		if (other == gpRaceData->m_pBaseTerrain) {
			Vector pos = *GetPos();
			Vector out;
			Vector scratch;
			gpRaceData->m_pBaseTerrain->GetSupportPoint(pos, scratch, out);
			m_surfaceNormal = out;
			m_contactFlags |= 2;
			if (m_unk0x2ec) {
				m_upDir = m_surfaceNormal;
			}
			else {
				m_upDir = Vector(0.0f, 1.0f, 0.0f);
			}
			// the body position, not m_lastGroundContact (it is set further down)
			gpRaceData->m_pBaseTerrain->GetSurfacePropsAtPos(*record, m_pos, 2.0f);
		}
		else if (other->m_pPhysicsObject) {
			sPhysicalSurfaceProps* rec = other->m_pPhysicsObject->GetSurfaceProps();
			if (rec && rec->m_type == 100) {
				m_upDir = p_contact->m_normal;
				m_surfaceNormal = p_contact->m_normal;
				m_contactFlags |= 2;
				if (m_racer) {
					*record = *rec;
				}
			}
		}
	}
	m_lastGroundContact = *GetPos();
	Vector up;
	up.m_x = 0.0f;
	up.m_y = 1.0f;
	up.m_z = 0.0f;
	if (m_racer && (m_racer->m_racerFlags & 4)) {
		up = m_surfaceNormal;
	}
	float upDot = up.Dot(m_surfaceNormal);
	if (upDot < 0.2f) {
		// A steep contact starts the 0.5 s no-drive timer; without it a minifig keeps driving
		// after landing on a steep surface.
		m_noDriveTimer = 0.5f;
		if (upDot < 0.0f) {
			upDot = 0.0f;
		}
	}
	m_traction = upDot;
	return 0;
}

// FUNCTION: LEGORACERS2 0x452dd0
int cWalkerSkeleton::PreparePhysics()
{
	m_t = Vector(0.0f, 0.0f, 0.0f);
	m_w = Vector(0.0f, 0.0f, 0.0f);
	m_l = Vector(0.0f, 0.0f, 0.0f);
	if (m_contactFlags & 2) {
		m_skeletonDisplayOff |= 0x40000;
		return 0;
	}
	cLegoRacer* owner = m_racer;
	if (owner == 0 || !(owner->m_racerFlags & 4)) {
		StandardPreparePhysics();
		return 0;
	}
	m_f = Vector(0.0f, 0.0f, 0.0f);
	float mass = owner->m_magnaTrack.m_fade;
	Scale(&m_t, cMobilePhysics::PhysicsDampingConst, m_l);
	Scale(&m_f, cMobilePhysics::PhysicsDampingConst, m_p);
	float gravity = cMobilePhysics::AccelDueToGravity * m_mass;
	Vector force = m_upDir;
	force *= gravity * mass;
	m_f += force;
	m_f.m_y = (1.0f - mass) * gravity + m_f.m_y;
	return 0;
}

// FUNCTION: LEGORACERS2 0x452fc0
int cWalkerSkeleton::UpdatePhysics()
{
	if (m_skeletonDisplayOff & 0x40000) {
		m_skeletonDisplayOff &= ~0x40000;
		m_f.Set(0.0f, 0.0f, 0.0f);
	}
	if (m_skeletonDisplayOff & 0x20000) {
		AddTo(&m_f, m_externalForce);
		m_skeletonDisplayOff &= ~0x20000;
	}
	if ((m_contactFlags & 8) && m_vel.GetLengthSquared() < 0.1f) {
		m_vel = Vector(0.0f, 0.0f, 0.0f);
		Vector& momentum = m_p; // UNSURE-REF: reference local reproduces original order; author intent unverified
		momentum = Vector(0.0f, 0.0f, 0.0f);
	}
	m_contactFlags &= ~4;
	if (m_contactTimer != 0) {
		m_contactTimer--;
	}
	if (m_contactFlags & 3) {
		m_contactTimer = 5;
		m_contactFlags |= 4;
	}
	m_contactFlags &= ~3;
	if (m_contactObject != 0) {
		m_blendTime = 0.0f;
		m_contactObject = 0;
		m_targetUpDir = m_upDir;
		return StandardUpdatePhysics();
	}
	m_blendTime = cMobilePhysics::DeltaTime + m_blendTime;
	float blend = m_blendTime;
	if (blend > 1.0f) {
		blend = 1.0f;
	}
	m_upDir.LinearInterpolation(Vector(0.0f, 1.0f, 0.0f), m_targetUpDir, blend);
	m_contactObject = 0;
	return StandardUpdatePhysics();
}

// FUNCTION: LEGORACERS2 0x453210
void cWalkerSkeleton::ProcessFootsteps(int p_index)
{
	if (m_footsteps.m_on != 0) {
		cAnimPlayer* track = m_pAnimMaster->m_tracks[p_index];
		float time = track->m_pose.m_frame;
		float rate;
		if (track->m_entry) {
			rate = track->m_entry->m_frameRate;
		}
		else {
			rate = 30.0f;
		}
		float frameTime = (30.0f / rate) * time;
		if (m_footsteps.m_wrapped != 0 && frameTime < m_footsteps.m_lastFrame) {
			m_footsteps.m_wrapped = 0;
		}
		sSkelStep* entry = &m_footsteps.m_steps[m_footsteps.m_next];
		FloatToInt(frameTime);
		if (!(frameTime < entry->m_frame) && m_footsteps.m_wrapped == 0) {
			GetPos();
			m_footsteps.m_next++;
			if (m_footsteps.m_next >= m_footsteps.m_numSteps) {
				m_footsteps.m_next = 0;
				m_footsteps.m_wrapped = 1;
				m_footsteps.m_lastFrame = frameTime;
			}
			if (m_contactTimer != 0) {
				int voice = entry->m_voiceIndex;
				if (voice >= 0) {
					m_footsteps.m_voices[voice]->StartSound();
				}
			}
		}
	}
}

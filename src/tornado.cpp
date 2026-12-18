#include "speedconv.h"
#include "tornado.h"

#include "flare.h"
#include "terrain.h"
#include "collision.h"

#include <math.h>

// Unit 0x486aa0 - 0x4888a0: the tornado weapon. 0x486aa0 is the maths.h 2 pi initialiser (its jmp
// thunk is the last function of the previous unit). 0x486ab0 - 0x486b00 are the gamestatics.h
// initialisers (a name and two divisions), 0x486b30/0x486b40 and 0x486b60/0x486b70 are this unit's
// own initialisers below. 0x4875d0 - 0x487680 and 0x488860 - 0x488880 are the atexit destructors
// of the static sound descriptions / point tables of the functions below; 0x488890 is the
// compiler's this-adjusting thunk for slot 12 of the cMobilePhysics vtable (to 0x487e20).

#include "gamestatics.h"

#include "objflags.h"
#include "aisupervisor.h"
#include "mathmacros.h"
#include "random.h"
#include "smokeparticles.h"
#include "soundmanager.h"
#include "aicontroller.h"

// GLOBAL: LEGORACERS2 0x533830
const float cWeaponNemesis::m_EffectRadius = 30.0f;
// GLOBAL: LEGORACERS2 0x533834
const float cWeaponNemesis::m_GrowTime = 2.0f;
// GLOBAL: LEGORACERS2 0x533838
const float cWeaponNemesis::m_ReleaseTime = 6.0f;
// GLOBAL: LEGORACERS2 0x53383c
const float cWeaponNemesis::m_FadeTime = 3.0f;
// GLOBAL: LEGORACERS2 0x533840
const float cWeaponNemesis::m_WhorlMaxSizeAttached = 1.3f;
// GLOBAL: LEGORACERS2 0x533844
const float cWeaponNemesis::m_WhorlMaxSize = 0.4f;


// GLOBAL: LEGORACERS2 0x5753f8
float cWeaponNemesis::m_OneOverEffectRadius = 1.0f / cWeaponNemesis::m_EffectRadius;

// GLOBAL: LEGORACERS2 0x575260
float cWeaponNemesis::m_WhorlCircleAngle = (g_pi + g_pi) * 0.0625f;


// The force structure of kart slot 0x80: a kind, a magnitude and a direction.
struct sTorForce {
	int m_kind;    // 0x00
	float m_mag;   // 0x04
	Vector m_dir;  // 0x08
};

// Point tables of the funnel (the empty atexit stubs 0x488860 - 0x488880 come with any function-local array of a type
// with a constructor, no destructor needed: STATIC-ATEXIT).
// match-only: the wrapper type names are chosen so Render's three statics hash into the
// original's .bss order among InitialiseObject's statics (CirclePoints first, WhorlPoints after SFXFile2,
// WhorlCentreLevels between SFXDrop and SFXLoop). The original's element type is PS2 `Vector`; no Vector key fits.
struct sWhorlCentreLevels {
	~sWhorlCentreLevels() {}
	Vector m_p[8];
};
struct sWhorlPoints {
	~sWhorlPoints() {}
	Vector m_p[8][16];
};
struct sWhorlCircles {
	~sWhorlCircles() {}
	Vector m_p[7][14];
};

// FUNCTION: LEGORACERS2 0x486b90
cWeaponNemesis::cWeaponNemesis(sInitLegoWeapon* p_desc) : cWeapon(p_desc)
{
	m_kind = tWeaponTornado;
}

// FUNCTION: LEGORACERS2 0x486c60
void cWeaponNemesis::InitialiseObject()
{
	int i;
	if (!(GetControl().GetMemAlloced())) {
		char funnel[] = "game data\\common\\effects\\common\\textures\\tornado\\test01.tga";
		for (i = 0; i < 16; i++) {
			funnel[53] = (char) ((i + 1) / 10) + '0';
			funnel[54] = (char) ((i + 1) % 10) + '0';
			m_whorlTextures[i] = gpRenderer->LoadTexture(funnel, tMapTypeBase, -1, 1, 1);
		}
		char whisp[] = "game data\\common\\effects\\common\\textures\\tornado\\whisp01.tga";
		for (i = 0; i < 6; i++) {
			whisp[54] = (char) ((i + 1) / 10) + '0';
			whisp[55] = (char) ((i + 1) % 10) + '0';
			m_whispTextures[i] = gpRenderer->LoadTexture(whisp, tMapTypeBase, -1, 1, 1);
		}
		cPS2SoundInterface* sm = cSoundInterface::GetSoundSystem(1);
		static String24 SFXName1("Grow");
		static String24 SFXName2("Loop");
		static String24 SFXName3("Fade");
		static String24 SFXName4("Drop");
		static sFileName SFXFile1("Game Data\\sounds\\weapons\\ncharge.vag");
		static sFileName SFXFile2("Game Data\\sounds\\common\\looped\\cavewind.vag");
		static sFileName SFXFile3("Game Data\\sounds\\weapons\\ndissap.vag");
		static sFileName SFXFile4("Game Data\\sounds\\weapons\\ndrop.vag");
		static sInitSoundEffect SFXGrow(SFXName1, SFXFile1, m_name);
		static sInitSoundEffect SFXLoop(SFXName2, SFXFile2, m_name);
		static sInitSoundEffect SFXFade(SFXName3, SFXFile3, m_name);
		static sInitSoundEffect SFXDrop(SFXName4, SFXFile4, m_name);
		sm->SfxAddSound(&SFXGrow, this, 0);
		sm->SfxAddSound(&SFXLoop, this, 0);
		sm->SfxAddSound(&SFXFade, this, 0);
		sm->SfxAddSound(&SFXDrop, this, 0);
		m_growSound = sm->SfxGetSound(this, &SFXName1);
		m_loopSound = sm->SfxGetSound(this, &SFXName2);
		m_fadeSound = sm->SfxGetSound(this, &SFXName3);
		m_dropSound = sm->SfxGetSound(this, &SFXName4);
		m_growSound->SetVol(1.0f, 1.0f);
		m_growSound->SetPitch(1.0f);
		m_growSound->SetFlags(0x1c0);
		m_growSound->StopSound();
		m_loopSound->SetVol(1.0f, 1.0f);
		m_loopSound->SetPitch(1.0f);
		m_loopSound->SetFlags(0x5c0);
		m_loopSound->StopSound();
		m_fadeSound->SetVol(1.0f, 1.0f);
		m_fadeSound->SetPitch(1.0f);
		m_fadeSound->SetFlags(0x1c0);
		m_fadeSound->StopSound();
		m_dropSound->SetVol(1.0f, 1.0f);
		m_dropSound->SetPitch(1.0f);
		m_dropSound->SetFlags(0x1c0);
		m_dropSound->StopSound();
	}
	cWeapon::InitialiseObject();
	GetControl().SetRenderSleep(1);
	GetControl().SetUpdateSleep(1);
	GetControl().SetPhysicsSleep(1);
	// 4-byte colours built byte by byte (orig: byte stores into the local, read back as one dword).
	struct sTorColor {
		unsigned char m_b;
		unsigned char m_g;
		unsigned char m_r;
		unsigned char m_a;
	};
	sTorColor funnelCol;
	funnelCol.m_b = 0x30;
	funnelCol.m_g = 0x90;
	funnelCol.m_r = 0xff;
	funnelCol.m_a = 0xff;
	unsigned char zero = (unsigned char) FloatToInt(0.0f);
	sTorColor clear;
	clear.m_a = zero;
	clear.m_b = zero;
	clear.m_g = zero;
	clear.m_r = zero;
	int j;
	for (i = 0; i < 7; i++) {
		for (j = 0; j < 16; j++) {
			sTornadoQuad* q = &m_whorlQuads[i * 16 + j];
			q->m_texture = m_whorlTextures[0];
			q->SetUnitUVs();
			q->m_blend = 2;
			q->m_v[0].m_col = *(unsigned int*) &funnelCol;
			q->m_v[1].m_col = *(unsigned int*) &funnelCol;
			q->m_v[2].m_col = *(unsigned int*) &funnelCol;
			q->m_v[3].m_col = *(unsigned int*) &funnelCol;
		}
	}
	for (i = 0; i < 16; i++) {
		sTornadoQuad* last = &m_whorlQuads[96 + i];
		last->m_v[2].m_col = *(unsigned int*) &clear;
		last->m_v[3].m_col = *(unsigned int*) &clear;
	}
	sTorColor whispCol;
	whispCol.m_b = 0xff;
	whispCol.m_g = 0x70;
	whispCol.m_r = 0x70;
	whispCol.m_a = 0xff;
	sTornadoQuad* row = m_whispQuads;
	for (i = 0; i < 7; i++) {
		sTornadoQuad* w = row;
		for (j = 0; j < 6; j++, w++) {
			w->m_texture = m_whispTextures[j];
			w->SetUnitUVs();
			w->m_blend = 2;
			w->m_v[0].m_col = *(unsigned int*) &whispCol;
			w->m_v[1].m_col = *(unsigned int*) &whispCol;
			w->m_v[2].m_col = *(unsigned int*) &whispCol;
			w->m_v[3].m_col = *(unsigned int*) &whispCol;
			if (j == 0) {
				w->m_v[0].m_col = *(unsigned int*) &clear;
				w->m_v[2].m_col = *(unsigned int*) &clear;
			}
			else if (j == 5) {
				w->m_v[1].m_col = *(unsigned int*) &clear;
				w->m_v[3].m_col = *(unsigned int*) &clear;
			}
		}
		row += 6;
	}
	GetControl().SetAIData(tAIDataWeapon);
}

// FUNCTION: LEGORACERS2 0x487690
void cWeaponNemesis::ShutDownObject()
{
	cWeapon::ShutDownObject();
	cPS2SoundInterface* sm = cSoundInterface::GetSoundSystem(1);
	sm->SfxRemoveSound(m_growSound);
	sm->SfxRemoveSound(m_loopSound);
	sm->SfxRemoveSound(m_fadeSound);
	sm->SfxRemoveSound(m_dropSound);
	for (int i = 5; i >= 0; i--) {
		gpRenderer->UnloadTexture(m_whispTextures[i], 1);
	}
	for (int j = 15; j >= 0; j--) {
		gpRenderer->UnloadTexture(m_whorlTextures[j], 1);
	}
}

// FUNCTION: LEGORACERS2 0x487730
void cWeaponNemesis::UseWeapon()
{
	m_state = tWeaponStateInUse;
	GetControl().SetRenderSleep(0);
	GetControl().SetPhysicsSleep(0);
	m_subState = tTornadoLaunch;
	m_phaseTime = 0.0f;
	m_centre = *m_ownerRacer->GetPosition();
	m_whorlSize = 0.0f;
	m_swayAngle = 0.0f;
	m_ringAngle = 0.0f;
	m_centre.m_y = m_centre.m_y + 2.0f;
	m_bobAngle = 0.0f;
	m_frameTime = 0.0f;
	m_frame = 0;
	m_whorlSizeRate = cWeaponNemesis::m_WhorlMaxSize / m_GrowTime;
	float* w = &m_whispAngles[6];
	int n = 7;
	do {
		cRandom* rnd = cRandom::GetRandomWrapper();
		float scale = g_pi + g_pi;
		if (rnd->m_criticalEnabled == 0) {
			scale = 0.0f;
		}
		else {
			cRandqfloat* gen = &rnd->m_float0;
			scale = (gen->FUN_inline_Next() - 1.0f) * scale;
		}
		*w = scale;
		w--;
		n--;
	} while (n != 0);
	m_attachFlags = 1;
	m_growSound->StartSound();
	m_loopSound->StartSound();
}

// FUNCTION: LEGORACERS2 0x487860
void cWeaponNemesis::DeactivateWeapon()
{
	GetControl().SetRenderSleep(1);
	GetControl().SetPhysicsSleep(1);
	cWeapon::DeactivateWeapon();
	m_loopSound->StopSound();
}

// FUNCTION: LEGORACERS2 0x4878b0
int cWeaponNemesis::UpdateObject(float p_time)
{
	int result = cWeapon::UpdateObject(p_time);
	if (m_state >= tWeaponStateInUse) {
		m_ringAngle = p_time + p_time + m_ringAngle;
		m_swayAngle = p_time + m_swayAngle;
		m_bobAngle = p_time * 2.6f + m_bobAngle;
		m_frameTime = p_time * 15.0f + m_frameTime;
		if (m_frameTime > 1.0f) {
			m_frameTime = m_frameTime - 1.0f;
			m_frame++;
			if (m_frame > 15) {
				m_frame = 0;
			}
		}
		if (m_attachFlags & 1) {
			cGeneralMobile* kart = (cGeneralMobile*) m_ownerRacer->GetCurrentMobile();
			Vector base = *kart->GetPos();
			Vector off;
			off.Set(0.0f, 0.0f, -3.0f);
			Matrix mat;
			const Quaternion& rot = *m_ownerRacer->GetOrientation();
			mat = rot;
			off *= mat;
			base += off;
			m_centre = base;
		}
		int n = 6;
		float* w = &m_whispAngles[6];
		do {
			int v = n + 6;
			n--;
			*w = (float) v * p_time * 1.1f + *w;
			w--;
		} while (n >= 0);
		switch (m_subState) {
		case tTornadoLoop:
			m_phaseTime = p_time + m_phaseTime;
			if (m_phaseTime > m_ReleaseTime) {
				sTorForce force;
				force.m_kind = 1;
				force.m_mag = 15.0f;
				force.m_dir = Vector(0.0f, 0.0f, 0.0f);
				m_ownerRacer->HitRacerWithWeapon(m_kind, 0, &force);
				m_subState = tTornadoFade;
				m_phaseTime = 0.0f;
				m_whorlSizeRate = m_whorlSize / m_FadeTime;
			}
			if (!(m_ownerRacer->GetControlData(0)->m_buttons[1] & 8)) {
				m_subState = tTornadoDrop;
				m_attachFlags &= ~1;
				m_dropSound->StartSound();
			}
			break;
		case tTornadoDrop:
			m_phaseTime = p_time + m_phaseTime;
			if (m_whorlSize < cWeaponNemesis::m_WhorlMaxSizeAttached) {
				m_whorlSize = p_time * m_whorlSizeRate + m_whorlSize;
				if (m_whorlSize > cWeaponNemesis::m_WhorlMaxSizeAttached) {
					m_whorlSize = cWeaponNemesis::m_WhorlMaxSizeAttached;
				}
			}
			if (m_phaseTime > m_ReleaseTime) {
				m_subState = tTornadoFade;
				m_phaseTime = 0.0f;
				m_whorlSizeRate = m_whorlSize / m_FadeTime;
			}
			break;
		case tTornadoFade:
			if (m_phaseTime == 0.0f) {
				m_fadeSound->StartSound();
			}
			m_phaseTime = p_time + m_phaseTime;
			m_whorlSize = m_whorlSize - p_time * m_whorlSizeRate;
			if (m_phaseTime > m_FadeTime) {
				DeactivateWeapon();
			}
			break;
		default:
			m_subState = tTornadoGrow;
		case tTornadoGrow:
			m_phaseTime = p_time + m_phaseTime;
			m_whorlSize = p_time * m_whorlSizeRate + m_whorlSize;
			if (m_phaseTime > m_GrowTime) {
				m_subState = tTornadoLoop;
				m_phaseTime = 0.0f;
			}
		}
		float ratio = m_whorlSize / cWeaponNemesis::m_WhorlMaxSizeAttached;
		p_time = (ratio + 1.0f) * 0.5f;
		m_loopSound->SetPitch(ratio * 1.5f + 0.5f);
		m_loopSound->SetVol(p_time, p_time);
		Vector pos = m_centre;
		float s = m_whorlSize * 0.5f;
		pos.m_x = cRandom::GetRandomWrapper()->FUN_inline_RandRange(-s, s) + pos.m_x;
		cRandom* rnd = cRandom::GetRandomWrapper();
		pos.m_y = rnd->FUN_inline_RandRange(0.0f, m_whorlSize * 1.5f) + pos.m_y;
		pos.m_z = cRandom::GetRandomWrapper()->FUN_inline_RandRange(-s, s) + pos.m_z;
		gTheGameManager.m_pEffectsManager->m_pFXCarSmoke->MakeSmokeMask(pos, m_whorlSize * 1.5f, 0xffff9030);
		SetPos(m_centre);
		return 1;
	}
	return result;
}

// FUNCTION: LEGORACERS2 0x487e20
int cWeaponNemesis::PreparePhysics()
{
	if (m_state < tWeaponStateInUse) {
		return StandardPreparePhysics();
	}
	// The collision query's result buffer (PS2 pPhysObs, a local static): the first entry is the capacity, the
	// results replace it.
	static int pPhysObs[0x80];
	float range = cWeaponNemesis::m_EffectRadius;
	pPhysObs[0] = 0x80;
	float range2 = range * range;
	int i;
	for (i = 0; i < gpRaceData->m_numberOfRacers; i++) {
		sTorForce force;
		cLegoRacer* racer = (cLegoRacer*) gpRaceData->m_pRacer[i];
		if (racer != (cLegoRacer*) m_ownerRacer) {
			cGeneralMobile* kart = (cGeneralMobile*) racer->GetCurrentMobile();
			Vector d = *kart->GetPos();
			d -= m_centre;
			float dist2 = d.GetLengthSquared();
			if (dist2 <= range2) {
				float& stun = racer->m_gripLoss; // UNSURE-REF: reference local reproduces original order; author intent unverified
				stun = stun + 0.05f;
				if (stun > 1.0f) {
					stun = 1.0f;
				}
				float mag = (cWeaponNemesis::m_EffectRadius - sqrtf(dist2)) * cWeaponNemesis::m_OneOverEffectRadius;
				float tx = d.m_z;
				d.m_y = 0.0f;
				d.m_z = -d.m_x;
				d.m_x = tx;
				d.Normalise();
				force.m_kind = 0;
				force.m_mag = mag * 0.8f;
				force.m_dir.m_x = d.m_x;
				force.m_dir.m_y = d.m_y;
				force.m_dir.m_z = d.m_z;
				racer->HitRacerWithWeapon(m_kind, 0, &force);
			}
		}
	}
	Vector* centre = &m_centre;
	int count = pCollisionSystem->GetClosestMobiles(*centre, cWeaponNemesis::m_EffectRadius, pPhysObs);
	int* entry = pPhysObs;
	if (count > 0) {
		int left = count;
		do {
			cMobilePhysics* item = (cMobilePhysics*) *entry;
			Vector p = *item->GetPos();
			p -= *centre;
			float distSq = p.GetLengthSquared();
			if (distSq <= range2) {
				cGeneralMobile* other = (cGeneralMobile*) item->m_owner;
				int type = other->GetPhysicsGroup();
				if ((type < 0x400 || (type & 0x7f) == 2) && type != tPhysicsGroupWheel) {
					other = (cGeneralMobile*) item->m_owner;
					Vector v = *other->GetPos();
					v -= *centre;
					float len = v.GetLength();
					float f = (cWeaponNemesis::m_EffectRadius - len) * cWeaponNemesis::m_OneOverEffectRadius;
					float t = f + f;
					f = f - 0.3f;
					if (f < 0.0f) {
						f = 0.0f;
					}
					if (t > 1.0f) {
						if (t > 1.5f) {
							t = 1.0f - (t - 1.0f);
						}
						else {
							t = 1.0f;
						}
					}
					if (t < 0.0f) {
						t = 0.0f;
					}
					v.m_y = 0.0f;
					v /= len;
					v /= cMobilePhysics::DeltaTime;
					Vector w = v;
					v *= t;
					v *= -10.0f;
					float wz = w.m_z;
					w.m_z = -w.m_x;
					w.m_x = wz;
					w *= f;
					w *= 2.0f;
					v += w;
					cObject* body = other->m_owner;
					if (body->GetControl().EditorSleepAll | body->GetControl().GetPhysicsSleep()) {
						other->m_owner->GetControl().SetPhysicsSleep(0);
					}
					v *= 0.2f;
					float y = m_mass;
					v.m_y = -(y * cMobilePhysics::AccelDueToGravity);
					other->FUN_inline_GetForce() += v;
				}
			}
			entry++;
			left--;
		} while (left != 0);
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x4882e0
void cWeaponNemesis::Render()
{
	if (m_state == tWeaponStateInUse && m_subState != tTornadoLaunch) {
		Vector pos;
		if (m_attachFlags & 1) {
			cGeneralMobile* kart = (cGeneralMobile*) m_ownerRacer->GetCurrentMobile();
			Vector base = kart->m_pRenderObject->m_pos;
			Vector off;
			off.Set(0.0f, 0.0f, -3.0f);
			Matrix mat;
			const Quaternion& rot = *m_ownerRacer->GetOrientation();
			mat = rot;
			off *= mat;
			// UNSURE-FORM (X87-FIRST-REF): written out rather than `base += off`; off is filled through Set
			base.m_x = off.m_x + base.m_x;
			base.m_y = off.m_y + base.m_y;
			base.m_z = off.m_z + base.m_z;
			pos = base;
		}
		else {
			pos = *GetPos();
		}
		static sWhorlCentreLevels WhorlCentreLevels;
		static sWhorlPoints WhorlPoints;
		static sWhorlCircles CirclePoints;
		float ratio = m_whorlSize / cWeaponNemesis::m_WhorlMaxSize;
		if (ratio > 1.0f) {
			ratio = 1.0f;
		}
		int k;
		for (k = 0; k < 8; k++) {
			float kf = (float) k;
			float scale = (float) (k + 1) * ratio * 0.2f;
			float ang = kf * 0.6f + m_swayAngle;
			WhorlCentreLevels.m_p[k].m_x = cosf(ang) * scale;
			WhorlCentreLevels.m_p[k].m_z = sinf(ang) * scale;
			WhorlCentreLevels.m_p[k].m_y = kf * m_whorlSize * 0.8f;
			WhorlCentreLevels.m_p[k] += pos;
		}
		float size = m_whorlSize;
		int j;
		for (k = 0; k < 8; k++) {
			Vector* c = &WhorlCentreLevels.m_p[k];
			float radius = size * 0.3f;
			size = size * 1.5f;
			float a1 = m_ringAngle;
			float a2 = m_bobAngle;
			Vector* w = WhorlPoints.m_p[k];
			for (j = 0; j < 16; j++, w++) {
				w->m_x = cosf(a1) * radius + c->m_x;
				w->m_y = cosf(a2) * radius * 0.1f + c->m_y;
				w->m_z = sinf(a1) * radius + c->m_z;
				a1 = cWeaponNemesis::m_WhorlCircleAngle + a1;
				a2 = a2 + cWeaponNemesis::m_WhorlCircleAngle;
			}
			if (k != 7) {
				float rad = radius * 1.1f + 0.2f;
				float b1 = m_whispAngles[k];
				float b2 = m_bobAngle;
				float lift = rad * 0.2f;
				float step = g_pi * 0.0055555557f;
				step = step * 15.0f;
				int n = 0;
				for (j = 0; j < 7; j++) {
					Vector& v = CirclePoints.m_p[k][n]; // UNSURE-REF: reference local reproduces original order; author intent unverified
					v.m_x = cosf(b1) * rad * 1.1f + c->m_x;
					v.m_y = cosf(b2) * rad * 0.1f + c->m_y;
					v.m_z = sinf(b1) * rad * 1.1f + c->m_z;
					n++;
					Vector& u = CirclePoints.m_p[k][n]; // UNSURE-REF: reference local reproduces original order; author intent unverified
					u = CirclePoints.m_p[k][n - 1];
					u.m_y = lift + u.m_y;
					n++;
					b1 = step + b1;
					b2 = step + b2;
				}
			}
		}
		for (k = 0; k < 7; k++) {
			sTornadoQuad* quad = &m_whorlQuads[k * 16];
			for (j = 0; j < 16; j++, quad++) {
				sTornadoQuad* q = quad;
				int next = j + 1;
				if (next >= 16) {
					next = 0;
				}
				q->m_v[0].m_pos = WhorlPoints.m_p[k][j];
				q->m_v[2].m_pos = WhorlPoints.m_p[k + 1][j];
				q->m_v[1].m_pos = WhorlPoints.m_p[k][next];
				q->m_v[3].m_pos = WhorlPoints.m_p[k + 1][next];
				q->m_texture = m_whorlTextures[(m_frame + j) % 16];
				cRenderer* view = cRenderer::Instance();
				view->m_caches[0]->Add(tPolygon, 0, quad, 100);
			}
		}
		for (k = 0; k < 7; k++) {
			sTornadoQuad* quad = &m_whispQuads[k * 6];
			Vector* b = CirclePoints.m_p[k];
			for (j = 0; j < 6; j++) {
				sTornadoQuad* q = quad;
				q->m_v[0].m_pos = b[0];
				q->m_v[1].m_pos = b[2];
				q->m_v[2].m_pos = b[1];
				q->m_v[3].m_pos = b[3];
				cRenderer* view = cRenderer::Instance();
				view->m_caches[0]->Add(tPolygon, 0, quad, 100);
				quad++;
				b += 2;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x48e020 FOLDED
void cWeaponNemesis::ActivateWeapon(cLegoRacer* p_a)
{
	cWeapon::ActivateWeapon(p_a);
}

#include "speedconv.h"
#include "tbweapon.h"
#include "objflags.h"

#include "engineconsts.h"
#include "maths.h"
#include "cullingplanes.h"
#include "inputdevice.h"
#include "memmanager.h"
#include "terrain.h"
#include "aisupervisor.h"
#include "controller.h"
#include "camera.h"
#include "random.h"
#include "soundmanager.h"

#include <math.h>

// Unit 0x48e470 - 0x48fd30: the "TB" weapon (see tbweapon.h). The 2 pi initialiser is
// 0x48e470/0x48e480; the globals below each have their own jmp thunk and initialiser. 0x48ef60 -
// 0x48efb0 are the atexit destructors of the statics in InitialiseObject, 0x48fd20 is the compiler's
// this-adjusting thunk for the destructor in the cMobilePhysics vtable.

// Shared constant (0x530b9c, 1/16): not annotated, defined in stubs.cpp.
extern const float g_u23_0x530b9c;

// GLOBAL: LEGORACERS2 0x533e64
const float cWeaponThunderBall::m_ThunderBuildTime = 4.5f;
// GLOBAL: LEGORACERS2 0x533e68
const float cWeaponThunderBall::m_ThunderFireTime = 0.0f;
// GLOBAL: LEGORACERS2 0x533e6c
const int cWeaponThunderBall::m_XComplexity = 16;
// GLOBAL: LEGORACERS2 0x533e70
const int cWeaponThunderBall::m_YComplexity = 16;
// GLOBAL: LEGORACERS2 0x533e74
const int cWeaponThunderBall::m_NumIndices = m_XComplexity * m_YComplexity * 6;
// GLOBAL: LEGORACERS2 0x533e78
const int cWeaponThunderBall::m_NumTriangles = m_XComplexity * m_YComplexity * 2;
// GLOBAL: LEGORACERS2 0x533e7c
const int cWeaponThunderBall::m_NumVectors = (m_XComplexity + 1) * (m_YComplexity + 1);
// GLOBAL: LEGORACERS2 0x533e80
const float cWeaponThunderBall::m_GV_UDelta = 1.0f / (m_XComplexity + 1);
// GLOBAL: LEGORACERS2 0x533e84
const float cWeaponThunderBall::m_GV_VDelta = 1.0f / (m_YComplexity + 1);
// 0x533f40 (0.98f) and 0x533f44 (0.03125f) are pooled literals; 0x533f44 shared with objectrender.cpp (0x4aa8e0): written as a literal (D2)

// Angle steps of the sphere's grid (a sixteenth of a turn / half turn).
// GLOBAL: LEGORACERS2 0x576f20
float g_unk0x576f20 = (g_pi * 2.0f) * 0.0625f;
// GLOBAL: LEGORACERS2 0x576a48
float g_unk0x576a48 = g_pi * 0.0625f;

// FUNCTION: LEGORACERS2 0x48e4f0
cWeaponThunderBall::cWeaponThunderBall(sGeneralMobileDesc* p_desc) : cWeapon(p_desc)
{
}

// SYNTHETIC: LEGORACERS2 0x48e530
// cWeaponThunderBall::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x48e550 (the scalar deleting destructor 0x48e530 is generated)
cWeaponThunderBall::~cWeaponThunderBall()
{
}

// Temporaries of the set-up (built in place, copied as blocks).


// FUNCTION: LEGORACERS2 0x48e570
void cWeaponThunderBall::InitialiseObject()
{
	if (!(m_flags.FUN_inline_Bits() & 0x800000)) {
		sMaterialInfo material;
		m_unk0x180 = 6;
		m_mesh = new cRenderGroup;

		m_pos = *GetPos();
		m_quat = Quaternion(Vector(0.0f, 0.0f, 0.0f), 1.0f);
		m_angle = Vector(0.0f, 0.0f, 0.0f);
		m_angleSpeed = Vector(0.0f, 0.05f, 0.025f);

		m_tex1 = gpRenderer->LoadTexture("game data\\common\\weapons\\common\\textures\\bubble.tga", 0, -1, 1, 1);
		m_tex2 = gpRenderer->LoadTexture("game data\\common\\skybox\\default sky box.tga", 9, m_tex1, 1, 1);

		// The material description: the two colours, flag 2 at 0x48, the rest cleared.
		*(sMaterialColourValue*) m_color0 = sMaterialColourValue(0.75f, 0.75f, 0.75f, 0.0f);
		*(sMaterialColourValue*) m_color1 = sMaterialColourValue(1.0f, 1.0f, 1.0f, 0.0f);
		material.m_diffuse = *(sMaterialColourValue*) m_color0;
		material.m_ambient = *(sMaterialColourValue*) m_color1;
		material.m_specular = sMaterialColourValue(0.0f, 0.0f, 0.0f, 0.0f);
		material.m_emissive = sMaterialColourValue(0.0f, 0.0f, 0.0f, 0.0f);
		material.m_power = 0.0f; // original: the opacity (0x44) is left unset
		material.m_transparencyType = tAdditiveColour;
		m_material = gpRenderer->LoadMaterial(material, 0);

		m_mesh->FUN_inline_SetMaterial(m_material);
		m_mesh->FUN_inline_SetNumPrims(m_NumTriangles);
		m_mesh->FUN_inline_SetNumVertices(m_NumVectors);
		m_mesh->FUN_inline_SetVertices(cRenderer::Instance()->CreateVertexBuffer(0xb, m_NumVectors, 1, 1));
		m_mesh->FUN_inline_SetIndices(cRenderer::Instance()->CreatePrimitiveBuffer(tTriangleListPrimitive, m_NumIndices));

		m_mesh->FUN_inline_GetLayers()->FUN_inline_Reset(1);
		m_mesh->FUN_inline_GetLayers()->FUN_inline_AddLayer(0, m_tex1, 0, 3);
		m_mesh->FUN_inline_GetLayers()->FUN_inline_AddLayer(9, m_tex2, 1, 0);
		m_mesh->FUN_inline_SetFlag(0x20);

		GenerateVertices(cObject::m_radius, 0);

		cPrimitiveBuffer* ib = m_mesh->FUN_inline_GetIndices();
		if (ib->Open(0, m_NumIndices, 1) == 1) {
			int n = 0;
			unsigned short* idx = (unsigned short*) cMemorySystem::GetMemorySys()->GetMemoryHigh(0xc00, "Temp indices");
			int base = 0;
			do {
				int col = 0;
				do {
					idx[n++] = (short) (col + base);
					idx[n++] = (short) (col + base + 0x12);
					idx[n++] = (short) (col + base + 1);
					idx[n++] = (short) (col + base);
					idx[n++] = (short) (col + base + (m_XComplexity + 1));
					idx[n++] = (short) (col + base + 0x12);
					col++;
				} while (col < m_XComplexity);
				base += (m_XComplexity + 1);
			} while (base < 0x110);
			ib->FUN_inline_AddIndices(idx, 0x600);
			cMemorySystem::GetMemorySys()->FreeMemory(idx);
			ib->Close(1, 1);
		}
		cRenderer::Instance()->FinaliseRenderGroup(*m_mesh);

		cPS2SoundInterface* sm = cSoundInterface::GetSoundSystem(1);
		String24 fireName("Fire");
		String24 dropName("Drop");
		String24 chargeName("Charge");
		static sFileName fireFile("Game Data\\sounds\\weapons\\tbfire.vag");
		static sFileName dropFile("Game Data\\sounds\\weapons\\tbdrop.vag");
		static sFileName chargeFile("Game Data\\sounds\\weapons\\loops\\tbcharge.vag");
		static sInitSoundEffect fireDesc(fireName, fireFile, m_name);
		static sInitSoundEffect dropDesc(dropName, dropFile, m_name);
		static sInitSoundEffect chargeDesc(chargeName, chargeFile, m_name);
		sm->SfxAddSound((sInitSoundEffect*) &fireDesc, this, 0);
		sm->SfxAddSound((sInitSoundEffect*) &dropDesc, this, 0);
		sm->SfxAddSound((sInitSoundEffect*) &chargeDesc, this, 0);
		m_fire = sm->SfxGetSound(this, &fireName);
		m_fire->SetVol(1.0f, 1.0f);
		m_fire->SetPitch(1.0f);
		m_fire->SetFlags(0x1c0);
		m_fire->StopSound();
		m_drop = sm->SfxGetSound(this, &dropName);
		m_drop->SetVol(1.0f, 1.0f);
		m_drop->SetPitch(1.0f);
		m_drop->SetFlags(0x1c0);
		m_drop->StopSound();
		m_charge = sm->SfxGetSound(this, &chargeName);
		m_charge->SetVol(1.0f, 1.0f);
		m_charge->SetPitch(1.0f);
		m_charge->SetFlags(0x5c0);
		m_charge->StopSound();
	}
	m_flags.FUN_inline_SetFlagNotify(8);
	m_flags.FUN_inline_SetFlag(4);
	cWeapon::InitialiseObject();
	m_flags.FUN_inline_SetMask(~0x1fe000, 0);
}

// FUNCTION: LEGORACERS2 0x48efc0
void cWeaponThunderBall::ShutDownObject()
{
	cWeapon::ShutDownObject();
	cPS2SoundInterface* sm = cSoundInterface::GetSoundSystem(1);
	sm->SfxRemoveSound(m_fire);
	sm->SfxRemoveSound(m_drop);
	sm->SfxRemoveSound(m_charge);
	gpRenderer->UnloadMaterial(m_material);
	gpRenderer->UnloadTexture(m_tex2, 1);
	gpRenderer->UnloadTexture(m_tex1, 1);
	cRenderGroup* mesh = m_mesh;
	if (mesh) {
		delete mesh;
		m_mesh = 0;
	}
}

// FUNCTION: LEGORACERS2 0x48f060
void cWeaponThunderBall::ActivateWeapon(cLegoRacer* p_a)
{
	cWeapon::ActivateWeapon(p_a);
	m_radius = 2.0f;
	m_blastColor0 = cBGRA(0x80, 0x80, 0xff, 0x80);
	m_blastColor1 = cBGRA(0x10, 0x10, 0xff, 0x80);
	m_wavePhase = 0;
	m_state = tThunderBallStateReady;
}

// FUNCTION: LEGORACERS2 0x48f0d0
void cWeaponThunderBall::UseWeapon()
{
	m_unk0x184 = 5;
	m_flags.FUN_inline_ClearFlagNotify(8);
	int i = 0;
	if (0 < gpRaceData->m_numberOfRacers) {
		int* p = &m_hit[0];
		do {
			*p = 0;
			i++;
			p++;
		} while (i < gpRaceData->m_numberOfRacers);
	}
	m_time = 0.0f;
	m_state = tThunderBallStateCharging;
	m_phase = 2;
	m_charge->StartSound();
	Vector* pos = ((cGeneralMobile*) m_unk0x190->GetCurrentMobile())->GetPos();
	m_pos = *pos;
	m_radiusSpeed = 1.2f;
	m_fade = 0.0f;
}

// FUNCTION: LEGORACERS2 0x48f190
void cWeaponThunderBall::DeactivateWeapon()
{
	m_flags.FUN_inline_SetFlagNotify(8);
	cWeapon::DeactivateWeapon();
	m_state = tThunderBallStateReady;
}

// FUNCTION: LEGORACERS2 0x48f1d0
int cWeaponThunderBall::UpdateObject(float p_time)
{
	int r = cWeapon::UpdateObject(p_time);
	int hit = 0;
	// The two input bytes as one word, first byte high (orig: xor ebx; mov bh,[eax]; mov bl,[eax+1]).
	unsigned char* in = (unsigned char*) m_unk0x190->GetControlData(0);
	unsigned short buttons = (unsigned short) (in[0] << 8 | in[1]);

	// The owner's input device, if it is a human player's and has force feedback.
	cInputDevice* dev;
	if (m_unk0x190->m_unk0x68 != 1) {
		dev = 0;
	}
	else {
		cController* rec = gpControlInterface->GetController(m_unk0x190, 0, 0, 1);
		if (!rec) {
			dev = 0;
		}
		else {
			cInputDevice* d = rec->GetRealDevice();
			if (!d) {
				dev = 0;
			}
			else {
				dev = d->IsAForceFeedbackDevice() ? d : 0;
			}
		}
	}

	if (m_phase == 2 && !(buttons & 8)) {
		float time = m_time;
		if (time >= 1.0f) {
			m_drop->StartSound();
			m_phase = 1;
		}
		else {
			m_phase = 0;
		}
	}
	m_time = p_time + m_time;
	m_angle += m_angleSpeed;

	switch (m_state) {
	case tThunderBallStateBlast:
		((cTBEffects*) gTheGameManager.m_pEffectsManager->m_pExplosionManager)->InitiateBlastRing(m_pos, 1.0f, 15.0f, 2.65f, 0.0f, m_blastColor0, m_blastColor1, 0);
		if (dev) {
			dev->ApplyJolt(1.0f);
		}
		m_fire->StartSound();
		m_charge->StopSound();
		if (m_phase == 2) {
			m_unk0x190->HitRacerWithWeapon(6, 255.0f, 0);
		}
		m_unk0x184 = 4;
		m_state = tThunderBallStateFading;
		// fall through
	case tThunderBallStateFading:
		GenerateVertices(m_radius, 2);
		m_radius = m_radius + m_radiusSpeed;
		m_radiusSpeed *= 0.98f;
		if (m_radius > 50.0f) {
			DeactivateWeapon();
		}
		m_fade = 1.0f - m_radius * 0.02f;
		RadiusCollisionCheck(m_state, FloatToInt(m_fade * 255.0f));
		return r;
	case tThunderBallStateCharging: {
		Vector vel;
		if (m_phase != 1) {
			// The cMobilePhysics part at +0x58 (no null check in the original).
			cGeneralMobile* car = (cGeneralMobile*) m_unk0x190->GetCurrentMobile();
			vel = car->GetVel();
			m_pos = *car->GetPos();
			((cTBBody*) ((char*) this + 0x58))->SetPos(m_pos);
			((cTBBody*) ((char*) this + 0x58))->SetVelocity(vel);
			float v = (m_time * 0.5f) / m_ThunderBuildTime;
			if (dev) {
				dev->ApplyConstantForce(0, v < 0.2f ? 0.2f : v);
			}
		}
		else {
			if (dev) {
				dev->RemoveConstantForce();
			}
			cTBBody* body = (cTBBody*) ((char*) this + 0x58);
			body->SetPos(m_pos);
			vel.m_x = 0.0f;
			vel.m_y = 0.0f;
			vel.m_z = 0.0f;
			body->SetVelocity(vel);
			hit = RadiusCollisionCheck(m_state, FloatToInt(m_fade * 255.0f));
		}
		cSoundVoice* charge = m_charge;
		if (m_time < 2.0f) {
			float f = m_time * 0.25f + 0.5f;
			charge->SetVol(f, f);
		}
		else {
			charge->SetVol(1.0f, 1.0f);
		}
		cSoundVoice* charge2 = m_charge;
		if (m_time < 4.0f) {
			charge2->SetPitch(m_time * 0.125f + 0.5f);
			float t = m_time * 0.125f; // oa1: the original names this product (one fp-pseudo entry, schedwhy PSEUDO-ORIG)
			m_fire->SetPitch(t + 0.5f);
		}
		else {
			charge2->SetPitch(1.0f);
			m_fire->SetPitch(1.0f);
		}
		GenerateVertices(m_radius, 1);
		if (m_fade < 1.0f) {
			m_fade = 1.0f / ((float) (int) cAtomPhysics::PhysicsFPS + (float) (int) cAtomPhysics::PhysicsFPS) + m_fade;
		}
		if (m_fade > 1.0f) {
			m_fade = 1.0f;
		}
		m_radius = m_radius + 0.005f;
		if (m_time >= m_ThunderBuildTime || hit) {
			if (dev) {
				dev->RemoveConstantForce();
			}
			m_state = tThunderBallStateBlast;
			m_time = cWeaponThunderBall::m_ThunderBuildTime;
		}
		return r;
	}
	}
	return r;
}

// FUNCTION: LEGORACERS2 0x48f710
int cWeaponThunderBall::RadiusCollisionCheck(int p_state, int p_value)
{
	int result = 0;
	int count = gpRaceData->m_numberOfRacers;
	for (int i = 0; i < count; i++) {
		cLegoRacer* other = (cLegoRacer*) gpRaceData->m_pRacer[i];
		if (other && other != (cLegoRacer*) m_unk0x190) {
			Vector d = m_pos;
			d -= *((cGeneralMobile*) other->GetCurrentMobile())->GetPos();
			float len = sqrtf(d.GetLengthSquared());
			if (!(len > m_radius) && m_hit[i] == 0) {
				float amount = (float) p_value;
				m_hit[i] = 1;
				if (p_state < 3) {
					other->HitRacerWithWeapon(6, amount + amount, 0);
				} else {
					other->HitRacerWithWeapon(6, amount, 0);
				}
				result = 1;
			}
		}
	}
	return result;
}

// A colour scaled by the fade: the original copies the colour into a temporary, scales it in
// place and copies it out as a block.
// FUNCTION: LEGORACERS2 0x48f850
void cWeaponThunderBall::GenerateVertices(float p_radius, int p_mode)
{
	int i;
	cTBVertexBuffer* vb = (cTBVertexBuffer*) m_mesh->m_pVertexBuffer;
	m_params = (float*) gpRenderer->GetMaterial(m_material);
	sMaterialColourValue c = *(sMaterialColourValue*) m_color0;
	c *= m_fade;
	((sMaterialColourValue*) m_params)[0] = c;
	c = *(sMaterialColourValue*) m_color1;
	c *= m_fade;
	((sMaterialColourValue*) m_params)[1] = c;

	if (vb->Open(0, m_NumVectors, 1, 0) != 1) {
		return;
	}
	vb->SetVertex(0);
	if (p_mode == 0) {
		// A unit sphere of 17 x 17 vertices, with the normals and the texture coordinates.
		float v = 0.0f;
		i = 0;
		do {
			float u = 0.0f;
			float ring = sinf((float) i * g_unk0x576a48) * p_radius;
			float fi = (float) i;
			int j = 0;
			do {
				Vector pos;
				pos.m_x = sinf((float) j * g_unk0x576f20) * ring;
				pos.m_y = -(cosf(g_unk0x576a48 * fi) * p_radius);
				pos.m_z = -(cosf((float) j * g_unk0x576f20) * ring);
				vb->SetVector(&pos);
				pos.Normalise();
				vb->SetNormal(&pos);
				sTBUV uv;
				uv.m_u = u;
				uv.m_v = v;
				vb->SetTextureCoord(0, &uv);
				vb->SetNextVertex();
				u = m_GV_UDelta + u;
				j++;
			} while (j <= m_XComplexity);
			v = m_GV_VDelta + v;
			i++;
		} while (i <= m_YComplexity);
	} else {
		// Wobble: every vertex is moved along its normal by an amount from a table of 8 steps
		// rotated by the wave phase.
		float shrink = p_radius * 0.0625f;
		float step = shrink * 0.03125f;
		int phase = m_wavePhase;
		i = 0;
		do {
			int pos0;
			int first;
			phase &= 0xf;
			if (i == 0x10) {
				pos0 = m_wavePhase;
			} else {
				pos0 = phase;
				first = 0;
			}
			if (i == 0x10 || i == 0) {
				first = 1;
			}
			int col = 0;
			do {
				int k;
				if (col == 0x10 || first) {
					k = pos0;
				} else {
					k = phase;
				}
				if (k >= 8) {
					k = 0x10 - k;
				}
				Vector* normal = vb->GetNormal();
				Vector pos = *normal;
				float scale;
				if (p_mode == 2) {
					scale = p_radius;
				} else {
					scale = (float) k * step + (p_radius - shrink);
				}
				pos.m_x = pos.m_x * scale;
				pos.m_y = pos.m_y * scale;
				pos.m_z = pos.m_z * scale;
				vb->SetVector(&pos);
				vb->SetNextVertex();
				phase++;
				phase &= 0xf;
				col++;
			} while (col <= m_XComplexity);
			cRandomInt* rnd = &cRandom::GetRandomWrapper()->m_int1;
			rnd->m_seed = rnd->m_mul * rnd->m_seed + rnd->m_add;
			phase += rnd->m_seed & 7;
			i++;
		} while (i <= m_YComplexity);
		m_wavePhase++;
		if (m_wavePhase > 0x10) {
			m_wavePhase = 0;
		}
	}
	vb->Close(1);
}

// FUNCTION: LEGORACERS2 0x48fbf0
void cWeaponThunderBall::Render()
{
	if (gpCurrentCamera->m_transCullingPlanes.IsSphereInside(&m_pos, m_radius)) {
		int n = gpRenderer->GetZOrder(&m_pos) - 10;
		if (n < 0) {
			n = 0;
		}
		gpRenderer->m_caches[0]->Add(tGenericObject, 0, this, n);
	}
}

// FUNCTION: LEGORACERS2 0x48fc80
void cWeaponThunderBall::RenderDirectly(void* p_a)
{
	Matrix rot;
	rot.RotAnglesToMatrix(m_angle);
	Vector pos;
	if (m_phase == 1 || m_state >= tThunderBallStateBlast) {
		pos = m_pos;
	} else {
		pos = ((cUnk0x48View*) m_unk0x190->GetCurrentMobile()->m_pRenderObject)->m_pos;
	}
	cRenderer::Instance()->SetWorldMatrix(&rot, &pos);
	cRenderer::Instance()->ProcessAndRenderGeometry(*m_mesh);
}

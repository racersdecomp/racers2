#include "speedconv.h"
#include "gamestatics.h"
#include "shockwave.h"
#include "objflags.h"

#include "engineconsts.h"
#include "flare.h"
#include "maths.h"
#include "mathmacros.h"
#include "random.h"
#include "model.h"
#include "terrain.h"
#include "objflags.h"
#include "aisupervisor.h"
#include "soundmanager.h"
#include "unk0x684.h"

#include <math.h>


// Unit 0x489a10 - 0x48b490: the shockwave weapon. The 2 pi initialiser is 0x489a10/0x489a20; every
// global initialiser below has its own jmp thunk (0x489a30, 0x489a50, ...). 0x48a150 - 0x48a1d0 are
// the atexit destructors of the statics in FUN_00489b60. 0x4038d0 / 0x403920 (the empty slots of
// the effect vtables) are folded and not annotated.

// The shared 0x100-entry sine table the ring uses (lazily filled by InitSineTable), defined by
// stubs_u24.cpp until its owner is decompiled.

// GLOBAL: LEGORACERS2 0x533aac
const float cWeaponShockwave::m_ShockBuildTime = 3.0f;
// GLOBAL: LEGORACERS2 0x533ab0
const float cWeaponShockwave::m_ShockFireTime = 4.0f;
// GLOBAL: LEGORACERS2 0x533ab4
const int cWeaponShockwave::m_TotalShocks = 8;
// (0x533b9c is annotated in contactresponse.cpp)
const float g_unk0x533b9c = 0.06666667f;

// GLOBAL: LEGORACERS2 0x575cec
float cWeaponShockwave::m_NextShockTime = cWeaponShockwave::m_ShockFireTime * 0.0625f;

// FUNCTION: LEGORACERS2 0x489ae0
cWeaponShockwave::cWeaponShockwave(sGeneralMobileDesc* p_desc) : cWeapon(p_desc)
{
	m_unk0x180 = 2;
}

// Plays the fire sound / sets up the voice with the usual parameters.
inline void FUN_inline_SetupVoice(cSoundVoice*& p_voice)
{
	p_voice->SetVol(1.0f, 1.0f);
	p_voice->SetPitch(1.0f);
	p_voice->SetFlags(0x140);
	p_voice->StopSound();
}

// The texture member is passed by reference, so the sparks copy re-reads it after the store (REF-1 / CRP-1).
static inline void FUN_inline_SetSparkTexture(cShockwaveParticles& p_sparks, const int& p_tex)
{
	p_sparks.m_tex = p_tex;
}

// FUNCTION: LEGORACERS2 0x489b60
void cWeaponShockwave::InitialiseObject()
{
	if (!(m_flags.FUN_inline_Bits() & 0x800000)) {
		m_ring.Initialise();
		m_unk0x5b0 = gpRenderer->LoadTexture("game data\\arctic\\textures\\snowflakes\\snowflake2.tga", 0, -1, 1, 1);
		FUN_inline_SetSparkTexture(m_sparks, m_unk0x5b0);
		cPS2SoundInterface* sm = cSoundInterface::GetSoundSystem(1);
		static String24 SFXName1("SWCharge"); // original: PS2 static names (ps2db Weapon Shockwave.cpp); the .bss order is a hash walk over them, D37
		static String24 SFXName2("SWFire");
		static String24 SFXName3("SWRumble");
		static sFileName SFXFile1("Game Data\\sounds\\weapons\\swcharge.vag");
		static sFileName SFXFile2("Game Data\\sounds\\weapons\\swfire.vag");
		static sFileName SFXFile3("Game Data\\sounds\\weapons\\swrumble.vag");
		static sInitSoundEffect SFXCharge(SFXName1, SFXFile1, m_name);
		static sInitSoundEffect SFXFire(SFXName2, SFXFile2, m_name);
		static sInitSoundEffect SFXRumble(SFXName3, SFXFile3, m_name);
		sm->SfxAddSound((sInitSoundEffect*) &SFXCharge, this, 0);
		sm->SfxAddSound((sInitSoundEffect*) &SFXFire, this, 0);
		sm->SfxAddSound((sInitSoundEffect*) &SFXRumble, this, 0);
		m_unk0x6b0 = sm->SfxGetSound(this, &SFXName1);
		m_unk0x6b4 = sm->SfxGetSound(this, &SFXName2);
		m_unk0x6b8 = sm->SfxGetSound(this, &SFXName3);
		m_unk0x6b0->SetVol(1.0f, 1.0f);
		m_unk0x6b0->SetPitch(1.0f);
		m_unk0x6b0->SetFlags(0x140);
		m_unk0x6b0->StopSound();
		m_unk0x6b4->SetVol(1.0f, 1.0f);
		m_unk0x6b4->SetPitch(1.0f);
		m_unk0x6b4->SetFlags(0x140);
		m_unk0x6b4->StopSound();
		m_unk0x6b8->SetVol(1.0f, 1.0f);
		m_unk0x6b8->SetPitch(1.0f);
		m_unk0x6b8->SetFlags(0x140);
		m_unk0x6b8->StopSound();
	}

	cWeapon::InitialiseObject();
	m_flags.FUN_inline_SetFlagNotify(8);

	m_flags.FUN_inline_SetFlag(4);

	m_unk0x6ac = 0;
}

// FUNCTION: LEGORACERS2 0x48a1e0
void cWeaponShockwave::ShutDownObject()
{
	cWeapon::ShutDownObject();
	cPS2SoundInterface* sm = cSoundInterface::GetSoundSystem(1);
	sm->SfxRemoveSound(m_unk0x6b8);
	sm->SfxRemoveSound(m_unk0x6b4);
	sm->SfxRemoveSound(m_unk0x6b0);
	gpRenderer->UnloadTexture(m_unk0x5b0, 1);
	m_ring.Shutdown();
	m_sparks.Shutdown();
}

// FUNCTION: LEGORACERS2 0x48a260
void cWeaponShockwave::UseWeapon()
{
	m_unk0x184 = 5;
	m_flags.FUN_inline_ClearFlagNotify(8);

	m_unk0x188 = 1;
	m_unk0x6a4 = 0;
	m_unk0x6a8 = 0;
	m_unk0x6ac = 0;
	m_unk0x6b0->StartSound();
}

// FUNCTION: LEGORACERS2 0x48a2b0
void cWeaponShockwave::DeactivateWeapon()
{
	m_flags.FUN_inline_SetFlagNotify(8);

	cWeapon::DeactivateWeapon();
	m_sparks.Shutdown();
}

// FUNCTION: LEGORACERS2 0x48a2f0
int cWeaponShockwave::UpdateObject(float p_time)
{
	int r = cWeapon::UpdateObject(p_time);
	if (m_unk0x184 >= 5) {
		Vector pos = ((cUnk0x48View*) m_unk0x190->GetCurrentMobile()->m_pRenderObject)->m_pos;
		int i;

		switch (m_unk0x188) {
		case 1:
			for (i = 0; i < 6; i++) {
				m_unk0x670[i] = (float) i * 10.0f + 80.0f;
				m_unk0x688[i] = 0;
			}

			m_unk0x6a0 = 0.75f;
			m_sparks.Initialise(p_time, m_ShockBuildTime);
			m_sparks.Update(0.0f, m_ShockBuildTime);
			m_unk0x188 = 2;
			break;
		case 2: {
			m_unk0x6a4 = p_time + m_unk0x6a4;
			for (i = 0; i < 6; i++) {
				m_unk0x688[i] += (i & 1) ? 1 : -1;
				if (m_ShockBuildTime * 0.7f > m_unk0x6a4) {
					m_unk0x670[i] = m_unk0x670[i] - m_unk0x6a0;
					if (m_unk0x670[i] < 5.0f) {
						m_unk0x670[i] = m_unk0x670[i] + 60.0f;
					}
				} else if (m_unk0x670[i] > 5.0f) {
					m_unk0x670[i] = m_unk0x670[i] - m_unk0x6a0;
				}
			}

			m_unk0x6a0 *= 1.01f;
			m_sparks.Update(m_unk0x6a4, m_ShockBuildTime);
			if (m_unk0x6a4 >= m_ShockBuildTime) {
				m_unk0x188 = 3;
				m_unk0x6a4 = 0;
				gTheGameManager.m_pEffectsManager->m_pCameraShaker->StartGlobalShake(m_ShockFireTime, 10.0f, 0);
				cUnk0x48View* model = ((cUnk0x48View*) m_unk0x190->GetCurrentMobile()->m_pRenderObject);
				// effectspawner.cpp types the 5th argument int (0x3c23d70a = 0.01f) and the last one int (a position).
				cBGRA orange(0xffff4000);
				cBGRA yellow(0xffffff00);
				Vector up;
				up.m_x = 0;
				up.m_y = 1.0f;
				up.m_z = 0;
				((cExplosionManager*) gTheGameManager.m_pEffectsManager->m_pExplosionManager)->InitiateBlastRing(*((Vector*) &up), 2.5f, 15.0f, 3.0f, 0.01f, yellow, orange, &model->m_pos);
				cBGRA spark(0xffffff00);
				((cExplosionManager*) gTheGameManager.m_pEffectsManager->m_pExplosionManager)->InitiateScreenFlash(spark, (Vector*) &pos, 2.0f, 500.0f);
				m_sparks.Shutdown();
				m_unk0x6b4->StartSound();
				break;
			}

			break;
		}
		case 3: {
			for (i = 0; i < 6; i++) {
				m_unk0x688[i] += (i & 1) ? 1 : -1;
				if (m_unk0x670[i] > 5.0f) {
					m_unk0x670[i] = m_unk0x670[i] - m_unk0x6a0;
				}
			}

			m_unk0x6a0 *= 1.01f;
			if (m_unk0x6ac < m_TotalShocks) {
				if (m_unk0x6ac == 2) {
					m_unk0x6b8->StartSound();
				}

				m_unk0x6a8 = p_time + m_unk0x6a8;
				if (m_unk0x6a8 >= m_NextShockTime) {
					ShockThemCars();
					m_unk0x6a8 = m_unk0x6a8 - m_NextShockTime;
				}
			}

			m_unk0x6a4 = p_time + m_unk0x6a4;
			if (m_unk0x6a4 >= m_ShockFireTime) {
				DeactivateWeapon();
				break;
			}

			break;
		}
		}

		return 1;
	}

	return r;
}

// FUNCTION: LEGORACERS2 0x48a650
void cWeaponShockwave::Render()
{
	if (m_unk0x184 == 5 && m_unk0x188 != 1) {
		Vector raw = ((cUnk0x48View*) m_unk0x190->GetCurrentMobile()->m_pRenderObject)->m_pos;
		Vector top = raw;
		top.m_y = raw.m_y + 1.0f;

		for (int i = 0; i < 6; i++) {
			float scale = FMUL(FADD(FMUL(FMUL(m_unk0x670[i], 0.0125f), 0.5f), 0.5f), 30.0f);
			m_ring.Render(m_unk0x670[i], scale, CalculateRingColour(m_unk0x670[i]), m_unk0x688[i], top);
		}

		m_sparks.Render(raw);
	}
}

// FUNCTION: LEGORACERS2 0x48a730
void cWeaponShockwave::ShockThemCars()
{
	int count = gpRaceData->m_count;
	if (count > 0) {
		for (int i = 0; i < count; i++) {
			cLegoRacer* kart = gpRaceData->m_players[i];
			if (kart != m_unk0x190) {
				kart->HitRacerWithWeapon(m_unk0x180, 0.0f, 0);
			}
		}
	}

	m_unk0x6ac++;
}

// A colour value of the material description, built as a temporary and copied as one block.

// FUNCTION: LEGORACERS2 0x48a7a0
void cShockwaveRing::Initialise()
{
	sMaterialInfo mat;
	mat.m_diffuse = sMaterialColourValue(0.0f, 0.0f, 0.0f, 0.0f);
	mat.m_ambient = sMaterialColourValue(0.0f, 0.0f, 0.0f, 0.0f);
	mat.m_specular = sMaterialColourValue(0.0f, 0.0f, 0.0f, 0.0f);
	mat.m_emissive = sMaterialColourValue(1.0f, 1.0f, 1.0f, 1.0f);
	mat.m_power = 0.0f;
	mat.m_transparency = 0.0f;
	mat.m_transparencyType = tSaturativeColour;

	m_count = 0;
	m_material = gpRenderer->LoadMaterial(mat, 0);
	m_tex = gpRenderer->LoadTexture("Game Data\\Common\\Effects\\Common\\Textures\\shockwave\\shock0001.tga", 0, -1, 1, 1);
	m_mesh = new cRenderGroup();
	m_mesh->FUN_inline_SetNumVertices(99);
	m_mesh->FUN_inline_SetNumPrims(0x80);
	m_mesh->FUN_inline_SetMaterial(m_material);
	m_mesh->FUN_inline_SetFlag(0x20);
	m_mesh->FUN_inline_GetLayers()->FUN_inline_Reset(1);
	m_mesh->FUN_inline_GetLayers()->FUN_inline_AddLayer(0, m_tex, 0, 3);

	m_mesh->FUN_inline_SetVertices(cRenderer::Instance()->CreateVertexBuffer(9, 0x63, 1, 1));
	m_mesh->FUN_inline_SetIndices(cRenderer::Instance()->CreatePrimitiveBuffer(tTriangleListPrimitive, 0x180));
	FillRingVertexBuffer((cShockVB*) m_mesh->FUN_inline_GetVertices(), 1.0f, 1.0f, 0, 0);
	if (m_mesh->FUN_inline_GetIndices()->Open(0, 0, 1) == 1) {
		int base = 0;
		unsigned short* out = m_mesh->FUN_inline_GetIndices()->m_vertexIndices;
		for (int quad = 0x20; quad != 0; quad--) {
			for (int n = 2; n != 0; n--) {
				*out++ = base;
				*out++ = base + 1;
				*out++ = base + 3;
				*out++ = base + 1;
				*out++ = base + 4;
				*out++ = base + 3;
				base++;
			}

			base++;
		}

		m_mesh->FUN_inline_GetIndices()->Close(1, 1);
	}

	cRenderer::Instance()->FinaliseRenderGroup(*m_mesh);
}

// FUNCTION: LEGORACERS2 0x48aa00
int cShockwaveRing::Update()
{
	m_count = 0;
	return 1;
}

// Rotation from a vector part and w (0x48aa10 copies the vector temporary as a whole).

// FUNCTION: LEGORACERS2 0x48aa10
void cShockwaveRing::RenderDirectly(void* p_a)
{
	sShockRingEntry* entry = (sShockRingEntry*) p_a;
	cActiveLights lights;
	lights.m_lightMask = 0;
	m_count = 0;
	FillRingVertexBuffer((cShockVB*) m_mesh->FUN_inline_GetVertices(), entry->m_unk0x14, entry->m_unk0x18, 1, entry->m_unk0x0c);
	float level = entry->m_unk0x10;
	gpRenderer->GetMaterial(m_material)->m_emissive = sMaterialColourValue(level, level, 0.0f, level);

	gpRenderer->SetWorldMatrix(&Quaternion(Vector(0.0f, 0.0f, 0.0f), 1.0f), &entry->m_unk0x00);
	gpRenderer->SetupLights(&Vector(0.0f, 0.0f, 0.0f), 0.0f, 0, lights);
	gpRenderer->ProcessAndRenderGeometry(*m_mesh);
}

// FUNCTION: LEGORACERS2 0x48ab40
void cShockwaveRing::Shutdown()
{
	cRenderGroup* mesh = m_mesh;
	if (mesh) {
		mesh->~cRenderGroup();
		operator delete(mesh);
	}

	gpRenderer->UnloadTexture(m_tex, 1);
	gpRenderer->UnloadMaterial(m_material);
}

// Builds the ring's strip of 33 columns of 3 vertices, each column displaced by the noise table.
// FUNCTION: LEGORACERS2 0x48ab80
void cShockwaveRing::FillRingVertexBuffer(cShockVB* p_vb, float p_radius, float p_height, int p_lockFlags, int p_angle)
{
	float half = p_height * 0.5f;
	p_height = half;
	float step = -((half + half) * 0.5f);
	p_angle &= 0xff;
	p_vb->SetDirectAccess(p_lockFlags);
	if (p_vb->Open(0, 0, 1, 0) == 1) {
		p_vb->SetVertex(0);
		float uv[2];
		uv[0] = 0.0f;
		for (int i = 0x21; i != 0; i--) {
			Vector pos;
			pos.m_x = SineLookup(p_angle) * p_radius;
			int j = p_angle + 0x40;
			if (j > 0xff) {
				j -= 0x100;
			}

			pos.m_z = SineLookup(j) * p_radius;
			uv[1] = 0.0f;
			float y = p_height;
			for (int layer = 3; layer != 0; layer--) {
				pos.m_y = y;
				p_vb->SetVector(&pos);
				p_vb->SetTextureCoord(0, uv);
				p_vb->SetNextVertex();
				y += step;
				uv[1] += 0.5f;
			}

			uv[0] += g_unk0x52f49c;
			p_angle = (p_angle + 8) & 0xff;
		}

		p_vb->Close(1);
	}

	p_vb->SetDirectAccess(0);
}

// FUNCTION: LEGORACERS2 0x48ad00
void cShockwaveRing::Render(float p_radius, float p_height, float p_size, int p_angle, const Vector& p_pos)
{
	float size = p_size * 0.5f;
	sShockRingEntry* entry = &m_entries[m_count];
	if (size == 0.0f || m_count >= 6) {
		return;
	}

	entry->m_unk0x14 = p_radius;
	entry->m_unk0x10 = size;
	entry->m_unk0x0c = p_angle;
	entry->m_unk0x00 = p_pos;
	entry->m_unk0x18 = p_height;
	int depth = gpRenderer->GetZOrder((Vector*) &p_pos);
	gpRenderer->m_caches[0]->Add(tEffectRenderer, entry, this, depth);
	m_count++;
}

// FUNCTION: LEGORACERS2 0x48ada0
float cWeaponShockwave::CalculateRingColour(float p_dist)
{
	if (p_dist > 80.0f) {
		return 0.0f;
	}

	if (p_dist < 5.0f) {
		return 0.0f;
	}

	if (p_dist > 20.0f) {
		return 1.0f - (p_dist - 20.0f) * 0.016666668f;
	}

	return 1.0f - (20.0f - p_dist) * g_unk0x533b9c;
}

// p_v *= p_s with the scale read through a reference (reloaded after every store).
static inline void ShockScale(Vector& p_v, const float& p_s)
{
	p_v.m_x *= p_s;
	p_v.m_y *= p_s;
	p_v.m_z *= p_s;
}

// FUNCTION: LEGORACERS2 0x48ae20
void cShockwaveParticles::Initialise(float p_a, float p_b)
{
	cTextureRect tex(m_tex, sVec2(0.0f, 1.0f), sVec2(1.0f, 0.0f));
	Shutdown();
	m_count = 0;
	Vector v(0.0f, 0.0f, 0.0f);
	m_unk0x400 = v;
	v.FUN_inline_Set(0.0f, 0.01f, 0.0f);
	m_unk0x3f4 = v;
	m_unk0x418 = 0.005f;

	for (int i = 0; i < 0xfa; i++) {
		cParticle* node = gParticleManager.GetParticle();
		if (!node) {
			return;
		}

		float a = gRandom()->FUN_inline_Scaled(g_pi + g_pi);
		float b = gRandom()->FUN_inline_Scaled(g_pi + g_pi);
		float speed = gRandom()->FUN_inline_Scaled(5.0f) + 1e+01f;
		v.m_x = FMUL(sinf(b), sinf(a)) * speed;
		v.m_y = -(cosf(b) * speed);
		v.m_z = FMUL(sinf(b), cosf(a)) * speed;
		*(Vector*) node->m_userFloats = v;
		node->FUN_0048b0c0(0xffff8000);
		node->FUN_inline_SetSize(0.25f, 0.25f);
		node->m_transparency = tSaturativeColour;
		node->m_texture = tex;

		Vector unit;
		unit = v;
		unit.Normalise();
		unit *= 3.0f;
		v -= unit;
		float k = 1.0f / (p_b / p_a);
		ShockScale(v, k);
		node->GetVelocity() = v;
		m_nodes[m_count] = node;
		m_count++;
	}
}

// FUNCTION: LEGORACERS2 0x48b0d0
int cShockwaveParticles::Update(float p_time, float p_total)
{
	if (m_count > 0) {
		cBGRA colors[4];
		colors[0] = cBGRA(0xffff3000);
		colors[1] = cBGRA(0xffff4000);
		colors[2] = cBGRA(0xffff5000);
		colors[3] = cBGRA(0xffff6000);

		float rise = p_total * g_unk0x52f49c;
		float fall = p_total * 0.9f;
		float fade;
		if (p_time < rise) {
			fade = p_time / rise;
		} else if (p_time < fall) {
			fade = 1.0f;
		} else {
			fade = (p_total - p_time) / (p_total - fall);
		}

		fade = fade * 255.0f;
		for (int corner = 0; corner < 4; corner++) {
			colors[corner].FUN_inline_Scale(FUN_inline_ClampByte(FloatToInt(fade)));
		}

		m_unk0x3f4.m_y = m_unk0x3f4.m_y + m_unk0x418;
		m_unk0x418 = m_unk0x418 + 0.0025f;
		Matrix rot;
		rot.RotAnglesToMatrix(m_unk0x3f4);
		Vector axisX;
		axisX.FUN_inline_Set(rot.m_m[0][0], rot.m_m[1][0], rot.m_m[2][0]);
		Vector axisZ;
		axisZ.FUN_inline_Set(rot.m_m[0][2], rot.m_m[1][2], rot.m_m[2][2]);

		cParticle** nodes = m_nodes;
		for (int i = 0; i < m_count; i++) {
			cParticle* node = nodes[i];
			Vector* rel = (Vector*) node->m_userFloats;
			*rel -= node->GetVelocity();
			node->GetPosition().m_x = axisX.m_y * rel->m_y + (axisX.m_x * rel->m_x + rel->m_z * axisX.m_z);
			node->GetPosition().m_y = rel->m_y;
			node->GetPosition().m_z = axisZ.m_y * rel->m_y + (axisZ.m_x * rel->m_x + (axisZ.m_z * rel->m_z));
			nodes[i]->m_colour = colors[i & 3];
		}

		m_unk0x40c = Vector(0.0f, 0.0f, 0.0f);
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x48b2e0
void cShockwaveParticles::Render(Vector& p_pos)
{
	m_unk0x400 = p_pos;
	int z = gpRenderer->GetZOrder(&m_unk0x400);
	cRenderer* view = gpRenderer;
	view->m_caches[0]->Add(tEffectRenderer, 0, this, z);
}

// The node offset update of 0x48b330.
static inline void FUN_inline_SparkMove(Vector* p_v, const Vector& p_d)
{
	p_v->m_x = p_d.m_x + p_v->m_x;
	p_v->m_y = p_d.m_y + p_v->m_y;
	p_v->m_z = p_d.m_z + p_v->m_z;
}

// FUNCTION: LEGORACERS2 0x48b330
void cShockwaveParticles::RenderDirectly(void* p_a)
{
	Vector delta = m_unk0x400;
	cParticle** node = m_nodes;
	delta -= m_unk0x40c;
	if (m_count > 0) {
		gpRenderer->SetRenderPipeline(tParticleRendering);
		gpRenderer->SetupParticleRendering(m_tex, (*node)->m_transparency, (*node)->FUN_inline_GetXSize(), (*node)->FUN_inline_GetMaxSize());
		for (int i = 0; i < m_count; i++, node++) {
			FUN_inline_SparkMove(&(*node)->m_position, delta);
			gpRenderer->RenderParticle(**node);
		}

		gpRenderer->SetRenderPipeline(tUndoParticleRendering);
	}

	m_unk0x40c = delta;
}

// FUNCTION: LEGORACERS2 0x48b440
void cShockwaveParticles::Shutdown()
{
	for (int i = 0; i < m_count; i++) {
		gParticleManager.FreeParticle(m_nodes[i]);
		m_nodes[i] = 0;
	}

	m_count = 0;
}

// Not annotated: this slot points at the stealth unit's identical forwarder 0x48e020.
// FUNCTION: LEGORACERS2 0x48e020 FOLDED
void cWeaponShockwave::ActivateWeapon(cLegoRacer* p_a)
{
	cWeapon::ActivateWeapon(p_a);
}

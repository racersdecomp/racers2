// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x533a9c
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "speedconv.h"
#include "gamestatics.h"
#include "shockwave.h"
#include "objflags.h"

#include "engineconsts.h"
#include "flare.h"
#include "maths.h"
#include "random.h"
#include "rendererview.h"
#include "terrain.h"
#include "objflags.h"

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
// GLOBAL: LEGORACERS2 0x533b98
const float g_unk0x533b98 = 1.01f;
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
	p_voice->VTable0x18(1.0f, 1.0f);
	p_voice->VTable0x1c(1.0f);
	p_voice->VTable0x08(0x140);
	p_voice->VTable0x38();
}

// The texture member is passed by reference, so the sparks copy re-reads it after the store (REF-1 / CRP-1).
static inline void FUN_inline_SetSparkTexture(cShockwaveParticles& p_sparks, const int& p_tex)
{
	p_sparks.m_tex = p_tex;
}

// FUNCTION: LEGORACERS2 0x489b60
void cWeaponShockwave::InitialiseObject()
{
	if (!(m_flags & 0x800000)) {
		m_ring.Initialise();
		m_unk0x5b0 = g_renderer->LoadTexture("game data\\arctic\\textures\\snowflakes\\snowflake2.tga", 0, -1, 1, 1);
		FUN_inline_SetSparkTexture(m_sparks, m_unk0x5b0);
		cUnk0x4af2f0* sm = FUN_004af2f0(1);
		static String24 SFXName1("SWCharge"); // PS2 names (the .bss order is a hash walk over them, D37)
		static String24 SFXName2("SWFire");
		static String24 SFXName3("SWRumble");
		static sFileName SFXFile1("Game Data\\sounds\\weapons\\swcharge.vag");
		static sFileName SFXFile2("Game Data\\sounds\\weapons\\swfire.vag");
		static sFileName SFXFile3("Game Data\\sounds\\weapons\\swrumble.vag");
		static sInitSoundEffect SFXCharge(m_name, SFXName1, SFXFile1);
		static sInitSoundEffect SFXFire(m_name, SFXName2, SFXFile2);
		static sInitSoundEffect SFXRumble(m_name, SFXName3, SFXFile3);
		sm->SfxAddSound((sSoundDesc*) &SFXCharge, this, 0);
		sm->SfxAddSound((sSoundDesc*) &SFXFire, this, 0);
		sm->SfxAddSound((sSoundDesc*) &SFXRumble, this, 0);
		m_unk0x6b0 = sm->VTable0x44(this, &SFXName1);
		m_unk0x6b4 = sm->VTable0x44(this, &SFXName2);
		m_unk0x6b8 = sm->VTable0x44(this, &SFXName3);
		m_unk0x6b0->VTable0x18(1.0f, 1.0f);
		m_unk0x6b0->VTable0x1c(1.0f);
		m_unk0x6b0->VTable0x08(0x140);
		m_unk0x6b0->VTable0x38();
		m_unk0x6b4->VTable0x18(1.0f, 1.0f);
		m_unk0x6b4->VTable0x1c(1.0f);
		m_unk0x6b4->VTable0x08(0x140);
		m_unk0x6b4->VTable0x38();
		m_unk0x6b8->VTable0x18(1.0f, 1.0f);
		m_unk0x6b8->VTable0x1c(1.0f);
		m_unk0x6b8->VTable0x08(0x140);
		m_unk0x6b8->VTable0x38();
	}

	cWeapon::InitialiseObject();
	if ((m_flags & 8) != 8) {
		m_flags |= 8;
		if (!(m_flags & 8)) {
			m_flags |= 0x2000000;
		}
	}

	if ((m_flags & 4) != 4) {
		m_flags |= 4;
	}

	m_unk0x6ac = 0;
}

// FUNCTION: LEGORACERS2 0x48a1e0
void cWeaponShockwave::ShutDownObject()
{
	cWeapon::ShutDownObject();
	cUnk0x4af2f0* sm = FUN_004af2f0(1);
	sm->VTable0x3c(m_unk0x6b8);
	sm->VTable0x3c(m_unk0x6b4);
	sm->VTable0x3c(m_unk0x6b0);
	g_renderer->UnloadTexture(m_unk0x5b0, 1);
	m_ring.Shutdown();
	m_sparks.Shutdown();
}

// FUNCTION: LEGORACERS2 0x48a260
void cWeaponShockwave::UseWeapon()
{
	m_unk0x184 = 5;
	FUN_inline_ClearFlagNotify(&m_flags, 8);

	m_unk0x188 = 1;
	m_unk0x6a4 = 0;
	m_unk0x6a8 = 0;
	m_unk0x6ac = 0;
	m_unk0x6b0->VTable0x34();
}

// FUNCTION: LEGORACERS2 0x48a2b0
void cWeaponShockwave::DeactivateWeapon()
{
	if ((m_flags & 8) != 8) {
		m_flags |= 8;
		if (!(m_flags & 8)) {
			m_flags |= 0x2000000;
		}
	}

	cWeapon::DeactivateWeapon();
	m_sparks.Shutdown();
}

// FUNCTION: LEGORACERS2 0x48a2f0
int cWeaponShockwave::UpdateObject(float p_time)
{
	int r = cWeapon::UpdateObject(p_time);
	if (m_unk0x184 >= 5) {
		char* body = *(char**) (*(char**) ((char*) m_unk0x190 + 0x1e8) + 0x48);
		Vector pos = *(Vector*) (body + 0x9c);
		int i;

		switch (m_unk0x188) {
		case 1:
			for (i = 0; i < 6; i++) {
				m_unk0x670[i] = (float) i * 10.0f + 80.0f;
				m_unk0x688[i] = 0;
			}

			m_unk0x6a0 = 0.75f;
			m_sparks.FUN_0048ae20(p_time, m_ShockBuildTime);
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

			float shrink = m_unk0x6a0;
			m_unk0x6a0 = shrink * g_unk0x533b98;
			m_sparks.Update(m_unk0x6a4, m_ShockBuildTime);
			if (m_unk0x6a4 >= m_ShockBuildTime) {
				m_unk0x188 = 3;
				m_unk0x6a4 = 0;
				g_unk0x55449c->m_unk0x68->StartGlobalShake(m_ShockFireTime, 10.0f, 0);
				char* body2 = *(char**) (*(char**) ((char*) m_unk0x190 + 0x1e8) + 0x48);
				// effectspawner.cpp types the 5th argument int (0x3c23d70a = 0.01f) and the last one int (a position).
				sColour orange;
				*(unsigned int*) &orange = 0xffff4000;
				sColour yellow;
				*(unsigned int*) &yellow = 0xffffff00;
				Vector up;
				up.m_x = 0;
				up.m_y = 1.0f;
				up.m_z = 0;
				((cExplosionManager*) g_unk0x55449c->m_unk0x64)->InitiateBlastRing((Vector*) &up, 2.5f, 15.0f, 3.0f, 0.01f, yellow, orange, (int) (body2 + 0x9c));
				sColour spark;
				*(unsigned int*) &spark = 0xffffff00;
				((cExplosionManager*) g_unk0x55449c->m_unk0x64)->InitiateScreenFlash(spark, (Vector*) &pos, 2.0f, 500.0f);
				m_sparks.Shutdown();
				m_unk0x6b4->VTable0x34();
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

			float shrink = m_unk0x6a0;
			m_unk0x6a0 = shrink * g_unk0x533b98;
			if (m_unk0x6ac < m_TotalShocks) {
				if (m_unk0x6ac == 2) {
					m_unk0x6b8->VTable0x34();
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
		char* body = *(char**) (*(char**) ((char*) m_unk0x190 + 0x1e8) + 0x48);
		Vector* owner = (Vector*) (body + 0x9c);
		Vector raw = *owner;
		Vector top = raw;
		top.m_y = raw.m_y + 1.0f;

		for (int i = 0; i < 6; i++) {
			float t = m_unk0x670[i];
			float scale = (((t * 0.0125f) * g_unk0x52f408) + 0.5f) * 30.0f; // match-only: the named 0.5 stops VC6 folding 0.0125 * 0.5
			m_ring.Render(m_unk0x670[i], scale, CalculateRingColour(t), m_unk0x688[i], &top);
		}

		m_sparks.Render(&raw);
	}
}

// FUNCTION: LEGORACERS2 0x48a730
void cWeaponShockwave::ShockThemCars()
{
	int count = gpRaceData->m_count;
	if (count > 0) {
		for (int i = 0; i < count; i++) {
			cLegoRacer* kart = (cLegoRacer*) gpRaceData->m_karts[i];
			if ((cWeaponOwner*) kart != m_unk0x190) {
				kart->HitRacerWithWeapon(m_unk0x180, 0.0f, 0);
			}
		}
	}

	m_unk0x6ac++;
}

// A colour value of the material description, built as a temporary and copied as one block.
struct sShockColour : public sMaterialColourValue {
	sShockColour(float p_r, float p_g, float p_b, float p_a)
	{
		m_r = p_r;
		m_g = p_g;
		m_b = p_b;
		m_a = p_a;
	}
};

// FUNCTION: LEGORACERS2 0x48a7a0
void cShockwaveRing::Initialise()
{
	sMaterialInfo mat;
	mat.m_diffuse = sShockColour(0.0f, 0.0f, 0.0f, 0.0f);
	mat.m_ambient = sShockColour(0.0f, 0.0f, 0.0f, 0.0f);
	mat.m_specular = sShockColour(0.0f, 0.0f, 0.0f, 0.0f);
	mat.m_emissive = sShockColour(1.0f, 1.0f, 1.0f, 1.0f);
	mat.m_power = 0.0f;
	mat.m_unk0x44 = 0.0f;
	mat.m_unk0x48 = 4;

	m_count = 0;
	m_material = g_renderer->LoadMaterial(&mat, 0);
	m_tex = g_renderer->LoadTexture("Game Data\\Common\\Effects\\Common\\Textures\\shockwave\\shock0001.tga", 0, -1, 1, 1);
	m_mesh = new cRenderGroup();
	m_mesh->FUN_inline_SetNumVertices(99);
	m_mesh->FUN_inline_SetNumPrims(0x80);
	m_mesh->FUN_inline_SetMaterial(m_material);
	m_mesh->FUN_inline_SetFlag(0x20);
	m_mesh->m_layers.FUN_inline_Reset(1);
	m_mesh->m_layers.FUN_inline_AddLayer(0, m_tex, 0, 3);

	m_mesh->FUN_inline_SetVertices((cVertexBufferView*) FUN_inline_Renderer()->VTable0x44(9, 0x63, 1, 1));
	m_mesh->FUN_inline_SetIndices(FUN_inline_Renderer()->VTable0x100(0, 0x180));
	FillRingVertexBuffer((cShockVB*) m_mesh->FUN_inline_GetVertices(), 1.0f, 1.0f, 0, 0);
	if (m_mesh->FUN_inline_GetIndices()->VTable0x04(0, 0, 1) == 1) {
		int base = 0;
		short* out = m_mesh->FUN_inline_GetIndices()->m_unk0x10;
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

		m_mesh->FUN_inline_GetIndices()->VTable0x08(1, 1);
	}

	FUN_inline_Renderer()->VTable0x48(m_mesh);
}

// FUNCTION: LEGORACERS2 0x48aa00
int cShockwaveRing::Update()
{
	m_count = 0;
	return 1;
}

// Rotation from a vector part and w (0x48aa10 copies the vector temporary as a whole).
struct sShockQuat : Quaternion {
	sShockQuat(const Vector& p_v, float p_w)
	{
		*(Vector*) this = p_v;
		m_w = p_w;
	}
};

// Material colour (four floats at material + 0x30).
struct sShockColor {
	float m_r;
	float m_g;
	float m_b;
	float m_a;
};

// The renderer's light selection for a position (cf. worldrain sRainLights), cleared by its constructor.
struct sShockLights {
	// The original zeroes +0x04..+0x0c before +0x00 (store order of 0x48aa10).
	sShockLights()
	{
		m_unk0x04 = 0.0f;
		m_unk0x08 = 0.0f;
		m_unk0x0c = 0.0f;
		m_unk0x00 = 0.0f;
	}
	float m_unk0x00;
	float m_unk0x04;
	float m_unk0x08;
	float m_unk0x0c;
};

// FUNCTION: LEGORACERS2 0x48aa10
void cShockwaveRing::RenderDirectly(int p_a)
{
	sShockRingEntry* entry = (sShockRingEntry*) p_a;
	sShockLights lights;
	m_count = 0;
	FillRingVertexBuffer((cShockVB*) m_mesh->FUN_inline_GetVertices(), entry->m_unk0x14, entry->m_unk0x18, 1, entry->m_unk0x0c);
	sShockColor color;
	float level = entry->m_unk0x10;
	color.m_r = level;
	color.m_g = level;
	color.m_b = 0.0f;
	color.m_a = level;
	*(sShockColor*) ((char*) g_renderer->GetMaterial(m_material) + 0x30) = color;

	g_renderer->VTable0x2c(&sShockQuat(Vector(0.0f, 0.0f, 0.0f), 1.0f), &entry->m_unk0x00);
	g_renderer->VTable0x3c(&Vector(0.0f, 0.0f, 0.0f), 0.0f, 0, (int*) &lights);
	g_renderer->VTable0x4c(m_mesh);
}

// FUNCTION: LEGORACERS2 0x48ab40
void cShockwaveRing::Shutdown()
{
	cRenderGroup* mesh = m_mesh;
	if (mesh) {
		mesh->~cRenderGroup();
		operator delete(mesh);
	}

	g_renderer->UnloadTexture(m_tex, 1);
	g_renderer->UnloadMaterial(m_material);
}

// Builds the ring's strip of 33 columns of 3 vertices, each column displaced by the noise table.
// FUNCTION: LEGORACERS2 0x48ab80
void cShockwaveRing::FillRingVertexBuffer(cShockVB* p_vb, float p_radius, float p_height, int p_lockFlags, unsigned int p_angle)
{
	float half = p_height * 0.5f;
	p_height = half;
	float step = -((half + half) * 0.5f);
	p_angle &= 0xff;
	p_vb->VTable0x1c(p_lockFlags);
	if (p_vb->VTable0x04(0, 0, 1, 0) == 1) {
		p_vb->VTable0x4c(0);
		float uv[2];
		uv[0] = 0.0f;
		for (int i = 0x21; i != 0; i--) {
			Vector pos;
			if (!g_sineTableReady) {
				InitSineTable(g_sineTable, 0x100);
				g_sineTableReady = 1;
			}

			float sinA = g_sineTable[p_angle]; // match-only (lastmile: operand-order tie)
			pos.m_x = sinA * p_radius;
			int j = p_angle + 0x40;
			if (j > 0xff) {
				j -= 0x100;
			}

			if (!g_sineTableReady) {
				InitSineTable(g_sineTable, 0x100);
				g_sineTableReady = 1;
			}

			float cosA = g_sineTable[j]; // match-only (lastmile: operand-order tie)
			pos.m_z = cosA * p_radius;
			uv[1] = 0.0f;
			float y = p_height;
			for (int layer = 3; layer != 0; layer--) {
				pos.m_y = y;
				p_vb->VTable0x78(&pos);
				p_vb->VTable0x90(0, uv);
				p_vb->VTable0x50();
				y += step;
				uv[1] += 0.5f;
			}

			uv[0] += g_unk0x52f49c;
			p_angle = (p_angle + 8) & 0xff;
		}

		p_vb->VTable0x08(1);
	}

	p_vb->VTable0x1c(0);
}

// FUNCTION: LEGORACERS2 0x48ad00
void cShockwaveRing::Render(float p_radius, float p_height, float p_size, unsigned int p_angle, const Vector* p_pos)
{
	float size = p_size * 0.5f;
	sShockRingEntry* entry = &m_entries[m_count];
	if (size == 0.0f || m_count >= 6) {
		return;
	}

	entry->m_unk0x14 = p_radius;
	entry->m_unk0x10 = size;
	entry->m_unk0x0c = p_angle;
	entry->m_unk0x00 = *p_pos;
	entry->m_unk0x18 = p_height;
	int depth = g_renderer->FUN_004bdf00((Vector*) p_pos);
	((cRendererView*) gpRenderer)->m_drawer->VTable0x00(4, (int) entry, this, depth);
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

static inline cRandom* ShockRandom()
{
	return GetRandomWrapper();
}

// Float sine / cosine (the original's products are float products of these, and each call is an inline site).
// match-only DOUBLE-PAREN: likely SIN(x) ((float) sin(x)) / COS macros: the outer layer is one fp-pseudo per
// trig value (window-2 entries before the 81-entry cut, pe1); the products below are fully bracketed for the same reason.
static inline float ShockSin(float p_x)
{
	return ((float) sin(p_x));
}

static inline float ShockCos(float p_x)
{
	return ((float) cos(p_x));
}

// p_v *= p_s with the scale read through a reference (reloaded after every store).
static inline void ShockScale(Vector& p_v, const float& p_s)
{
	p_v.m_x *= p_s;
	p_v.m_y *= p_s;
	p_v.m_z *= p_s;
}

// FUNCTION: LEGORACERS2 0x48ae20
void cShockwaveParticles::FUN_0048ae20(float p_a, float p_b)
{
	sUnk0x67a318Tex tex(m_tex, sVec2(0.0f, 1.0f), sVec2(1.0f, 0.0f));
	Shutdown();
	m_count = 0;
	Vector v(0.0f, 0.0f, 0.0f);
	m_unk0x400 = v;
	v.FUN_inline_Set(0.0f, 0.01f, 0.0f);
	m_unk0x3f4 = v;
	m_unk0x418 = 0.005f;

	for (int i = 0; i < 0xfa; i++) {
		sShockNode* node = (sShockNode*) g_unk0x67a318.GetParticle();
		if (!node) {
			return;
		}

		float a = ShockRandom()->FUN_inline_Scaled(c_pi + c_pi);
		float b = ShockRandom()->FUN_inline_Scaled(c_pi + c_pi);
		float speed = ShockRandom()->FUN_inline_Scaled(5.0f) + 1e+01f;
		v.m_x = ((ShockSin(a) * ShockSin(b)) * speed);
		v.m_y = (-(ShockCos(b) * speed));
		v.m_z = ((ShockCos(a) * ShockSin(b)) * speed);
		*(Vector*) &node->m_unk0x4c = v;
		node->FUN_0048b0c0(0xffff8000);
		node->FUN_inline_SetSize(0.25f, 0.25f);
		node->m_unk0x48 = 4;
		node->m_unk0x20 = tex;

		Vector unit;
		unit = v;
		unit.Normalise();
		unit *= 3.0f;
		v -= unit;
		float k = 1.0f / (p_b / p_a);
		ShockScale(v, k);
		node->m_unk0x00 = v;
		m_nodes[m_count] = node;
		m_count++;
	}
}

// FUNCTION: LEGORACERS2 0x48b0c0
void cParticle::FUN_0048b0c0(sColorBGRA p_color)
{
	m_unk0x1c = *(unsigned int*) &p_color;
}

// FUNCTION: LEGORACERS2 0x48b0d0
int cShockwaveParticles::Update(float p_time, float p_total)
{
	if (m_count > 0) {
		unsigned int colors[4];
		colors[0] = 0xffff3000;
		colors[1] = 0xffff4000;
		colors[2] = 0xffff5000;
		colors[3] = 0xffff6000;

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
			((sColorBGRA*) &colors[corner])->FUN_inline_Scale(FUN_inline_ClampByte(FUN_inline_FloatToInt(fade)));
		}

		m_unk0x3f4.m_y = m_unk0x3f4.m_y + m_unk0x418;
		m_unk0x418 = m_unk0x418 + 0.0025f;
		Matrix rot;
		rot.RotAnglesToMatrix(m_unk0x3f4);
		Vector axisX;
		axisX.FUN_inline_Set(rot.m_m[0][0], rot.m_m[1][0], rot.m_m[2][0]);
		Vector axisZ;
		axisZ.FUN_inline_Set(rot.m_m[0][2], rot.m_m[1][2], rot.m_m[2][2]);

		sShockNode** nodes = m_nodes;
		for (int i = 0; i < m_count; i++) {
			sShockNode* node = nodes[i];
			Vector* rel = (Vector*) &node->m_unk0x4c;
			*rel -= node->m_unk0x00;
			node->m_unk0x10.m_x = axisX.m_y * rel->m_y + (axisX.m_x * rel->m_x + rel->m_z * axisX.m_z);
			node->m_unk0x10.m_y = rel->m_y;
			float zTerm = axisZ.m_z * rel->m_z; // match-only: own statement = the y store before this product
			node->m_unk0x10.m_z = axisZ.m_y * rel->m_y + (axisZ.m_x * rel->m_x + zTerm);
			nodes[i]->m_unk0x1c = colors[i & 3];
		}

		m_unk0x40c = Vector(0.0f, 0.0f, 0.0f);
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x48b2e0
void cShockwaveParticles::Render(const Vector* p_pos)
{
	m_unk0x400 = *p_pos;
	int z = g_renderer->FUN_004bdf00(&m_unk0x400);
	cRendererView* view = (cRendererView*) gpRenderer;
	view->m_drawer->VTable0x00(4, 0, this, z);
}

// Pass-through of a float argument (the original loads it through the FPU) and the node offset
// update of 0x48b330.
static inline float FUN_inline_SparkArg(float p_value)
{
	return p_value;
}

static inline void FUN_inline_SparkMove(Vector* p_v, const Vector& p_d)
{
	p_v->m_x = p_d.m_x + p_v->m_x;
	p_v->m_y = p_d.m_y + p_v->m_y;
	p_v->m_z = p_d.m_z + p_v->m_z;
}

// FUNCTION: LEGORACERS2 0x48b330
void cShockwaveParticles::RenderDirectly(int p_a)
{
	Vector delta = m_unk0x400;
	sShockNode** node = m_nodes;
	delta -= m_unk0x40c;
	if (m_count > 0) {
		g_renderer->VTable0x124(5);
		g_renderer->VTable0x144(m_tex, (*node)->m_unk0x48, FUN_inline_SparkArg((*node)->m_unk0x38), FUN_inline_SparkArg((*node)->m_unk0x34));
		for (int i = 0; i < m_count; i++, node++) {
			FUN_inline_SparkMove(&(*node)->m_unk0x10, delta);
			g_renderer->VTable0x148(*node);
		}

		g_renderer->VTable0x124(6);
	}

	m_unk0x40c = delta;
}

// FUNCTION: LEGORACERS2 0x48b440
void cShockwaveParticles::Shutdown()
{
	for (int i = 0; i < m_count; i++) {
		g_unk0x67a318.FreeParticle(m_nodes[i]);
		m_nodes[i] = 0;
	}

	m_count = 0;
}

// Not annotated: this slot points at the stealth unit's identical forwarder 0x48e020.
// FUNCTION: LEGORACERS2 0x48e020 FOLDED
void cWeaponShockwave::ActivateWeapon(int p_a)
{
	cWeapon::ActivateWeapon(p_a);
}

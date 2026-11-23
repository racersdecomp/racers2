// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x533a9c
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "speedconv.h"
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

// GLOBAL: LEGORACERS2 0x575e30
String24 g_unk0x575e30 = String24("noname");

// GLOBAL: LEGORACERS2 0x548b98
float g_unk0x548b98 = 0.5f;

// GLOBAL: LEGORACERS2 0x533aa8
const float g_unk0x533aa8 = 0.25f;
// GLOBAL: LEGORACERS2 0x533aac
const float cWeaponShockwave::m_ShockBuildTime = 3.0f;
// GLOBAL: LEGORACERS2 0x533ab0
const float cWeaponShockwave::m_ShockFireTime = 4.0f;
// GLOBAL: LEGORACERS2 0x533b98
const float g_unk0x533b98 = 1.01f;
// (0x533b9c is annotated in contactresponse.cpp)
const float g_unk0x533b9c = 0.06666667f;

// GLOBAL: LEGORACERS2 0x575ce8
float g_unk0x575ce8 = 1.0f / g_unk0x548b98;

// GLOBAL: LEGORACERS2 0x575d0c
float g_unk0x575d0c = 1.0f / g_unk0x533aa8;

// GLOBAL: LEGORACERS2 0x575cec
float g_unk0x575cec = cWeaponShockwave::m_ShockFireTime * 0.0625f;

// FUNCTION: LEGORACERS2 0x489ae0
cWeaponShockwave::cWeaponShockwave(sGeneralMobileDesc* p_desc) : cWeapon(p_desc)
{
	m_unk0x180 = 2;
}

// FUNCTION: LEGORACERS2 0x489b40
int cWeaponShockwave::VTable0x50()
{
	return sizeof(cWeaponShockwave);
}

// FUNCTION: LEGORACERS2 0x489b50
float cWeaponShockwave::VTable0x54()
{
	float r = m_ShockFireTime;
	r += m_ShockBuildTime;
	return r;
}

// Plays the fire sound / sets up the voice with the usual parameters.
inline void FUN_inline_SetupVoice(cSoundVoice*& p_voice)
{
	p_voice->VTable0x18(1.0f, 1.0f);
	p_voice->VTable0x1c(1.0f);
	p_voice->VTable0x08(0x140);
	p_voice->VTable0x38();
}

// FUNCTION: LEGORACERS2 0x489b60
void cWeaponShockwave::InitialiseObject()
{
	if (!(m_flags & 0x800000)) {
		m_ring.Initialise();
		int& tex = m_unk0x5b0; // match-only: the reference keeps the two texture stores apart (Q6)
		tex = g_renderer->LoadTexture("game data\\arctic\\textures\\snowflakes\\snowflake2.tga", 0, -1, 1, 1);
		m_sparks.m_tex = tex;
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
		sm->VTable0x34((sSoundDesc*) &SFXCharge, this, 0);
		sm->VTable0x34((sSoundDesc*) &SFXFire, this, 0);
		sm->VTable0x34((sSoundDesc*) &SFXRumble, this, 0);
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
	m_ring.VTable0x10();
	m_sparks.VTable0x10();
}

// FUNCTION: LEGORACERS2 0x48a260
void cWeaponShockwave::VTable0x5c()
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
void cWeaponShockwave::VTable0x60()
{
	if ((m_flags & 8) != 8) {
		m_flags |= 8;
		if (!(m_flags & 8)) {
			m_flags |= 0x2000000;
		}
	}

	cWeapon::VTable0x60();
	m_sparks.VTable0x10();
}

// FUNCTION: LEGORACERS2 0x48a2f0
int cWeaponShockwave::VTable0x18(float p_time)
{
	int r = cWeapon::VTable0x18(p_time);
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
		case 2:
			m_unk0x6a4 = p_time + m_unk0x6a4;
			for (i = 0; i < 6; i++) {
				m_unk0x688[i] += (i & 1) ? 1 : -1;
				if (m_ShockBuildTime * 0.7f > m_unk0x6a4) {
					float f = m_unk0x670[i] - m_unk0x6a0;
					m_unk0x670[i] = f;
					if (f < 5.0f) {
						f += 60.0f;
						m_unk0x670[i] = f;
					}
				} else if (m_unk0x670[i] > 5.0f) {
					m_unk0x670[i] = m_unk0x670[i] - m_unk0x6a0;
				}
			}

			m_unk0x6a0 = m_unk0x6a0 * g_unk0x533b98;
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
				m_sparks.VTable0x10();
				m_unk0x6b4->VTable0x34();
				break;
			}

			break;
		case 3:
			for (i = 0; i < 6; i++) {
				m_unk0x688[i] += (i & 1) ? 1 : -1;
				if (m_unk0x670[i] > 5.0f) {
					m_unk0x670[i] = m_unk0x670[i] - m_unk0x6a0;
				}
			}

			m_unk0x6a0 = m_unk0x6a0 * g_unk0x533b98;
			if (m_unk0x6ac < 8) {
				if (m_unk0x6ac == 2) {
					m_unk0x6b8->VTable0x34();
				}

				m_unk0x6a8 = p_time + m_unk0x6a8;
				if (m_unk0x6a8 >= g_unk0x575cec) {
					FUN_0048a730();
					m_unk0x6a8 = m_unk0x6a8 - g_unk0x575cec;
				}
			}

			m_unk0x6a4 = p_time + m_unk0x6a4;
			if (m_unk0x6a4 >= m_ShockFireTime) {
				VTable0x60();
				break;
			}

			break;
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
void cWeaponShockwave::FUN_0048a730()
{
	int count = gpRaceData->m_count;
	if (count > 0) {
		for (int i = 0; i < count; i++) {
			cLegoRacer* kart = (cLegoRacer*) gpRaceData->m_karts[i];
			if ((cWeaponOwner*) kart != m_unk0x190) {
				kart->VTable0x80(m_unk0x180, 0.0f, 0);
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

// The layer header reset (mask, count, flag 7), through the layers' address as in the original.
static inline void FUN_inline_ShockResetLayers(sModelMeshLayers* p_layers)
{
	p_layers->m_mask = 0;
	p_layers->m_count = 0;
	p_layers->m_unk0x07 = 1;
}

// Appends one layer (the fields as arguments; the mask bit is the layer id).
static inline void FUN_inline_ShockAddLayer(sModelMeshLayers* p_layers, int p_id, int p_texture, unsigned char p_a, unsigned char p_b)
{
	if (p_layers->m_count < 4) {
		sUnk0x08& layer = p_layers->m_layers[p_layers->m_count++];
		layer.m_unk0x00 = p_id;
		layer.m_unk0x04.m_unk0x00 = (short) p_texture;
		layer.m_unk0x04.m_unk0x02 = p_a;
		layer.m_unk0x04.m_unk0x03 = p_b;
		p_layers->m_mask |= 1 << p_id;
	}
}

// match-only: the three helpers below are inline call sites after `new cRenderGroup` that cut the inliner's nested
// share so the mesh constructor calls the layer-list constructor (0x479490) out of line, as in the original
// (I11; same device as shootingstars.cpp). Which accessors the original really had is unknown.
inline void FUN_inline_ShockSetShort(short* p_field, int p_value)
{
	*p_field = (short) p_value;
}

inline void FUN_inline_ShockPut(short*& p_index, int p_value)
{
	*p_index++ = (short) p_value;
}

inline void FUN_inline_ShockSetFlag(cRenderGroup* p_mesh, int p_flag)
{
	p_mesh->m_flags.m_word |= p_flag;
}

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
	m_material = g_renderer->FUN_004c0770(&mat, 0);
	m_tex = g_renderer->LoadTexture("Game Data\\Common\\Effects\\Common\\Textures\\shockwave\\shock0001.tga", 0, -1, 1, 1);
	m_mesh = new cRenderGroup();
	FUN_inline_ShockSetShort(&m_mesh->m_unk0x02, 99);
	FUN_inline_ShockSetShort(&m_mesh->m_unk0x00, 0x80);
	FUN_inline_ShockSetShort(&m_mesh->m_unk0x04, m_material);
	FUN_inline_ShockSetFlag(m_mesh, 0x20);
	FUN_inline_ShockResetLayers(&m_mesh->m_layers);
	FUN_inline_ShockAddLayer(&m_mesh->m_layers, 0, m_tex, 0, 3);

	m_mesh->m_unk0x0c = (cVertexBufferView*) ((cShockRenderer*) gpRenderer)->VTable0x44(9, 0x63, 1, 1);
	m_mesh->m_unk0x10 = ((cShockRenderer*) gpRenderer)->VTable0x100(0, 0x180);
	FillRingVertexBuffer((cShockVB*) m_mesh->m_unk0x0c, 1.0f, 1.0f, 0, 0);
	if (m_mesh->m_unk0x10->VTable0x04(0, 0, 1) == 1) {
		int base = 0;
		short* p = m_mesh->m_unk0x10->m_unk0x10;
		for (int o = 0x20; o != 0; o--) {
			for (int n = 2; n != 0; n--) {
				FUN_inline_ShockPut(p, base);
				FUN_inline_ShockPut(p, base + 1);
				FUN_inline_ShockPut(p, base + 3);
				FUN_inline_ShockPut(p, base + 1);
				FUN_inline_ShockPut(p, base + 4);
				FUN_inline_ShockPut(p, base + 3);
				base++;
			}

			base++;
		}

		m_mesh->m_unk0x10->VTable0x08(1, 1);
	}

	((cShockRenderer*) gpRenderer)->VTable0x48(m_mesh);
}

// FUNCTION: LEGORACERS2 0x48aa00
int cShockwaveRing::VTable0x04()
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
	sShockLights() : m_unk0x00(0.0f), m_unk0x04(0.0f), m_unk0x08(0.0f), m_unk0x0c(0.0f) {}
	float m_unk0x00;
	float m_unk0x04;
	float m_unk0x08;
	float m_unk0x0c;
};

// FUNCTION: LEGORACERS2 0x48aa10
void cShockwaveRing::VTable0x0c(int p_a)
{
	sShockRingEntry* entry = (sShockRingEntry*) p_a;
	sShockLights lights;
	m_count = 0;
	FillRingVertexBuffer((cShockVB*) m_mesh->m_unk0x0c, entry->m_unk0x14, entry->m_unk0x18, 1, entry->m_unk0x0c);
	sShockColor color;
	float s = entry->m_unk0x10;
	color.m_r = s;
	color.m_g = s;
	color.m_b = 0.0f;
	color.m_a = s;
	*(sShockColor*) ((char*) g_renderer->GetMaterial(m_material) + 0x30) = color;

	sShockQuat rot(sVec3C(0.0f, 0.0f, 0.0f), 1.0f);
	g_renderer->VTable0x2c(&rot, &entry->m_unk0x00);
	g_renderer->VTable0x3c(&sVec3C(0.0f, 0.0f, 0.0f), 0.0f, 0, (int*) &lights);
	g_renderer->VTable0x4c(m_mesh);
}

// FUNCTION: LEGORACERS2 0x48ab40
void cShockwaveRing::VTable0x10()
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
void cShockwaveRing::FillRingVertexBuffer(cShockVB* p_vb, float p_a, float p_b, int p_c, unsigned int p_d)
{
	float half = p_b * 0.5f;
	p_b = half;
	float step = -((half + half) * 0.5f);
	p_d &= 0xff;
	p_vb->VTable0x1c(p_c);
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

			float f0 = g_sineTable[p_d]; // match-only (lastmile: operand-order tie)
			pos.m_x = f0 * p_a;
			int j = p_d + 0x40;
			if (j > 0xff) {
				j -= 0x100;
			}

			if (!g_sineTableReady) {
				InitSineTable(g_sineTable, 0x100);
				g_sineTableReady = 1;
			}

			float f1 = g_sineTable[j]; // match-only (lastmile: operand-order tie)
			pos.m_z = f1 * p_a;
			uv[1] = 0.0f;
			float y = p_b;
			for (int k = 3; k != 0; k--) {
				pos.m_y = y;
				p_vb->VTable0x78(&pos);
				p_vb->VTable0x90(0, uv);
				p_vb->VTable0x50();
				y += step;
				uv[1] += 0.5f;
			}

			uv[0] += g_unk0x52f49c;
			p_d = (p_d + 8) & 0xff;
		}

		p_vb->VTable0x08(1);
	}

	p_vb->VTable0x1c(0);
}

// FUNCTION: LEGORACERS2 0x48ad00
void cShockwaveRing::Render(float p_a, float p_b, float p_c, unsigned int p_d, const Vector* p_pos)
{
	float size = p_c * 0.5f;
	sShockRingEntry* entry = &m_entries[m_count];
	if (size == 0.0f || m_count >= 6) {
		return;
	}

	entry->m_unk0x14 = p_a;
	entry->m_unk0x10 = size;
	entry->m_unk0x0c = p_d;
	entry->m_unk0x00 = *p_pos;
	entry->m_unk0x18 = p_b;
	int z = g_renderer->FUN_004bdf00((Vector*) p_pos);
	((cRendererView*) gpRenderer)->m_drawer->VTable0x00(4, (int) entry, this, z);
	m_count++;
}

// FUNCTION: LEGORACERS2 0x48ada0
float cWeaponShockwave::CalculateRingColour(float p_a)
{
	if (p_a > 80.0f) {
		return 0.0f;
	}

	if (p_a < 5.0f) {
		return 0.0f;
	}

	if (p_a > 20.0f) {
		return 1.0f - (p_a - 20.0f) * 0.016666668f;
	}

	return 1.0f - (20.0f - p_a) * g_unk0x533b9c;
}

static inline cRandom* ShockRandom()
{
	return GetRandomWrapper();
}

// Float sine / cosine (the original's products are float products of these, and each call is an inline site).
static inline float ShockSin(float p_x)
{
	return (float) sin(p_x);
}

static inline float ShockCos(float p_x)
{
	return (float) cos(p_x);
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
	VTable0x10();
	m_count = 0;
	sVec3C v(0.0f, 0.0f, 0.0f);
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
		v.m_x = ShockSin(a) * ShockSin(b) * speed;
		v.m_y = -(ShockCos(b) * speed);
		v.m_z = ShockCos(a) * ShockSin(b) * speed;
		*(Vector*) &node->m_unk0x4c = v;
		node->FUN_0048b0c0(0xffff8000);
		node->FUN_inline_SetSize(0.25f, 0.25f);
		node->m_unk0x48 = 4;
		node->m_unk0x20 = tex;

		sVec3C unit;
		unit = v;
		unit.FUN_004a4c80();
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
int cShockwaveParticles::Update(float p_t, float p_total)
{
	if (m_count > 0) {
		unsigned int colors[4];
		colors[0] = 0xffff3000;
		colors[1] = 0xffff4000;
		colors[2] = 0xffff5000;
		colors[3] = 0xffff6000;

		float rise = p_total * g_unk0x52f49c;
		float fall = p_total * 0.9f;
		float f;
		if (p_t < rise) {
			f = p_t / rise;
		} else if (p_t < fall) {
			f = 1.0f;
		} else {
			f = (p_total - p_t) / (p_total - fall);
		}

		f = f * 255.0f;
		for (int c = 0; c < 4; c++) {
			((sColorBGRA*) &colors[c])->FUN_inline_Scale(FUN_inline_ClampByte(FUN_inline_FloatToInt(f)));
		}

		m_unk0x3f4.m_y = m_unk0x3f4.m_y + m_unk0x418;
		m_unk0x418 = m_unk0x418 + 0.0025f;
		Matrix m;
		m.RotAnglesToMatrix(m_unk0x3f4);
		Vector a;
		a.FUN_inline_Set(m.m_m[0][0], m.m_m[1][0], m.m_m[2][0]);
		Vector b;
		b.FUN_inline_Set(m.m_m[0][2], m.m_m[1][2], m.m_m[2][2]);

		for (int i = 0; i < m_count; i++) {
			sShockNode* node = m_nodes[i];
			Vector* v = (Vector*) &node->m_unk0x4c;
			*v -= node->m_unk0x00;
			node->m_unk0x10.m_x = a.m_y * v->m_y + (a.m_x * v->m_x + v->m_z * a.m_z);
			node->m_unk0x10.m_y = v->m_y;
			float t = b.m_z * v->m_z; // match-only: own statement = the y store before this product
			node->m_unk0x10.m_z = b.m_y * v->m_y + (b.m_x * v->m_x + t);
			m_nodes[i]->m_unk0x1c = colors[i & 3];
		}

		m_unk0x40c = sVec3C(0.0f, 0.0f, 0.0f);
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x48b2e0
void cShockwaveParticles::Render(const Vector* p_pos)
{
	m_unk0x400 = *p_pos;
	int z = g_renderer->FUN_004bdf00(&m_unk0x400);
	cRendererView* r = (cRendererView*) gpRenderer;
	r->m_drawer->VTable0x00(4, 0, this, z);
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
void cShockwaveParticles::VTable0x0c(int p_a)
{
	Vector d = m_unk0x400;
	sShockNode** node = m_nodes;
	d -= m_unk0x40c;
	if (m_count > 0) {
		g_renderer->VTable0x124(5);
		g_renderer->VTable0x144(m_tex, (*node)->m_unk0x48, FUN_inline_SparkArg((*node)->m_unk0x38), FUN_inline_SparkArg((*node)->m_unk0x34));
		for (int i = 0; i < m_count; i++, node++) {
			FUN_inline_SparkMove(&(*node)->m_unk0x10, d);
			g_renderer->VTable0x148(*node);
		}

		g_renderer->VTable0x124(6);
	}

	m_unk0x40c = d;
}

// FUNCTION: LEGORACERS2 0x48b440
void cShockwaveParticles::VTable0x10()
{
	for (int i = 0; i < m_count; i++) {
		g_unk0x67a318.FreeParticle(m_nodes[i]);
		m_nodes[i] = 0;
	}

	m_count = 0;
}

// Not annotated: this slot points at the stealth unit's identical forwarder 0x48e020.
// FUNCTION: LEGORACERS2 0x48e020 FOLDED
void cWeaponShockwave::VTable0x58(int p_a)
{
	cWeapon::VTable0x58(p_a);
}

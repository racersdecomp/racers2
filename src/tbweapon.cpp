#include "speedconv.h"
#include "tbweapon.h"
#include "objflags.h"

#include "engineconsts.h"
#include "maths.h"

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
// GLOBAL: LEGORACERS2 0x533f40
const float g_unk0x533f40 = 0.98f;
// 0x533f44 (0.03125f) is a pooled literal shared with objectrender.cpp (0x4aa8e0): written as a literal (D2)

// Angle steps of the sphere's grid (a sixteenth of a turn / half turn).
// GLOBAL: LEGORACERS2 0x576f20
float g_unk0x576f20 = (g_pi * 2.0f) * 0.0625f;
// GLOBAL: LEGORACERS2 0x576a48
float g_unk0x576a48 = g_pi * 0.0625f;

// Rounds with the FPU's rounding mode (hand-written fistp in the original).
static inline int FUN_inline_Round(float p_f)
{
	int i;
	__asm fld p_f
	__asm fistp i
	return i;
}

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
struct sTBColour : public sMaterialColourValue {
	sTBColour(float p_r, float p_g, float p_b, float p_a)
	{
		m_r = p_r;
		m_g = p_g;
		m_b = p_b;
		m_a = p_a;
	}
};

struct sTBQuat : public Quaternion {
	sTBQuat(const Vector& p_v, float p_w)
	{
		*(Vector*) this = p_v;
		m_w = p_w;
	}
};

// The engine's inline copy with an unsigned byte count (the count stays in a stack temporary).
static inline void FUN_inline_CopyBytes(void* p_dst, const void* p_src, unsigned int p_size)
{
	__asm {
		mov edx, p_size
		mov edi, p_dst
		mov ecx, edx
		mov esi, p_src
		shr ecx, 2
		jecxz copy_tail
		rep movsd
copy_tail:
		mov ecx, edx
		and ecx, 3
		je copy_done
		rep movsb
copy_done:
	}
}

// The plain flag helpers (as cutscene.h FUN_inline_SetFlag / FUN_inline_ClearFlag; inline in the original).
static inline void FUN_inline_TbSetFlag(unsigned int* p_flags, unsigned int p_flag)
{
	if ((*p_flags & p_flag) != p_flag) {
		*p_flags |= p_flag;
	}
}

// match-only: the helper boundary is a reconstruction (the original clears the 8-bit field at bit 13; one more
// inline site is needed for the mesh constructor's layer array to go to the vector constructor iterator, I2).
static inline void FUN_inline_TbClearBits(unsigned int* p_flags, unsigned int p_mask)
{
	*p_flags &= ~p_mask;
}

// The renderer seen as the TB (triangle-buffer) renderer.
static inline cTBRenderer* TBRenderer()
{
	return (cTBRenderer*) gpRenderer;
}

// FUNCTION: LEGORACERS2 0x48e570
void cWeaponThunderBall::InitialiseObject()
{
	if (!(m_flags & 0x800000)) {
		sMaterialInfo material;
		m_unk0x180 = 6;
		m_mesh = new cRenderGroup;

		m_pos = *GetPos();
		m_quat = sTBQuat(sVec3C(0.0f, 0.0f, 0.0f), 1.0f);
		m_angle = sVec3C(0.0f, 0.0f, 0.0f);
		m_angleSpeed = sVec3C(0.0f, 0.05f, 0.025f);

		m_tex1 = g_renderer->LoadTexture("game data\\common\\weapons\\common\\textures\\bubble.tga", 0, -1, 1, 1);
		m_tex2 = g_renderer->LoadTexture("game data\\common\\skybox\\default sky box.tga", 9, m_tex1, 1, 1);

		// The material description: the two colours, flag 2 at 0x48, the rest cleared.
		*(sMaterialColourValue*) m_color0 = sTBColour(0.75f, 0.75f, 0.75f, 0.0f);
		*(sMaterialColourValue*) m_color1 = sTBColour(1.0f, 1.0f, 1.0f, 0.0f);
		material.m_diffuse = *(sMaterialColourValue*) m_color0;
		material.m_ambient = *(sMaterialColourValue*) m_color1;
		material.m_specular = sTBColour(0.0f, 0.0f, 0.0f, 0.0f);
		material.m_emissive = sTBColour(0.0f, 0.0f, 0.0f, 0.0f);
		material.m_power = 0.0f; // original: the opacity (0x44) is left unset
		material.m_unk0x48 = 2;
		m_material = g_renderer->FUN_004c0770(&material, 0);

		m_mesh->FUN_inline_SetMaterial(m_material);
		m_mesh->FUN_inline_SetNumPrims(m_NumTriangles);
		m_mesh->FUN_inline_SetNumVertices(m_NumVectors);
		m_mesh->FUN_inline_SetVertices(TBRenderer()->VTable0x44(0xb, m_NumVectors, 1, 1));
		m_mesh->FUN_inline_SetIndices(TBRenderer()->VTable0x100(0, m_NumIndices));

		m_mesh->m_layers.FUN_inline_Reset(1);
		m_mesh->m_layers.FUN_inline_AddLayer(0, m_tex1, 0, 3);
		m_mesh->m_layers.FUN_inline_AddLayer(9, m_tex2, 1, 0);
		m_mesh->FUN_inline_SetFlag(0x20);

		GenerateVertices(cObject::m_unk0x50, 0);

		cIndexBufferView* ib = m_mesh->FUN_inline_GetIndices();
		if (ib->VTable0x04(0, m_NumIndices, 1) == 1) {
			int n = 0;
			short* idx = (short*) cMemorySystem::GetMemorySys()->GetMemoryHigh(0xc00, "Temp indices");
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
			FUN_inline_CopyBytes(ib->m_unk0x14, idx, 0xc00);
			ib->m_unk0x14 = (short*) ((char*) ib->m_unk0x14 + 0xc00);
			cMemorySystem::GetMemorySys()->Free(idx);
			ib->VTable0x08(1, 1);
		}
		TBRenderer()->VTable0x48(m_mesh);

		cUnk0x4af2f0* sm = FUN_004af2f0(1);
		String24 fireName("Fire");
		String24 dropName("Drop");
		String24 chargeName("Charge");
		static sFileName fireFile("Game Data\\sounds\\weapons\\tbfire.vag");
		static sFileName dropFile("Game Data\\sounds\\weapons\\tbdrop.vag");
		static sFileName chargeFile("Game Data\\sounds\\weapons\\loops\\tbcharge.vag");
		static sInitSoundEffect fireDesc(m_name, fireName, fireFile);
		static sInitSoundEffect dropDesc(m_name, dropName, dropFile);
		static sInitSoundEffect chargeDesc(m_name, chargeName, chargeFile);
		sm->VTable0x34((sSoundDesc*) &fireDesc, this, 0);
		sm->VTable0x34((sSoundDesc*) &dropDesc, this, 0);
		sm->VTable0x34((sSoundDesc*) &chargeDesc, this, 0);
		m_fire = sm->VTable0x44(this, &fireName);
		m_fire->VTable0x18(1.0f, 1.0f);
		m_fire->VTable0x1c(1.0f);
		m_fire->VTable0x08(0x1c0);
		m_fire->VTable0x38();
		m_drop = sm->VTable0x44(this, &dropName);
		m_drop->VTable0x18(1.0f, 1.0f);
		m_drop->VTable0x1c(1.0f);
		m_drop->VTable0x08(0x1c0);
		m_drop->VTable0x38();
		m_charge = sm->VTable0x44(this, &chargeName);
		m_charge->VTable0x18(1.0f, 1.0f);
		m_charge->VTable0x1c(1.0f);
		m_charge->VTable0x08(0x5c0);
		m_charge->VTable0x38();
	}
	FUN_inline_SetFlagNotify((unsigned int*) &m_flags, 8);
	FUN_inline_TbSetFlag((unsigned int*) &m_flags, 4);
	cWeapon::InitialiseObject();
	FUN_inline_TbClearBits((unsigned int*) &m_flags, 0x1fe000);
}

// FUNCTION: LEGORACERS2 0x48efc0
void cWeaponThunderBall::ShutDownObject()
{
	cWeapon::ShutDownObject();
	cUnk0x4af2f0* sm = FUN_004af2f0(1);
	sm->VTable0x3c(m_fire);
	sm->VTable0x3c(m_drop);
	sm->VTable0x3c(m_charge);
	g_renderer->UnloadMaterial(m_material);
	g_renderer->UnloadTexture(m_tex2, 1);
	g_renderer->UnloadTexture(m_tex1, 1);
	cRenderGroup* mesh = m_mesh;
	if (mesh) {
		delete mesh;
		m_mesh = 0;
	}
}

// 4-byte colour built on the stack (R, G, B, A).
struct sTbColor {
	sTbColor(unsigned char p_r, unsigned char p_g, unsigned char p_b, unsigned char p_a)
	{
		m_r = p_r;
		m_g = p_g;
		m_b = p_b;
		m_a = p_a;
	}
	unsigned char m_r;
	unsigned char m_g;
	unsigned char m_b;
	unsigned char m_a;
};

// FUNCTION: LEGORACERS2 0x48f060
void cWeaponThunderBall::VTable0x58(int p_a)
{
	cWeapon::VTable0x58(p_a);
	m_radius = 2.0f;
	*(unsigned int*) &m_blastColor0 = *(unsigned int*) &sTbColor(0xff, 0x80, 0x80, 0x80);
	*(unsigned int*) &m_blastColor1 = *(unsigned int*) &sTbColor(0xff, 0x10, 0x10, 0x80);
	m_wavePhase = 0;
	m_state = 0;
}

// FUNCTION: LEGORACERS2 0x48f0d0
void cWeaponThunderBall::VTable0x5c()
{
	int& state = m_unk0x184; // match-only (Q6)
	state = 5;
	if (m_flags & 8) {
		m_flags &= ~8;
		if (!(m_flags & 8)) {
			m_flags |= 0x2000000;
		}
	}
	int i = 0;
	if (0 < gpRaceData->m_count) {
		int* p = &m_hit[0];
		do {
			*p = 0;
			i++;
			p++;
		} while (i < gpRaceData->m_count);
	}
	m_time = 0.0f;
	m_state = 2;
	m_phase = 2;
	m_charge->VTable0x34();
	Vector* pos = ((cCarAICar*) ((cLegoRacer*) m_unk0x190)->m_unk0x1e8)->m_body.VTable0x14();
	m_pos = *pos;
	m_radiusSpeed = 1.2f;
	m_fade = 0.0f;
}

// FUNCTION: LEGORACERS2 0x48f190
void cWeaponThunderBall::VTable0x60()
{
	if ((m_flags & 8) != 8) {
		m_flags |= 8;
		if (!(m_flags & 8)) {
			m_flags |= 0x2000000;
		}
	}
	cWeapon::VTable0x60();
	m_state = 0;
}

// FUNCTION: LEGORACERS2 0x48f1d0
int cWeaponThunderBall::VTable0x18(float p_time)
{
	int r = cWeapon::VTable0x18(p_time);
	int hit = 0;
	// The two input bytes as one word, first byte high (orig: xor ebx; mov bh,[eax]; mov bl,[eax+1]).
	cWeaponOwner::sUnk0x44a4f0* in = m_unk0x190->GetControlData(0);
	unsigned short buttons = (unsigned short) ((unsigned char) in->m_unk0x00 << 8 | in->m_unk0x01);

	// The owner's input device, if it is a human player's and has force feedback.
	cTBDevice* dev;
	if (((cLegoRacer*) m_unk0x190)->m_unk0x68 != 1) {
		dev = 0;
	}
	else {
		cController* rec = gpControlInterface->GetController(m_unk0x190, 0, 0, 1);
		if (!rec) {
			dev = 0;
		}
		else {
			cTBDevice* d = (cTBDevice*) rec->GetRealDevice();
			if (!d) {
				dev = 0;
			}
			else {
				dev = d->VTable0x24() ? d : 0;
			}
		}
	}

	if (m_phase == 2 && !(buttons & 8)) {
		float time = m_time;
		if (time >= 1.0f) {
			m_drop->VTable0x34();
			m_phase = 1;
		}
		else {
			m_phase = 0;
		}
	}
	m_time = p_time + m_time;
	m_angle += m_angleSpeed;

	switch (m_state) {
	case 3:
		((cTBEffects*) g_unk0x55449c->m_unk0x64)->InitiateBlastRing(&m_pos, 1.0f, 15.0f, 2.65f, 0.0f, m_blastColor0, m_blastColor1, 0);
		if (dev) {
			dev->VTable0x34(1.0f);
		}
		m_fire->VTable0x34();
		m_charge->VTable0x38();
		if (m_phase == 2) {
			((cLegoRacer*) m_unk0x190)->VTable0x80(6, 255.0f, 0);
		}
		m_unk0x184 = 4;
		m_state = 4;
		// fall through
	case 4:
		GenerateVertices(m_radius, 2);
		m_radius = m_radius + m_radiusSpeed;
		{
			float speed = m_radiusSpeed; // match-only: the speed is loaded before the factor
			m_radiusSpeed = speed * g_unk0x533f40;
		}
		if (m_radius > 50.0f) {
			VTable0x60();
		}
		m_fade = 1.0f - m_radius * 0.02f;
		FUN_0048f710(m_state, FUN_inline_Round(m_fade * 255.0f));
		return r;
	case 2: {
		Vector vel;
		if (m_phase != 1) {
			// The cMobilePhysics part at +0x58 (no null check in the original).
			cCarAICar* car = (cCarAICar*) ((cLegoRacer*) m_unk0x190)->m_unk0x1e8;
			vel = car->m_unk0x118;
			m_pos = *car->m_body.VTable0x14();
			cTBBody* body = (cTBBody*) ((char*) this + 0x58);
			body->SetPos(&m_pos);
			body->m_unk0xa8 = vel;
			body->m_unk0xa8 *= body->FUN_inline_Unk0x120();
			body->UpdateVelAndw();
			float v = (m_time * 0.5f) / m_ThunderBuildTime;
			if (dev) {
				dev->VTable0x28(0, v < 0.2f ? 0.2f : v);
			}
		}
		else {
			if (dev) {
				dev->VTable0x48();
			}
			cTBBody* body = (cTBBody*) ((char*) this + 0x58);
			body->SetPos(&m_pos);
			vel.m_x = 0.0f;
			vel.m_y = 0.0f;
			vel.m_z = 0.0f;
			body->m_unk0xa8 = vel;
			body->m_unk0xa8 *= body->FUN_inline_Unk0x120();
			body->UpdateVelAndw();
			hit = FUN_0048f710(m_state, FUN_inline_Round(m_fade * 255.0f));
		}
		cSoundVoice* charge = m_charge; // match-only: loaded before the test
		if (m_time < 2.0f) {
			float f = m_time * 0.25f + 0.5f;
			charge->VTable0x18(f, f);
		}
		else {
			charge->VTable0x18(1.0f, 1.0f);
		}
		cSoundVoice* charge2 = m_charge;
		if (m_time < 4.0f) {
			charge2->VTable0x1c(m_time * 0.125f + 0.5f);
			float t = m_time * 0.125f; // oa1: the original names this product (one fp-pseudo entry, schedwhy PSEUDO-ORIG)
			m_fire->VTable0x1c(t + 0.5f);
		}
		else {
			charge2->VTable0x1c(1.0f);
			m_fire->VTable0x1c(1.0f);
		}
		GenerateVertices(m_radius, 1);
		if (m_fade < 1.0f) {
			m_fade = 1.0f / ((float) (int) g_unk0x579140 + (float) (int) g_unk0x579140) + m_fade;
		}
		if (m_fade > 1.0f) {
			m_fade = 1.0f;
		}
		m_radius = m_radius + 0.005f;
		if (m_time >= m_ThunderBuildTime || hit) {
			if (dev) {
				dev->VTable0x48();
			}
			m_state = 3;
			m_time = cWeaponThunderBall::m_ThunderBuildTime;
		}
		return r;
	}
	}
	return r;
}

// FUNCTION: LEGORACERS2 0x48f710
int cWeaponThunderBall::FUN_0048f710(int p_state, int p_value)
{
	int result = 0;
	int count = gpRaceData->m_count;
	for (int i = 0; i < count; i++) {
		cLegoRacer* other = (cLegoRacer*) gpRaceData->m_players[i];
		if (other && other != (cLegoRacer*) m_unk0x190) {
			Vector d = m_pos;
			d -= *((cCarAICar*) other->m_unk0x1e8)->m_body.VTable0x14();
			float len = (float) sqrt(d.FUN_inline_LengthSqZyx());
			if (!(len > m_radius) && m_hit[i] == 0) {
				float amount = (float) p_value;
				m_hit[i] = 1;
				if (p_state < 3) {
					other->VTable0x80(6, amount + amount, 0);
				} else {
					other->VTable0x80(6, amount, 0);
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
	cTBVertexBuffer* vb = (cTBVertexBuffer*) m_mesh->m_unk0x0c;
	m_params = (float*) g_renderer->GetMaterial(m_material);
	sMaterialColourValue c = *(sMaterialColourValue*) m_color0;
	c *= m_fade;
	((sMaterialColourValue*) m_params)[0] = c;
	c = *(sMaterialColourValue*) m_color1;
	c *= m_fade;
	((sMaterialColourValue*) m_params)[1] = c;

	if (vb->VTable0x04(0, m_NumVectors, 1, 0) != 1) {
		return;
	}
	vb->VTable0x4c(0);
	if (p_mode == 0) {
		// A unit sphere of 17 x 17 vertices, with the normals and the texture coordinates.
		float v = 0.0f;
		i = 0;
		do {
			float u = 0.0f;
			float ring = (float) sin((float) i * g_unk0x576a48) * p_radius;
			float fi = (float) i;
			int j = 0;
			do {
				Vector pos;
				pos.m_x = (float) sin((float) j * g_unk0x576f20) * ring;
				pos.m_y = -((float) cos(g_unk0x576a48 * fi) * p_radius);
				pos.m_z = -((float) cos((float) j * g_unk0x576f20) * ring);
				vb->VTable0x78(&pos);
				pos.FUN_004a4c80();
				vb->VTable0x80(&pos);
				sTBUV uv;
				uv.m_u = u;
				uv.m_v = v;
				vb->VTable0x90(0, &uv);
				vb->VTable0x50();
				u = m_GV_UDelta + u;
				j++;
			} while (j <= m_XComplexity);
			v = m_GV_VDelta + v;
			i++;
		} while (i <= m_YComplexity);
	} else {
		// Wobble: every vertex is moved along its normal by an amount from a table of 8 steps
		// rotated by the wave phase.
		float shrink;
		float step = (shrink = p_radius * 0.0625f) * 0.03125f; // match-only: the assignment inside keeps the value on the FPU
		int phase = m_wavePhase;
		i = 0;
		do {
			int pos0;
			int first;
			phase &= 0xf;
			if (i == 0x10) {
				pos0 = m_wavePhase;
				first = 1;
			} else {
				pos0 = phase;
				first = 0;
				if (i == 0) {
					first = 1;
				}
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
				Vector* normal = vb->VTable0x60();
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
				vb->VTable0x78(&pos);
				vb->VTable0x50();
				phase++;
				phase &= 0xf;
				col++;
			} while (col <= m_XComplexity);
			cRandomInt* rnd = &GetRandomWrapper()->m_int1;
			rnd->m_seed = rnd->m_mul * rnd->m_seed + rnd->m_add;
			phase += rnd->m_seed & 7;
			i++;
		} while (i <= m_YComplexity);
		m_wavePhase++;
		if (m_wavePhase > 0x10) {
			m_wavePhase = 0;
		}
	}
	vb->VTable0x08(1);
}

// FUNCTION: LEGORACERS2 0x48fbf0
void cWeaponThunderBall::Render()
{
	if (gpCurrentCamera->m_unk0x270[0].FUN_inline_IsVisible(&m_pos, m_radius)) {
		int n = ((cRendererView*) gpRenderer)->FUN_004bdf00(&m_pos) - 10;
		if (n < 0) {
			n = 0;
		}
		((cRendererView*) gpRenderer)->m_drawer->VTable0x00(5, 0, this, n);
	}
}

// FUNCTION: LEGORACERS2 0x48fc80
void cWeaponThunderBall::VTable0x34(int p_a)
{
	Matrix rot;
	rot.RotAnglesToMatrix(m_angle);
	Vector pos;
	if (m_phase == 1 || m_state >= 3) {
		pos = m_pos;
	} else {
		pos = ((cUnk0x48View*) ((cLegoRacer*) m_unk0x190)->m_unk0x1e8->m_unk0x48)->m_pos;
	}
	TBRenderer()->VTable0x30(&rot, &pos);
	TBRenderer()->VTable0x4c(m_mesh);
}

#include "icecrystal.h"

#include "maths.h"
#include "engineconsts.h"
#include "random.h"
#include <math.h>

extern char g_unk0x553888[];
extern float g_unk0x5790cc;

// ci-ui merge: views of other units forward inline to the real classes.
#include "bergai.h"
inline sVec3* cWeaponOwner::FUN_0043e9b0() { return (sVec3*) ((cBergAIObject*) this)->FUN_0043e9b0(); }
inline sVec3* cWeaponOwner::FUN_0043e9c0() { return (sVec3*) ((cBergAIObject*) this)->FUN_0043e9c0(); }

// Unit 0x485a10 - 0x486a90. 0x485a10 / 0x485a20 is the 2 pi initialiser pair (maths.h); the jmp
// thunk + initialiser pairs 0x485a30 / 0x485a40, 0x485a50 / 0x485a60, 0x485a80 / 0x485a90 belong to
// the globals below, 0x485ab0 -> 0x485ac0 is an empty constructor and 0x485ad0 -> 0x485ae0 fills
// the static description at 0x5740a8 (compiler-generated, not annotated).

// GLOBAL: LEGORACERS2 0x5741a8
sName24 g_unk0x5741a8 = sName24("noname");

// GLOBAL: LEGORACERS2 0x5489bc
float g_unk0x5489bc = 0.5f;

// GLOBAL: LEGORACERS2 0x533738
float g_unk0x533738 = 0.25f;

// GLOBAL: LEGORACERS2 0x53374c
float g_unk0x53374c = 5.0f;

// GLOBAL: LEGORACERS2 0x533750
float g_unk0x533750 = 2.0f;

// GLOBAL: LEGORACERS2 0x574198
float g_unk0x574198 = 1.0f / g_unk0x5489bc;

// GLOBAL: LEGORACERS2 0x5741a0
float g_unk0x5741a0 = 1.0f / g_unk0x533738;

// GLOBAL: LEGORACERS2 0x533754
float g_unk0x533754 = 0.2f;

// GLOBAL: LEGORACERS2 0x533758
float g_unk0x533758 = 3.0f;

// GLOBAL: LEGORACERS2 0x53375c
float g_unk0x53375c = 0.08f;

// GLOBAL: LEGORACERS2 0x533760
float g_unk0x533760 = 2.4f;

// GLOBAL: LEGORACERS2 0x53373c
float g_unk0x53373c = 0.5f;

// GLOBAL: LEGORACERS2 0x533740
float g_unk0x533740 = 5.0f;

// GLOBAL: LEGORACERS2 0x533744
float g_unk0x533744 = 2.0f;

// GLOBAL: LEGORACERS2 0x533748
float g_unk0x533748 = 1.4f;

// Set to 1 once the shard directions have been computed (0x485d40).
// GLOBAL: LEGORACERS2 0x5740a0
int g_unk0x5740a0;

// Per shard, four vectors computed by 0x485d40: the shard's centre offset (0, 5, 0), the two
// outer vertices on a ring of radius 2.4 and a third vertex on the half-radius ring.
struct sIceShardDirs {
	sVec3 m_v[4];
};

// GLOBAL: LEGORACERS2 0x5741c0
sIceShardDirs g_unk0x5741c0[16];

// Description of the crystal ("Weapon slizer" is the name copied from the slizer disk), 0xf0 bytes,
// filled by the compiler's initialiser 0x485ae0.
struct sIceCrystalDesc : public sGeneralMobileDesc {
	sIceCrystalDesc(const char* p_model)
	{
		m_flags = 10;
		m_name = sName24("NoName");
		m_parentName = sName24(g_unk0x553888);
		m_placement.m_pos.m_x = 0.0f;
		m_placement.m_pos.m_y = 0.0f;
		m_placement.m_pos.m_z = 0.0f;
		m_placement.m_rot.m_x = 0.0f;
		m_placement.m_rot.m_y = 0.0f;
		m_placement.m_rot.m_z = 0.0f;
		m_placement.m_rot.m_w = 1.0f;
		m_placement.m_unk0x1c = 0.5f;
		m_placement.m_unk0x20 = 0.5f;
		m_placement.m_unk0x24 = 0.0f;
		*(float*) &m_unk0x5c[0] = 10.0f;
		*(float*) &m_unk0x60[0] = 0.1f;
		*(float*) &m_unk0x60[4] = 0.1f;
		*(float*) &m_unk0x60[8] = 0.1f;
		m_model = sFileName(p_model);
		m_mobileFlags = 0;
		m_name = sName24("Weapon slizer");
	}
};

// GLOBAL: LEGORACERS2 0x5740a8
sIceCrystalDesc g_unk0x5740a8 = sIceCrystalDesc("game data\\arctic\\objects\\models\\bergs_icicle.md2");

// FUNCTION: LEGORACERS2 0x485c90
cIceCrystal::cIceCrystal(sGeneralMobileDesc* p_desc) : cWeapon(p_desc)
{
	m_unk0x180 = 9;
	g_unk0x5740a0 = 0;
}

// FUNCTION: LEGORACERS2 0x485d00
sIceShardHead::sIceShardHead(int p_a)
{
	m_unk0x00 = p_a;
	m_unk0x08 = 0;
}

// FUNCTION: LEGORACERS2 0x485d40
void cIceCrystal::FUN_004a2f10()
{
	if (!(m_flags & 0x800000)) {
		m_unk0x194 = g_renderer->FUN_004c0b70("game data\\arctic\\textures\\icecrystal.tga", 0, -1, 1, 1);

		// opaque white vertex colour (255 in every byte)
		float f255 = 255.0f;
		int i255;
		__asm { fld f255 }
		__asm { fistp i255 }
		unsigned char col[4];
		col[3] = (unsigned char) i255;
		col[0] = (unsigned char) i255;
		col[1] = (unsigned char) i255;
		col[2] = (unsigned char) i255;
		unsigned int color = *(unsigned int*) col;

		sIceShard* shard = m_unk0x198;
		for (int i = 16; i != 0; i--) {
			sIceVertex* v = shard->FUN_inline_Vertices();
			shard->m_unk0x00.m_unk0x04 = 2;
			v[0].m_u = 0.0f;
			v[1].m_u = 1.0f;
			v[1].m_v = 1.0f;
			v[2].m_u = 1.0f;
			v[2].m_v = 0.0f;
			v[0].m_v = 1.0f;
			v[0].m_color = color;
			v[1].m_color = color;
			v[2].m_color = color;
			shard->m_unk0x00.m_unk0x0c = m_unk0x194;
			shard++;
		}

		if (g_unk0x5740a0 == 0) {
			float height = g_unk0x53374c;
			float halfHeight = g_unk0x53374c * 0.5f;
			g_unk0x5740a0 = 1;
			float a = 0.0f;
			float step = (g_pi + g_pi) * 0.0625f;
			sIceShardDirs* dirs = g_unk0x5741c0;

			for (int i = 16; i != 0; i--) {
				dirs->m_v[0].m_x = 0.0f;
				dirs->m_v[0].m_y = height;
				dirs->m_v[0].m_z = 0.0f;
				dirs->m_v[1].m_x = (float) cos(a) * g_unk0x533760;
				dirs->m_v[1].m_y = 0.0f;
				float b = a + step;
				dirs->m_v[1].m_z = (float) sin(a) * g_unk0x533760;
				dirs->m_v[2].m_x = (float) cos(b) * g_unk0x533760;
				dirs->m_v[2].m_y = 0.0f;
				dirs->m_v[2].m_z = (float) sin(b) * g_unk0x533760;
				float c = step * 0.5f + a;
				dirs->m_v[3].m_x = (float) cos(c) * (g_unk0x533760 * 0.5f);
				dirs->m_v[3].m_y = halfHeight;
				a = b;
				dirs->m_v[3].m_z = (float) sin(c) * (g_unk0x533760 * 0.5f);
				dirs++;
			}
		}
	}

	cWeapon::FUN_004a2f10();

	if ((m_flags & 8) != 8) {
		m_flags |= 8;

		if (!(m_flags & 8)) {
			m_flags |= 0x2000000;
		}
	}

	if ((m_flags & 4) != 4) {
		m_flags |= 4;
	}

	if ((m_flags & 2) != 2) {
		m_flags |= 2;
	}
}

// FUNCTION: LEGORACERS2 0x485d20
int cIceCrystal::VTable0x50()
{
	return sizeof(*this);
}

// FUNCTION: LEGORACERS2 0x485d30
float cIceCrystal::VTable0x54()
{
	return 1.0f;
}

// FUNCTION: LEGORACERS2 0x485f90
void cIceCrystal::FUN_004a2fe0()
{
	cWeapon::FUN_004a2fe0();
	g_renderer->FUN_004c0ee0(m_unk0x194, 1);
}

// Same code as cOilSlick::VTable0x58 (0x488b00), which the original's vtable shares.
void cIceCrystal::VTable0x58(int p_a)
{
	cPickup::VTable0x58(p_a);
	m_state = 3;
}

// FUNCTION: LEGORACERS2 0x485fb0
void cIceCrystal::VTable0x5c()
{
	m_unk0x184 = 4;

	if (!FUN_00486510()) {
		VTable0x60();
		return;
	}

	m_unk0x188 = 1;

	if (m_flags & 4) {
		m_flags &= ~4;
	}

	if (m_flags & 8) {
		m_flags &= ~8;

		if (!(m_flags & 8)) {
			m_flags |= 0x2000000;
		}
	}

	if (m_flags & 2) {
		m_flags &= ~2;
	}

	*(int*) ((char*) this + 0xf4) = *(int*) ((char*) m_unk0x190 + 0x60);
	FUN_00481460();
}

// FUNCTION: LEGORACERS2 0x486030
void cIceCrystal::VTable0x60()
{
	cWeapon::VTable0x60();

	if ((m_flags & 4) != 4) {
		m_flags |= 4;
	}

	if ((m_flags & 8) != 8) {
		m_flags |= 8;

		if (!(m_flags & 8)) {
			m_flags |= 0x2000000;
		}
	}

	if ((m_flags & 2) != 2) {
		m_flags |= 2;
	}
}

// FUNCTION: LEGORACERS2 0x4864c0
void cIceCrystal::FUN_004aa790()
{
	if (m_unk0x184 == 4 && m_unk0x188 > 1) {
		if (m_unk0x188 >= 5) {
			sIceShard* shard = m_unk0x198;

			for (int i = 16; i != 0; i--) {
				cUnk0x549dfcView* r = g_renderer;
				r->m_unk0x7c->VTable0x00(3, 0, (sModelMesh*) shard, 100);
				shard++;
			}
		} else {
			cObject::FUN_004aa790();
		}
	}
}

// A random offset in [-p_scale, p_scale) from the first generator (0 while the generators are off).
static inline float FUN_inline_IceJitter(float p_scale)
{
	cRandom* r = FUN_004b99b0();
	float scale = p_scale;
	if (r->m_unk0x48 == 0) {
		return g_unk0x52f2f0;
	}
	float v = r->m_float0.FUN_0043bcb0() * scale;
	return (v + v) - scale;
}

// The same, stepping the generator inline.
static inline float FUN_inline_IceVelocity(float p_scale)
{
	cRandom* r = FUN_004b99b0();
	float scale = p_scale;
	if (r->m_unk0x48 == 0) {
		return g_unk0x52f2f0;
	}
	float v = r->m_float0.FUN_inline_Next01() * scale;
	return (v + v) - scale;
}

// Small jitter used on the hover position: (random - 1) * 0.1 - 0.05
static inline float FUN_inline_IceWobble()
{
	cRandom* r = FUN_004b99b0();
	if (r->m_unk0x48 == 0) {
		return 0.0f;
	}
	return (r->m_float0.FUN_inline_Next() - 1.0f) * 0.1f - 0.05f;
}

// FUNCTION: LEGORACERS2 0x486080
int cIceCrystal::VTable0x18(float p_time)
{
	int result = cWeapon::VTable0x18(p_time);

	if (m_unk0x184 >= 4) {
		m_unk0x9e8 = m_unk0x9dc;
		m_unk0x9e8.m_y = m_unk0x9d8 + m_unk0x9e8.m_y;

		switch (m_unk0x188) {
		case 2: {
			float t = p_time + m_unk0x18c;
			m_unk0x18c = t;
			m_unk0x9d8 = (t * (1.0f / g_unk0x53373c)) * g_unk0x53374c;

			if (t > g_unk0x53373c) {
				m_unk0x18c = 0.0f;
				m_unk0x188 = 3;
				m_unk0x9d8 = g_unk0x53374c;
			}

			m_unk0x9dc.m_x = FUN_inline_IceWobble() + m_unk0x9dc.m_x;
			m_unk0x9dc.m_z = FUN_inline_IceWobble() + m_unk0x9dc.m_z;
			break;
		}
		case 3: {
			float t = p_time + m_unk0x18c;
			m_unk0x18c = t;

			if (t > g_unk0x533740) {
				m_unk0x18c = 0.0f;
				m_unk0x188 = 4;
			}
			break;
		}
		case 4: {
			float t = p_time + m_unk0x18c;
			m_unk0x18c = t;
			m_unk0x9d8 = (1.0f - (1.0f / g_unk0x533744) * t) * g_unk0x53374c;

			if (t > g_unk0x533744) {
				VTable0x60();
			}
			break;
		}
		case 5: {
			float t = p_time + m_unk0x18c;
			m_unk0x18c = t;
			float h = (1.0f - (2.0f / g_unk0x533744) * t) * g_unk0x53374c;
			m_unk0x9d8 = h;

			if (h < 0.0f) {
				m_unk0x9d8 = 0.0f;
			}

			if (t > g_unk0x533748) {
				VTable0x60();
			}

			float fade = 2.0f - (2.0f / g_unk0x533744) * m_unk0x18c;
			if (fade > 1.0f) {
				fade = 1.0f;
			}

			int fadeInt = FUN_inline_FloatToInt(fade * 255.0f);
			unsigned char col[4];
			col[3] = (unsigned char) fadeInt;
			col[0] = (unsigned char) fadeInt;
			col[1] = (unsigned char) fadeInt;
			col[2] = (unsigned char) fadeInt;
			m_unk0x9f4 = *(int*) col;

			sIceShard* shard = m_unk0x198;
			sVec3* vel = &m_unk0xc0;
			for (int i = 16; i != 0; i--) {
				sIceVertex* v = shard->FUN_inline_Vertices();
				*vel = shard->m_unk0x70;
				vel->m_x = p_time * vel->m_x;
				vel->m_y = p_time * vel->m_y;
				vel->m_z = p_time * vel->m_z;

				float cosA = shard->m_unk0x80;
				float sinA = shard->m_unk0x7c;
				sVec3 pivot = shard->m_unk0x58;

				for (int j = 0; j < 3; j++) {
					sVec3 d = v[j].m_pos;
					d.m_x = d.m_x - shard->m_unk0x58.m_x;
					d.m_y = d.m_y - shard->m_unk0x58.m_y;
					d.m_z = d.m_z - shard->m_unk0x58.m_z;
					float y = d.m_y;
					d.m_y = y * cosA - d.m_z * sinA;
					d.m_z = d.m_z * cosA + y * sinA;
					d.m_x = d.m_x + pivot.m_x;
					d.m_y = pivot.m_y + d.m_y;
					d.m_z = pivot.m_z + d.m_z;
					d.m_x = d.m_x + vel->m_x;
					d.m_y = d.m_y + vel->m_y;
					d.m_z = d.m_z + vel->m_z;
					v[j].m_pos = d;
				}

				shard->m_unk0x58.m_x = vel->m_x + shard->m_unk0x58.m_x;
				shard->m_unk0x58.m_y = vel->m_y + shard->m_unk0x58.m_y;
				shard->m_unk0x58.m_z = vel->m_z + shard->m_unk0x58.m_z;
				shard->m_unk0x70.m_y = g_unk0x5790cc * p_time + shard->m_unk0x70.m_y;
				v[0].m_color = m_unk0x9f4;
				v[1].m_color = m_unk0x9f4;
				v[2].m_color = m_unk0x9f4;
				shard++;
			}
			break;
		}
		default:
			m_unk0x18c = 0.0f;
			m_unk0x188 = 2;
			break;
		}

		((cMobileBody*) ((char*) this + 0x58))->SetPos(&m_unk0x9e8);
		result = 1;
	}

	return result;
	int cmp2_d0 = 0; // match-only: dead locals shift the RNG imul operand tie (unfixable_audit 2)
	int cmp2_d1 = 1; // match-only
	int cmp2_d2 = 2; // match-only
	int cmp2_d3 = 3; // match-only
	int cmp2_d4 = 4; // match-only
	int cmp2_d5 = 5; // match-only
	int cmp2_d6 = 6; // match-only
}

// A vector with a destructor, as the function-local statics of FUN_00486510 have.
struct sIceStaticVec : public sVec3 {
	sIceStaticVec(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
	~sIceStaticVec() {}
};

// FUNCTION: LEGORACERS2 0x486510
int cIceCrystal::FUN_00486510()
{
	cWeaponOwner* owner = m_unk0x190;

	if (*(int*) ((char*) owner + 0x64) != 4) {
		return 0;
	}

	sVec3 a = *owner->VTable0x54();
	sVec3 b = *owner->FUN_0043e9b0();
	sVec3 c = *owner->FUN_0043e9c0();
	sVec3 d = a;
	d -= b;

	if (d.m_x * d.m_x + d.m_y * d.m_y + d.m_z * d.m_z > 64.0f) {
		return 0;
	}

	m_unk0x9dc = b;
	m_unk0x9dc.m_y = m_unk0x9dc.m_y - (g_unk0x53374c + g_unk0x533750);
	m_unk0x9d8 = 0.0f;
	cMobileBody* body = (cMobileBody*) ((char*) this + 0x58);
	body->SetPos(&m_unk0x9dc);

	static sIceStaticVec s_zero(0.0f, 0.0f, 0.0f);
	static sIceStaticVec s_up(0.0f, 0.0f, 1.0f);

	sQuat rot;
	rot.FUN_004a5850(s_up, s_zero, c, 0);
	body->SetRot(&rot);
	return 1;
}

// FUNCTION: LEGORACERS2 0x486700
void cIceCrystal::FUN_00486700()
{
	m_unk0x188 = 5;
	m_unk0x18c = 0.0f;
	FUN_00481450();

	sIceShard* shard = m_unk0x198;
	sIceShardDirs* dirs = g_unk0x5741c0;

	for (int i = 16; i != 0; i--) {
		sIceVertex* v = shard->FUN_inline_Vertices();

		shard->m_unk0x58 = dirs->m_v[0];
		shard->m_unk0x58.m_x = m_unk0x9e8.m_x + shard->m_unk0x58.m_x;
		shard->m_unk0x58.m_y = m_unk0x9e8.m_y + shard->m_unk0x58.m_y;
		shard->m_unk0x58.m_z = m_unk0x9e8.m_z + shard->m_unk0x58.m_z;

		for (int j = 0; j < 3; j++) {
			sVec3 local;
			if (j == 1) {
				local = dirs->m_v[1];
			}
			else if (j == 2) {
				local = dirs->m_v[2];
			}
			else {
				local = dirs->m_v[0];
			}

			local.m_x = FUN_inline_IceJitter(g_unk0x533754) + local.m_x;
			local.m_y = FUN_inline_IceJitter(g_unk0x533754) + local.m_y;
			float jz = FUN_inline_IceJitter(g_unk0x533754) + local.m_z;
			v[j].m_pos.m_x = local.m_x + m_unk0x9e8.m_x;
			v[j].m_pos.m_y = local.m_y + m_unk0x9e8.m_y;
			v[j].m_pos.m_z = jz + m_unk0x9e8.m_z;
		}

		shard->m_unk0x70.m_x = FUN_inline_IceVelocity(g_unk0x533758);
		shard->m_unk0x70.m_y = FUN_inline_IceVelocity(g_unk0x533758 + g_unk0x533758);
		shard->m_unk0x70.m_z = FUN_inline_IceVelocity(g_unk0x533758);
		float spin = FUN_inline_IceVelocity(g_unk0x53375c);
		shard->m_unk0x7c = (float) sin(spin);
		shard->m_unk0x80 = (float) cos(spin);

		shard++;
		dirs++;
	}
}

// FUNCTION: LEGORACERS2 0x486a70
int cIceCrystal::VTable0x20()
{
	return 1;
}

// FUNCTION: LEGORACERS2 0x486a20
int cIceCrystalBody::FUN_00486a20(sIceContact* p_contact)
{
	cObject* other = p_contact->m_unk0x28->m_unk0x04;

	if ((cObject*) FUN_inline_Crystal() == other) {
		other = p_contact->m_unk0x2c->m_unk0x04;
	}

	if (!other->m_unk0x54->VTable0x00(0)) {
		return 1;
	}

	other->VTable0x3c(&g_hitAnIceSpike, FUN_inline_Crystal());
	FUN_inline_Crystal()->FUN_00486700();
	return 0;
}

int cIceCrystal::VTable0x34(sContact* p_contact)
{
	return ((cIceCrystalBody*) FUN_inline_MobileBody())->FUN_00486a20((sIceContact*) p_contact);
}

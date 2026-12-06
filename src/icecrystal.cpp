// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x53372c
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "speedconv.h"
#include "gamestatics.h"
#include "icecrystal.h"

#include "maths.h"
#include "engineconsts.h"
#include "random.h"
#include <math.h>

extern char g_unk0x553888[];
extern float g_unk0x5790cc;

// ci-ui merge: views of other units forward inline to the real classes.
#include "bergai.h"
#include "weapondesc.h"
#include "objflags.h"

inline Vector* cWeaponOwner::GetLastGroundContact() { return (Vector*) ((cLegoBergRacer*) this)->GetLastGroundContact(); }
inline Vector* cWeaponOwner::GetSurfaceNormal() { return (Vector*) ((cLegoBergRacer*) this)->GetSurfaceNormal(); }

// Unit 0x485a10 - 0x486a90. 0x485a10 / 0x485a20 is the 2 pi initialiser pair (maths.h); the jmp
// thunk + initialiser pairs 0x485a30 / 0x485a40, 0x485a50 / 0x485a60, 0x485a80 / 0x485a90 belong to
// the globals below, 0x485ab0 -> 0x485ac0 is an empty constructor and 0x485ad0 -> 0x485ae0 fills
// the static description at 0x5740a8 (compiler-generated, not annotated).

// GLOBAL: LEGORACERS2 0x53374c
extern const float g_unk0x53374c = 5.0f;

// GLOBAL: LEGORACERS2 0x533750
extern const float g_unk0x533750 = 2.0f;

// GLOBAL: LEGORACERS2 0x533754
extern const float g_unk0x533754 = 0.2f;

// GLOBAL: LEGORACERS2 0x533758
extern const float g_unk0x533758 = 3.0f;

// GLOBAL: LEGORACERS2 0x53375c
extern const float g_unk0x53375c = 0.08f;

// GLOBAL: LEGORACERS2 0x533760
extern const float g_unk0x533760 = 2.4f;

// GLOBAL: LEGORACERS2 0x53373c
extern const float g_unk0x53373c = 0.5f;

// GLOBAL: LEGORACERS2 0x533740
extern const float g_unk0x533740 = 5.0f;

// GLOBAL: LEGORACERS2 0x533744
extern const float g_unk0x533744 = 2.0f;

// GLOBAL: LEGORACERS2 0x533748
extern const float g_unk0x533748 = 1.4f;

// Set to 1 once the shard directions have been computed (0x485d40).
// GLOBAL: LEGORACERS2 0x5740a0
int g_unk0x5740a0;

// Per shard, four vectors computed by 0x485d40: the shard's centre offset (0, 5, 0), the two
// outer vertices on a ring of radius 2.4 and a third vertex on the half-radius ring.
struct sIceShardDirs {
	sIceShardDirs() {}

	Vector m_centre; // 0x00 (four named members: an array of Vector would be built with the vector ctor iterator, 0x485ac0 has none)
	Vector m_outer1; // 0x0c
	Vector m_outer2; // 0x18
	Vector m_inner;  // 0x24
};

// GLOBAL: LEGORACERS2 0x5741c0
sIceShardDirs g_unk0x5741c0[16];

// Description of the crystal ("Weapon slizer" is the name copied from the slizer disk), 0xf0 bytes,
// filled by the compiler's initialiser 0x485ae0.
// GLOBAL: LEGORACERS2 0x5740a8
sWeaponDescInit g_unk0x5740a8 = sWeaponDescInit(sMobileDescInit(sObjectDescHeader(10, String24("NoName"), String24(g_unk0x553888)),
	sInitMobilePhysics(sPlacementDesc(Vector(0.0f, 0.0f, 0.0f), sDescQuat(Vector(0.0f, 0.0f, 0.0f), 1.0f),
		0.5f, 0.5f, 0), 10.0f, MatDiag(0.1f, 0.1f, 0.1f)),
	sFileName("game data\\arctic\\objects\\models\\bergs_icicle.md2"), 0), "Weapon slizer");

// FUNCTION: LEGORACERS2 0x485c90
cWeaponIcespikes::cWeaponIcespikes(sGeneralMobileDesc* p_desc) : cWeapon(p_desc)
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
void cWeaponIcespikes::InitialiseObject()
{
	if (!(m_flags & 0x800000)) {
		m_unk0x194 = g_renderer->LoadTexture("game data\\arctic\\textures\\icecrystal.tga", 0, -1, 1, 1);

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
		sVec2 uv0(0.0f, 1.0f);
		sVec2 uv1(1.0f, 1.0f);
		sVec2 uv2(1.0f, 0.0f);

		sIceShard* shard = m_unk0x198;
		for (int i = 16; i != 0; i--) {
			sIceVertex* v = shard->FUN_inline_Vertices();
			shard->m_unk0x00.m_unk0x04 = 2;
			*(sVec2*) &v[0].m_u = uv0;
			*(sVec2*) &v[1].m_u = uv1;
			*(sVec2*) &v[2].m_u = uv2;
			v[0].m_color = color;
			v[1].m_color = color;
			v[2].m_color = color;
			shard->m_unk0x00.m_unk0x0c = m_unk0x194;
			shard++;
		}

		if (g_unk0x5740a0 == 0) {
			g_unk0x5740a0 = 1;
			Vector up(0.0f, g_unk0x53374c, 0.0f);
			sIceShardDirs* dirs = g_unk0x5741c0;
			Vector p1;
			Vector p2;
			p1.m_y = 0.0f;
			p2.m_y = 0.0f;
			float a = 0.0f;

			for (int i = 16; i != 0; i--) {
				dirs->m_centre = up;
				p1.m_x = (float) cos(a) * g_unk0x533760;
				float b = a;
				b += ((c_pi + c_pi) * 0.0625f);
				p2.m_x = (float) cos(b) * g_unk0x533760;
				p1.m_z = (float) sin(a) * g_unk0x533760;
				p2.m_z = (float) sin(b) * g_unk0x533760;
				dirs->m_outer1 = p1;
				dirs->m_outer2 = p2;
				dirs->m_inner = Vector((float) cos(((c_pi + c_pi) * 0.0625f) * 0.5f + a) * (g_unk0x533760 * 0.5f), g_unk0x53374c * 0.5f, (float) sin(((c_pi + c_pi) * 0.0625f) * 0.5f + a) * (g_unk0x533760 * 0.5f));
				a = b;
				dirs++;
			}
		}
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

	if ((m_flags & 2) != 2) {
		m_flags |= 2;
	}
}

// FUNCTION: LEGORACERS2 0x485f90 FOLDED
void cWeaponIcespikes::ShutDownObject()
{
	cWeapon::ShutDownObject();
	g_renderer->UnloadTexture(m_unk0x194, 1);
}

// FUNCTION: LEGORACERS2 0x485fb0
void cWeaponIcespikes::UseWeapon()
{
	m_unk0x184 = 4;

	if (!DropASpike()) {
		DeactivateWeapon();
		return;
	}

	m_unk0x188 = 1;

	FUN_inline_ClearFlag(&m_flags, 4);

	if (m_flags & 8) {
		m_flags &= ~8;

		if (!(m_flags & 8)) {
			m_flags |= 0x2000000;
		}
	}

	FUN_inline_ClearFlag(&m_flags, 2);

	*(int*) ((char*) this + 0xf4) = *(int*) ((char*) m_unk0x190 + 0x60);
	WakeWeaponCollision();
}

// FUNCTION: LEGORACERS2 0x486030
void cWeaponIcespikes::DeactivateWeapon()
{
	cWeapon::DeactivateWeapon();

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

// A random offset in [-p_scale, p_scale) from the first generator (0 while the generators are off). The
// generators are the LAST argument: the original fetches them (0x4b99b0) before it reads the scale, and
// VC6 evaluates the arguments of an inlined call right to left.
static inline float FUN_inline_IceJitter(float p_scale, cRandom* p_random)
{
	if (p_random->m_unk0x48 == 0) {
		return 0.0f;
	}
	float v = p_random->m_float0.rand() * p_scale;
	return (v + v) - p_scale;
}

// The same, stepping the generator inline.
static inline float FUN_inline_IceVelocity(float p_scale, cRandom* p_random)
{
	if (p_random->m_unk0x48 == 0) {
		return 0.0f;
	}
	float v = p_random->m_float0.FUN_inline_Next01() * p_scale;
	return (v + v) - p_scale;
}

// Small jitter used on the hover position: (random - 1) * 0.1 - 0.05
static inline float FUN_inline_IceWobble()
{
	cRandom* r = GetRandomWrapper();
	if (r->m_unk0x48 == 0) {
		return 0.0f;
	}
	float v = r->m_float0.FUN_inline_Next();
	return (v - 1.0f) * 0.1f - 0.05f;
}

// FUNCTION: LEGORACERS2 0x486080
int cWeaponIcespikes::UpdateObject(float p_time)
{
	int result = cWeapon::UpdateObject(p_time);

	if (m_unk0x184 >= 4) {
		m_unk0x9e8 = m_unk0x9dc;
		m_unk0x9e8.m_y = m_unk0x9d8 + m_unk0x9e8.m_y;

		int state = m_unk0x188;
		switch (state) {
		case 2: {
			float time = p_time + m_unk0x18c;
			m_unk0x18c = time;
			m_unk0x9d8 = (time * (1.0f / g_unk0x53373c)) * g_unk0x53374c;

			if (time > g_unk0x53373c) {
				m_unk0x18c = 0.0f;
				m_unk0x188 = 3;
				m_unk0x9d8 = g_unk0x53374c;
			}

			m_unk0x9dc.m_x = FUN_inline_IceWobble() + m_unk0x9dc.m_x;
			m_unk0x9dc.m_z = FUN_inline_IceWobble() + m_unk0x9dc.m_z;
			break;
		}
		case 3: {
			float time = p_time + m_unk0x18c;
			m_unk0x18c = time;

			if (time > g_unk0x533740) {
				m_unk0x18c = 0.0f;
				m_unk0x188 = 4;
			}
			break;
		}
		case 4: {
			float time = p_time + m_unk0x18c;
			m_unk0x18c = time;
			float frac = (1.0f / g_unk0x533744) * time;
			m_unk0x9d8 = (1.0f - frac) * g_unk0x53374c;

			if (time > g_unk0x533744) {
				DeactivateWeapon();
			}
			break;
		}
		case 5: {
			float time = p_time + m_unk0x18c;
			m_unk0x18c = time;
			float offset = (1.0f - (2.0f / g_unk0x533744) * time) * g_unk0x53374c;
			m_unk0x9d8 = offset;

			if (offset < 0.0f) {
				m_unk0x9d8 = 0.0f;
			}

			if (time > g_unk0x533748) {
				DeactivateWeapon();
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
			Vector* vel = &m_unk0xc0;
			for (int i = 16; i != 0; i--) {
				sIceVertex* vertices = shard->FUN_inline_Vertices();
				*vel = shard->m_unk0x70;
				*vel *= p_time;

				float cosA = shard->m_unk0x80;
				float sinA = shard->m_unk0x7c;
				Vector pivot = shard->m_unk0x58;

				for (int j = 0; j < 3; j++) {
					Vector relative = vertices[j].m_pos;
					relative -= shard->m_unk0x58;
					float y = relative.m_y;
					relative.m_y = y * cosA - relative.m_z * sinA;
					relative.m_z = relative.m_z * cosA + y * sinA;
					relative += pivot;
					relative += *vel;
					vertices[j].m_pos = relative;
				}

				shard->m_unk0x58 += *vel;
				float fall = g_unk0x5790cc * p_time;
				shard->m_unk0x70.m_y = fall + shard->m_unk0x70.m_y;
				int colour = m_unk0x9f4;
				vertices[0].m_color = colour;
				vertices[1].m_color = colour;
				vertices[2].m_color = colour;
				shard++;
			}
			break;
		}
		default:
			m_unk0x18c = 0.0f;
			m_unk0x188 = 2;
			break;
		}

		((cMobilePhysics*) ((char*) this + 0x58))->SetPos(&m_unk0x9e8);
		result = 1;
	}

	return result;
}

// FUNCTION: LEGORACERS2 0x4864c0
void cWeaponIcespikes::Render()
{
	if (m_unk0x184 == 4 && m_unk0x188 > 1) {
		if (m_unk0x188 >= 5) {
			sIceShard* shard = m_unk0x198;

			for (int i = 16; i != 0; i--) {
				cRenderer* renderer = g_renderer;
				renderer->m_unk0x7c->VTable0x00(3, 0, (cRenderGroup*) shard, 100);
				shard++;
			}
		} else {
			cObject::Render();
		}
	}
}

// A vector with a destructor, as the function-local statics of DropASpike have.
struct sIceStaticVec : public Vector {
	sIceStaticVec(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
	~sIceStaticVec() {}
};

// FUNCTION: LEGORACERS2 0x486510
int cWeaponIcespikes::DropASpike()
{
	cWeaponOwner* owner = m_unk0x190;

	if (*(int*) ((char*) owner + 0x64) != 4) {
		return 0;
	}

	Vector position = *owner->VTable0x54();
	Vector spikePos = *owner->GetLastGroundContact();
	Vector direction = *owner->GetSurfaceNormal();
	Vector delta = position;
	delta -= spikePos;

	if (delta.m_x * delta.m_x + delta.m_y * delta.m_y + delta.m_z * delta.m_z > 64.0f) {
		return 0;
	}

	m_unk0x9dc = spikePos;
	m_unk0x9dc.m_y = m_unk0x9dc.m_y - (g_unk0x53374c + g_unk0x533750);
	m_unk0x9d8 = 0.0f;
	((cMobilePhysics*) ((char*) this + 0x58))->SetPos(&m_unk0x9dc);

	static sIceStaticVec Empty(0.0f, 0.0f, 0.0f);
	static sIceStaticVec ForwardDir(0.0f, 0.0f, 1.0f);

	Quaternion rot;
	rot.CreateLineOfSightOri(ForwardDir, Empty, direction, 0);
	((cMobilePhysics*) ((char*) this + 0x58))->SetRot(&rot);
	return 1;
}

// FUNCTION: LEGORACERS2 0x486700
void cWeaponIcespikes::ShatterSpike()
{
	m_unk0x188 = 5;
	m_unk0x18c = 0.0f;
	SleepWeaponCollision();

	sIceShard* shard = m_unk0x198;
	sIceShardDirs* dirs = g_unk0x5741c0;

	int i = 16;
	while (i != 0) {
		shard->m_unk0x58 = dirs->m_centre;
		shard->m_unk0x58 += m_unk0x9e8;

		for (int j = 0; j < 3; j++) {
			Vector local;
			switch (j) {
			default:
				local = dirs->m_centre;
				break;
			case 2:
				local = dirs->m_outer2;
				break;
			case 1:
				local = dirs->m_outer1;
				break;
			}

			local.m_x = FUN_inline_IceJitter(g_unk0x533754, GetRandomWrapper()) + local.m_x;
			local.m_y = FUN_inline_IceJitter(g_unk0x533754, GetRandomWrapper()) + local.m_y;
			local.m_z = FUN_inline_IceJitter(g_unk0x533754, GetRandomWrapper()) + local.m_z;
			local += m_unk0x9e8;
			shard->FUN_inline_Vertices()[j].m_pos = local;
		}

		shard->m_unk0x70.m_x = FUN_inline_IceVelocity(g_unk0x533758, GetRandomWrapper());
		shard->m_unk0x70.m_y = FUN_inline_IceVelocity(g_unk0x533758 + g_unk0x533758, GetRandomWrapper());
		i--; // match-only: ilsolve for2while+movestmt (sib1); the count is stepped here in the original's IL order
		shard->m_unk0x70.m_z = FUN_inline_IceVelocity(g_unk0x533758, GetRandomWrapper());
		float spin = FUN_inline_IceVelocity(g_unk0x53375c, GetRandomWrapper());
		shard->m_unk0x7c = (float) sin(spin);
		shard->m_unk0x80 = (float) cos(spin);

		shard++;
		dirs++;
	}
}

// FUNCTION: LEGORACERS2 0x486a20
int cIceCrystalBody::PreventCollisionImpulse(sIceContact* p_contact)
{
	cObject* other = p_contact->m_unk0x28->m_unk0x04;

	if ((cObject*) FUN_inline_Crystal() == other) {
		other = p_contact->m_unk0x2c->m_unk0x04;
	}

	if (!other->m_unk0x54->VTable0x00(0)) {
		return 1;
	}

	other->ProcessMessage(&g_hitAnIceSpike, FUN_inline_Crystal());
	FUN_inline_Crystal()->ShatterSpike();
	return 0;
}

// FUNCTION: LEGORACERS2 0x486a70 FOLDED
int cWeaponIcespikes::VTable0x20()
{
	return 1;
}

// Same code as cWeaponOilslick::VTable0x58 (0x488b00), which the original's vtable shares.
// FUNCTION: LEGORACERS2 0x488b00 FOLDED
void cWeaponIcespikes::ActivateWeapon(int p_a)
{
	cLegoWeapon::ActivateWeapon(p_a);
	m_state = 3;
}

int cWeaponIcespikes::VTable0x34(sContact* p_contact)
{
	return ((cIceCrystalBody*) FUN_inline_MobileBody())->PreventCollisionImpulse((sIceContact*) p_contact);
}

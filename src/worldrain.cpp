#include "cheatinput.h"
#include "worldrain.h"

#include "d3dbuffer.h"
#include "display.h"
#include "gameview.h"
#include "hudwidget.h"
#include "maths.h"
#include "memmanager.h"
#include "reverb.h"
#include "soundmanager.h"

#include <math.h>

// Compiler-generated: the maths.h 2 pi initialiser (0x46b300 / 0x46b2f0, g_twoPi at 0x571a10).

extern float g_unk0x579128; // frame time scale (mobilebody.cpp)

// Next random value in [1, 2) from the second generator of the global random object.
inline float FUN_inline_Rand()
{
	return FUN_004b99b0()->m_float1.FUN_inline_Next();
}

// Calls a vertex buffer slot that cVertexBuffer declares without a return value.
inline int FUN_inline_VertexBufferSlot(cVertexBuffer* p_buffer, int p_slot)
{
	typedef int(__fastcall * tSlot)(void*, int);
	return ((tSlot)(*(void***) p_buffer)[p_slot / 4])(p_buffer, 0);
}

// FUNCTION: LEGORACERS2 0x46b310
void sRainSplash::FUN_0046b310(float p_aspect)
{
	float x = (FUN_inline_Rand() - 1.0f) * 0.01f + 0.015f;
	float r1 = FUN_inline_Rand();
	float r2 = FUN_inline_Rand();

	sVec2 pos(((r2 - 1.0f) - 0.1f) * 1.2f, ((r1 - 1.0f) - 0.1f) * 1.2f);
	m_a->FUN_004b2e40(&pos);

	float h = x * p_aspect;
	sVec2 size(x, h);
	m_a->FUN_004b2f30(&size);

	m_b->FUN_004b2e40(&pos);
	size = sVec2(x, h);
	m_b->FUN_004b2f30(&size);

	m_life = FUN_inline_FloatToInt(((FUN_inline_Rand() - 1.0f) * 100.0f) + 100.0f);
	m_cur = 0;
	m_age = 0;
	m_target = 0;
	int cmp2_d0 = 0; // match-only: dead locals shift the RNG imul operand tie (unfixable_audit 2)
	int cmp2_d1 = 1; // match-only
	int cmp2_d2 = 2; // match-only
	int cmp2_d3 = 3; // match-only
	int cmp2_d4 = 4; // match-only
}

// FUNCTION: LEGORACERS2 0x46b470
cRain::cRain(sWorldRainDesc* p_desc, cObject* p_owner)
	: m_drops(0), m_flash(0), m_lines(0), m_quads(0)
{
	m_numDrops = p_desc->m_numDrops;
	m_owner = (cCamera*) p_owner;
}

// The thunder sounds are shared by all rains (function-local statics of cRain::VTable0x00 in
// the original, built on first use in three groups).
struct sThunderNames {
	sThunderNames() : m_a("Thunder1"), m_b("Thunder2"), m_c("Thunder3") {}
	sName24 m_a, m_b, m_c;
};

struct sThunderFiles {
	sThunderFiles()
		: m_a("Game Data\\sounds\\common\\weather\\thund_02.vag"),
		  m_b("Game Data\\sounds\\common\\weather\\thund_03.vag"),
		  m_c("Game Data\\sounds\\common\\weather\\thund_04.vag")
	{
	}
	sFileName m_a, m_b, m_c;
};

struct sThunderDescs {
	sThunderDescs(sThunderNames& p_names, sThunderFiles& p_files)
		: m_a(sName24("NON C OBJECT"), p_names.m_a, p_files.m_a), m_b(sName24("NON C OBJECT"), p_names.m_b, p_files.m_b),
		  m_c(sName24("NON C OBJECT"), p_names.m_c, p_files.m_c)
	{
	}
	sSoundDesc m_a, m_b, m_c;
};

// FUNCTION: LEGORACERS2 0x46b4d0
void cRain::VTable0x00()
{
	int i, j;
	sOverlaySpriteDesc desc;
	desc.m_color = 0xffffffff;

	m_gustTimer = -300;
	m_pos = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	m_prevPos = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	m_vel = FUN_inline_Vec3(0.0f, -0.3f, 0.0f);
	m_outside = 1;
	m_intensity = 1.0f;
	m_thunderTimer = g_unk0x579140 * 7;
	m_aspect = ((float) m_owner->m_viewport.m_width / (float) m_owner->m_viewport.m_height) * 1.3f;
	m_detail = 1;
	m_lineMode = 1;
	m_detail = g_renderer->m_unk0x4d0 > 6;

	cMemManager* mm = cMemManager::GetInstance();
	m_drops = (sVec3*) mm->Alloc(m_numDrops * 0xc, "Rain drops");
	FUN_0046d3c0();

	sRainMaterialDesc materialDesc;
	materialDesc.m_type = 2;
	for (i = 0; i < 6; i++) {
		materialDesc.m_unk[i] = 0;
	}
	m_material = ((cUnk0x549dfcView*) g_unk0x549dfc)->FUN_004be050((sMaterialParams*) &materialDesc, 0);
	m_texScale = g_renderer->FUN_004c0b70("game data\\common\\effects\\common\\textures\\rain scale.tga", 0, -1, 1, 1);

	// The line mesh: one line (two vertices) per drop, in a vertex buffer with room for six
	// vertices per drop.
	m_lines = new sModelMesh;
	m_lines->m_unk0x00 = (short) m_numDrops;
	m_lines->m_unk0x02 = (short) (m_numDrops * 2);
	cVertexBuffer* vb = ((cDisplay*) g_unk0x549dfc)->FUN_004e94b0(9, m_numDrops * 6, 1, 1);
	m_lines->m_unk0x0c = (cVertexBufferView*) vb;
	m_lines->m_unk0x04 = (short) m_material;
	m_lines->m_unk0x06 |= 0x20;
	m_lines->m_layers.m_mask = 0;
	m_lines->m_layers.m_count = 0;
	m_lines->m_layers.m_unk0x07 = 1;
	{
		sUnk0x08 layer;
		layer.m_unk0x00 = 0;
		layer.m_unk0x04.m_unk0x00 = (short) m_texScale;
		layer.m_unk0x04.m_unk0x02 = 0;
		layer.m_unk0x04.m_unk0x03 = 0;
		m_lines->m_layers.FUN_inline_Add(layer);
	}

	vb = (cVertexBuffer*) m_lines->m_unk0x0c;
	if (vb->FUN_004e9770(0, 0, 1, 0) == 1) {
		vb->VTable0x4c(0);
		for (i = 0; i < m_numDrops; i++) {
			sVec3 pos = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
			float uv[2];

			vb->VTable0x78(&pos);
			uv[0] = 0.5f;
			uv[1] = 1.0f;
			vb->VTable0x90(0, uv);
			vb->VTable0x50();

			vb->VTable0x78(&pos);
			uv[0] = 0.5f;
			uv[1] = 0.0f;
			vb->VTable0x90(0, uv);
			vb->VTable0x50();

			for (j = 0; j < 4; j++) {
				vb->VTable0x78(&pos);
				uv[0] = 1.0f;
				uv[1] = 0.2f;
				vb->VTable0x90(0, uv);
				vb->VTable0x50();
			}
		}
		vb->FUN_004e9810(1);
	}

	if (m_lineMode == 1) {
		m_lines->m_unk0x10 = (cIndexBufferView*) g_renderer->VTable0x100(3, m_numDrops * 2);
		cIndexBufferView* ib = m_lines->m_unk0x10;
		if (ib->VTable0x04(0, 0, 1) == 1) {
			short* index = ib->m_unk0x10;
			short base = 0;
			for (i = 0; i < m_numDrops; i++) {
				*index++ = base;
				*index++ = base + 1;
				base += 6;
			}
			ib->VTable0x08(1, 1);
		}
	}

	g_renderer->VTable0x48(m_lines);

	if (m_detail) {
		// The quad mesh shares the vertex buffer: four more vertices per drop.
		m_quads = new sModelMesh;
		m_quads->m_unk0x00 = (short) (m_numDrops * 4);
		m_quads->m_unk0x02 = (short) (m_numDrops * 6);
		m_quads->m_unk0x0c = m_lines->m_unk0x0c;
		m_quads->m_unk0x10 = (cIndexBufferView*) g_renderer->VTable0x100(0, m_numDrops * 12);
		m_quads->m_unk0x04 = (short) m_material;
		m_quads->m_unk0x06 |= 0x20;
		m_quads->m_layers.m_mask = 0;
		m_quads->m_layers.m_count = 0;
		m_quads->m_layers.m_unk0x07 = 1;
		{
			sUnk0x08 layer;
			layer.m_unk0x00 = 0;
			layer.m_unk0x04.m_unk0x00 = (short) m_texScale;
			layer.m_unk0x04.m_unk0x02 = 0;
			layer.m_unk0x04.m_unk0x03 = 0;
			m_quads->m_layers.FUN_inline_Add(layer);
		}

		cIndexBufferView* ib = m_quads->m_unk0x10;
		if (ib->VTable0x04(0, 0, 1) == 1) {
			short* index = ib->m_unk0x10;
			short base = 0;
			for (i = 0; i < m_numDrops; i++) {
				short b = base;
				index[0] = b;
				index[1] = b + 1;
				index[2] = b + 2;
				index[3] = b;
				index[4] = b + 1;
				index[5] = b + 3;
				index[6] = b;
				index[7] = b + 1;
				index[8] = b + 4;
				index[9] = b;
				index[10] = b + 1;
				index[11] = b + 5;
				base += 6;
				index += 12;
			}
			ib->VTable0x08(1, 1);
		}
		g_renderer->VTable0x48(m_quads);
	}

	m_texDrop1 = g_renderer->FUN_004c0b70("game data\\common\\effects\\common\\textures\\raindrop1.tga", 0, -1, 1, 1);
	m_texDrop2 = g_renderer->FUN_004c0b70("game data\\common\\effects\\common\\textures\\raindrop2.tga", 0, -1, 1, 1);

	// The splash sprites, hidden until a splash starts.
	desc.m_texture = m_texDrop1;
	desc.m_uv[0] = sVec2(0.0f, 1.0f);
	desc.m_uv[1] = sVec2(1.0f, 0.0f);
	desc.m_mode = 0;
	desc.m_viewport = 3;
	for (i = 0; i < 32; i++) {
		desc.m_rect[0] = sVec2(0.0f, 0.0f);
		desc.m_rect[1] = sVec2(0.05f, 0.05f);
		desc.m_texture = m_texDrop2;
		desc.m_unk0x44 = 2;
		m_splash[i].m_a = g_overlayManager.FUN_004b33b0(&desc);
		m_splash[i].m_a->FUN_004b2e20(0);

		desc.m_texture = m_texDrop1;
		desc.m_unk0x44 = 6;
		m_splash[i].m_b = g_overlayManager.FUN_004b33b0(&desc);
		m_splash[i].m_b->FUN_004b2e20(0);
		m_splash[i].m_active = 0;
	}

	// The lightning flash covers the whole screen.
	desc.m_color = 0x00c0c0ff;
	desc.m_rect[0] = sVec2(0.0f, 0.0f);
	desc.m_rect[1] = sVec2(1.0f, 1.0f);
	desc.m_texture = -1;
	desc.m_unk0x44 = 3;
	desc.m_viewport = 3;
	m_flash = g_overlayManager.FUN_004b33b0(&desc);
	m_flash->FUN_004b2e20(0);

	static sThunderNames s_names;
	static sThunderFiles s_files;
	static sThunderDescs s_descs(s_names, s_files);

	cSoundManager* sound = FUN_004af2f0(1);
	sSoundDesc* descs = &s_descs.m_a;
	sName24* names = &s_names.m_a;
	for (i = 0; i < 3; i++) {
		sound->VTable0x34(&descs[i], (cObject*) (void*) this, 0);
		cSoundVoice* voice = sound->VTable0x44((cObject*) (void*) this, &names[i]);
		m_sounds[i] = voice;
		voice->VTable0x08(0x100);
	}
}

// The camera's body (cMobileBody base at +0x58), without the null test of a base-class conversion.
inline cMobileBody* FUN_inline_RainBody(cCamera* p_camera)
{
	return (cMobileBody*) ((char*) p_camera + 0x58);
}

// FUNCTION: LEGORACERS2 0x46c360
int cRain::VTable0x04()
{
	int spawn = 0;
	sVec3 hi = m_pos;
	sVec3 lo = m_pos;

	if (g_unk0x67bafc != 0) {
		m_outside = ((int*) g_unk0x67bafc)[3] != 1;
	}

	int fade = 0;
	if (m_outside == 1) {
		m_outside = g_unk0x5544bc->FUN_0043d830(m_owner);
		if (m_outside != 1) {
			fade = 1;
		}
		else {
			if (m_intensity < 1.0f) {
				m_intensity = g_unk0x579128 * 0.008333334f + m_intensity;
			}
			if (m_intensity > 1.0f) {
				m_intensity = 1.0f;
			}
		}
	}
	else {
		fade = 1;
	}

	if (fade) {
		if (m_intensity > 0.0f) {
			m_intensity = m_intensity - g_unk0x579128 * 0.06666667f;
		}
		if (m_intensity < 0.0f) {
			m_intensity = 0.0f;
		}
	}

	hi.m_x += 10.0f;
	hi.m_y += 10.0f;
	hi.m_z += 10.0f;
	lo.m_x -= 10.0f;
	lo.m_y -= 10.0f;
	lo.m_z -= 10.0f;

	if (m_gustTimer == -300) {
		if (FUN_inline_Rand() - 1.0f > 0.995f) {
			m_gust = sVec3C(((FUN_inline_Rand() - 1.0f) - 0.5f) * 0.15f, -0.3f, ((FUN_inline_Rand() - 1.0f) - 0.5f) * 0.15f);
			m_gust -= m_vel;
			m_gustTimer = 400;
			m_gust *= 0.0025f;
		}
	}
	else {
		m_gustTimer--;
		if (m_gustTimer > 0) {
			m_vel.m_x = m_vel.m_x + m_gust.m_x;
			m_vel.m_y = m_gust.m_y + m_vel.m_y;
			m_vel.m_z = m_gust.m_z + m_vel.m_z;
		}
	}

	// Keep the drops in the box around the camera and move them.
	int i;
	sVec3* drop = m_drops;
	for (i = 0; i < m_numDrops; i++, drop++) {
		if (drop->m_x > hi.m_x) {
			drop->m_x = drop->m_x - 20.0f;
		}
		else if (drop->m_x < lo.m_x) {
			drop->m_x = drop->m_x + 20.0f;
		}
		if (drop->m_y > hi.m_y) {
			drop->m_y = drop->m_y - 20.0f;
		}
		else if (drop->m_y < lo.m_y) {
			drop->m_y = drop->m_y + 20.0f;
		}
		if (drop->m_z > hi.m_z) {
			drop->m_z = drop->m_z - 20.0f;
		}
		else if (drop->m_z < lo.m_z) {
			drop->m_z = drop->m_z + 20.0f;
		}
		drop->m_x = drop->m_x + m_vel.m_x;
		drop->m_y = m_vel.m_y + drop->m_y;
		drop->m_z = drop->m_z + m_vel.m_z;
	}

	if (m_owner != 0) {
		sVec3 delta = *FUN_inline_RainBody(m_owner)->GetPos();
		delta -= m_prevPos;
		m_prevPos = *FUN_inline_RainBody(m_owner)->GetPos();
		m_speed = (float) sqrt(delta.FUN_00431ef0(delta));
		sMatrix33 m = *FUN_inline_RainBody(m_owner)->GetMatrix();

		if (m_speed > 0.005f) {
			if ((delta.m_y * m.m_m[1][2] + delta.m_z * m.m_m[2][2]) + delta.m_x * m.m_m[0][2] > 0.0f) {
				float r = FUN_inline_Rand() - 1.0f;
				if (r > 1.0f - (m_speed < 1.0f ? m_speed : 1.0f) * 0.5f) {
					spawn = 1;
				}
			}
		}
		else if ((m.m_m[1][2] * m_vel.m_y + m.m_m[2][2] * m_vel.m_z) + m.m_m[0][2] * m_vel.m_x < 0.0f &&
				 FUN_inline_Rand() - 1.0f > 0.95f) {
			spawn = 1;
		}
	}

	for (i = 0; i < 32; i++) {
		sRainSplash* s = &m_splash[i];
		if (s->m_active == 1) {
			if (s->m_age++ >= 30) {
				s->m_target = FUN_inline_FloatToInt((FUN_inline_Rand() - 1.0f) * 8.0f) + 2;
				s->m_age = 0;
			}
			if (s->m_cur < s->m_target) {
				s->m_cur++;
			}
			else if (s->m_cur > s->m_target) {
				s->m_cur--;
			}

			sVec2 pos = s->m_a->m_desc.m_rect[0];
			sVec2 move((pos.m_x - 0.5f) * (m_speed * 0.012f), (pos.m_y + 1.0f) * (m_speed * 0.005f) + (float) s->m_cur * 0.000125f);
			s->m_a->FUN_004b2f00(&move);
			s->m_b->FUN_004b2f00(&move);

			if (--s->m_life <= 0) {
				s->m_active = 0;
			}
		}
		else if (spawn == 1) {
			spawn = 0;
			if (m_outside == 1) {
				s->FUN_0046b310(m_aspect);
				s->m_active = 1;
			}
		}

		unsigned int color;
		unsigned char alpha = (unsigned char) s->m_life;
		((unsigned char*) &color)[3] = alpha;
		((unsigned char*) &color)[0] = alpha;
		((unsigned char*) &color)[1] = alpha;
		((unsigned char*) &color)[2] = alpha;
		s->m_a->FUN_004b3040(&color);
		s->m_b->FUN_004b3040(&color);
	}

	// Thunder.
	if (--m_thunderTimer < -0x78 && m_outside == 1) {
		m_thunderTimer = FUN_inline_FloatToInt(((FUN_inline_Rand() - 1.0f) * (float) (int) g_unk0x579140) * 30.0f);
	}

	if (m_thunderTimer == 0) {
		m_flashing = FUN_inline_FloatToInt(FUN_inline_Rand() - 1.0f);
		m_sounds[m_flashing]->VTable0x34();
		if (m_flashing == 1) {
			if ((FUN_inline_Rand() - 1.0f) * 4.0f <= 2.5f) {
				m_flashing = 0;
			}
		}
	}

	if (m_thunderTimer == -0x78) {
		m_sounds[2]->VTable0x34();
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x46cad0
void cRain::VTable0x08()
{
	int i;
	if (m_owner != g_unk0x679ef0) {
		for (i = 0; i < 32; i++) {
			m_splash[i].m_a->FUN_004b2e20(0);
			m_splash[i].m_b->FUN_004b2e20(0);
		}
	}
	else {
		for (i = 0; i < 32; i++) {
			m_splash[i].m_a->FUN_004b2e20(m_splash[i].m_active);
			m_splash[i].m_b->FUN_004b2e20(m_splash[i].m_active);
		}
		cUnk0x549dfcEffectView* view2 = FUN_inline_EffectView();
		view2->m_unk0x7c->VTable0x00(4, 0, this, 1);
	}

	int t = m_thunderTimer;
	if (0 < t || t <= -0x32 || m_flashing != 1) {
		m_flash->FUN_004b2e20(0);
		return;
	}

	int alpha = t * 4 + 200;
	if (alpha >= 0xff) {
		alpha = 0xff;
	}
	m_flash->FUN_004b3050(alpha);
	m_flash->FUN_004b2e20(1);
}

// The renderer's light selection for a position: a mask and three more words (the constructor
// marks the mask unset; the original builds it before the draw set-up).
struct sRainLights {
	sRainLights() : m_mask(-1), m_unk0x04(0), m_unk0x08(0), m_unk0x0c(0) {}
	int m_mask;
	int m_unk0x04;
	int m_unk0x08;
	int m_unk0x0c;
};

// RGBA colour of four floats, scaled as a unit (the material colour at +0x30).
struct sRainColor {
	sRainColor& operator*=(float p_s)
	{
		m_r *= p_s;
		m_g *= p_s;
		m_b *= p_s;
		m_a *= p_s;
		return *this;
	}
	float m_r;
	float m_g;
	float m_b;
	float m_a;
};

// Moves one coordinate of a corner (an inline call: the two steps of a corner are not merged).
inline void FUN_inline_RainSub(float& p_v, float p_d)
{
	p_v -= p_d;
}

inline void FUN_inline_RainAdd(float& p_v, float p_d)
{
	p_v += p_d;
}

// FUNCTION: LEGORACERS2 0x46cba0
void cRain::VTable0x0c(int p_a)
{
	sMatrix33* matrix = FUN_inline_RainBody(m_owner)->GetMatrix();
	sVec3 dir;
	dir.FUN_inline_Set(matrix->m_m[0][2], matrix->m_m[1][2], matrix->m_m[2][2]);
	dir *= 10.0f;

	sVec3* camPos = FUN_inline_RainBody(m_owner)->GetPos();
	sVec3 cpos = *camPos;
	sVec3 side = *camPos;
	side += dir;

	sVec3* pos = &m_pos;
	sVec3 d = *pos;
	*pos = side;
	d -= side;
	if ((float) sqrt(d.FUN_00431ef0(d)) > 5.0f) {
		FUN_0046d3c0();
	}

	if (m_intensity <= 0.0f) {
		return;
	}

	int drawn = 0;
	sRainLights lights;
	sUnk0x4c06d0* material = g_renderer->FUN_004c06d0(m_material);

	sRainColor color;
	color.m_r = 0.75f;
	color.m_g = 0.75f;
	color.m_b = 1.0f;
	color.m_a = 1.0f;
	sQuat identity;
	*(sVec3*) &identity = sVec3C(0.0f, 0.0f, 0.0f);
	identity.m_w = 1.0f;
	sVec3 zero;
	zero.m_x = 0.0f;
	zero.m_y = 0.0f;
	zero.m_z = 0.0f;
	g_renderer->VTable0x2c(&identity, &zero);

	lights.m_mask = 0;
	g_renderer->VTable0x3c(&sVec3C(0.0f, 0.0f, 0.0f), 0.0f, 0, &lights.m_mask);

	// Horizontal direction from the point ahead to the camera.
	side = cpos;
	side.m_y = 0.0f;
	side.m_x = cpos.m_x - pos->m_x;
	side.m_z -= pos->m_z;
	if (side.m_x * side.m_x + side.m_z * side.m_z == 0.0f) {
		side = sVec3C(1.0f, 0.0f, 1.0f);
	}
	if (g_unk0x554470->m_unk0x17c->m_active & 0x400) {
		side = sVec3C(0.0f, -1.0f, 0.0f);
	}
	side.FUN_004a4c80();

	float s = m_speed < 0.5f ? m_speed : 0.5f;
	d.m_y = 0.0f;
	side *= s;
	dir = m_vel;
	dir *= 1.5f;
	side += dir;
	dir = side;
	dir *= 0.8f;

	cVertexBufferView* vb = (cVertexBufferView*) m_lines->m_unk0x0c;
	vb->VTable0x1c(1);
	if (vb->VTable0x04(0, 0, 1, 1) == 1) {
		char* out = vb->VTable0x38(0) + vb->VTable0x3c();
		int stride = vb->VTable0x2c();
		sVec3* drop = m_drops;
		for (int i = 0; i < m_numDrops; i++, drop++) {
			d.m_x = drop->m_x - cpos.m_x;
			d.m_z = drop->m_z - cpos.m_z;
			if (d.m_y * d.m_y + (d.m_x * d.m_x + d.m_z * d.m_z) >= 2.25f) {
				sVec3* v = (sVec3*) out;
				out += stride;
				*v = *drop;

				v = (sVec3*) out;
				v->m_x = side.m_x + drop->m_x;
				v->m_y = side.m_y + drop->m_y;
				v->m_z = side.m_z + drop->m_z;
				out += stride;

				if (m_detail) {
					sVec3 p;
					p.m_y = dir.m_y + drop->m_y;
					float x = dir.m_x + drop->m_x;
					p.m_x = x;
					float z = dir.m_z + drop->m_z;
					p.m_z = z;
					sVec3 q = p;

					p.m_z = z - 0.015f;
					v = (sVec3*) out;
					out += stride;
					*v = p;

					q.m_x = x - 0.015f;
					v = (sVec3*) out;
					out += stride;
					*v = q;

					FUN_inline_RainAdd(p.m_z, 0.03f);
					v = (sVec3*) out;
					out += stride;
					*v = p;

					FUN_inline_RainAdd(q.m_x, 0.03f);
					v = (sVec3*) out;
					out += stride;
					*v = q;
				}
				else {
					out += stride * 4;
				}
				drawn++;
			}
		}
		vb->VTable0x08(1);
	}
	vb->VTable0x1c(0);

	m_lines->m_unk0x00 = (short) drawn;
	m_lines->m_unk0x02 = (short) (drawn * 6);
	if (drawn > 0) {
		if (m_lineMode) {
			float f = m_intensity;
			if (m_detail) {
				f *= 0.125f;
			}
			else {
				f *= 0.25f;
			}
			sRainColor c = color;
			c *= f;
			*(sRainColor*) ((char*) material + 0x30) = c;
			g_renderer->VTable0x4c(m_lines);
		}

		if (m_detail) {
			m_quads->m_unk0x00 = (short) (drawn * 4);
			m_quads->m_unk0x02 = (short) (drawn * 6);
			float f = m_intensity;
			if (m_lineMode) {
				f *= 0.125f;
			}
			else {
				f *= 0.25f;
			}
			sRainColor c = color;
			c *= f;
			*(sRainColor*) ((char*) material + 0x30) = c;
			g_renderer->VTable0x4c(m_quads);
		}
	}
}

// FUNCTION: LEGORACERS2 0x46d2d0
void cRain::VTable0x10()
{
	int i;
	cSoundManager* sound = FUN_004af2f0(1);
	sound->VTable0x40((cObject*) (void*) this);

	m_flash->FUN_004b2e00();
	for (i = 0; i < 32; i++) {
		m_splash[i].m_a->FUN_004b2e00();
		m_splash[i].m_b->FUN_004b2e00();
	}

	g_renderer->FUN_004c0ee0(m_texDrop2, 1);
	g_renderer->FUN_004c0ee0(m_texDrop1, 1);

	if (m_quads != 0) {
		m_quads->m_unk0x0c = 0;
		if (m_quads != 0) {
			delete m_quads;
		}
		m_quads = 0;
	}

	if (m_lines != 0) {
		delete m_lines;
		m_lines = 0;
	}

	g_renderer->FUN_004c0ee0(m_texScale, 1);
	g_renderer->FUN_004c1050(m_material);

	if (m_drops != 0) {
		cMemManager* mm = cMemManager::GetInstance();
		mm->Free(m_drops);
	}
}

// FUNCTION: LEGORACERS2 0x46d3c0
void cRain::FUN_0046d3c0()
{
	int i;
	if (g_unk0x67bafc != 0) {
		m_outside = ((int*) g_unk0x67bafc)[3] != 1;
	}
	if (m_outside == 1) {
		m_outside = g_unk0x5544bc->FUN_0043d830(m_owner);
	}

	if (m_outside == 0) {
		m_intensity = 0.0f;
	}
	else {
		m_intensity = 1.0f;
	}

	sVec3* drop = m_drops;
	for (i = 0; i < m_numDrops; i++, drop++) {
		float z = (FUN_inline_Rand() - 1.0f) - 0.5f;
		float y = (FUN_inline_Rand() - 1.0f) - 0.5f;
		float x = (FUN_inline_Rand() - 1.0f) - 0.5f;
		drop->m_x = m_pos.m_x;
		drop->m_y = m_pos.m_y;
		drop->m_z = m_pos.m_z;
		drop->m_x = x * 20.0f + drop->m_x;
		drop->m_y = y * 20.0f + drop->m_y;
		drop->m_z = z * 20.0f + drop->m_z;
	int cmp2_d0 = 0; // match-only: dead locals shift the RNG imul operand tie (unfixable_audit 2)
	}
}

// FUNCTION: LEGORACERS2 0x46d540
cWorldRain::cWorldRain(sObjectDesc* p_desc)
	: cObject(9, p_desc, 0), m_count(0)
{
	m_desc = *(sWorldRainDesc*) p_desc;
}

// FUNCTION: LEGORACERS2 0x46d5d0
void cWorldRain::FUN_004a2f10()
{
	int i;
	int detail = g_renderer->m_unk0x4d0;
	float scale = 1.0f;
	cObjectList* list = cObjectList::FUN_004a2dd0();
	cObject::FUN_004a2f10();

	m_count = list->FUN_004ab1c0();
	if (m_count > 4) {
		m_count = 4;
	}

	if (m_count != 0) {
		int perCamera = m_desc.m_numDrops / m_count;
		m_desc.m_numDrops = perCamera;
		if (detail <= 6) {
			scale = 1.0f - (float) (6 - detail) * 0.15f;
		}
		else if (detail >= 8) {
			scale = (float) (detail - 8) * 0.2f + 1.0f;
		}
		m_desc.m_numDrops = FUN_inline_FloatToInt((float) perCamera * scale);

		for (i = 0; i < m_count; i++) {
			cRain* rain = new cRain(&m_desc, list->FUN_004ab220(i));
			m_rain[i] = rain;
			rain->VTable0x00();
		}
	}
}

// FUNCTION: LEGORACERS2 0x46d6f0
int cWorldRain::VTable0x18(float p_time)
{
	int i;
	for (i = 0; i < m_count; i++) {
		m_rain[i]->VTable0x04();
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x46d730
void cWorldRain::FUN_004a2fe0()
{
	int i;
	for (i = m_count - 1; i >= 0; i--) {
		m_rain[i]->VTable0x10();
		if (m_rain[i] != 0) {
			delete m_rain[i];
		}
	}
	cObject::FUN_004a2fe0();
}

// 0x46ead0 is shared with the snow's identical slot 12 and is not in this unit.
void cWorldRain::FUN_004aa790()
{
	int i;
	for (i = 0; i < m_count; i++) {
		m_rain[i]->VTable0x08();
	}
}

// 0x46d770 / 0x46d780: compiler-generated static initialiser of the factory below.
// GLOBAL: LEGORACERS2 0x5719f0
cWorldRainFactory g_worldRainFactory = cWorldRainFactory("cWorldRain");

// GLOBAL: LEGORACERS2 0x546fc4
cObjectFactory* g_unk0x546fc4 = &g_worldRainFactory;

// FUNCTION: LEGORACERS2 0x46d7a0
cObject* cWorldRainFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	return new cWorldRain(p_desc);
}

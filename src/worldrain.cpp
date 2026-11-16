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

// FUNCTION: LEGORACERS2 0x46c360
int cRain::VTable0x04()
{
	int i;
	int spawn = 0;
	float hi[3];
	float lo[3];

	hi[0] = m_pos.m_x;
	hi[1] = m_pos.m_y;
	lo[0] = m_pos.m_x;
	hi[2] = m_pos.m_z;
	lo[2] = m_pos.m_z;
	lo[1] = m_pos.m_y;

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

	hi[0] += 10.0f;
	hi[1] += 10.0f;
	hi[2] += 10.0f;
	lo[0] -= 10.0f;
	lo[1] -= 10.0f;
	lo[2] -= 10.0f;

	if (m_gustTimer == -300) {
		float r = FUN_inline_Rand();
		if (0.995f < r - 1.0f) {
			float r2 = FUN_inline_Rand();
			float r3 = FUN_inline_Rand();
			m_gust.m_x = ((r3 - 1.0f) - 0.5f) * 0.15f;
			m_gust.m_y = -0.3f;
			m_gust.m_z = ((r2 - 1.0f) - 0.5f) * 0.15f;
			m_gust.m_x -= m_vel.m_x;
			m_gust.m_y -= m_vel.m_y;
			m_gust.m_z -= m_vel.m_z;
			m_gustTimer = 400;
			m_gust.m_x *= 0.0025f;
			m_gust.m_y *= 0.0025f;
			m_gust.m_z *= 0.0025f;
		}
	}
	else {
		m_gustTimer--;
		if (0 < m_gustTimer) {
			m_vel.m_x = m_vel.m_x + m_gust.m_x;
			m_vel.m_y = m_gust.m_y + m_vel.m_y;
			m_vel.m_z = m_gust.m_z + m_vel.m_z;
		}
	}

	// Keep the drops in the box around the camera and move them.
	sVec3* drop = m_drops;
	for (i = 0; i < m_numDrops; i++, drop++) {
		if (drop->m_x <= hi[0]) {
			if (drop->m_x < lo[0]) {
				drop->m_x = drop->m_x + 20.0f;
			}
		}
		else {
			drop->m_x = drop->m_x - 20.0f;
		}
		if (drop->m_y <= hi[1]) {
			if (drop->m_y < lo[1]) {
				drop->m_y = drop->m_y + 20.0f;
			}
		}
		else {
			drop->m_y = drop->m_y - 20.0f;
		}
		if (drop->m_z <= hi[2]) {
			if (drop->m_z < lo[2]) {
				drop->m_z = drop->m_z + 20.0f;
			}
		}
		else {
			drop->m_z = drop->m_z - 20.0f;
		}
		drop->m_x = drop->m_x + m_vel.m_x;
		drop->m_y = drop->m_y + m_vel.m_y;
		drop->m_z = m_vel.m_z + drop->m_z;
	}

	if (m_owner != 0) {
		cMobileBody* body = m_owner;
		sVec3* camPos = body->GetPos();
		sVec3 delta;
		delta.m_x = camPos->m_x - m_prevPos.m_x;
		delta.m_y = camPos->m_y - m_prevPos.m_y;
		delta.m_z = camPos->m_z - m_prevPos.m_z;

		cMobileBody* body2 = m_owner;
		sVec3* camPos2 = body2->GetPos();
		m_prevPos.m_x = camPos2->m_x;
		m_prevPos.m_y = camPos2->m_y;
		m_prevPos.m_z = camPos2->m_z;
		m_speed = (float) sqrt(delta.FUN_00431ef0(delta));

		cMobileBody* body3 = m_owner;
		sMatrix33 m = *body3->GetMatrix();

		if (m_speed <= 0.005f) {
			if (0.0f <= m.m_m[0][2] * m_vel.m_x + m.m_m[1][2] * m_vel.m_y + m.m_m[2][2] * m_vel.m_z) {
				goto splashes;
			}
			float r = FUN_inline_Rand();
			if (r - 1.0f <= 0.95f) {
				goto splashes;
			}
		}
		else {
			if (delta.m_x * m.m_m[0][2] + delta.m_y * m.m_m[1][2] + delta.m_z * m.m_m[2][2] <= 0.0f) {
				goto splashes;
			}
			float r = FUN_inline_Rand();
			float s = m_speed;
			if (1.0f <= m_speed) {
				s = 1.0f;
			}
			if (r - 1.0f <= 1.0f - s * 0.5f) {
				goto splashes;
			}
		}
		spawn = 1;
	}

splashes:
	for (i = 0; i < 32; i++) {
		sRainSplash* s = &m_splash[i];
		if (s->m_active == 1) {
			int age = s->m_age;
			s->m_age = age + 1;
			if (0x1d < age) {
				float v = (FUN_inline_Rand() - 1.0f) * 8.0f;
				s->m_target = FUN_inline_FloatToInt(v) + 2;
				s->m_age = 0;
			}
			if (s->m_cur < s->m_target) {
				s->m_cur++;
			}
			else if (s->m_target < s->m_cur) {
				s->m_cur--;
			}

			float x = s->m_a->m_desc.m_rect[0].m_x;
			float y = s->m_a->m_desc.m_rect[0].m_y;
			sVec2 move((x - 0.5f) * (m_speed * 0.012f), (y + 1.0f) * (m_speed * 0.005f) + (float) s->m_cur * 0.000125f);
			s->m_a->FUN_004b2f00(&move);
			s->m_b->FUN_004b2f00(&move);

			s->m_life--;
			if (s->m_life < 1) {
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
		((unsigned char*) &color)[0] = alpha;
		((unsigned char*) &color)[1] = alpha;
		((unsigned char*) &color)[2] = alpha;
		((unsigned char*) &color)[3] = alpha;
		s->m_a->FUN_004b3040(&color);
		s->m_b->FUN_004b3040(&color);
	}

	// Thunder.
	m_thunderTimer--;
	if (m_thunderTimer < -0x78 && m_outside == 1) {
		float v = (FUN_inline_Rand() - 1.0f) * (float) (int) g_unk0x579140 * 30.0f;
		m_thunderTimer = FUN_inline_FloatToInt(v);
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

// FUNCTION: LEGORACERS2 0x46cba0
void cRain::VTable0x0c(int p_a)
{
	int i;
	cMobileBody* body = m_owner;
	sMatrix33* matrix = body->GetMatrix();
	float dir[3];
	dir[0] = matrix->m_m[0][2];
	dir[1] = matrix->m_m[1][2];
	dir[2] = matrix->m_m[2][2];
	dir[0] = dir[0] * 10.0f;
	dir[1] = dir[1] * 10.0f;
	dir[2] = dir[2] * 10.0f;

	cMobileBody* body2 = m_owner;
	sVec3* camPos = body2->GetPos();
	sVec3 cpos = *camPos;
	sVec3 ahead;
	ahead.m_x = camPos->m_x + dir[0];
	ahead.m_y = camPos->m_y + dir[1];
	ahead.m_z = camPos->m_z + dir[2];

	sVec3 old = m_pos;
	m_pos = ahead;
	sVec3 moved;
	moved.m_x = old.m_x - ahead.m_x;
	moved.m_y = old.m_y - ahead.m_y;
	moved.m_z = old.m_z - ahead.m_z;
	if (5.0f < (float) sqrt(moved.FUN_00431ef0(moved))) {
		FUN_0046d3c0();
	}

	if (m_intensity <= 0.0f) {
		return;
	}

	sUnk0x4c06d0* material = g_renderer->FUN_004c06d0(m_material);
	float color[4];
	color[0] = 0.75f;
	color[1] = 0.75f;
	color[2] = 1.0f;
	color[3] = 1.0f;

	sQuat identity;
	identity.m_x = 0.0f;
	identity.m_y = 0.0f;
	identity.m_z = 0.0f;
	identity.m_w = 1.0f;
	sVec3 zero = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	g_renderer->VTable0x2c(&identity, &zero);

	sVec3 origin = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	int lightMask = 0;
	g_renderer->VTable0x3c(&origin, 0.0f, 0, &lightMask);

	// Horizontal direction from the point ahead to the camera.
	sVec3 side;
	side.m_x = cpos.m_x - m_pos.m_x;
	side.m_y = 0.0f;
	side.m_z = cpos.m_z - m_pos.m_z;
	if (side.m_z * side.m_z + side.m_x * side.m_x == 0.0f) {
		side.m_x = 1.0f;
		side.m_y = 0.0f;
		side.m_z = 1.0f;
	}
	if (g_unk0x554470->m_unk0x17c->m_active & 0x400) {
		side.m_x = 0.0f;
		side.m_y = -1.0f;
		side.m_z = 0.0f;
	}
	side.FUN_004a4c80();

	float s = m_speed;
	if (0.5f <= m_speed) {
		s = 0.5f;
	}

	float tail[3];
	float len[3];
	len[0] = s * side.m_x;
	len[1] = s * side.m_y;
	len[2] = s * side.m_z;
	tail[0] = m_vel.m_x * 1.5f;
	tail[1] = m_vel.m_y * 1.5f;
	tail[2] = m_vel.m_z * 1.5f;
	sVec3 stretch;
	stretch.m_x = tail[0] + len[0];
	stretch.m_y = tail[1] + len[1];
	stretch.m_z = tail[2] + len[2];
	tail[0] = stretch.m_x * 0.8f;
	tail[1] = stretch.m_y * 0.8f;
	tail[2] = stretch.m_z * 0.8f;

	cVertexBuffer* vb = (cVertexBuffer*) m_lines->m_unk0x0c;
	vb->FUN_004e9d80(1);
	int drawn = 0;
	if (vb->FUN_004e9770(0, 0, 1, 1) == 1) {
		char* out = (char*) vb->VTable0x38(0) + FUN_inline_VertexBufferSlot(vb, 0x3c);
		int stride = vb->VTable0x2c();
		sVec3* drop = m_drops;
		for (i = 0; i < m_numDrops; i++, drop++) {
			float dx = drop->m_x - cpos.m_x;
			float dz = drop->m_z - cpos.m_z;
			float dy = 0.0f;
			if (dx * dx + dz * dz + dy * dy >= 2.25f) {
				sVec3* v0 = (sVec3*) out;
				out += stride;
				v0->m_x = drop->m_x;
				v0->m_y = drop->m_y;
				v0->m_z = drop->m_z;

				sVec3* v1 = (sVec3*) out;
				out += stride;
				v1->m_x = stretch.m_x + drop->m_x;
				v1->m_y = stretch.m_y + drop->m_y;
				v1->m_z = stretch.m_z + drop->m_z;

				if (m_detail) {
					float y2 = tail[1] + drop->m_y;
					float x2 = tail[0] + drop->m_x;
					float z2 = tail[2] + drop->m_z;

					sVec3* v2 = (sVec3*) out;
					out += stride;
					v2->m_x = x2;
					v2->m_y = y2;
					v2->m_z = z2 - 0.015f;

					sVec3* v3 = (sVec3*) out;
					out += stride;
					v3->m_x = x2 - 0.015f;
					v3->m_y = y2;
					v3->m_z = z2;

					sVec3* v4 = (sVec3*) out;
					out += stride;
					v4->m_x = x2;
					v4->m_y = y2;
					v4->m_z = (z2 - 0.015f) + 0.03f;

					sVec3* v5 = (sVec3*) out;
					out += stride;
					v5->m_x = (x2 - 0.015f) + 0.03f;
					v5->m_y = y2;
					v5->m_z = z2;
				}
				else {
					out += stride * 4;
				}
				drawn++;
			}
		}
		vb->FUN_004e9810(1);
	}
	vb->FUN_004e9d80(0);

	m_lines->m_unk0x00 = (short) drawn;
	m_lines->m_unk0x02 = (short) (drawn * 6);
	if (0 < drawn) {
		if (m_lineMode != 0) {
			float f = m_intensity;
			if (m_detail) {
				f = f * 0.125f;
			}
			else {
				f = f * 0.25f;
			}
			float* c = (float*) ((char*) material + 0x30);
			c[0] = f * color[0];
			c[1] = color[1] * f;
			c[2] = color[2] * f;
			c[3] = color[3] * f;
			g_renderer->VTable0x4c(m_lines);
		}

		if (m_detail) {
			m_quads->m_unk0x00 = (short) (drawn * 4);
			m_quads->m_unk0x02 = (short) (drawn * 6);
			float f = m_intensity;
			if (m_lineMode == 0) {
				f = f * 0.25f;
			}
			else {
				f = f * 0.125f;
			}
			float* c = (float*) ((char*) material + 0x30);
			c[0] = f * color[0];
			c[1] = color[1] * f;
			c[2] = color[2] * f;
			c[3] = color[3] * f;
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

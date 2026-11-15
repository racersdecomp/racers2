#include "sunflare.h"

#include "camera.h"
#include "collision.h"
#include "collisionworld.h"
#include "maths.h"
#include "occlusion.h"
#include "model.h"
#include "particlepool.h"
#include "v4renderer.h"

extern float g_unk0x579114; // frame time

// The camera position object at g_unk0x679ef0 + 0x58 (slot 5 returns the position).
class cSunFlareCameraPos {
public:
	virtual void VTable0x00() = 0;
	virtual void VTable0x04() = 0;
	virtual void VTable0x08() = 0;
	virtual void VTable0x0c() = 0;
	virtual void VTable0x10() = 0;
	virtual sVec3* VTable0x14() = 0;
};

// The colours of the 21 flares (static in the init function, with a destructor).
class cSunFlareColors {
public:
	cSunFlareColors()
	{
		m_c[0] = 0xffffff80;
		m_c[1] = 0xffd08040;
		m_c[2] = 0xffa08040;
		m_c[3] = 0;
		m_c[4] = 0xffffffb0;
		m_c[5] = 0xffc08040;
		m_c[6] = 0xff808020;
		m_c[7] = 0xff808020;
		m_c[8] = 0xffc08040;
		m_c[9] = 0xffffffb0;
		m_c[10] = 0;
		m_c[11] = 0xffa08040;
		m_c[12] = 0xffd08040;
		m_c[13] = 0xff808040;
		m_c[14] = 0;
		m_c[15] = 0xff808040;
		m_c[16] = 0xffffffb0;
		m_c[17] = 0xff808040;
		m_c[18] = 0xff808020;
		m_c[19] = 0;
		m_c[20] = 0xff808040;
	}
	~cSunFlareColors() {}

	unsigned int m_c[21];
};

// Static initialisers: 0x46ebb0 (2 pi, from maths.h), 0x46f6d0 (the factory).

// This unit's pi (0x532b54); the copy maths.h makes is only used by its 2 pi initialiser.
// GLOBAL: LEGORACERS2 0x532b54
const float c_sunFlarePi = 3.1415927f;

// Time scale of the fade.

// Size of each flare (screen fraction) and the texture it uses.
// GLOBAL: LEGORACERS2 0x5471a0
const float c_sunFlareSize[21] = {
	0.33333334f, 0.06666667f, 0.055555556f, 0.0f, 0.013333334f, 0.05f, 0.06666667f,
	0.06666667f, 0.05f, 0.013333334f, 0.0f, 0.055555556f, 0.06666667f, 0.04f,
	0.0f, 0.05f, 0.013333334f, 0.04f, 0.025f, 0.0f, 0.013333334f,
};

// GLOBAL: LEGORACERS2 0x5471f4
const int c_sunFlareTexture[21] = {0, 1, 2, 1, 3, 2, 1, 1, 2, 3, 1, 2, 1, 1, 1, 1, 3, 1, 1, 1, 1};

// GLOBAL: LEGORACERS2 0x571c20
cSunFlareFactory g_sunFlareFactory = cSunFlareFactory("cSunFlare");

// GLOBAL: LEGORACERS2 0x547248
cObjectFactory* g_unk0x547248 = &g_sunFlareFactory;

// FUNCTION: LEGORACERS2 0x46ebc0
cSunFlare::cSunFlare(sObjectDesc* p_desc) : cObject(0xd, p_desc, 0)
{
	const sQuat* q = (const sQuat*) &p_desc->m_placement;
	m_rot.m_x = q->m_x;
	m_rot.m_y = q->m_y;
	m_rot.m_z = q->m_z;
	m_rot.m_w = q->m_w;
}

// FUNCTION: LEGORACERS2 0x46ec10
void cSunFlare::FUN_004a2f10()
{
	sOverlaySpriteDesc desc;
	cV4Renderer* renderer = (cV4Renderer*) g_unk0x549dfc;
	int i;

	desc.m_rect[0] = sVec2(0.0f, 0.0f);
	desc.m_rect[1] = sVec2(0.0f, 0.0f);
	desc.m_clip[0] = sVec2(0.0f, 0.0f);
	desc.m_clip[1] = sVec2(1.0f, 1.0f);
	desc.m_color = 0;
	desc.m_texture = -1;
	desc.m_uv[0] = sVec2(0.0f, 0.0f);
	desc.m_uv[1] = sVec2(1.0f, 1.0f);
	desc.m_unk0x40 = 0.0f;
	desc.m_viewport = 0;
	desc.m_layer = 0;

	cObjectList* list = cObjectList::FUN_004a2dd0();

	static cSunFlareColors colors;

	cObject::FUN_004a2f10();

	m_texture[0] = g_renderer->FUN_004c0b70("game data\\common\\effects\\common\\textures\\flares\\big_flare.tga", 0, -1, 1, 1);
	m_texture[1] = g_renderer->FUN_004c0b70("game data\\common\\effects\\common\\textures\\flares\\sml_flare.tga", 0, -1, 1, 1);
	m_texture[2] = g_renderer->FUN_004c0b70("game data\\common\\effects\\common\\textures\\flares\\sml_flare2.tga", 0, -1, 1, 1);
	m_texture[3] = g_renderer->FUN_004c0b70("game data\\common\\effects\\common\\textures\\flares\\sml_flare3.tga", 0, -1, 1, 1);

	for (i = 0; i < 21; i++) {
		m_size[i][0] = c_sunFlareSize[i];
		m_size[i][1] = c_sunFlareSize[i];
		m_color[i] = colors.m_c[i];

		desc.m_rect[0] = sVec2(0.0f, 0.0f);
		desc.m_rect[1] = sVec2(0.0f, 0.0f);
		desc.m_unk0x40 = 0.0f;
		desc.m_color = 0;
		desc.m_mode = 1;
		desc.m_unk0x44 = 4;
		desc.m_texture = m_texture[c_sunFlareTexture[i]];
		desc.m_uv[0] = sVec2(0.0f, 0.0f);
		desc.m_uv[1] = sVec2(1.0f, 1.0f);
		m_sprite[i] = g_overlayManager.FUN_004b33b0(&desc);
		m_sprite[i]->FUN_004b2e20(0);
	}

	desc.m_rect[0] = sVec2(0.0f, 0.0f);
	desc.m_rect[1] = sVec2(1.0f, 1.0f);
	desc.m_uv[0] = sVec2(0.0f, 0.0f);
	desc.m_uv[1] = sVec2(1.0f, 1.0f);
	desc.m_color = 0;
	desc.m_unk0x40 = 0.0f;
	desc.m_mode = 0;
	desc.m_unk0x44 = 2;
	desc.m_texture = -1;
	m_sprite[i] = g_overlayManager.FUN_004b33b0(&desc);
	m_sprite[i]->FUN_004b2e20(0);

	m_maxFade = 1.0f;
	m_fade = 0.0f;
	m_visible = 0;
	m_time = list->FUN_004ab1c0();
}

// FUNCTION: LEGORACERS2 0x46f090
// (the empty destructor of the static colour table)

// FUNCTION: LEGORACERS2 0x46f0a0
int cSunFlare::VTable0x18(float p_time)
{
	float step = (1.0f / (150.0f / g_unk0x579114)) * m_maxFade;

	if (m_visible == 0) {
		if (0.0f < m_fade) {
			m_fade = m_fade - step;
		}
		if (m_fade < 0.0f) {
			m_fade = 0.0f;
			return 0;
		}
	}
	else {
		if (m_fade < m_maxFade) {
			m_fade = step + m_fade;
		}
		if (m_maxFade < m_fade) {
			m_fade = m_maxFade;
		}
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x46f130
void cSunFlare::FUN_004aa790()
{
	cV4Renderer* renderer = (cV4Renderer*) g_unk0x549dfc;

	if (renderer->m_detail >= 5 && renderer->m_detail2 >= 4 && m_time == 1) {
		cUnk0x67bafc* occlusion = g_unk0x67bafc;
		sViewport* viewport = &g_unk0x679ef0->m_viewport;
		float aspect = (float) viewport->m_height / (float) viewport->m_width;
		sVec3 dir;
		float screen[2];
		sMatrix33 matrix;
		sUnk0x4f53e0 hit[2];
		int i;

		dir.m_x = 0.0f;
		dir.m_y = 0.0f;
		dir.m_z = 8192.0f;

		for (i = 0; i < 22; i++) {
			m_sprite[i]->FUN_004b2e20(0);
		}

		renderer->VTable0x34();
		((cV4Renderer*) g_unk0x549dfc)->VTable0x68();
		matrix.FUN_004a4d30(&m_rot);
		dir.FUN_004a4e00(matrix);
		m_visible = 0;

		float depth = ((cV4Renderer*) g_unk0x549dfc)->VTable0x60(&dir, screen);
		if (0.0f < depth) {
			float edgeDist = screen[1];
			if (fabs(screen[1]) < fabs(screen[0])) {
				edgeDist = screen[0];
			}
			edgeDist = fabs(edgeDist);
			float edge = 1.0f - edgeDist * 0.5f;

			if (0.0f < edge) {
				if (((cV4Renderer*) g_unk0x549dfc)->VTable0xac(screen[0], screen[1], &m_visible) == 0) {
					cSunFlareCameraPos* camPos = (cSunFlareCameraPos*) ((char*) g_unk0x679ef0 + 0x58);
					int result = g_unk0x679e34->VTable0x0c(camPos->VTable0x14(), &dir, hit);
					m_visible = (result != 1);
				}
				if (occlusion && occlusion->m_hidden == 1) {
					m_visible = 0;
				}

				if (0.0f < m_fade) {
					edge = edge * m_fade;

					float t = screen[1];
					if (fabs(screen[1]) < fabs(screen[0])) {
						t = screen[0];
					}
					float v;
					if ((1.0f - fabs(t)) * m_fade <= 0.0f) {
						v = 0.0f;
					}
					else {
						t = screen[1];
						if (fabs(screen[1]) < fabs(screen[0])) {
							t = screen[0];
						}
						v = (1.0f - fabs(t)) * m_fade;
					}

					unsigned int g1 = (unsigned char) FUN_inline_FloatToInt(edge * 255.0f);
					unsigned int g2 = (unsigned char) FUN_inline_FloatToInt(v * 255.0f);

					float px = screen[0] * 0.5f;
					float py = screen[1] * -0.5f;
					float dx = (px * 0.0625f) + (px * 0.0625f);
					float dy = (py * 0.0625f) + (py * 0.0625f);
					float pos[42];
					pos[0] = px + 0.5f;
					pos[1] = py + 0.5f;
					for (i = 0; i < 20; i++) {
						pos[2 * i + 2] = pos[2 * i] - dx;
						pos[2 * i + 3] = pos[2 * i + 1] - dy;
					}

					unsigned int g = g1;
					for (i = 0; i < 21; i++) {
						sColorBGRA color = *(sColorBGRA*) &m_color[i];
						float size[2];
						color.FUN_inline_Scale(g);
						size[0] = (m_size[i][0] + m_size[i][0]) * aspect;
						size[1] = m_size[i][1] + m_size[i][1];
						m_sprite[i]->FUN_004b2e40((const sVec2*) &pos[2 * i]);
						m_sprite[i]->FUN_004b2f30((const sVec2*) size);
						m_sprite[i]->FUN_004b3040((const unsigned int*) &color);
						m_sprite[i]->FUN_004b2e20(1);
						g = g2;
					}

					if (0.75f < edge) {
						unsigned int a = (unsigned int) FUN_inline_FloatToInt((edge - 0.75f) * 4.0f * 255.0f) & 0xff;
						sColorBGRA color = *(sColorBGRA*) &m_color[0];
						color.FUN_inline_Scale(a);
						m_sprite[21]->FUN_004b3040((const unsigned int*) &color);
						m_sprite[21]->FUN_004b2e20(1);
					}
				}
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x46f670
void cSunFlare::FUN_004a2fe0()
{
	int i;

	for (i = 0; i < 22; i++) {
		m_sprite[i]->FUN_004b2e00();
	}
	for (i = 3; i >= 0; i--) {
		g_renderer->FUN_004c0ee0(m_texture[i], 1);
	}
	cObject::FUN_004a2fe0();
}

// FUNCTION: LEGORACERS2 0x46f6f0
cObject* cSunFlareFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	return new cSunFlare(p_desc);
}

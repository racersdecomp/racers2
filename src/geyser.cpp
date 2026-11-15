#include "geyser.h"

#include "flare.h" // g_unk0x55449c
#include "dustpuffs.h"
#include "maths.h"
#include "model.h"
#include "random.h"

#include <math.h>

extern float g_unk0x5790d4; // frame time

// Static initialisers: 0x4774e0 (2 pi, from maths.h), 0x477500 (the factory).

// This unit's pi (0x532f64); the copy maths.h makes is only used by its 2 pi initialiser.
// GLOBAL: LEGORACERS2 0x532f64
const float c_geyserPi = 3.1415927f;

// GLOBAL: LEGORACERS2 0x5726a8
cGeyserFactory g_geyserFactory = cGeyserFactory("cGeyser");

// GLOBAL: LEGORACERS2 0x5477e0
cObjectFactory* g_unk0x5477e0 = &g_geyserFactory;

// Counts the updates; selects the texture of a new particle.
// GLOBAL: LEGORACERS2 0x5726c4
int g_geyserTick;

// FUNCTION: LEGORACERS2 0x477520
cObject* cGeyserFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	char* desc = (char*) p_desc;
	g_unk0x55449c->m_unk0x7c->FUN_004780b0((const sVec3*) (desc + 0x34), (const int*) (desc + 0x44), *(float*) (desc + 0x40));
	return (cObject*) 1;
}

// FUNCTION: LEGORACERS2 0x477550
cGeyser::cGeyser() : m_maxAge(4.0f)
{
	for (int i = 0; i < 4; i++) {
		m_tex[i].m_unk0x00 = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4775a0
void cGeyser::VTable0x00()
{
	int tex;

	m_strength = 0.0f;
	m_ramp = 0.0f;

	tex = g_renderer->FUN_004c0b70("game data\\common\\textures\\geyser01.tga", 0, -1, 1, 1);
	m_texture[0] = tex;
	m_tex[0] = sUnk0x67a318Tex(tex, sVec2(0.0f, 1.0f), sVec2(1.0f, 0.0f));

	tex = g_renderer->FUN_004c0b70("game data\\common\\textures\\geyser02.tga", 0, -1, 1, 1);
	m_texture[1] = tex;
	m_tex[1] = sUnk0x67a318Tex(tex, sVec2(0.0f, 1.0f), sVec2(1.0f, 0.0f));

	tex = g_renderer->FUN_004c0b70("game data\\common\\textures\\geyser03.tga", 0, -1, 1, 1);
	m_texture[2] = tex;
	m_tex[2] = sUnk0x67a318Tex(tex, sVec2(0.0f, 1.0f), sVec2(1.0f, 0.0f));

	tex = g_renderer->FUN_004c0b70("game data\\common\\textures\\geyser04.tga", 0, -1, 1, 1);
	m_texture[3] = tex;
	m_tex[3] = sUnk0x67a318Tex(tex, sVec2(0.0f, 1.0f), sVec2(1.0f, 0.0f));

	for (int i = 0; i < 0x80; i++) {
		m_part[i] = 0;
	}
	m_state = 0;
	g_unk0x67a318.FUN_004bd480(this);
}

// FUNCTION: LEGORACERS2 0x4777a0
void cGeyser::VTable0x10()
{
	for (int i = 0; i < 0x80; i++) {
		g_unk0x67a318.FUN_004bd590(m_part[i]);
		m_part[i] = 0;
	}
	g_renderer->FUN_004c0ee0(m_texture[3], 1);
	g_renderer->FUN_004c0ee0(m_texture[2], 1);
	g_renderer->FUN_004c0ee0(m_texture[1], 1);
	g_renderer->FUN_004c0ee0(m_texture[0], 1);
	g_unk0x67a318.FUN_004bd4a0(this);
}

// FUNCTION: LEGORACERS2 0x477830
int cGeyser::VTable0x04()
{
	bool spawned = false;
	float gust = FUN_004b99b0()->m_float1.FUN_0043bcb0() * 0.3f + 0.7f;
	unsigned int rnd;
	sVec3 up;
	int i;

	cRandomInt* ints = &FUN_004b99b0()->m_int1;
	ints->m_seed = ints->m_mul * ints->m_seed + ints->m_add;
	rnd = ints->m_seed;
	up.m_x = 0.0f;
	up.m_z = 0.0f;
	up.m_y = m_strength * m_ramp;

	if (m_part[0] == 0) {
		return 0;
	}

	g_geyserTick++;

	if (m_state == 1) {
		if (m_ramp < 1.0f) {
			m_ramp = m_ramp + 0.01f;
		}
		else {
			m_state = 2;
			m_ramp = 1.0f;
		}
	}
	else if (m_state == 2) {
		m_timer = m_timer - g_unk0x5790d4;
		if ((rnd & 0x7f) > 0x78) {
			if (m_ramp <= gust) {
				gust = m_ramp;
			}
			m_ramp = gust;
		}
		if (m_timer <= 0.0f) {
			m_timer = 30.0f;
			m_timer2 = 10.0f;
			m_state = 3;
		}
		else if (m_ramp < 1.0f) {
			m_ramp = m_ramp + 0.01f;
		}
		else {
			m_state = 2;
			m_ramp = 1.0f;
		}
	}
	else if (m_state == 3) {
		if (m_ramp <= 0.0f) {
			m_state = 0;
			m_ramp = 0.0f;
		}
		else {
			m_ramp = m_ramp - 0.005f;
		}
	}
	else {
		m_timer2 = m_timer2 - g_unk0x5790d4;
		if (m_timer2 <= 0.0f) {
			m_state = 1;
		}
	}

	for (i = 0; i < 0x80; i++) {
		sGeyserParticle* p = (sGeyserParticle*) m_part[i];

		if (p->m_life <= 0.0f) {
			if (!spawned && m_state != 0) {
				sVec3 pos;
				pos.m_x = m_pos.m_x;
				pos.m_y = m_pos.m_y - p->m_sideZ;
				pos.m_z = m_pos.m_z;
				p->m_pos.m_x = pos.m_x;
				p->m_pos.m_y = pos.m_y;
				p->m_pos.m_z = pos.m_z;

				cRandomInt* r = &FUN_004b99b0()->m_int1;
				r->m_seed = r->m_add + r->m_mul * r->m_seed;
				p->m_color = (p->m_baseColor & 0xffffff00) | (unsigned char) ((r->m_seed & 0x7f) + 0x80);

				if ((i & 0xf) == 0) {
					unsigned int color;
					((unsigned char*) &color)[0] = 0x40;
					((unsigned char*) &color)[1] = 0x40;
					((unsigned char*) &color)[2] = 0x40;
					((unsigned char*) &color)[3] = 0;
					float size = FUN_004b99b0()->m_float1.FUN_inline_Next01() * 0.5f + 0.5f;
					g_unk0x55449c->m_unk0x78->FUN_00470ad0(&pos, &color, size + 2.0f, *(int*) &size);
				}

				p->m_vel[0] = up.m_x;
				p->m_vel[1] = up.m_y;
				p->m_vel[2] = up.m_z;
				p->m_tex = m_tex[g_geyserTick & 3];
				p->m_age = 0.0f;
				p->m_life = 0.1f;
				p->m_sideX = FUN_004b99b0()->m_float1.FUN_inline_Next01() * 0.2f - 0.1f;
				spawned = true;
				p->m_sideZ = FUN_004b99b0()->m_float1.FUN_inline_Next01() * 0.2f - 0.1f;
				p->m_ramp = m_ramp;
			}
		}
		else {
			p->m_age = g_unk0x5790d4 + p->m_age;
			if (m_maxAge <= p->m_age) {
				p->m_life = 0.0f;
			}
			else {
				unsigned char* c = (unsigned char*) &p->m_color;
				if (c[2] != 0) {
					c[2]--;
				}
				if (c[1] != 0) {
					c[1]--;
				}
				if (c[0] != 0) {
					c[0]--;
				}

				sVec3 oldPos = p->m_pos;
				p->m_pos.m_x = p->m_pos.m_x + p->m_vel[0];
				p->m_pos.m_y = p->m_pos.m_y + p->m_vel[1];
				p->m_pos.m_z = p->m_pos.m_z + p->m_vel[2];

				sVec3 delta;
				delta.m_x = p->m_pos.m_x - oldPos.m_x;
				delta.m_y = p->m_pos.m_y - oldPos.m_y;
				delta.m_z = p->m_pos.m_z - oldPos.m_z;
				float lenSq = delta.FUN_00431ef0(delta);
				p->m_width = (4.0f - p->m_age) * 0.2857143f;
				p->m_height = (float) sqrt(lenSq) * 3.0f;

				// The wind pushes the velocity.
				cUnk0x47b230* wind = g_unk0x55449c->m_unk0x5c;
				sVec3 oldWind;
				sVec3 newWind;
				oldWind.m_x = wind->m_oldPos.m_x * 30.0f;
				oldWind.m_y = wind->m_oldPos.m_y * 30.0f;
				oldWind.m_z = wind->m_oldPos.m_z * 30.0f;
				newWind.m_x = wind->m_pos.m_x * 30.0f;
				newWind.m_y = wind->m_pos.m_y * 30.0f;
				newWind.m_z = wind->m_pos.m_z * 30.0f;
				p->m_vel[0] = (p->m_vel[0] - oldWind.m_x) + newWind.m_x;
				p->m_vel[1] = (p->m_vel[1] - oldWind.m_y) + newWind.m_y;
				p->m_vel[2] = (p->m_vel[2] - oldWind.m_z) + newWind.m_z;

				if (0.5f < p->m_vel[1]) {
					cRandomInt* r = &FUN_004b99b0()->m_int1;
					r->m_seed = r->m_seed * r->m_mul + r->m_add;
					if ((r->m_seed & 0x7f) > 0x78) {
						unsigned int color;
						((unsigned char*) &color)[0] = 0x40;
						((unsigned char*) &color)[1] = 0x40;
						((unsigned char*) &color)[2] = 0x40;
						((unsigned char*) &color)[3] = 0;
						float size = FUN_004b99b0()->m_float1.FUN_inline_Next01() * 0.5f + 0.5f;
						g_unk0x55449c->m_unk0x78->FUN_00470ad0(&p->m_pos, &color, size + 1.0f, *(int*) &size);
					}
				}

				float limit;
				if (m_state == 3) {
					limit = 1.0f;
				}
				else {
					limit = p->m_ramp;
				}
				if (p->m_vel[1] < limit * 0.8f) {
					if (p->m_life <= 1.0f) {
						p->m_life = p->m_life + 0.05f;
					}
					p->m_vel[0] = p->m_sideX * p->m_life;
					p->m_vel[2] = p->m_sideZ * p->m_life;
				}
				p->m_vel[1] = p->m_vel[1] - 0.0165f;
			}
		}
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x477e70
void cGeyser::FUN_00477e70(const sVec3* p_pos, int p_color, float p_strength)
{
	int i;

	m_pos = *p_pos;
	m_color = p_color;
	m_strength = p_strength;
	m_state = 1;
	m_ramp = 0.0f;
	m_timer = 30.0f;
	m_timer2 = 10.0f;

	for (i = 0; i < 0x80; i++) {
		sGeyserParticle* node = (sGeyserParticle*) g_unk0x67a318.FUN_004bd4f0();
		if (node == 0) {
			FUN_004ab2a0("Not enough Particals to generate the Geyser effect\r\n");
		}
		m_part[i] = (sUnk0x67a318Node*) node;
		node->m_age = 0.0f;
		node->m_life = 0.0f;
		node->m_sideX = 0.0f;
		node->m_sideZ = 0.0f;
		node->m_ramp = 0.0f;
		node->m_unk0x48 = 2;
		node->m_unk0x34 = 5.0f;
		node->m_baseColor = m_color;
	}
}

// FUNCTION: LEGORACERS2 0x477f20
void cGeyser::VTable0x08()
{
	if (m_part[0] != 0) {
		int distance = g_renderer->FUN_004bdf00(&m_pos);
		FUN_inline_EffectView()->m_unk0x7c->VTable0x00(4, 0, this, distance);
	}
}

// FUNCTION: LEGORACERS2 0x477f50
void cGeyser::VTable0x0c(int p_a)
{
	bool first = false;

	if (m_part[0] != 0) {
		FUN_inline_EffectView()->VTable0x124(5);
		for (int i = 0; i < 0x80; i++) {
			sUnk0x67a318Node* node = m_part[i];
			if (node != 0 && ((sGeyserParticle*) node)->m_life > 0.0f) {
				if (first) {
					FUN_inline_EffectView()->VTable0x148(node);
				}
				else {
					FUN_inline_EffectView()->VTable0x14c(node);
					first = true;
				}
			}
		}
		FUN_inline_EffectView()->VTable0x124(6);
	}
}

// FUNCTION: LEGORACERS2 0x477fd0
cUnk0x477fd0::cUnk0x477fd0()
{
	for (int i = 0; i < 8; i++) {
		m_geyser[i] = new cGeyser;
	}
}

// FUNCTION: LEGORACERS2 0x478010
cUnk0x477fd0::~cUnk0x477fd0()
{
	for (int i = 7; i >= 0; i--) {
		delete m_geyser[i];
	}
}

// FUNCTION: LEGORACERS2 0x478030
void cUnk0x477fd0::FUN_00478030()
{
	cGeyser** g = m_geyser;
	m_count = 0;
	for (int i = 0; i < 8; i++) {
		g[i]->VTable0x00();
	}
}

// FUNCTION: LEGORACERS2 0x478050
void cUnk0x477fd0::FUN_00478050()
{
	for (int i = 7; i >= 0; i--) {
		m_geyser[i]->VTable0x10();
	}
}

// FUNCTION: LEGORACERS2 0x478070
int cUnk0x477fd0::FUN_00478070()
{
	for (int i = 0; i < 8; i++) {
		m_geyser[i]->VTable0x04();
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x478090
void cUnk0x477fd0::FUN_00478090()
{
	for (int i = 0; i < 8; i++) {
		m_geyser[i]->VTable0x08();
	}
}

// FUNCTION: LEGORACERS2 0x4780b0
void cUnk0x477fd0::FUN_004780b0(const sVec3* p_pos, const int* p_color, float p_strength)
{
	cGeyser* geyser;

	m_count++;
	geyser = m_geyser[m_count - 1];
	if (m_count == 8) {
		FUN_004ab2a0("Trying to allocate Too many Geysers\r\n");
	}
	geyser->FUN_00477e70(p_pos, *p_color, p_strength);
}

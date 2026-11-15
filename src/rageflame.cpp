#include "rageflame.h"

#include "flare.h"
#include "maths.h"

#include <math.h>

// Compiler-generated: the maths.h 2 pi initialiser (0x475bb0/0x475bc0, g_twoPi at 0x572690) and
// the initialisers of the four globals below (0x475bd0.., 0x475c00.., 0x475c30.., 0x475c60..).

// GLOBAL: LEGORACERS2 0x532f14
const float g_unk0x532f14 = 3.0f;

// GLOBAL: LEGORACERS2 0x532f18
const float g_unk0x532f18 = 3.0f;

// GLOBAL: LEGORACERS2 0x572688
float g_unk0x572688 = g_unk0x532f14 - g_unk0x532f14 * 0.05f;

// GLOBAL: LEGORACERS2 0x57268c
float g_unk0x57268c = g_unk0x532f14 * 0.3f;

// GLOBAL: LEGORACERS2 0x572698
float g_unk0x572698 = 1.0f / g_unk0x532f18;

// GLOBAL: LEGORACERS2 0x572694
float g_unk0x572694 = g_unk0x532f18 * g_unk0x532f18;

// FUNCTION: LEGORACERS2 0x475c90
cRageFlame::cRageFlame() : m_count(0), m_mesh(0)
{
}

// FUNCTION: LEGORACERS2 0x475fe0
void cRageFlame::VTable0x10()
{
	sModelMesh* mesh = m_mesh;
	if (mesh) {
		delete mesh;
		m_mesh = 0;
	}

	for (int i = 7; i >= 0; i--) {
		g_renderer->FUN_004c0ee0(m_textures[i], 1);
	}

	g_renderer->FUN_004c1050(m_material);
}

// FUNCTION: LEGORACERS2 0x476040
void cRageFlame::FUN_00476040()
{
	m_count = 0;
	m_frame = 0;
	int step = FUN_inline_FloatToInt((g_unk0x579114 * 0.0125f) * 65536.0f);
	m_frameEnd = 0x80000;
	m_frameStep = step;
	m_unk0x443c = 0;
}

// FUNCTION: LEGORACERS2 0x4761e0
void cRageFlame::VTable0x08()
{
	if (m_count > 0) {
		cRageRenderer* sub = (cRageRenderer*) g_renderer->m_unk0x7c;
		int mask = ((sub->m_unk0x1c - 1) << sub->m_unk0x14) - 1;
		sub->VTable0x00(4, 0, this, mask);
	}
}

// FUNCTION: LEGORACERS2 0x476090
int cRageFlame::VTable0x04()
{
	float dt = g_unk0x5790d0;
	m_frame += m_frameStep;
	if (m_frame >= m_frameEnd) {
		m_frame -= m_frameEnd;
	}

	int tex = m_textures[m_frame >> 16];
	m_mesh->m_layers.m_layers[0].m_unk0x04.m_unk0x00 = (short) tex;
	int i = 0;
	sRageFlameTrail* trail = m_trails;
	if (m_count > 0) {
		do {
			int n = 0;
			unsigned int alive = 0;
			float* life = &trail->m_points[0].m_life;
			for (; n < trail->m_count; n++) {
				*life = *life - dt;
				if (*(unsigned int*) life & 0x80000000) {
					*(unsigned int*) life = 0;
				}

				unsigned int bits = *(unsigned int*) life;
				life += 8;
				alive |= bits;
			}

			if (alive == 0) {
				if (m_count > 1) {
					int j = 0;
					sRageFlameTrail* last = &m_trails[m_count - 1];
					if (m_count > 0) {
						int* nq = (int*) this + 0x88;
						do {
							int* q = nq - 0x88;
							if ((sRageFlameTrail*) (q + 2) != trail) {
								if ((sRageFlameTrail*) nq[0] == trail) {
									nq[0] = 0;
								} else if ((sRageFlameTrail*) nq[0] == last) {
									nq[0] = (int) trail;
								}

								if ((sRageFlameTrail*) nq[1] == trail) {
									nq[1] = 0;
								} else if ((sRageFlameTrail*) nq[1] == last) {
									nq[1] = (int) trail;
								}
							}

							j++;
							nq += 0x88;
						} while (j < m_count);
					}

					*trail = *last;
				}

				m_count--;
				i--;
				trail--;
			}

			i++;
			trail++;
		} while (i < m_count);
	}

	return 1;
}

// STUB: LEGORACERS2 0x475ce0
void cRageFlame::VTable0x00()
{
}

// STUB: LEGORACERS2 0x476220
void cRageFlame::VTable0x0c(int p_a)
{
}

// FUNCTION: LEGORACERS2 0x476d40
int cRageFlame::FUN_00476d40(sVec3 p_dir)
{
	sVec3* dir = &p_dir;
	float lenSq = dir->m_y * dir->m_y + dir->m_z * dir->m_z + dir->m_x * dir->m_x;
	if (lenSq > 0.0001f) {
		float inv = 1.0f / (float) sqrt(lenSq);
		dir->m_x *= inv;
		dir->m_y *= inv;
		dir->m_z *= inv;
		dir->m_x = dir->m_y;
		*(unsigned int*) &dir->m_x = *(unsigned int*) &dir->m_x & 0x7fffffff;
		if (dir->m_x > 0.75f) {
			return 1;
		}
	}

	return 0;
}

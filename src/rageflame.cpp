#include "rageflame.h"
#include "engineconsts.h"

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
			unsigned int alive = 0;
			int n = 0;
			float* life = &trail->m_points[0].m_life;
			for (; n < trail->m_count; n++) {
				*life = *life - dt;
				if (*(unsigned int*) life & 0x80000000) {
					*(unsigned int*) life = 0;
				}

				alive |= *(unsigned int*) life;
				life += 8;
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

				i--;
				m_count--;
				trail--;
			}

			i++;
			trail++;
		} while (i < m_count);
	}

	return 1;
}

// The unit's own constants (0x532f1c - 0x532f3c, between the two 3.0 values and the vtable).
// GLOBAL: LEGORACERS2 0x532f1c
const float g_flameMergeDistSq = 25.0f;

// GLOBAL: LEGORACERS2 0x532f24
const float g_flameWidthScale = 0.75f;

// GLOBAL: LEGORACERS2 0x532f30
const float g_flameSideScale = 0.4f;

// GLOBAL: LEGORACERS2 0x532f34
const float g_flameUScale = 0.25f;

// GLOBAL: LEGORACERS2 0x532f38
const float g_flameWidthGrow = 0.05f;

// GLOBAL: LEGORACERS2 0x532f3c
const float g_flameFadeStep = 0.2f;

#define FLAME_MIN(x, y) ((x) < (y) ? (x) : (y))
#define FLAME_MAX(x, y) ((x) > (y) ? (x) : (y))

// A colour value of the material description, built as a temporary and copied as one block.
struct sFlameColour : public sMaterialColourValue {
	sFlameColour(float p_r, float p_g, float p_b, float p_a)
	{
		m_r = p_r;
		m_g = p_g;
		m_b = p_b;
		m_a = p_a;
	}
};

// Stores a count or an id into a 16-bit field of a mesh (the value is read as a dword).
inline void FUN_inline_FlameSetShort(short* p_dst, int p_value)
{
	*p_dst = (short) p_value;
}

// Empties the layer list of a mesh.
inline void FUN_inline_FlameResetLayers(sModelMeshLayers* p_layers)
{
	p_layers->m_mask = 0;
	p_layers->m_count = 0;
	p_layers->m_unk0x07 = 1;
}

// Appends a layer, written field by field into its slot.
inline void FUN_inline_FlameAddLayer(sModelMeshLayers* p_layers, int p_id, int p_texture, int p_a, int p_b)
{
	if (p_layers->m_count < 4) {
		sUnk0x08* layer = &p_layers->m_layers[p_layers->m_count++];
		layer->m_unk0x00 = p_id;
		layer->m_unk0x04.m_unk0x00 = (short) p_texture;
		layer->m_unk0x04.m_unk0x02 = (unsigned char) p_a;
		layer->m_unk0x04.m_unk0x03 = (unsigned char) p_b;
		p_layers->m_mask |= 1 << p_id;
	}
}

// Sets a flag bit of a mesh.
// match-only: the original calls the vector constructor iterator for the new mesh's layer array, which
// needs six more inline call sites after the `new` than plain member stores give (nested inline
// share, measured with empty inline calls: 5 more = a loop of direct constructor calls, 6 = the
// iterator). The three count / id stores, the two flag stores and the index pointer go through
// accessor-style helpers; which accessors the original really had is unknown.
inline void FUN_inline_FlameSetFlag(sModelMesh* p_mesh, int p_flag)
{
	p_mesh->m_flags.m_unk0 |= p_flag;
}

// The locked index data of an index buffer.
// match-only: one of the extra inline call sites (see FUN_inline_FlameSetFlag).
inline short* FUN_inline_FlameIndices(cIndexBufferView* p_ib)
{
	return p_ib->m_unk0x10;
}

// Builds the mesh (15 triangle pairs of index data, 48 vertices), the material and the textures.
// FUNCTION: LEGORACERS2 0x475ce0
void cRageFlame::VTable0x00()
{
	int i = 0;
	char name[] = "game data\\common\\textures\\rageflame_01.tga";
	sMaterialInfo material;
	material.m_diffuse = sFlameColour(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_ambient = sFlameColour(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_specular = sFlameColour(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_emissive = sFlameColour(1.0f, 1.0f, 1.0f, 1.0f);
	material.m_power = 0.0f;
	material.m_unk0x44 = 0.0f;
	material.m_unk0x48 = 4;
	m_material = g_renderer->FUN_004c0770(&material, 0);
	for (; i < 8; i++) {
		name[37] = (char) ('1' + i);
		m_textures[i] = g_renderer->FUN_004c0b70(name, 0, -1, 1, 1);
	}

	m_mesh = new sModelMesh;
	FUN_inline_FlameSetShort(&m_mesh->m_unk0x02, 0x30);
	FUN_inline_FlameSetShort(&m_mesh->m_unk0x00, 0x3c);
	FUN_inline_FlameSetShort(&m_mesh->m_unk0x04, m_material);
	FUN_inline_FlameSetFlag(m_mesh, 0x20);
	FUN_inline_FlameSetFlag(m_mesh, 0x40);
	FUN_inline_FlameResetLayers(&m_mesh->m_layers);
	FUN_inline_FlameAddLayer(&m_mesh->m_layers, 0, m_textures[0], 0, 3);

	m_mesh->m_unk0x0c = (cVertexBufferView*) ((cRageRendererView*) g_unk0x549dfc)->VTable0x44(0xd, 0x30, 1, 1);
	m_mesh->m_unk0x10 = ((cRageRendererView*) g_unk0x549dfc)->VTable0x100(0, 0xb4);
	if (m_mesh->m_unk0x10->VTable0x04(0, 0, 1) == 1) {
		short* index = FUN_inline_FlameIndices(m_mesh->m_unk0x10);
		for (i = 0; i < 15; i++) {
			int base = i * 3;
			*index++ = base;
			*index++ = base + 2;
			*index++ = base + 5;
			*index++ = base;
			*index++ = base + 5;
			*index++ = base + 3;
			*index++ = base;
			*index++ = base + 1;
			*index++ = base + 4;
			*index++ = base;
			*index++ = base + 4;
			*index++ = base + 3;
		}

		m_mesh->m_unk0x10->VTable0x08(1, 1);
	}

	((cRageRendererView*) g_unk0x549dfc)->VTable0x48(m_mesh);
	FUN_00476040();
}

// Fills the mesh from the trails: each trail point becomes three vertices (the point and the two
// sides of the flame) with an alpha that fades with the point's life.
// The renderer's light selection for a position: a mask and three more words (the constructor
// marks the mask unset; the original builds it at the top of the function).
struct sRageLights {
	sRageLights() : m_mask(-1), m_unk0x04(0), m_unk0x08(0), m_unk0x0c(0) {}
	int m_mask;
	int m_unk0x04;
	int m_unk0x08;
	int m_unk0x0c;
};

// FUNCTION: LEGORACERS2 0x476220
void cRageFlame::VTable0x0c(int p_a)
{
	cRageVertexBuffer* vb = (cRageVertexBuffer*) m_mesh->m_unk0x0c;
	sRageLights lights;
	float uvA[2];
	float uvB[2];
	uvA[0] = 0.0f;
	uvA[1] = 0.0f;
	uvB[0] = 0.0f;
	uvB[1] = 0.9f;
	int i;
	if (m_unk0x443c == 1) {
		m_unk0x443c = 0;
		sRageFlameTrail* trail = m_trails;
		for (i = 0; i < m_count; i++, trail++) {
			if (trail->m_next == 0) {
				float total = 0.0f;
				for (sRageFlameTrail* t = trail; t; t = t->m_prev) {
					for (int k = t->m_count - 1; k > 0; k--) {
						total = g_flameFadeStep * t->m_points[k].m_dist + total;
					}

					t->m_unk0x210 = total;
				}
			}
		}
	}

	cRageRendererView* renderer = (cRageRendererView*) g_unk0x549dfc;
	{
		sVec3 origin;
		origin.m_x = 0.0f;
		origin.m_y = 0.0f;
		origin.m_z = 0.0f;
		lights.m_mask = 0;
		renderer->VTable0x3c(&origin, 0, 0, &lights.m_mask);
	}
	renderer = (cRageRendererView*) g_unk0x549dfc;
	renderer->VTable0x34();
	sRageFlameTrail* trail = m_trails;
	for (i = 0; i < m_count; i++, trail++) {
		if (trail->m_count < 2) {
			continue;
		}

		if (vb->VTable0x04(0, trail->m_count * 3, 1, 1) != 1) {
			continue;
		}

		float a = trail->m_unk0x20c;
		float b = trail->m_unk0x210;
		float u = trail->m_unk0x208;
		uvB[0] = u;
		uvA[0] = u;
		float size = (float) trail->m_unk0x206 * g_flameWidthScale;
		vb->VTable0x4c(0);
		sRageFlamePoint* point = trail->m_points;
		for (int k = trail->m_count - 1; k >= 0; k--, point++) {
			float fade = 1.0f;
			if (point->m_life < g_unk0x57268c) {
				fade = (1.0f / g_unk0x57268c) * point->m_life;
			}

			float alphaF = fade * FLAME_MIN(FLAME_MIN(a, b), 1.0f);
			float height = FLAME_MIN(FLAME_MIN(a, FLAME_MAX(b, 0.5f)), 1.0f) * size;
			sColorBGRA colour;
			*(unsigned int*) &colour = 0xffffffff;
			unsigned int alpha = FUN_inline_ClampByte(FUN_inline_FloatToInt(alphaF * 255.0f));
			colour.FUN_inline_Scale(alpha);

			sVec3 dir = point->m_dir;
			vb->VTable0x78(&point->m_pos);
			vb->VTable0x88(&colour);
			vb->VTable0x90(0, uvA);
			vb->VTable0x50();

			sVec3 side;
			side.m_x = dir.m_x + point->m_pos.m_x;
			side.m_y = height + point->m_pos.m_y;
			side.m_z = dir.m_z + point->m_pos.m_z;
			vb->VTable0x78(&side);
			vb->VTable0x88(&colour);
			vb->VTable0x90(0, uvB);
			vb->VTable0x50();

			side.m_x = point->m_pos.m_x - dir.m_x;
			side.m_z = point->m_pos.m_z - dir.m_z;
			vb->VTable0x78(&side);
			vb->VTable0x88(&colour);
			vb->VTable0x90(0, uvB);
			vb->VTable0x50();

			float nextDist = *(float*) ((char*) point + 0x2c);
			uvA[0] = g_flameUScale * nextDist + uvA[0];
			uvB[0] = uvA[0];
			if (k > 0) {
				a = g_flameWidthGrow * point[1].m_dist + a;
				b = b - g_flameFadeStep * point[1].m_dist;
			}
		}

		vb->VTable0x08(1);
		m_mesh->m_unk0x02 = (short) (trail->m_count * 3);
		m_mesh->m_unk0x00 = (short) ((trail->m_count + 0x3fff) << 2);
		renderer = (cRageRendererView*) g_unk0x549dfc;
		renderer->VTable0x4c(m_mesh);
	}
}

// Adds a point to the trail of an owner (or starts one): the owner passes its pointer as an id.
// FUNCTION: LEGORACERS2 0x4766c0
void cRageFlame::FUN_004766c0(sVec3* p_pos, sVec3* p_dir, cUnk0x54* p_owner, int p_flag)
{
	int i = 0;
	m_unk0x443c = 1;
	sRageFlameTrail* trail = m_trails;
	sRageFlameTrail* prev = 0;
	if (0 < m_count) {
		do {
			if (trail->m_state == 1 && trail->m_id == (int) p_owner) {
				short count = trail->m_count;
				sVec3 delta = *p_pos;
				delta.m_x -= trail->m_points[count - 1].m_pos.m_x;
				delta.m_y -= trail->m_points[count - 1].m_pos.m_y;
				delta.m_z -= trail->m_points[count - 1].m_pos.m_z;
				if ((delta.m_x * delta.m_x + delta.m_y * delta.m_y + delta.m_z * delta.m_z) <= g_flameMergeDistSq) {
					if (count != 0x10) {
						FUN_00476a90(p_pos, p_dir, p_flag, trail);
						return;
					}

					trail->m_state = 2;
					prev = trail;
					break;
				}

				trail->m_state = 2;
				break;
			}

			i++;
			trail++;
		} while (i < m_count);
	}

	FUN_004767c0(p_pos, p_dir, p_owner, p_flag, prev);
}

// Starts a new trail, continuing prev if there is one.
// FUNCTION: LEGORACERS2 0x4767c0
void cRageFlame::FUN_004767c0(sVec3* p_pos, sVec3* p_dir, cUnk0x54* p_owner, int p_flag, sRageFlameTrail* p_prev)
{
	if (m_count == 0x20) {
		return;
	}

	sRageFlameTrail* trail = &m_trails[m_count];
	m_count++;
	trail->m_state = 1;
	trail->m_unk0x206 = (p_flag != 1) + 1;
	trail->m_id = (int) p_owner;
	trail->m_unk0x208 = 0.0f;
	trail->m_unk0x20c = 0.0f;
	trail->m_unk0x210 = 0.0f;
	trail->m_prev = p_prev;
	trail->m_next = 0;
	sRageFlamePoint* point = trail->m_points;
	if (p_prev) {
		point = &trail->m_points[1];
		trail->m_unk0x208 = p_prev->m_unk0x208;
		trail->m_unk0x20c = p_prev->m_unk0x20c;
		p_prev->m_next = trail;
		int k = 1;
		if (1 < p_prev->m_count) {
			float* dist = &p_prev->m_points[1].m_dist;
			do {
				k++;
				dist += 8;
				trail->m_unk0x208 = g_flameUScale * dist[-8] + trail->m_unk0x208;
				trail->m_unk0x20c = g_flameWidthGrow * dist[-8] + trail->m_unk0x20c;
			} while (k < p_prev->m_count);
		}

		trail->m_unk0x208 = (float) fmod(trail->m_unk0x208, 1.0);
	}

	point->m_pos = *p_pos;
	point->m_life = g_unk0x532f14;
	if (p_flag != 0) {
		point->m_life = point->m_life * 0.5f;
	}

	if (p_prev) {
		trail->m_count = 2;
		sRageFlamePoint* last = &p_prev->m_points[p_prev->m_count - 1];
		trail->m_points[0] = *last;
		sVec3 delta;
		delta.m_x = p_pos->m_x - last->m_pos.m_x;
		delta.m_y = p_pos->m_y - last->m_pos.m_y;
		delta.m_z = p_pos->m_z - last->m_pos.m_z;
		if (FUN_00476d40(delta) == 1) {
			m_count--;
			return;
		}

		float len = (float) sqrt(delta.m_y * delta.m_y + delta.m_z * delta.m_z + delta.m_x * delta.m_x);
		if (g_unk0x532f18 < len) {
			float s = g_unk0x532f18 / len;
			delta.m_x = delta.m_x * s;
			delta.m_y = delta.m_y * s;
			delta.m_z = s * delta.m_z;
			point->m_pos.m_x = delta.m_x + last->m_pos.m_x;
			point->m_pos.m_y = delta.m_y + last->m_pos.m_y;
			point->m_pos.m_z = delta.m_z + last->m_pos.m_z;
			point->m_dist = g_unk0x532f18;
			FUN_00476dd0(p_dir, trail);
			FUN_004766c0(p_pos, p_dir, p_owner, p_flag);
			return;
		}

		point->m_dist = len;
		FUN_00476dd0(p_dir, trail);
		return;
	}

	trail->m_count = 1;
	point->m_dist = 0.0f;
}

// Appends a point to an existing trail, or replaces its last one when it is close.
// FUNCTION: LEGORACERS2 0x476a90
void cRageFlame::FUN_00476a90(sVec3* p_pos, sVec3* p_dir, int p_flag, sRageFlameTrail* p_trail)
{
	short count = p_trail->m_count;
	sRageFlamePoint* second = &p_trail->m_points[count - 2];
	if (count > 1) {
		sVec3 delta;
		delta.m_x = p_pos->m_x - second->m_pos.m_x;
		delta.m_y = p_pos->m_y - second->m_pos.m_y;
		delta.m_z = p_pos->m_z - second->m_pos.m_z;
		float len = (float) sqrt(delta.m_y * delta.m_y + delta.m_z * delta.m_z + delta.m_x * delta.m_x);
		if (0.01f < len && len < g_unk0x532f18) {
			sRageFlamePoint* last = second + 1;
			if (FUN_00476d40(delta) != 0) {
				return;
			}

			last->m_pos = *p_pos;
			last->m_dist = len;
			last->m_life = g_unk0x532f14;
			if (p_flag != 0) {
				last->m_life = last->m_life * 0.5f;
			}

			FUN_00476dd0(p_dir, p_trail);
			return;
		}
	}

	sRageFlamePoint* next = &p_trail->m_points[count];
	sVec3 delta;
	delta.m_x = p_pos->m_x - next[-1].m_pos.m_x;
	delta.m_y = p_pos->m_y - next[-1].m_pos.m_y;
	delta.m_z = p_pos->m_z - next[-1].m_pos.m_z;
	if (FUN_00476d40(delta) == 1) {
		return;
	}

	next->m_pos = *p_pos;
	next->m_life = g_unk0x532f14;
	if (p_flag != 0) {
		next->m_life = next->m_life * 0.5f;
	}

	float len = (float) sqrt(delta.m_y * delta.m_y + delta.m_z * delta.m_z + delta.m_x * delta.m_x);
	if (len >= 0.01f) {
		p_trail->m_count++;
		if (g_unk0x532f18 < len) {
			float s = g_unk0x532f18 / len;
			delta.m_x = delta.m_x * s;
			delta.m_y = delta.m_y * s;
			delta.m_z = s * delta.m_z;
			next->m_pos.m_x = delta.m_x + next[-1].m_pos.m_x;
			next->m_pos.m_y = delta.m_y + next[-1].m_pos.m_y;
			next->m_pos.m_z = delta.m_z + next[-1].m_pos.m_z;
			next->m_dist = g_unk0x532f18;
			FUN_00476dd0(p_dir, p_trail);
			FUN_004766c0(p_pos, p_dir, (cUnk0x54*) p_trail->m_id, p_flag);
			return;
		}

		next->m_dist = len;
		FUN_00476dd0(p_dir, p_trail);
	}
}

// Sets the sideways vector of a trail's last point: the direction from the previous point turned
// a quarter turn in the ground plane and scaled by its own length times 0.4.
// FUNCTION: LEGORACERS2 0x476dd0
void cRageFlame::FUN_00476dd0(sVec3* p_dir, sRageFlameTrail* p_trail)
{
	sRageFlamePoint* point = &p_trail->m_points[p_trail->m_count - 1];
	sVec3 delta;
	delta.m_x = point->m_pos.m_x - point[-1].m_pos.m_x;
	delta.m_y = point->m_pos.m_y - point[-1].m_pos.m_y;
	delta.m_z = point->m_pos.m_z - point[-1].m_pos.m_z;
	if (point->m_dist > 0.01f) {
		float inv = 1.0f / point->m_dist;
		delta.m_x = delta.m_x * inv;
		delta.m_y = delta.m_y * inv;
		delta.m_z = delta.m_z * inv;
		point->m_dir.m_y = 0.0f;
		point->m_dir.m_z = delta.m_x - g_unk0x52f2f0;
		point->m_dir.m_x = g_unk0x52f2f0 - delta.m_z;
		point->m_dir.m_y = 0.0f;
		float scale = (float) sqrt(point->m_dir.m_z * point->m_dir.m_z + point->m_dir.m_y * point->m_dir.m_y + point->m_dir.m_x * point->m_dir.m_x) * g_flameSideScale;
		point->m_dir.m_x = scale * point->m_dir.m_x;
		point->m_dir.m_y = scale * point->m_dir.m_y;
		point->m_dir.m_z = scale * point->m_dir.m_z;
		if (p_trail->m_count == 2) {
			point[-1].m_dir = point->m_dir;
		}
	}
	else {
		point->m_dir.m_x = 0.0f;
		point->m_dir.m_y = 0.0f;
		point->m_dir.m_z = 0.0f;
	}
}

// FUNCTION: LEGORACERS2 0x476d40
int cRageFlame::FUN_00476d40(sVec3 p_dir)
{
	float lenSq = p_dir.m_x * p_dir.m_x + (p_dir.m_z * p_dir.m_z + p_dir.m_y * p_dir.m_y);
	if (lenSq > 0.0001f) {
		float inv = 1.0f / (float) sqrt(lenSq);
		p_dir.m_x *= inv;
		p_dir.m_y *= inv;
		p_dir.m_z *= inv;
		if (FUN_inline_Abs(p_dir.m_y) > 0.75f) {
			return 1;
		}
	}

	return 0;
}

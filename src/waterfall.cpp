#include "maths.h"
#include "waterfall.h"

#include "camera.h"
#include "memmanager.h"
#include "texture.h"
#include "watersheet.h"

#include <math.h>

// Compilation unit 0x4ce3a0 - 0x4d0b40. 0x4ce3a0 (jmp thunk) / 0x4ce3b0: compiler-generated dynamic
// initialiser of this unit's copy of g_twoPi, from maths.h (0x67b6f4). Not annotated.
// 0x4cfe00 (jmp thunk) / 0x4cfe10 is the static initialiser of g_waterFallFactory and 0x4d0ae0 /
// 0x4d0af0 that of g_steamPointFactory.

// The shared sine table the original builds on first use (g_sineTable 0x578cc0, guard 0x5790c0; maths.cpp).

inline float* FUN_inline_SineTable()
{
	if (!g_sineTableReady) {
		FUN_004a5e10(g_sineTable, 0x100);
		g_sineTableReady = 1;
	}

	return g_sineTable;
}

// FUNCTION: LEGORACERS2 0x4ce3c0
cWaterFall::cWaterFall(sObjectDesc* p_desc) : cObject(9, p_desc, 0)
{
	m_desc = *(sWaterFallDesc*) p_desc;
	m_target = 0;
	m_target2 = 0;
	m_scrollU = 0.0f;
	m_scrollV = 0.0f;
	m_color.m_r = m_desc.m_color[0];
	m_color.m_g = m_desc.m_color[1];
	m_color.m_b = m_desc.m_color[2];
	m_color.m_a = m_desc.m_color[3];
	m_centre.m_x = 0.0f;
	m_centre.m_y = 0.0f;
	m_centre.m_z = 0.0f;
	m_radius = 0.0f;
	m_numSplash = 0;
	m_numDrops = 0;
	m_numSpray = 0;
	m_numPoints = 0;
	m_color.m_a = 0xff;
}

// FUNCTION: LEGORACERS2 0x4ce500
void cWaterFall::FUN_004a2f10()
{
	cObject::FUN_004a2f10();
	m_texSmoke = FUN_inline_EffectView()->FUN_004c0b70("game data\\common\\effects\\common\\textures\\smoke1.tga", 0, -1, 1, 1);
	m_texDrop = FUN_inline_EffectView()->FUN_004c0b70(
		"game data\\common\\effects\\common\\textures\\waterfall_effects\\water_droplet.tga", 0, -1, 1, 1
	);

	int i;
	for (i = 0; i < 0x20; i++) {
		m_spray[i] = 0;
	}

	for (i = 0; i < 0x20; i++) {
		m_drops[i] = 0;
	}

	for (i = 0; i < 0x40; i++) {
		m_splash[i] = 0;
	}

	if (m_desc.m_source.m_name[0] != '\0') {
		m_target = FUN_004a37f0(&m_desc.m_source, 1, 0);
	}
	else {
		m_target = 0;
	}

	if (m_desc.m_second.m_name[0] != '\0') {
		m_target2 = FUN_004a37f0(&m_desc.m_second, 1, 0);
	}
	else {
		m_target2 = 0;
	}

	FUN_004ce7a0(m_desc.m_mode);
	m_unk0x4d8 = FUN_0049a760()->VTable0x14();
}

// FUNCTION: LEGORACERS2 0x4ce5f0
void cWaterFall::FUN_004a2fe0()
{
	FUN_004ce640();
	m_numSplash = 0;
	m_numDrops = 0;
	m_numSpray = 0;
	FUN_inline_EffectView()->FUN_004c0ee0(m_texDrop, 1);
	FUN_inline_EffectView()->FUN_004c0ee0(m_texSmoke, 1);
	cObject::FUN_004a2fe0();
}

// Frees every particle.
// FUNCTION: LEGORACERS2 0x4ce640
void cWaterFall::FUN_004ce640()
{
	sUnk0x67a318Node** p = m_spray;
	int n = 0x20;
	do {
		g_unk0x67a318.FUN_004bd590(*p);
		*p = 0;
		p++;
		n--;
	} while (n != 0);

	p = m_drops;
	n = 0x20;
	do {
		g_unk0x67a318.FUN_004bd590(*p);
		*p = 0;
		p++;
		n--;
	} while (n != 0);

	p = m_splash;
	n = 0x40;
	do {
		g_unk0x67a318.FUN_004bd590(*p);
		*p = 0;
		p++;
		n--;
	} while (n != 0);
}

// FUNCTION: LEGORACERS2 0x4ce6c0
int cWaterFall::VTable0x18(float p_time)
{
	cObject* oldTarget = m_target;
	if (!oldTarget || m_unk0x4d8 != 0) {
		if (m_desc.m_source.m_name[0] != '\0') {
			m_target = FUN_004a37f0(&m_desc.m_source, 1, 0);
		}
		else {
			m_target = 0;
		}
	}

	if (!m_target2 || m_unk0x4d8 != 0) {
		if (m_desc.m_second.m_name[0] != '\0') {
			m_target2 = FUN_004a37f0(&m_desc.m_second, 1, 0);
		}
		else {
			m_target2 = 0;
		}
	}

	if (oldTarget != m_target) {
		FUN_004ce640();
		FUN_004ce7a0(m_desc.m_mode);
	}

	if (m_target) {
		FUN_004cef80();
		FUN_004cf740();
		FUN_004cf2b0();
		FUN_004cfb80();
		FUN_004cf900();
	}

	return 0;
}

// Reads the vertices of the model of the target: the lowest ones form the top edge of the fall,
// they are sorted into a path (greedy nearest neighbour) and the length, the bounding sphere and
// the particle counts are derived from it.
// FUNCTION: LEGORACERS2 0x4ce7a0
void cWaterFall::FUN_004ce7a0(int p_unused)
{
	if (m_target) {
		cUnk0x48* instance = m_target->m_unk0x48;
		cModel* model = instance->m_unk0x08;
		if (!model) {
			m_target = 0;
			return;
		}

		int bestIndex = 0;
		cWaterFallVertices* vertices = (cWaterFallVertices*) model->m_groups->m_meshes->m_unk0x0c;
		sMatrix33 matrix;
		matrix.FUN_004a4d30(&instance->m_rot);
		float bestLength = 0.0f;
		sVec3 offset = instance->m_pos;
		int count = vertices->VTable0x30();
		m_numPoints = 0;
		m_minY = 2147483648.0f;

		int g;
		int m;
		for (g = 0; g < model->m_numGroups; g++) {
			sModelGroup* group = &model->m_groups[g];
			for (m = 0; m < group->m_numMeshes; m++) {
				*(unsigned char*) &group->m_meshes[m].m_unk0x06 |= 0x20;
			}
		}

		if (vertices->VTable0x04(0, 0, 1, 0) == 1) {
			int i;
			for (i = 0; i < count; i++) {
				float* v = vertices->VTable0x54(i);
				if (v[1] < m_minY) {
					m_minY = v[1];
				}
			}

			for (i = 0; i < count; i++) {
				if (m_numPoints < 0x10) {
					float* v = vertices->VTable0x54(i);
					if (FUN_inline_Abs(m_minY - v[1]) < 0.05f) {
						int j = 0;
						if (0 < m_numPoints) {
							for (; j < m_numPoints; j++) {
								float* w = vertices->VTable0x54(i);
								if (FUN_inline_Abs(w[0] - m_points[j].m_pos.m_x) <= 0.0001f &&
									FUN_inline_Abs(w[1] - m_points[j].m_pos.m_y) <= 0.0001f &&
									FUN_inline_Abs(w[2] - m_points[j].m_pos.m_z) <= 0.0001f) {
									break;
								}
							}
						}

						if (j == m_numPoints) {
							float* pos = vertices->VTable0x54(i);
							sWaterFallPoint* point = &m_points[m_numPoints];
							point->m_pos.m_x = pos[0];
							point->m_pos.m_y = pos[1];
							point->m_pos.m_z = pos[2];
							float* normal = vertices->VTable0x5c(i);
							sVec3 dir;
							dir.m_x = normal[0];
							dir.m_z = normal[2];
							dir.m_y = 0.0f;
							if (dir.m_z * dir.m_z + dir.m_x * dir.m_x <= 0.01f) {
								dir.m_x = 0.0f;
								dir.m_y = 1.0f;
								dir.m_z = 0.0f;
							}
							else {
								dir.FUN_004a4c80();
							}

							point->m_dir = dir;
							m_numPoints++;
						}
					}
				}
			}

			// The point farthest from the origin goes first.
			for (i = 0; i < m_numPoints; i++) {
				sVec3* p = &m_points[i].m_pos;
				float d = p->m_y * p->m_y + p->m_z * p->m_z + p->m_x * p->m_x;
				if (bestLength < d) {
					bestLength = d;
					bestIndex = i;
				}
			}

			sWaterFallPoint temp = m_points[0];
			m_points[0] = m_points[bestIndex];
			m_points[bestIndex] = temp;

			// Then every point is followed by the nearest of the remaining ones.
			for (i = 1; i < m_numPoints - 1; i++) {
				bestIndex = 0;
				bestLength = 2147483648.0f;
				for (int j = i; j < m_numPoints; j++) {
					sVec3* prev = &m_points[i - 1].m_pos;
					sVec3* cur = &m_points[j].m_pos;
					float dx = prev->m_x - cur->m_x;
					float dy = prev->m_y - cur->m_y;
					float dz = prev->m_z - cur->m_z;
					float d = dz * dz + dy * dy + dx * dx;
					if (d < bestLength) {
						bestLength = d;
						bestIndex = j;
					}
				}

				temp = m_points[i];
				m_points[i] = m_points[bestIndex];
				m_points[bestIndex] = temp;
			}

			m_length = 0.0f;
			float minX = 2147483648.0f;
			float minY = 2147483648.0f;
			float minZ = 2147483648.0f;
			float maxX = -2147483648.0f;
			float maxY = -2147483648.0f;
			float maxZ = -2147483648.0f;
			for (i = 0; i < m_numPoints; i++) {
				sWaterFallPoint* point = &m_points[i];
				point->m_pos.FUN_004a4e00(matrix);
				point->m_dir.FUN_004a4e00(matrix);
				point->m_pos.m_x = offset.m_x + point->m_pos.m_x;
				point->m_pos.m_y = offset.m_y + point->m_pos.m_y;
				point->m_pos.m_z = offset.m_z + point->m_pos.m_z;
				point->m_dist = 0.0f;
				if (0 < i) {
					float dx = point->m_pos.m_x - point[-1].m_pos.m_x;
					float dy = point->m_pos.m_y - point[-1].m_pos.m_y;
					float dz = point->m_pos.m_z - point[-1].m_pos.m_z;
					float len = sqrt(dx * dx + dy * dy + dz * dz);
					point->m_dist = len;
					m_length = len + m_length;
				}

				if (point->m_pos.m_x < minX) {
					minX = point->m_pos.m_x;
				}
				if (point->m_pos.m_y < minY) {
					minY = point->m_pos.m_y;
				}
				if (point->m_pos.m_z < minZ) {
					minZ = point->m_pos.m_z;
				}
				if (maxX < point->m_pos.m_x) {
					maxX = point->m_pos.m_x;
				}
				if (maxY < point->m_pos.m_y) {
					maxY = point->m_pos.m_y;
				}
				if (maxZ < point->m_pos.m_z) {
					maxZ = point->m_pos.m_z;
				}
			}

			m_length = m_length * 0.999f;
			maxX = (maxX - minX) * 0.5f;
			maxY = (maxY - minY) * 0.5f;
			maxZ = (maxZ - minZ) * 0.5f;
			float hx = maxX + 2.0f;
			float hy = maxY + 4.0f;
			float hz = maxZ + 2.0f;
			m_centre.m_x = minX;
			m_centre.m_y = minY;
			m_centre.m_z = minZ;
			m_radius = sqrt(hy * hy + hz * hz + hx * hx);
			m_centre.m_x = maxX + m_centre.m_x;
			m_centre.m_y = maxY + m_centre.m_y;
			m_centre.m_z = maxZ + m_centre.m_z;
			vertices->VTable0x08(0);
		}

		float length;
		if (50.0f <= m_length || 10.0f < m_length) {
			if (50.0f <= m_length) {
				length = 50.0f;
			}
			else {
				length = m_length;
			}
		}
		else {
			length = 10.0f;
		}

		float intensity;
		if (1.0f <= m_desc.m_intensity || 0.0f < m_desc.m_intensity) {
			if (1.0f <= m_desc.m_intensity) {
				intensity = 1.0f;
			}
			else {
				intensity = m_desc.m_intensity;
			}
		}
		else {
			intensity = 0.0f;
		}

		length = intensity * length * 0.02f;
		float spray = length * 32.0f;
		m_numSpray = FUN_inline_FloatToInt(spray) & 0xfffffffe;
		length = length * 64.0f;
		m_numDrops = FUN_inline_FloatToInt(spray);
		m_numSplash = FUN_inline_FloatToInt(length);
	}
}

// Scrolls the texture coordinates of the model of the target.
// FUNCTION: LEGORACERS2 0x4cef80
void cWaterFall::FUN_004cef80()
{
	int i = 0;
	sModelGroup* group = m_target->m_unk0x48->m_unk0x08->m_groups;
	int numGroups = m_target->m_unk0x48->m_unk0x08->m_numGroups;
	sModelMesh* meshes;
	if (0 < numGroups) {
		sModelGroup* g = group;
		for (; i < numGroups; i++, g++) {
			if (g->m_unk0x00 == 1) {
				group = &group[i];
				if (group) {
					meshes = group->m_meshes;
					goto found;
				}

				break;
			}
		}
	}

	meshes = 0;
found:
	cWaterFallVertices* vertices = (cWaterFallVertices*) meshes->m_unk0x0c;
	float u;
	float v;
	int offset;
	switch (m_desc.m_mode) {
	case 0:
		u = m_desc.m_scroll[0];
		v = m_desc.m_scroll[1];
		offset = vertices->VTable0x48();
		break;
	case 1:
		u = m_desc.m_scroll[0];
		v = m_desc.m_scroll[1];
		offset = vertices->VTable0x48() + 4;
		break;
	case 2:
		u = -m_desc.m_scroll[0];
		v = -m_desc.m_scroll[1];
		offset = vertices->VTable0x48();
		break;
	case 3:
		u = -m_desc.m_scroll[0];
		v = -m_desc.m_scroll[1];
		offset = vertices->VTable0x48() + 4;
		break;
	}

	float limit = 8.0f;
	float sum = u + m_scrollU;
	m_scrollU = sum;
	if (limit < FUN_inline_Abs(sum)) {
		if (sum < 0.0f) {
			limit = -8.0f;
		}

		m_scrollU = sum - limit;
		u = u - limit;
	}

	limit = 8.0f;
	sum = v + m_scrollV;
	m_scrollV = sum;
	if (limit < FUN_inline_Abs(sum)) {
		if (sum < 0.0f) {
			limit = -8.0f;
		}

		m_scrollV = sum - limit;
		v = v - limit;
	}

	if (vertices->VTable0x04(0, 0, 1, 0) == 1) {
		float* data = (float*) (vertices->VTable0x38(0) + offset);
		int stride = vertices->VTable0x2c();
		if (vertices->VTable0x34() > 1) {
			int n = vertices->VTable0x30();
			if (0 < n) {
				do {
					data[0] = data[0] + u;
					data[2] = data[2] + v;
					data = (float*) ((char*) data + stride);
					n--;
				} while (n != 0);
			}

			vertices->VTable0x08(1);
			return;
		}

		int n = vertices->VTable0x30();
		if (0 < n) {
			do {
				data[0] = data[0] + u;
				data = (float*) ((char*) data + stride);
				n--;
			} while (n != 0);
		}

		vertices->VTable0x08(1);
	}
}

// Finds the segment of the path at the given distance from its start and the fraction along it.
// FUNCTION: LEGORACERS2 0x4cf1f0
void cWaterFall::FUN_004cf1f0(float p_distance, int* p_segment, float* p_fraction)
{
	if (p_distance < 0.0f) {
		p_distance = 0.0f;
	}

	if (m_length < p_distance) {
		p_distance = m_length;
	}

	int i = 1;
	if (1 < m_numPoints) {
		float acc = 0.0f;
		do {
			acc = acc + m_points[i].m_dist;
			if (p_distance <= acc) {
				*p_segment = i - 1;
				float start = acc - m_points[i].m_dist;
				*p_fraction = (p_distance - start) / (acc - start);
				return;
			}

			i++;
		} while (i < m_numPoints);
	}

	*p_segment = 0;
	*p_fraction = 0.0f;
}

// Creates the particles that are missing: spray and droplets along the top edge of the fall.
// FUNCTION: LEGORACERS2 0x4cf2b0
void cWaterFall::FUN_004cf2b0()
{
	sUnk0x67a318Node** slot = m_spray;
	float position = 0.0f;
	unsigned int i = 0;
	float step = m_length / (float) (m_numSpray >> 1);
	if (0 < m_numSpray) {
		do {
			sUnk0x67a318Node** current = slot;
			if (*slot == 0) {
				sUnk0x67a318Node* node = g_unk0x67a318.FUN_004bd4f0();
				*current = node;
				if (node) {
					int segment;
					float fraction;
					FUN_004cf1f0(position, &segment, &fraction);
					sWaterFallPoint* a = &m_points[segment];
					sWaterFallPoint* b = a + 1;
					node->m_unk0x20 = sUnk0x67a318Tex(m_texSmoke, sVec2(0.0f, 0.0f), sVec2(1.0f, 1.0f));
					float x = (b->m_pos.m_x - a->m_pos.m_x) * fraction + a->m_pos.m_x;
					float y = (b->m_pos.m_y - a->m_pos.m_y) * fraction + a->m_pos.m_y;
					float z = (b->m_pos.m_z - a->m_pos.m_z) * fraction;
					z = z + a->m_pos.m_z;
					node->m_unk0x10.m_x = x;
					node->m_unk0x10.m_y = y;
					node->m_unk0x10.m_z = z;
					sColorBGRA none;
					none.m_b = 0;
					none.m_g = 0;
					none.m_r = 0;
					none.m_a = 0;
					node->FUN_0048b0c0(none);
					node->m_unk0x4c = 0;
					float rate = (1000.0f / g_unk0x579114) * 0.001f;
					float random = FUN_004b99b0()->m_float1.FUN_0043bcb0();
					rate = (random * rate * 0.5f + rate) * 65536.0f;
					*(int*) &node->m_unk0x50 = FUN_inline_FloatToInt(rate);
					float rise;
					if ((i & 1) == 0) {
						rise = 0.0f;
					}
					else {
						random = FUN_004b99b0()->m_float1.FUN_0043bcb0();
						rise = (random + random + 1.0f) * 0.04f;
					}

					*(float*) &node->m_unk0x54 = rise;
					*(float*) &node->m_unk0x54 = rise * m_desc.m_scale;
					current = slot;
				}
			}

			if ((i & 1) != 0) {
				position = step + position;
			}

			i++;
			slot = current + 1;
		} while ((int) i < m_numSpray);
	}

	int numDrops = m_numDrops;
	slot = m_drops;
	position = 0.0f;
	i = 0;
	step = m_length / (float) numDrops;
	if (0 < numDrops) {
		do {
			sUnk0x67a318Node** current = slot;
			if (*slot == 0) {
				sUnk0x67a318Node* node = g_unk0x67a318.FUN_004bd4f0();
				*current = node;
				if (node) {
					int segment;
					float fraction;
					FUN_004cf1f0(position, &segment, &fraction);
					sWaterFallPoint* a = &m_points[segment];
					sWaterFallPoint* b = a + 1;
					node->m_unk0x20 = sUnk0x67a318Tex(m_texSmoke, sVec2(0.0f, 0.0f), sVec2(1.0f, 1.0f));
					float x = (b->m_pos.m_x - a->m_pos.m_x) * fraction + a->m_pos.m_x;
					float y = (b->m_pos.m_y - a->m_pos.m_y) * fraction + a->m_pos.m_y;
					float z = (b->m_pos.m_z - a->m_pos.m_z) * fraction;
					z = z + a->m_pos.m_z;
					node->m_unk0x10.m_x = x;
					node->m_unk0x10.m_y = y;
					node->m_unk0x10.m_z = z;
					node->m_unk0x1c = *(unsigned int*) &m_color;
					cRandomFloat* rng = &FUN_004b99b0()->m_float1;
					float value = (rng->FUN_inline_Next() - 1.0f) * 65536.0f;
					*(int*) &node->m_unk0x4c = FUN_inline_FloatToInt(value);
					float rate = (1000.0f / g_unk0x579114) * 0.0025f;
					rng = &FUN_004b99b0()->m_float1;
					value = ((rng->FUN_inline_Next() - 1.0f) * rate + rate) * 65536.0f * (256.0f / (g_pi + g_pi));
					*(int*) &node->m_unk0x50 = FUN_inline_FloatToInt(value);
					rng = &FUN_004b99b0()->m_float1;
					float r2 = rng->FUN_inline_Next();
					*(float*) &node->m_unk0x54 = (r2 - 1.0f) + (r2 - 1.0f) + 3.5f;
					current = slot;
				}
			}

			position = step + position;
			i++;
			slot = current + 1;
		} while ((int) i < m_numDrops);
	}
}

// Ages the spray and droplets: fades and grows them, lifts the spray.
// FUNCTION: LEGORACERS2 0x4cf740
void cWaterFall::FUN_004cf740()
{
	int i = 0;
	sUnk0x67a318Node** slot = m_spray;
	if (0 < m_numSpray) {
		do {
			sUnk0x67a318Node* node = *slot;
			if (node) {
				int age = node->m_unk0x4c + *(int*) &node->m_unk0x50;
				node->m_unk0x4c = age;
				sColorBGRA color = m_color;
				if (age < 0x8000) {
					color.FUN_inline_Scale((age * 0x1fe) >> 16);
				}
				else if (0x17fff < age) {
					if (0x27fff < age) {
						g_unk0x67a318.FUN_004bd590(node);
						*slot = 0;
						goto next;
					}

					color.FUN_inline_Scale(((0x28000 - age) * 0xff) >> 16);
				}

				node->m_unk0x1c = *(unsigned int*) &color;
				float size = (float) (((age >> 1) + 0x10000) * 3) * 1.52587890625e-05f * m_desc.m_scale;
				node->m_unk0x38 = size;
				node->m_unk0x3c = size;
				node->m_unk0x10.m_y = *(float*) &node->m_unk0x54 + node->m_unk0x10.m_y;
			}

		next:
			i++;
			slot++;
		} while (i < m_numSpray);
	}

	int j = 0;
	slot = m_drops;
	if (0 < m_numDrops) {
		do {
			sUnk0x67a318Node* node = *slot;
			if (node) {
				unsigned int age = node->m_unk0x4c + *(int*) &node->m_unk0x50;
				node->m_unk0x4c = age;
				float size = (FUN_inline_SineTable()[(age >> 16) & 0xff] + *(float*) &node->m_unk0x54) * m_desc.m_scale;
				node->m_unk0x38 = size;
				node->m_unk0x3c = size;
			}

			j++;
			slot++;
		} while (j < m_numDrops);
	}
}

// Creates the splash particles that are missing.
// FUNCTION: LEGORACERS2 0x4cf900
void cWaterFall::FUN_004cf900()
{
	int i = 0;
	sUnk0x67a318Node** slot = m_splash;
	float segments = (float) (m_numPoints - 2);
	float scale = m_desc.m_scale * 0.5f + 0.5f;
	if (0 < m_numSplash) {
		do {
			sUnk0x67a318Node** current = slot;
			if (*slot == 0) {
				sUnk0x67a318Node* node = g_unk0x67a318.FUN_004bd4f0();
				*current = node;
				if (node) {
					float r = FUN_004b99b0()->m_float1.FUN_0043bcb0();
					int segment = FUN_inline_FloatToInt(r * segments);
					r = FUN_004b99b0()->m_float1.FUN_0043bcb0();
					sWaterFallPoint* a = &m_points[segment];
					sWaterFallPoint* b = a + 1;
					float px = (b->m_pos.m_x - a->m_pos.m_x) * r + a->m_pos.m_x;
					float py = (b->m_pos.m_y - a->m_pos.m_y) * r + a->m_pos.m_y;
					float pz = r * (b->m_pos.m_z - a->m_pos.m_z) + a->m_pos.m_z;
					r = FUN_004b99b0()->m_float1.FUN_0043bcb0();
					float vx = r * 0.05f - 0.025f + a->m_dir.m_x * 0.15f;
					r = FUN_004b99b0()->m_float1.FUN_0043bcb0();
					float vy = r * 0.25f + 0.2f;
					float random = FUN_004b99b0()->m_float1.FUN_inline_Next();
					vx = vx * scale;
					vy = vy * scale;
					float vz = (a->m_dir.m_z * 0.15f + ((random - 1.0f) * 0.05f - 0.025f)) * scale;
					node->m_unk0x20 = sUnk0x67a318Tex(m_texDrop, sVec2(0.0f, 1.0f), sVec2(1.0f, 0.0f));
					node->m_unk0x10.m_x = px;
					node->m_unk0x10.m_y = py;
					node->m_unk0x10.m_z = pz;
					node->m_unk0x00.m_x = vx;
					node->m_unk0x00.m_y = vy;
					node->m_unk0x00.m_z = vz;
					node->m_unk0x1c = *(unsigned int*) &m_color;
					node->m_unk0x34 = 0.005f;
					node->m_unk0x38 = 0.1f;
					node->m_unk0x3c = 0.1f;
					*(float*) &node->m_unk0x58[0] = py;
					current = slot;
				}
			}

			i++;
			slot = current + 1;
		} while (i < m_numSplash);
	}
}

// Moves the splash particles and frees the ones that have fallen back to where they started.
// FUNCTION: LEGORACERS2 0x4cfb80
void cWaterFall::FUN_004cfb80()
{
	int i = 0;
	sUnk0x67a318Node** slot = m_splash;
	if (0 < m_numSplash) {
		do {
			sUnk0x67a318Node* node = *slot;
			if (node) {
				if (node->m_unk0x10.m_y < *(float*) &node->m_unk0x58[0]) {
					g_unk0x67a318.FUN_004bd590(node);
					*slot = 0;
				}
				else {
					node->m_unk0x10.m_x = node->m_unk0x10.m_x + node->m_unk0x00.m_x;
					node->m_unk0x10.m_y = node->m_unk0x00.m_y + node->m_unk0x10.m_y;
					node->m_unk0x10.m_z = node->m_unk0x00.m_z + node->m_unk0x10.m_z;
					node->m_unk0x00.m_y = node->m_unk0x00.m_y - 0.02f;
				}
			}

			i++;
			slot++;
		} while (i < m_numSplash);
	}
}

// FUNCTION: LEGORACERS2 0x4cfc00
void cWaterFall::FUN_004aa790()
{
	if (m_target) {
		float distance = g_unk0x679ef0->FUN_004ba370(&m_centre);
		if (distance + m_radius > 0.1f) {
			if (!g_unk0x679ef0->m_unk0x270.FUN_inline_IsVisibleXYZ(&m_centre, m_radius)) {
				return;
			}

			cObject* second = m_target2;
			int detail = 1;
			cUnk0x48* instance = m_target->m_unk0x48;
			if (instance) {
				detail = ((cUnk0x549dfcView*) g_unk0x549dfc)->FUN_004bdf00(&instance->m_pos) - 2;
			}

			if (second) {
				int limit = ((cWaterSheet*) second)->FUN_004f81b0();
				if (detail > limit - 1) {
					detail = limit - 1;
				}
			}

			if (detail < 0) {
				detail = 0;
			}

			((cUnk0x549dfcView*) g_unk0x549dfc)->m_unk0x7c->VTable0x00(5, 0, (sModelMesh*) this, detail);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4cfcf0
void cWaterFall::VTable0x34(int p_a)
{
	g_renderer->VTable0x124(5);
	g_renderer->VTable0x144(m_texSmoke, 2, 1.0f, 1.0f);

	int i;
	sUnk0x67a318Node** p = m_drops;
	for (i = 0; i < m_numDrops; i++, p++) {
		if (*p) {
			g_renderer->VTable0x148(*p);
		}
	}

	p = m_spray;
	for (i = 0; i < m_numSpray; i++, p++) {
		if (*p) {
			g_renderer->VTable0x148(*p);
		}
	}

	g_renderer->VTable0x144(m_texDrop, 2, 1.0f, 1.0f);
	p = m_splash;
	for (i = 0; i < m_numSplash; i++, p++) {
		if (*p) {
			g_renderer->VTable0x148(*p);
		}
	}

	g_renderer->VTable0x124(6);
}

class cWaterFallFactory : public cObjectFactory {
public:
	cWaterFallFactory(const char* p_name) : cObjectFactory(p_name) {}
	cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc);
};

// GLOBAL: LEGORACERS2 0x67b6d8
cWaterFallFactory g_waterFallFactory = cWaterFallFactory("cWaterFall");

// GLOBAL: LEGORACERS2 0x54aaa0
cObjectFactory* g_unk0x54aaa0 = &g_waterFallFactory;

// FUNCTION: LEGORACERS2 0x4cfe30
cObject* cWaterFallFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	return new cWaterFall(p_desc);
}

// FUNCTION: LEGORACERS2 0x4cfe60
cSteamPoint::cSteamPoint(sObjectDesc* p_desc) : cObject(9, p_desc, 0)
{
	m_desc = *(sSteamPointDesc*) p_desc;
	m_color.m_r = m_desc.m_color[0];
	m_color.m_g = m_desc.m_color[1];
	m_color.m_b = m_desc.m_color[2];
	m_color.m_a = m_desc.m_color[3];
	m_color.m_a = 0xff;

	float scaled = m_desc.m_unk0x74 * 255.0f;
	m_color2 = m_color;
	unsigned int alpha = FUN_inline_ClampByte(FUN_inline_FloatToInt(scaled));
	m_color2.FUN_inline_Scale(alpha);

	m_numParticles = FUN_inline_FloatToInt(m_desc.m_unk0x68 * 16.0f);
	m_rate = m_desc.m_unk0x64 / ((float) (int) g_unk0x579140 * m_desc.m_unk0x54);

	float a = m_desc.m_unk0x54 * 0.4f;
	m_unk0x138 = FUN_inline_FloatToInt(m_desc.m_unk0x54 * 0.2f * 256.0f);
	float b = m_desc.m_unk0x54 * 0.4f * 256.0f;
	m_unk0x13c = m_unk0x138 + FUN_inline_FloatToInt(a * 256.0f);
	float c = 1.0f / (m_desc.m_unk0x54 * 0.2f);
	m_unk0x140 = m_unk0x13c + FUN_inline_FloatToInt(b);
	float d = m_desc.m_unk0x54 * 0.4f;
	m_unk0x144 = FUN_inline_FloatToInt(c * 255.0f * m_desc.m_unk0x74 * 256.0f);
	m_unk0x148 = FUN_inline_FloatToInt((1.0f / d) * 255.0f * m_desc.m_unk0x74 * 256.0f);

	m_velocity.m_x = 0.0f;
	m_velocity.m_y = 0.0f;
	m_velocity.m_z = 0.0f;
	m_velocity2.m_x = 0.0f;
	m_velocity2.m_y = 0.0f;
	m_velocity2.m_z = 0.0f;
	float half = m_desc.m_unk0x64 * 0.5f;
	m_centre = m_desc.m_pos;
	m_centre.m_y = half + m_centre.m_y;
	float dx = (m_desc.m_unk0x58 * m_rate + m_desc.m_pos.m_x + m_desc.m_unk0x60 + m_desc.m_unk0x5c) * 1.25f - m_centre.m_x;
	m_radius = sqrt(
		dx * dx + (m_desc.m_pos.m_y - m_centre.m_y) * (m_desc.m_pos.m_y - m_centre.m_y) +
		(m_desc.m_pos.m_z - m_centre.m_z) * (m_desc.m_pos.m_z - m_centre.m_z)
	);

	if (m_desc.m_unk0x6c != 0.0f) {
		if (m_desc.m_rot.m_w == 1.0f && FUN_inline_Abs(-m_desc.m_rot.m_x) <= 0.0001f && FUN_inline_Abs(-m_desc.m_rot.m_y) <= 0.0001f &&
			FUN_inline_Abs(-m_desc.m_rot.m_z) <= 0.0001f) {
			goto done;
		}

		sMatrix33 matrix;
		matrix.FUN_004a4d30(&m_desc.m_rot);
		m_velocity.m_x = matrix.m_m[0][0];
		m_velocity.m_y = matrix.m_m[1][0];
		m_velocity.m_z = matrix.m_m[2][0];
		float speed = m_desc.m_unk0x6c;
		m_velocity.m_x = speed * m_velocity.m_x;
		m_velocity.m_y = speed * m_velocity.m_y;
		m_velocity.m_z = speed * m_velocity.m_z;
		m_velocity2 = m_velocity;
	}

done:
	m_attached = 0;
}

// FUNCTION: LEGORACERS2 0x4d02e0
void cSteamPoint::FUN_004a2f10()
{
	cObject::FUN_004a2f10();
	m_texture = FUN_inline_EffectView()->FUN_004c0b70("game data\\common\\effects\\common\\textures\\smoke1.tga", 0, -1, 1, 1);
	cMemManager* mm = cMemManager::GetInstance();
	m_particles = (sUnk0x67a318Node**) mm->Alloc(m_numParticles << 2, "Steam point particles");
	int i;
	for (i = 0; i < m_numParticles; i++) {
		m_particles[i] = 0;
	}

	sName24 empty(g_unk0x553888);
	if (!m_desc.m_target.FUN_inline_Equals(&empty)) {
		cObject* object = FUN_004a37f0(&m_desc.m_target, 1, 0);
		m_attached = object->m_unk0x54;
	}

	unsigned int visible = m_desc.m_unk0x9c != 0;
	if (((m_flags >> 3) & 1) != visible) {
		m_flags = (visible << 3) | (m_flags & 0xfffffff7);
		if (visible == 0) {
			m_flags |= 0x2000000;
		}
	}

	visible = m_desc.m_unk0x9c != 0;
	if (((m_flags >> 2) & 1) != visible) {
		m_flags = (visible << 2) | (m_flags & 0xfffffffb);
	}
}

// FUNCTION: LEGORACERS2 0x4d0400
void cSteamPoint::FUN_004a2fe0()
{
	int i = 0;
	sUnk0x67a318Node** p = m_particles;
	if (0 < m_numParticles) {
		do {
			g_unk0x67a318.FUN_004bd590(*p);
			*p = 0;
			i++;
			p++;
		} while (i < m_numParticles);
	}

	m_numParticles = 0;
	cMemManager* mm = cMemManager::GetInstance();
	mm->Free(m_particles);
	m_particles = 0;
	FUN_inline_EffectView()->FUN_004c0ee0(m_texture, 1);
	cObject::FUN_004a2fe0();
}

// FUNCTION: LEGORACERS2 0x4d0480
int cSteamPoint::VTable0x18(float p_time)
{
	unsigned int moving = m_desc.m_unk0x6c != 0.0f;
	if (m_attached) {
		FUN_004d0a00();
	}

	sUnk0x67a318Node** slot = m_particles;
	int i = 0;
	if (0 < m_numParticles) {
		do {
			sUnk0x67a318Node** current = slot;
			if (*slot == 0) {
				sUnk0x67a318Node* node = g_unk0x67a318.FUN_004bd4f0();
				*current = node;
				if (node) {
					float x = m_desc.m_pos.m_x;
					float y = m_desc.m_pos.m_y;
					float z = m_desc.m_pos.m_z;
					cRandomFloat* rng = &FUN_004b99b0()->m_float1;
					float twoPi = g_pi + g_pi;
					float angle = rng->FUN_0043bcb0() * twoPi;
					float radius = m_desc.m_unk0x60;
					float distance = FUN_004b99b0()->m_float1.FUN_0043bcb0() * radius;
					node->m_unk0x20 = sUnk0x67a318Tex(m_texture, sVec2(0.0f, 0.0f), sVec2(1.0f, 1.0f));
					x = sin(angle) * distance + x;
					z = cos(angle) * distance + z;
					node->m_unk0x10.m_x = x;
					node->m_unk0x10.m_y = y;
					node->m_unk0x10.m_z = z;
					node->m_unk0x00 = m_velocity;
					sColorBGRA none;
					none.m_b = 0;
					none.m_g = 0;
					none.m_r = 0;
					none.m_a = 0;
					node->FUN_0048b0c0(none);
					float rate = (1000.0f / g_unk0x579114) * 0.001f;
					node->m_unk0x4c = 0;
					cRandomFloat* rng2 = &FUN_004b99b0()->m_float1;
					*(float*) &node->m_unk0x50 = (rng2->FUN_inline_Next() - 1.0f) * rate * 0.25f + rate;
					rng2 = &FUN_004b99b0()->m_float1;
					float half = m_rate * 0.5f;
					float r2 = rng2->FUN_inline_Next() - 1.0f;
					*(float*) &node->m_unk0x54 = m_rate * 0.75f + r2 * half;
					*(float*) &node->m_unk0x50 = ((distance / m_desc.m_unk0x60) * 0.5f + 0.5f) * *(float*) &node->m_unk0x50;
					current = slot;
				}
			}

			sUnk0x67a318Node* node = *slot;
			if (node) {
				float age = *(float*) &node->m_unk0x50 + *(float*) &node->m_unk0x4c;
				*(float*) &node->m_unk0x4c = age;
				float size = age * m_desc.m_unk0x58 + m_desc.m_unk0x5c;
				int index = FUN_inline_FloatToInt(age * 256.0f);
				sColorBGRA color;
				if (index < m_unk0x138) {
					color = m_color;
					color.FUN_inline_Scale((m_unk0x144 * index) >> 16);
				}
				else if (index < m_unk0x13c) {
					color = m_color2;
				}
				else if (index < m_unk0x140) {
					color = m_color;
					color.FUN_inline_Scale(((m_unk0x140 - index) * m_unk0x148) >> 16);
				}

				if (!(*(unsigned int*) &size & 0x80000000) && index < m_unk0x140) {
					if (moving == 1) {
						node->m_unk0x10.m_x = node->m_unk0x10.m_x + node->m_unk0x00.m_x;
						node->m_unk0x10.m_y = node->m_unk0x00.m_y + node->m_unk0x10.m_y;
						node->m_unk0x10.m_z = node->m_unk0x00.m_z + node->m_unk0x10.m_z;
					}

					node->m_unk0x1c = *(unsigned int*) &color;
					node->m_unk0x38 = size;
					node->m_unk0x3c = size;
					int spin = FUN_inline_FloatToInt(m_desc.m_unk0x70 * *(float*) &node->m_unk0x4c * (256.0f / (g_pi + g_pi)));
					node->m_unk0x40 = spin & 0xff;
					node->m_unk0x10.m_y = *(float*) &node->m_unk0x54 + node->m_unk0x10.m_y;
				}
				else {
					g_unk0x67a318.FUN_004bd590(node);
					*slot = 0;
				}
			}

			i++;
			slot = slot + 1;
		} while (i < m_numParticles);
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4d0890
void cSteamPoint::FUN_004aa790()
{
	float distance = g_unk0x679ef0->FUN_004ba370(&m_centre);
	if (distance + m_radius > 0.1f) {
		if (!g_unk0x679ef0->m_unk0x270.FUN_inline_IsVisible(&m_centre, m_radius)) {
			return;
		}

		int detail = ((cUnk0x549dfcView*) g_unk0x549dfc)->FUN_004bdf00(&m_desc.m_pos);
		((cUnk0x549dfcView*) g_unk0x549dfc)->m_unk0x7c->VTable0x00(5, 0, (sModelMesh*) this, detail);
	}
}

// FUNCTION: LEGORACERS2 0x4d0940
void cSteamPoint::VTable0x34(int p_a)
{
	g_renderer->VTable0x124(5);
	g_renderer->VTable0x144(m_texture, 2, 1.0f, 1.0f);
	sUnk0x67a318Node** p = m_particles;
	int i = 0;
	if (0 < m_numParticles) {
		do {
			if (*p) {
				g_renderer->VTable0x148(*p);
			}

			i++;
			p++;
		} while (i < m_numParticles);
	}

	g_renderer->VTable0x124(6);
}

// Attaches the point to the physics part of another object, at an offset.
// FUNCTION: LEGORACERS2 0x4d09d0
void cSteamPoint::FUN_004d09d0(cUnk0x54* p_object, const sVec3* p_offset)
{
	m_attached = p_object;
	m_desc.m_offset = *p_offset;
}

// Moves the point and its velocity with the attached object.
// FUNCTION: LEGORACERS2 0x4d0a00
void cSteamPoint::FUN_004d0a00()
{
	sVec3* pos = &m_desc.m_pos;
	sQuat* rot = m_attached->VTable0x1c();
	pos->m_x = m_desc.m_offset.m_x;
	pos->m_y = m_desc.m_offset.m_y;
	pos->m_z = m_desc.m_offset.m_z;
	sMatrix33 matrix;
	matrix.FUN_004a4d30(rot);
	pos->FUN_004a4e00(matrix);
	sVec3* attachedPos = m_attached->VTable0x14();
	pos->m_x = attachedPos->m_x + pos->m_x;
	pos->m_y = attachedPos->m_y + pos->m_y;
	pos->m_z = attachedPos->m_z + pos->m_z;
	m_centre.m_x = pos->m_x;
	m_centre.m_y = pos->m_y;
	m_centre.m_z = pos->m_z;
	m_velocity.m_x = m_velocity2.m_x;
	m_velocity.m_y = m_velocity2.m_y;
	m_velocity.m_z = m_velocity2.m_z;
	matrix.FUN_004a4d30(rot);
	m_velocity.FUN_004a4e00(matrix);
	float speed = m_desc.m_unk0x6c;
	m_velocity.m_x = speed * m_velocity.m_x;
	m_velocity.m_y = speed * m_velocity.m_y;
	m_velocity.m_z = speed * m_velocity.m_z;
}

class cSteamPointFactory : public cObjectFactory {
public:
	cSteamPointFactory(const char* p_name) : cObjectFactory(p_name) {}
	cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc);
};

// GLOBAL: LEGORACERS2 0x67b6b8
cSteamPointFactory g_steamPointFactory = cSteamPointFactory("cSteamPoint");

// FUNCTION: LEGORACERS2 0x4d0b10
cObject* cSteamPointFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	return new cSteamPoint(p_desc);
}

#include "terrain2.h"

#include "engineconsts.h"
#include "file.h"
#include "maths.h"
#include "memmanager.h"
#include "model.h"
#include "app.h"
#include "name.h"
#include "profile.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

// Unit 0x4c8160 - 0x4cc800: the static initialisers are the 2 pi pair (0x4c8160 / 0x4c8170) and the
// factory (0x4c8180 / 0x4c8190). The shared trivial virtuals are folded in the original.

// GLOBAL: LEGORACERS2 0x67b670
cTerrain2Factory g_terrain2Factory = cTerrain2Factory("cTerrain2");

// GLOBAL: LEGORACERS2 0x5367e8
const float g_terrain2HeightScale = 0.015564915f;

// GLOBAL: LEGORACERS2 0x5367ec
const float g_terrain2HeightSum = 7.138562f;

// FUNCTION: LEGORACERS2 0x4c81b0
cObject* cTerrain2Factory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	return new cTerrain2(p_desc);
}

// FUNCTION: LEGORACERS2 0x4c81e0
cTerrain2::cTerrain2(sObjectDesc* p_desc)
	: cObject(9, p_desc, this), cUnk0x54(this, &p_desc->m_placement)
{
	sTerrainDesc* desc = (sTerrainDesc*) p_desc;

	m_unk0x16c = -1;
	m_unk0x170 = -1;
	m_unk0x1d8 = -1;
	m_unk0x4a0c = -1;
	m_unk0x4a10 = -1;
	m_unk0x4a14 = -1;
	m_unk0x4a58 = -1;
	m_unk0x4a08 = 0;
	m_material.m_blend = 0;
	m_unk0x4a80 = 0;
	m_unk0x4a84 = 0;
	m_unk0x4a88 = 0;
	m_unk0x4a8c = 0;
	m_unk0x4ad0 = 0;
	m_unk0x4ad4 = 0;
	m_unk0x4ad8 = 0;

	cUnk0x54::VTable0x20(&p_desc->m_placement.m_pos);
	cUnk0x54::VTable0x24(&p_desc->m_placement.m_rot);

	m_scaleX = desc->m_scale[0];
	m_scaleY = desc->m_scale[1];
	m_scaleZ = desc->m_scale[2];
	m_unk0x144 = 1.0f / m_scaleX;
	m_unk0x148 = 1.0f / m_scaleY;
	m_unk0x14c = 1.0f / m_scaleZ;
	m_tilesX = desc->m_tilesX;
	m_tilesY = desc->m_tilesY;
	m_tileCount = m_tilesY * m_tilesX;
	*(sVec3*) &m_unk0x49f8[0] = *(sVec3*) &desc->m_unk0xf4[0];
	m_unk0x49f8[3] = desc->m_unk0xf4[3];
	m_dir = desc->m_dir;
	m_material = desc->m_material;
	m_material.m_blend = (m_material.m_opacity != 0.0f);
	m_unk0x4adc = desc->m_flags & 1;
	m_unk0x4ae0 = (desc->m_flags >> 2) & 1;
	for (int i = 0; i < 16; i++) {
		m_unk0x4a90[i] = desc->m_unk0x124[i];
	}
}

// FUNCTION: LEGORACERS2 0x4c84c0
void cTerrain2::FUN_004a2f10()
{
	if ((m_flags & 0x800000) == 0) {
		sFileName path;
		sVec3 zero;
		sQuat identity;
		zero.m_x = 0.0f;
		zero.m_y = 0.0f;
		zero.m_z = 0.0f;
		identity.m_x = 0.0f;
		identity.m_y = 0.0f;
		identity.m_z = 0.0f;
		identity.m_w = 1.0f;
		m_unk0x48 = new cTerrain2Unk0x5367f0(this, sFileName(g_unk0x553888), zero, identity, 0);

		m_unk0x4a0c = g_renderer->FUN_004be050(&m_material, 1);
		m_unk0x4a08 = new sModelMesh;
		m_unk0x4a08->m_unk0x04 = (short) m_unk0x4a0c;

		int load = 1;
		if (FUN_0049a760()->VTable0x14() != 0) {
			load = 0;
		}

		int scan = 1;
		if (FUN_004cc7b0() != 0) {
			if (load != 0) {
				FUN_004cc300();
				scan = 0;
			}
		} else {
			load = 0;
		}

		if (scan != 0) {
			char name[0x80];
			int found = 1;
			m_unk0x134 = 0;
			while (1) {
				sprintf(name, "Texture%i.tga", m_unk0x134 + 1);
				m_dir.FUN_004a2480(&path, name);
				{
					cFile file(path.m_name, 0, &found);
				}

				if (found == 0) {
					break;
				}

				sprintf(name, "Alpha%i.tga", m_unk0x134 + 1);
				m_dir.FUN_004a2480(&path, name);
				{
					cFile file(path.m_name, 0, &found);
				}

				if (found == 0) {
					break;
				}

				m_unk0x134++;
			}

			if (m_unk0x134 < 1) {
				FUN_004ab2a0("NumTexLayers < 1");
			}
		}

		m_dir.FUN_004a2480(&path, "DRILLER_ROCK.TGA");
		m_unk0x4a58 = g_renderer->FUN_004c0b70(path.m_name, 0, -1, 1, 1);

		int i = 0;
		if (m_unk0x134 > 0) {
			int* id = m_layerIds;
			do {
				char name[0x80];
				i++;
				sprintf(name, "Texture%i.tga", i);
				m_dir.FUN_004a2480(&path, name);
				*id = g_renderer->FUN_004c0b70(path.m_name, 0, -1, 1, 1);
				id++;
			} while (i < m_unk0x134);
		}

		sUnk0x08 layer;
		layer.m_unk0x00 = 0;
		layer.m_unk0x04.m_unk0x00 = (short) m_layerIds[0];
		layer.m_unk0x04.m_unk0x02 = 0;
		layer.m_unk0x04.m_unk0x03 = 0;
		m_unk0x4a08->m_layers.FUN_inline_Add(layer);

		if (load == 0) {
			sTgaImage tga;
			sFileName mapName;
			m_dir.FUN_004a2480(&mapName, "HeightMap.tga");
			tga.FUN_004f54a0(mapName.m_name, 1);
			m_width = tga.m_width;
			m_height = tga.m_height;
			m_unk0x164 = (float) (m_width >> 1);
			m_unk0x168 = (float) (m_height >> 1);
			m_points = (sTerrainPoint*) cMemManager::GetInstance()->FUN_004a40d0(m_height * m_width * 8, "Terrain Height Data");

			unsigned char* pixels = tga.m_data;
			int x;
			for (x = 0; x < m_width; x++) {
				int y;
				for (y = 0; y < m_height; y++) {
					int sum = 0;
					int dx;
					for (dx = -1; dx < 2; dx++) {
						int cx = dx + x;
						if (cx < 0) {
							cx = 0;
						}

						if (cx >= m_width) {
							cx = m_width - 1;
						}

						int dy;
						for (dy = -1; dy < 2; dy++) {
							int cy = dy + y;
							if (cy < 0) {
								cy = 0;
							}

							if (cy >= m_height) {
								cy = m_height - 1;
							}

							sum += pixels[cy * m_height + cx];
						}
					}

					float average = (float) sum * g_terrain2HeightSum;
					int h = FUN_inline_FloatToInt(average);
					m_points[y * m_width + x].m_height = (unsigned short) (h + 0x1fff);
				}
			}

			float scaleY = g_terrain2HeightScale * m_scaleY;
			*(sVec3*) &m_unk0x150 = *(sVec3*) &m_scaleX;
			m_scaleY = scaleY;
			m_unk0x148 = 1.0f / scaleY;
			FUN_004cbb80();

			for (x = 0; x < m_width; x++) {
				int y;
				for (y = 0; y < m_height; y++) {
					sVec3 normal;
					FUN_004c9260(&normal, x, y);
					normal.m_x = normal.m_x * 127.0f;
					normal.m_y = normal.m_y * 127.0f;
					normal.m_z = normal.m_z * 127.0f;
					sTerrainPoint* point = &m_points[y * m_width + x];
					point->m_unk0x02 = (char) (int) normal.m_x;
					point->m_unk0x03 = (char) (int) normal.m_y;
					point->m_unk0x04 = (char) (int) normal.m_z;
				}
			}

			FUN_004cbd10();

			unsigned char* levels[16];
			int k = 16;
			unsigned char** level = levels;
			do {
				*level = (unsigned char*) cMemManager::GetInstance()->FUN_004a40d0(m_height * m_width, "Temp Alpha Levels");
				level++;
				k--;
			} while (k != 0);

			FUN_004c9370(levels);
			FUN_004c95b0(levels);
			m_unk0x1d4 = 1;
			FUN_004f6df0();

			level = &levels[15];
			k = 16;
			do {
				cMemManager::GetInstance()->Free(*level);
				level--;
				k--;
			} while (k != 0);

			cMemManager::GetInstance()->Free(m_points);
			m_points = 0;
			FUN_004cb470();
			FUN_004ca6a0();
			FUN_004caeb0();
			FUN_004c9fa0(0);

			cUnk0x4fa8f0* shell = FUN_004b98b0((int) this);
			cUnk0x54* body = cObject::m_unk0x54;
			m_unk0x4a80 = shell;
			body->m_unk0x08 = FUN_004b9810((int) shell, body);
			cObject::FUN_004e6a30();

			sFileName occName;
			m_dir.FUN_004a2480(&occName, "Occlusion Data");
			cUnk0x67bafc* occ = new cUnk0x67bafc(occName.m_name, this, 0x20, 0);
			m_unk0x4a84 = occ;
			FUN_004cbf30();
		} else {
			cUnk0x4fa8f0* shell = FUN_004b98b0((int) this);
			cUnk0x54* body = cObject::m_unk0x54;
			m_unk0x4a80 = shell;
			body->m_unk0x08 = FUN_004b9810((int) shell, body);
			cObject::FUN_004e6a30();

			sFileName occName;
			m_dir.FUN_004a2480(&occName, "Occlusion Data");
			cUnk0x67bafc* occ = new cUnk0x67bafc(occName.m_name, this, 0x20, 0);
			m_unk0x4a84 = occ;
			FUN_004cb470();
		}

		m_unk0x1b4 = 1.0f / ((float) (m_tileW - 1) * m_scaleX);
		m_unk0x1b8 = 1.0f / ((float) (m_tileH - 1) * m_scaleZ);
		m_matrix.FUN_004a5040(*cObject::m_unk0x54->VTable0x18());
		m_offset.m_y = 0.0f;
		m_offset.m_x = (float) (m_tileW - 1) * m_tilesX * m_scaleX * 0.5f;
		m_offset.m_z = (float) (m_tileH - 1) * m_tilesY * m_scaleZ * 0.5f;

		sQuat* rot = cObject::m_unk0x54->VTable0x1c();
		int axisAligned = 0;
		if (rot->m_w == 1.0f && FUN_inline_Abs(-rot->m_x) <= 0.0001f && FUN_inline_Abs(-rot->m_y) <= 0.0001f && FUN_inline_Abs(-rot->m_z) <= 0.0001f) {
			axisAligned = 1;
		}

		m_rotated = (axisAligned == 0);
		if (m_rotated == 1) {
			m_origin = m_offset;
			g_renderer->FUN_004be5b0(this);
		} else {
			sVec3* pos = cObject::m_unk0x54->VTable0x14();
			m_origin = *pos;
			m_origin.m_x = m_origin.m_x - m_offset.m_x;
			m_origin.m_y = m_origin.m_y - m_offset.m_y;
			m_origin.m_z = m_origin.m_z - m_offset.m_z;
			g_renderer->FUN_004be5b0(this);
		}
	}

	cObject::FUN_004a2f10();
	FUN_004b9850(cUnk0x54::m_unk0x08);
	m_unk0x16c = 10000000;
	m_unk0x170 = 0xff676980;
	int x;
	for (x = 0; x < m_width; x++) {
		int y;
		for (y = 0; y < m_height; y++) {
			sTerrainPoint* point = FUN_004cb630(x, y);
			if ((int) point->m_height < m_unk0x16c) {
				m_unk0x16c = point->m_height;
			}

			if ((int) point->m_height > m_unk0x170) {
				m_unk0x170 = point->m_height;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4c8f90
void cTerrain2Unk0x5367f0::FUN_004a9bd0()
{
	sName24 name(m_unk0xe4->m_name.m_name);
	int handle = FUN_004e71c0(name);
	g_renderer->VTable0xf8(m_unk0xe4);
	FUN_004e77f0(handle);
}

// FUNCTION: LEGORACERS2 0x4c8fe0
void cTerrain2::FUN_004a2fe0()
{
	cObject::FUN_004a2fe0();
	if ((m_flags & 1) == 0) {
		g_renderer->FUN_004be5e0(this);
		sTerrainFreed* shell = m_unk0x4a84;
		if (shell != 0) {
			delete shell;
			m_unk0x4a84 = 0;
		}

		if (m_unk0x4a80 == 0) {
			FUN_004ab2a0("Terrain should have a collision shell.");
		}

		FUN_004b9870(&cObject::m_unk0x54->m_unk0x08);
		FUN_004b9890(&m_unk0x4a80);
		int* link = (int*) &m_meshes[1].m_mesh.m_unk0x10;
		int i = 0xff;
		do {
			*link = 0;
			link += 0x12;
			i--;
		} while (i != 0);

		cVertexBufferView** vb = &m_meshes[0xff].m_mesh.m_unk0x0c;
		i = 0x100;
		do {
			(*vb)->VTable0x00();
			*vb = 0;
			vb -= 0x12;
			i--;
		} while (i != 0);

		g_renderer->FUN_004c1050(m_unk0x4a10);
		m_meshes[0].m_mesh.m_unk0x10->VTable0x00();
		m_meshes[0].m_mesh.m_unk0x10 = 0;
		i = m_unk0x4ae8 - 1;
		if (i >= 0) {
			int offset = i * 0x20;
			int count = i + 1;
			do {
				sTerrainMip* mip = (sTerrainMip*) ((char*) m_tiles + offset + 0x90);
				cMemManager* mm = cMemManager::GetInstance();
				mm->Free(mip->m_edges);
				offset -= 0x20;
				count--;
			} while (count != 0);
		}

		i = m_unk0x4aec - 1;
		if (i >= 1) {
			int offset = i * 0x20;
			int count = i;
			do {
				cMemManager::GetInstance()->Free(*(void**) ((char*) m_tiles + offset + 0x90));
				offset -= 0x20;
				count--;
			} while (count != 0);
		}

		cMemManager* mm = cMemManager::GetInstance();
		mm->Free(m_unk0x4a7c);
		mm = cMemManager::GetInstance();
		mm->Free(m_unk0x4ae4);
		delete m_tiles;
		i = m_unk0x134 - 1;
		if (i >= 0) {
			int* id = &m_layerIds[i];
			int count = i + 1;
			do {
				g_renderer->FUN_004c0ee0(*id, 1);
				id--;
				count--;
			} while (count != 0);
		}

		g_renderer->FUN_004c0ee0(m_unk0x4a58, 1);
		if (m_unk0x4a8c != 0) {
			if (m_unk0x4ad8 != 0) {
				FUN_004f6eb0(0);
			}

			mm = cMemManager::GetInstance();
			mm->Free(m_unk0x4a8c);
			m_unk0x4a8c = 0;
		}

		if (m_unk0x4a88 != 0) {
			mm = cMemManager::GetInstance();
			mm->Free(m_unk0x4a88);
			m_unk0x4a88 = 0;
		}

		sModelMesh* mesh = m_unk0x4a08;
		if (mesh != 0) {
			delete mesh;
		}

		g_renderer->FUN_004c1050(m_unk0x4a0c);
	}

	FUN_004aa530();
}

// FUNCTION: LEGORACERS2 0x4c9210
cTerrain2::~cTerrain2()
{
}

// FUNCTION: LEGORACERS2 0x4c9260
void cTerrain2::FUN_004c9260(sVec3* p_out, unsigned int p_x, int p_y)
{
	int x = p_x;
	sTerrainPoint* p = m_points + (m_width * p_y + p_x);
	unsigned int centre = p->m_height;
	unsigned int up;
	unsigned int right;

	if (p_x == 0) {
		p_x = centre;
	}
	else {
		p_x = p[-1].m_height;
	}

	if (p_y == 0) {
		up = centre;
	}
	else {
		up = p[-m_height].m_height;
	}

	if (x == m_width - 1) {
		right = centre;
	}
	else {
		right = p[1].m_height;
	}

	if (p_y != m_height - 1) {
		centre = p[m_height].m_height;
	}

	int dz = centre - up;
	int dx = right - p_x;
	float sx = m_scaleX + m_scaleX;
	float sz = m_scaleZ + m_scaleZ;
	p_out->m_z = -((float) dz * m_scaleY * sx);
	p_out->m_x = -((float) dx * m_scaleY * sz);
	p_out->m_y = sz * sx;
	p_out->FUN_004a4c80();
	if (p_out->m_y < 0.0f) {
		FUN_004ab2a0("Negative y?");
	}
}

// GLOBAL: LEGORACERS2 0x5367f8
const float g_terrain2Levels = 15.5f;

// FUNCTION: LEGORACERS2 0x4c9370
void cTerrain2::FUN_004c9370(unsigned char** p_out)
{
	sTgaImage layers[16];
	int i = 0;
	if (m_unk0x134 > 0) {
		sTgaImage* image = layers;
		do {
			char name[0x80];
			i++;
			sprintf(name, "Alpha%i.tga", i);
			sFileName path;
			m_dir.FUN_004a2480(&path, name);
			image->FUN_004f54a0(path.m_name, 1);
			image++;
		} while (i < m_unk0x134);
	}

	int x = 0;
	if (m_width > 0) {
		do {
			int y = 0;
			if (m_height > 0) {
				do {
					float weights[16];
					int k = 0;
					int j;
					for (j = 0; j < 16; j++) {
						weights[j] = 0.0f;
					}

					int count = m_unk0x134;
					if (count > 0) {
						sTgaImage* image = layers;
						float* w = weights;
						do {
							unsigned int index = image->m_data[m_width * y + x];
							unsigned char* colour = image->m_palette + index * 4;
							float value = (float) (colour[2] + colour[1] + colour[0]) * (1.0f / 3.0f) * (1.0f / 255.0f);
							*w = value;
							if (k > 0) {
								float* earlier = weights;
								int n = k;
								do {
									n--;
									*earlier = (1.0f - value) * *earlier;
									earlier++;
								} while (n != 0);
							}

							k++;
							image++;
							w++;
						} while (k < count);
					}

					j = 16;
					unsigned char** out = p_out;
					do {
						unsigned char* plane = *out;
						out++;
						plane[m_width * y + x] = (unsigned char) (weights[16 - j] * g_terrain2Levels);
						j--;
					} while (j != 0);

					y++;
				} while (y < m_height);
			}

			x++;
		} while (x < m_width);
	}
}

// Builds the tiles from the height map: bounds, per-tile texture layers, the level 0 mip data, and
// the tile order (tiles with the same layers are grouped). p_levels are the 16 alpha level buffers.
// FUNCTION: LEGORACERS2 0x4c95b0
void cTerrain2::FUN_004c95b0(unsigned char** p_levels)
{
	int overflow = 0;
	m_tiles = new sTerrainTile[m_tileCount];
	int lastX = m_width - 1;
	int lastZ = m_height - 1;
	int cellsX = lastX / m_tilesX;
	int cellsZ = lastZ / m_tilesY;

	sTgaImage alpha;
	char path[0x200];
	strcpy(path, m_dir.m_name);
	strcat(path, "\\alpha1.tga");
	alpha.FUN_004f54a0(path, 1);
	unsigned int i;
	i = 0;
	do {
		unsigned char value = (unsigned char) (i * 30);
		sMaterialColour colour;
		colour.m_r = value;
		colour.m_g = value;
		colour.m_b = value;
		colour.m_a = 0xff;
		*(sMaterialColour*) (alpha.m_palette + i * 4) = colour;
		i++;
	} while (i < 5);

	if (i < 0x10) {
		do {
			sMaterialColour colour;
			colour.m_r = 0;
			colour.m_g = 0;
			colour.m_a = 0xff;
			colour.m_b = (unsigned char) (i * 30);
			*(sMaterialColour*) (alpha.m_palette + i * 4) = colour;
			i++;
		} while (i < 0x10);
	}

	m_tileW = cellsX + 1;
	m_tileH = cellsZ + 1;

	int index = 0;
	int x;
	int z;
	if (lastX > 0) {
		x = 0;
		do {
			z = 0;
			if (lastZ > 0) {
				do {
					sTerrainTile* tile = &m_tiles[index];
					tile->m_originX = (short) x;
					tile->m_originY = (short) z;
					tile->m_flags = (tile->m_flags & 1) | 0xe;
					index++;
					z += cellsZ;
				} while (z < lastZ);
			}

			x += cellsX;
		} while (x < lastX);
	}

	sTerrainTile* tile = m_tiles;
	unsigned int t = 0;
	if (m_tileCount != 0) {
		do {
			int minH = 0xffff;
			int maxH = 0;
			for (x = tile->m_originX; x < tile->m_originX + m_tileW; x++) {
				for (z = tile->m_originY; z < tile->m_originY + m_tileH; z++) {
					sTerrainPoint* point = &m_points[z * m_width + x];
					unsigned short h = point->m_height;
					if (h > maxH) {
						maxH = h;
					}

					if (h < minH) {
						minH = h;
					}

					if (x != tile->m_originX && z != tile->m_originY && (point->m_flags & 0x80) != 0) {
						tile->m_flags = (m_unk0x1d8 << 1) | (tile->m_flags & 1);
					}
				}
			}

			int x0 = tile->m_originX;
			int z0 = tile->m_originY;
			FUN_004ca630(x0, z0, minH, &tile->m_corner[0].m_pos);
			FUN_004ca630(x0, z0, maxH, &tile->m_corner[1].m_pos);
			FUN_004ca630(x0 + cellsX, z0, minH, &tile->m_corner[2].m_pos);
			FUN_004ca630(x0 + cellsX, z0, maxH, &tile->m_corner[3].m_pos);
			FUN_004ca630(x0, z0 + cellsZ, minH, &tile->m_corner[4].m_pos);
			FUN_004ca630(x0, z0 + cellsZ, maxH, &tile->m_corner[5].m_pos);
			FUN_004ca630(x0 + cellsX, z0 + cellsZ, minH, &tile->m_corner[6].m_pos);
			FUN_004ca630(x0 + cellsX, z0 + cellsZ, maxH, &tile->m_corner[7].m_pos);
			FUN_004ca630(m_tileW / 2 + x0, m_tileH / 2 + z0, (minH + maxH) / 2, &tile->m_centre);
			t++;
			tile++;
		} while (t < (unsigned int) m_tileCount);
	}

	int cells = m_tileH * m_tileW;
	sTerrainTile* tiles = m_tiles;
	sTerrainPoint* dest = (sTerrainPoint*) cMemManager::GetInstance()->Alloc(cells * m_tileCount * 8, "Mip0 sHMapPoint Data");
	m_unk0x4ae4 = dest;
	t = 0;
	if (m_tileCount != 0) {
		tile = tiles;
		do {
			int used[16];
			for (i = 0; i < 16; i++) {
				used[i] = 0;
			}

			for (x = tile->m_originX; x < tile->m_originX + m_tileW; x++) {
				for (z = tile->m_originY; z < tile->m_originY + m_tileH; z++) {
					int l;
					for (l = 0; l < m_unk0x134; l++) {
						if (p_levels[l][z * m_width + x] > 1) {
							used[l] = 1;
						}
					}
				}
			}

			*(int*) tile->m_layers = -1;
			int count = 0;
			int l;
			if (m_unk0x134 > 0) {
				for (l = 0; l < m_unk0x134; l++) {
					if (used[l] != 0) {
						if (count < 4) {
							tile->m_layers[count] = (signed char) l;
						} else {
							overflow++;
						}

						count++;
					}
				}

				if (count > 4) {
					FUN_004ab3b0("Too many layers in grid box %d:", t);
					for (l = 0; l < m_unk0x134; l++) {
						if (used[l] != 0) {
							FUN_004ab3b0("\tlayer %d", l);
						}
					}
				}
			}

			FUN_004cbaa0(&alpha, t, count);
			tile->m_mip[0].m_data = dest;
			tile->m_mip[0].m_width = (short) m_tileW;
			tile->m_mip[0].m_height = (short) m_tileH;
			for (z = tile->m_originY; z < tile->m_originY + m_tileH; z++) {
				for (x = tile->m_originX; x < tile->m_originX + m_tileW; x++) {
					sTerrainPoint* source = &m_points[z * m_width + x];
					*(int*) dest = *(int*) source;
					*((int*) dest + 1) = *((int*) source + 1);
					int n = 0;
					do {
						int layer = tile->m_layers[n];
						if (layer == -1) {
							break;
						}

						unsigned char* pixel = p_levels[layer] + z * m_width + x;
						switch (n) {
						case 0:
							dest->m_bits.m_n0 = *pixel;
							break;
						case 1:
							dest->m_bits.m_n1 = *pixel;
							break;
						case 2:
							dest->m_bits.m_n2 = *pixel;
							break;
						case 3:
							dest->m_bits.m_n3 = *pixel;
						}

						n++;
					} while (n < 4);
					dest++;
				}
			}

			t++;
			tile++;
		} while (t < (unsigned int) m_tileCount);
	}

	char savePath[0x200];
	strcpy(savePath, m_dir.m_name);
	strcat(savePath, "\\terrain layers.tga");
	alpha.FUN_004f5a10(savePath);
	if (overflow > 0) {
		FUN_004e7b50("Too many layers in a grid");
	}

	alpha.FUN_004f59c0();

	sTerrainTile* firstTile = m_tiles;
	unsigned int* order = (unsigned int*) cMemManager::GetInstance()->Alloc(m_tileCount * 4, "Texture ordering for terrain");
	m_unk0x4a7c = order;
	order[0] = (unsigned int) firstTile;
	unsigned int o = 0;
	if (m_tileCount != 0) {
		int offset = 0;
		do {
			((int*) m_unk0x4a7c)[o] = offset + (int) m_tiles;
			offset += 0x120;
			o++;
		} while (o < (unsigned int) m_tileCount);
	}

	if (m_tileCount - 1 != 0) {
		unsigned int a = 1;
		int* slot = (int*) m_unk0x4a7c + 1;
		do {
			int* table = (int*) m_unk0x4a7c;
			char* previous = (char*) slot[-1];
			unsigned int b = a;
			if (b < (unsigned int) m_tileCount) {
				int* scan = slot;
				do {
					char* current = (char*) *scan;
					unsigned int k = 0;
					char* pa = previous + 0x118;
					do {
						if (*pa != pa[current - previous]) {
							break;
						}

						k++;
						pa++;
					} while (k < 4);
					if (k == 4) {
						break;
					}

					b++;
					scan++;
				} while (b < (unsigned int) m_tileCount);
			}

			if (b < (unsigned int) m_tileCount && b != a) {
				int swap = table[b];
				int other = *slot;
				*slot = swap;
				((int*) m_unk0x4a7c)[b] = other;
			}

			slot++;
			a++;
		} while (a - 1 < (unsigned int) m_tileCount - 1);
	}

	sTerrainTile* head = ((sTerrainTile**) m_unk0x4a7c)[0];
	head->m_flags = head->m_flags & 0xfe;
	unsigned int k = 0;
	do {
		if (head->m_layers[k] == -1) {
			break;
		}

		k++;
	} while (k < 4);
	head->m_layerCount = (unsigned char) k;

	unsigned int u = 1;
	if (u < (unsigned int) m_tileCount) {
		do {
			sTerrainTile** table = (sTerrainTile**) m_unk0x4a7c;
			sTerrainTile* previous = table[u - 1];
			sTerrainTile* current = table[u];
			k = 0;
			do {
				if (previous->m_layers[k] != current->m_layers[k]) {
					break;
				}

				k++;
			} while (k < 4);
			current->m_flags = (current->m_flags & 0xfe) | (k == 4);
			k = 0;
			do {
				if (current->m_layers[k] == -1) {
					break;
				}

				k++;
			} while (k < 4);
			current->m_layerCount = (unsigned char) k;
			u++;
		} while (u < (unsigned int) m_tileCount);
	}
}

// FUNCTION: LEGORACERS2 0x4c9fa0
void cTerrain2::FUN_004c9fa0(cFile* p_file)
{
	int a;
	int b;
	int sx = m_tilesX / 16;
	int sy = m_tilesY / 16;
	sTerrainMeshSlot* slot = m_meshes;
	for (a = 0; a < 16; a++) {
		int x0 = sx * a;
		for (b = 0; b < 16; b++) {
			int y0 = b * sy;
			slot->m_rect[0] = x0;
			slot->m_rect[1] = y0;
			slot->m_rect[2] = sx + x0;
			slot->m_rect[3] = y0 + sy;
			slot++;
		}
	}

	int cols = ((m_width / 16) / 8) + 1;
	int rows = ((m_height / 16) / 8) + 1;
	int indexCount = (cols * 2 + 1) * (rows - 1) - 1;
	cIndexBufferView* ib = g_renderer->VTable0x100(1, indexCount);
	short* indices = (short*) cMemManager::GetInstance()->FUN_004a40d0(indexCount * 2, "Temp Mip4Accel PrimBuffer");

	int rowPairs = rows >> 1;
	int written = 0;
	short* p = indices;
	a = 0;
	b = cols;
	while (rowPairs > 0) {
		if (cols > 0) {
			written += cols * 2;
			int n = cols;
			do {
				*p++ = (short) a;
				a++;
				*p++ = (short) b;
				b++;
				n--;
			} while (n != 0);
		}

		*p = p[-1];
		p++;
		written++;
		b = (b - 1) & 0xffff;
		a = (cols + b) & 0xffff;
		if (cols > 0) {
			written += cols * 2;
			int n = cols;
			do {
				*p++ = (short) b;
				b--;
				*p++ = (short) a;
				a--;
				n--;
			} while (n != 0);
		}

		if (rowPairs == 1) {
			*p = p[-1];
			p++;
			written++;
		}

		a = (a + 1) & 0xffff;
		b = (cols + a) & 0xffff;
		rowPairs--;
	}

	if (written != indexCount) {
		FUN_004ab2a0("Wrong amount of indices allocated");
	}

	ib->VTable0x04(0, 0, 1);
	short* dest = ib->m_unk0x14;
	memcpy(dest, indices, indexCount * 2);
	ib->m_unk0x14 += indexCount;
	ib->VTable0x08(1, 1);
	cMemManager::GetInstance()->Free(indices);

	sMaterialParams params;
	params.m_blend = 0;
	params.m_diffuse.m_r = 0;
	params.m_diffuse.m_g = 0;
	params.m_diffuse.m_b = 0;
	params.m_diffuse.m_a = 0;
	params.m_ambient.m_r = 0x70;
	params.m_ambient.m_g = 0x70;
	params.m_ambient.m_b = 0x70;
	params.m_ambient.m_a = 0x70;
	params.m_specular.m_r = 0;
	params.m_specular.m_g = 0;
	params.m_specular.m_b = 0;
	params.m_specular.m_a = 0;
	params.m_emissive = 0.0f;
	params.m_power = 0.0f;
	params.m_opacity = 0.0f;
	m_unk0x4a10 = g_renderer->FUN_004be050(&params, 0);

	char name[0x80];
	strcpy(name, "TerrainMipped.tga");
	sFileName path;
	m_dir.FUN_004a2480(&path, name);

	char* data = 0;
	char* cursor = 0;
	if (p_file != 0) {
		int size = rows * cols << 13;
		data = (char*) cMemManager::GetInstance()->FUN_004a40d0(size, "Temporary file Mip4 data");
		p_file->FUN_004a2290(data, size, 1);
		cursor = data;
	}

	int vertexCount = rows * cols;
	int quadCount = indexCount - 2;
	slot = m_meshes;
	int n = 0x100;
	do {
		sModelMesh* mesh = &slot->m_mesh;
		mesh->m_unk0x02 = (short) vertexCount;
		mesh->m_unk0x00 = (short) quadCount;
		mesh->m_unk0x04 = (short) m_unk0x4a10;
		mesh->m_unk0x0c = g_renderer->VTable0x44(0xb, (unsigned short) mesh->m_unk0x02, 1, 0);
		mesh->m_unk0x10 = ib;
		mesh->m_layers.m_mask = 0;
		mesh->m_layers.m_count = 0;
		mesh->m_layers.m_unk0x07 = 1;
		sUnk0x08 layer;
		layer.m_unk0x00 = 0;
		layer.m_unk0x04.m_unk0x00 = (short) m_unk0x4a14;
		layer.m_unk0x04.m_unk0x02 = 0;
		layer.m_unk0x04.m_unk0x03 = 0;
		mesh->m_layers.FUN_inline_Add(layer);

		cVertexBufferView* vb = mesh->m_unk0x0c;
		vb->VTable0x04(0, 0, 1, 0);
		vb->VTable0x4c(0);
		int ci;
		for (ci = 0; ci < cols; ci++) {
			int ri;
			for (ri = 0; ri < rows; ri++) {
				if (p_file == 0) {
					int tx = slot->m_rect[0];
					int tz = slot->m_rect[1];
					int xi = ci;
					int zi = ri;
					sTerrainTile* tile;
					int ok;
					while (1) {
						tile = FUN_004ca850(tx, tz);
						int w = tile->m_mip[3].m_width;
						ok = 1;
						if (xi >= w) {
							ok = 0;
							tx++;
							xi += 1 - w;
						}

						int h = tile->m_mip[3].m_height;
						if (zi >= h) {
							tz++;
							zi += 1 - h;
							continue;
						}

						if (ok == 0) {
							continue;
						}

						break;
					}

					sTerrainPoint* point = tile->m_mip[3].m_data + tile->m_mip[3].m_width * zi + xi;
					int x = tile->m_originX + xi * 8;
					int z = tile->m_originY + zi * 8;
					sVec3 pos;
					FUN_004ca630(x, z, point->m_height, &pos);
					vb->VTable0x78(&pos);
					sVec3 normal;
					normal.m_x = (float) point->m_unk0x02 * 127.0f;
					normal.m_y = (float) point->m_unk0x03 * 127.0f;
					normal.m_z = (float) point->m_unk0x04 * 127.0f;
					normal.FUN_004a4c80();
					vb->VTable0x80(&normal);
					float uv[2];
					uv[0] = (float) x / m_width;
					uv[1] = (float) z / m_height;
					vb->VTable0x90(0, uv);
				} else {
					sVec3 pos;
					sVec3 normal;
					float uv[2];
					memcpy(&pos, cursor, 0xc);
					cursor += 0xc;
					memcpy(&normal, cursor, 0xc);
					cursor += 0xc;
					memcpy(uv, cursor, 8);
					cursor += 8;
					vb->VTable0x78(&pos);
					vb->VTable0x80(&normal);
					vb->VTable0x90(0, uv);
				}

				vb->VTable0x50();
			}
		}

		vb->VTable0x08(1);
		g_renderer->VTable0x48(mesh);
		slot++;
		n--;
	} while (n != 0);

	if (p_file != 0) {
		cMemManager::GetInstance()->Free(data);
	}
}

// FUNCTION: LEGORACERS2 0x4ca630
void cTerrain2::FUN_004ca630(int p_x, int p_y, unsigned short p_h, sVec3* p_out)
{
	p_out->m_x = (float) (p_x - (m_width >> 1));
	p_out->m_z = (float) (p_y - (m_height >> 1));
	p_out->m_y = (float) p_h;
	p_out->m_x = m_scaleX * p_out->m_x;
	p_out->m_y = (float) p_h * m_scaleY;
	p_out->m_z = m_scaleZ * p_out->m_z;
}

// FUNCTION: LEGORACERS2 0x4ca6a0
void cTerrain2::FUN_004ca6a0()
{
	int level = 1;
	int offset = 0x20;

	do {
		sTerrainMip* prev = &m_tiles[0].m_mip[level - 1];
		if ((prev->m_width - 1) * (prev->m_height - 1) < 5) {
			m_unk0x4aec = level;
			return;
		}

		if (m_unk0x1d4 <= level) {
			m_unk0x1d4 = level + 1;
		}

		int w = (prev->m_width - 1) / 2 + 1;
		int h = (prev->m_height - 1) / 2 + 1;
		cMemManager* mm = cMemManager::GetInstance();
		sTerrainPoint* data = (sTerrainPoint*) mm->Alloc(h * w * m_tileCount * 8, "MipX sHMapPoint Data");
		int t = 0;
		if (m_tileCount > 0) {
			sTerrainTile* tile = m_tiles;
			do {
				sTerrainMip* mip = &tile->m_mip[level];
				mip->m_width = (short) w;
				mip->m_height = (short) h;
				mip->m_data = data;
				mip->m_edges = 0;
				short* p = &mip->m_unk0x0c;
				int k = 4;
				do {
					p[4] = 0;
					*p = 0;
					p++;
					k--;
				} while (k != 0);
				int x = 0;
				if (w > 0) {
					do {
						int y = 0;
						if (h > 0) {
							do {
								FUN_004cab90(mip, mip - 1, x, y);
								y++;
							} while (y < h);
						}
						x++;
					} while (x < w);
				}

				data += h * w;
				t++;
				tile++;
			} while (t < m_tileCount);
		}

		offset += 0x20;
		level++;
	} while (offset < 0x80);

	m_unk0x4aec = level;
}

// FUNCTION: LEGORACERS2 0x4ca850
sTerrainTile* cTerrain2::FUN_004ca850(int p_x, int p_y)
{
	return &m_tiles[m_tilesY * p_x + p_y];
}

// FUNCTION: LEGORACERS2 0x4ca880
void cTerrain2::FUN_004ca880(cSourceVertexBuffer* p_out, int p_level, int p_x, int p_y, int* p_width, int* p_height)
{
	sTerrainTile* tile = FUN_004ca850(p_x, p_y);
	unsigned int level = p_level & ((p_level < 0) - 1);
	sTerrainMip* mip = &tile->m_mip[level];
	int originX = tile->m_originX - (m_width >> 1);
	unsigned short* points = (unsigned short*) mip->m_data;
	int originZ = tile->m_originY - (m_height >> 1);
	*p_width = mip->m_width;
	*p_height = mip->m_height;
	p_out->m_cursor = p_out->m_data;
	if (p_level == -1) {
		float* v = (float*) (p_out->m_posOffset + (int) p_out->m_cursor);
		v[0] = (float) originX * m_scaleX;
		v[1] = (float) *(unsigned short*) mip->m_data * m_scaleY;
		v[2] = (float) originZ * m_scaleZ;
		p_out->m_cursor += p_out->m_stride;

		v = (float*) (p_out->m_posOffset + (int) p_out->m_cursor);
		v[0] = (float) (originX - 1 + *p_width) * m_scaleX;
		v[1] = (float) *(unsigned short*) ((char*) mip->m_data - 8 + *p_width * 8) * m_scaleY;
		v[2] = (float) originZ * m_scaleZ;
		p_out->m_cursor += p_out->m_stride;

		v = (float*) (p_out->m_posOffset + (int) p_out->m_cursor);
		v[0] = (float) originX * m_scaleX;
		v[1] = (float) *(unsigned short*) ((char*) mip->m_data + (*p_height - 1) * *p_width * 8) * m_scaleY;
		v[2] = (float) (*p_height - 1 + originZ) * m_scaleZ;
		p_out->m_cursor += p_out->m_stride;

		v = (float*) (p_out->m_posOffset + (int) p_out->m_cursor);
		v[0] = (float) (*p_width - 1 + originX) * m_scaleX;
		v[1] = (float) *(unsigned short*) ((char*) mip->m_data - 8 + *p_height * *p_width * 8) * m_scaleY;
		v[2] = (float) (*p_height - 1 + originZ) * m_scaleZ;
		return;
	}

	int z = 0;
	if (0 < *p_height) {
		do {
			int x = 0;
			if (0 < *p_width) {
				do {
					unsigned short height = *points;
					points += 4;
					float* v = (float*) (p_out->m_posOffset + (int) p_out->m_cursor);
					v[0] = (float) ((x << level) + originX) * m_scaleX;
					v[1] = (float) height * m_scaleY;
					v[2] = (float) ((z << level) + originZ) * m_scaleZ;
					x++;
					p_out->m_cursor += p_out->m_stride;
				} while (x < *p_width);
			}

			z++;
		} while (z < *p_height);
	}
}

// FUNCTION: LEGORACERS2 0x4cab90
void FUN_004cab90(sTerrainMip* p_dst, sTerrainMip* p_src, int p_x, int p_y)
{
	int kernel[9];
	int weights[9];
	sTerrainPoint* points[9];
	int count = 0;
	int centre;

	kernel[0] = 1;
	kernel[1] = 2;
	kernel[2] = 1;
	kernel[3] = 2;
	kernel[4] = 4;
	kernel[5] = 2;
	kernel[6] = 1;
	kernel[7] = 2;
	kernel[8] = 1;
	centre = 1;
	int dx;
	int dy;
	for (dx = 0; dx < 3; dx++) {
		for (dy = 0; dy < 3; dy++) {
			int px = dx + -1 + p_x * 2;
			int py = dy + -1 + p_y * 2;
			if (-1 < px && -1 < py && px < p_src->m_width && py < p_src->m_height
				&& ((p_x != 0 && p_x != p_dst->m_width - 1) || dx == 1)
				&& ((p_y != 0 && p_y != p_dst->m_height - 1) || dy == 1)) {
				if (dx == 1 && dy == 1) {
					centre = count;
				}

				points[count] = &p_src->m_data[p_src->m_width * py + dx + -1 + p_x * 2];
				weights[count] = kernel[dy + dx * 3];
				count++;
			}

		}
	}

	FUN_004cace0(&p_dst->m_data[p_dst->m_width * p_y + p_x], points, weights, count, centre);
}

// FUNCTION: LEGORACERS2 0x4cace0
void FUN_004cace0(sTerrainPoint* p_out, sTerrainPoint** p_points, int* p_weights, int p_count, int p_centre)
{
	int sumHeight = 0;
	int total = 0;
	int sum2 = 0;
	int sum3 = 0;
	int sum4 = 0;
	int n0 = 0;
	int n1 = 0;
	int n2 = 0;
	int n3 = 0;

	if (p_count > 0) {
		sTerrainPoint** pp = p_points;
		do {
			int weight = *(int*) ((char*) p_weights - (char*) p_points + (char*) pp);
			sTerrainPoint* pt = *pp;
			total += weight;
			sumHeight += pt->m_height * weight;
			pp++;
			sum2 += pt->m_unk0x02 * weight;
			sum3 += pt->m_unk0x03 * weight;
			sum4 += pt->m_unk0x04 * weight;
			unsigned int nib = pt->m_nibbles;
			n0 += (nib & 0xf) * weight;
			n1 += (nib >> 4 & 0xf) * weight;
			n2 += (nib >> 8 & 0xf) * weight;
			n3 += (nib >> 12) * weight;
			p_count--;
		} while (p_count != 0);
	}

	p_out->m_height = (unsigned short) (sumHeight / total);
	p_out->m_unk0x02 = (char) (sum2 / total);
	p_out->m_unk0x03 = (char) (sum3 / total);
	p_out->m_unk0x04 = (char) (sum4 / total);
	p_out->m_nibbles = (unsigned short) (((n3 / total << 4 | n2 / total & 0xf) << 4 | n1 / total & 0xf) << 4) | (unsigned short) (n0 / total) & 0xf;
	p_out->m_flags = (p_points[p_centre]->m_flags ^ p_out->m_flags) & 0x7f ^ p_points[p_centre]->m_flags;
}

// FUNCTION: LEGORACERS2 0x4cae70
void FUN_004cae70(unsigned short* p_out, const unsigned short* p_in, const int* p_weights, int p_count)
{
	int sum = 0;
	int total = 0;

	if (p_count > 0) {
		do {
			total += *p_weights;
			sum += *p_in * *p_weights;
			p_in++;
			p_weights++;
			p_count--;
		} while (p_count != 0);
	}

	*p_out = (unsigned short) (sum / total);
}

// GLOBAL: LEGORACERS2 0x67b68c
sTerrainEdgeFlags g_terrainNoEdges;

// FUNCTION: LEGORACERS2 0x4caeb0
void cTerrain2::FUN_004caeb0()
{
	int offset = 0;
	int count = 0;

	do {
		int next = count + 1;
		if (m_unk0x1d4 <= next) {
			break;
		}

		short height = ((sTerrainMip*) ((char*) m_tiles + 0x90 + offset))->m_height;
		int level = height + ((sTerrainMip*) ((char*) m_tiles + 0x90 + offset))->m_width;
		int size = m_tileCount * level * 2 * 2;
		cMemManager* mm = cMemManager::GetInstance();
		char* edges = (char*) mm->Alloc(size, "Terrain Edge Mip Data");
		int tileIndex = 0;
		int x = 0;
		if (m_tilesX > 0) {
			do {
				int y = 0;
				if (m_tilesY > 0) {
					short total = (short) level + height;
					int tileOffset = tileIndex * 0x120;
					char* cursor = edges + tileIndex * level * 2 * 2;
					do {
						sTerrainTile* tile = (sTerrainTile*) ((char*) m_tiles + tileOffset);
						FUN_004ca850(x, y);
						sTerrainMip* left = 0;
						sTerrainMip* up = 0;
						if (x > 0) {
							left = (sTerrainMip*) ((char*) FUN_004ca850(x - 1, y) + 0x90 + offset);
						}

						if (y > 0) {
							up = (sTerrainMip*) ((char*) FUN_004ca850(x, y - 1) + 0x90 + offset);
						}

						sTerrainMip* mip = (sTerrainMip*) ((char*) tile + 0x90 + offset);
						mip->m_unk0x12 = height;
						mip->m_unk0x16 = -1;
						mip->m_unk0x14 = -1;
						mip->m_unk0x0e = -1;
						mip->m_unk0x0c = -1;
						mip->m_unk0x18 = (short) level;
						mip->m_edges = (unsigned short*) cursor;
						mip->m_unk0x10 = 0;
						mip->m_unk0x1a = total;
						if (left != 0) {
							mip->m_unk0x0c = (short) (((left->m_unk0x10 * 2 - (int) cursor) + (int) left->m_edges) >> 1);
							mip->m_unk0x14 = (short) (((left->m_unk0x18 * 2 - (int) cursor) + (int) left->m_edges) >> 1);
						}

						if (up != 0) {
							mip->m_unk0x0e = (short) (((up->m_unk0x12 * 2 - (int) cursor) + (int) up->m_edges) >> 1);
							mip->m_unk0x16 = (short) (((up->m_unk0x1a * 2 - (int) cursor) + (int) up->m_edges) >> 1);
						}

						mip->FUN_004cb100(mip + 1);
						y++;
						cursor += level * 4;
						tileIndex++;
						tileOffset += 0x120;
					} while (y < m_tilesY);
				}

				x++;
			} while (x < m_tilesX);
		}

		count = next;
		offset += 0x20;
	} while (offset < 0x80);

	m_unk0x4ae8 = count;
}

// FUNCTION: LEGORACERS2 0x4cb100
void sTerrainMip::FUN_004cb100(sTerrainMip* p_next)
{
	m_flags.m_unk0x03 = 0;
	m_flags.m_unk0x02 = 0;
	m_flags.m_unk0x01 = 0;
	m_flags.m_unk0x00 = 0;
	int i = 0;
	if (m_height > 0) {
		do {
			int next = i + 1;
			m_edges[m_unk0x10 + i] = m_data[m_width * next - 1].m_height;
			i = next;
		} while (i < m_height);
	}

	int w = m_width;
	i = 0;
	if (w > 0) {
		do {
			w = (m_height - 1) * w + i;
			int index = m_unk0x12 + i;
			i++;
			m_edges[index] = m_data[w].m_height;
			w = m_width;
		} while (i < w);
	}

	unsigned short* edge = m_edges + m_unk0x18;
	i = 0;
	if (m_height > 0) {
		unsigned short* cursor = edge;
		do {
			short value = p_next->m_data[(i / 2 + 1) * p_next->m_width - 1].m_height;
			*cursor = value;
			if (i != 0 && i + 2 < m_height) {
				*cursor = value + 1;
			}

			i += 2;
			cursor += 2;
		} while (i < m_height);
	}

	i = 1;
	if (1 < m_height) {
		edge++;
		do {
			int weights[2];
			unsigned short pair[2];
			weights[0] = 1;
			weights[1] = 1;
			pair[0] = p_next->m_data[(i / 2 + 1) * p_next->m_width - 1].m_height;
			pair[1] = p_next->m_data[((i + 1) / 2 + 1) * p_next->m_width - 1].m_height;
			FUN_004cae70(edge, pair, weights, 2);
			*edge = *edge + 1;
			i += 2;
			edge += 2;
		} while (i < m_height);
	}

	i = 0;
	edge = m_edges + m_unk0x1a;
	unsigned short* cursor = edge;
	if (m_width > 0) {
		do {
			short value = p_next->m_data[(p_next->m_height - 1) * p_next->m_width + i / 2].m_height;
			*cursor = value;
			if (i != 0 && i + 2 < m_width) {
				*cursor = value + 1;
			}

			i += 2;
			cursor += 2;
		} while (i < m_width);
	}

	i = 1;
	if (1 < m_width) {
		edge++;
		do {
			int weights[2];
			unsigned short pair[2];
			int row = (p_next->m_height - 1) * p_next->m_width;
			weights[0] = 1;
			weights[1] = 1;
			pair[0] = p_next->m_data[i / 2 + row].m_height;
			pair[1] = p_next->m_data[(i + 1) / 2 + row].m_height;
			FUN_004cae70(edge, pair, weights, 2);
			*edge = *edge + 1;
			i += 2;
			edge += 2;
		} while (i < m_width);
	}
}

// FUNCTION: LEGORACERS2 0x4cb340
void sTerrainMip::FUN_004cb340(const sTerrainEdgeFlags* p_flags)
{
	if (*(const int*) p_flags != *(const int*) &m_flags) {
		char c = p_flags->m_unk0x00;
		if (c != m_flags.m_unk0x00) {
			int offset = m_unk0x0c;
			if (c != 0) {
				offset = m_unk0x14;
			}

			int i = 0;
			unsigned short* src = m_edges + offset;
			m_flags.m_unk0x00 = c;
			if (m_height > 0) {
				do {
					int index = m_width * i;
					unsigned short v = *src;
					i++;
					src++;
					m_data[index].m_height = v;
				} while (i < m_height);
			}
		}

		c = p_flags->m_unk0x02;
		if (c != m_flags.m_unk0x02) {
			int offset = m_unk0x10;
			if (c != 0) {
				offset = m_unk0x18;
			}

			int i = 0;
			unsigned short* src = m_edges + offset;
			m_flags.m_unk0x02 = c;
			if (m_height > 0) {
				do {
					i++;
					unsigned short v = *src;
					src++;
					m_data[m_width * i - 1].m_height = v;
				} while (i < m_height);
			}
		}

		c = p_flags->m_unk0x01;
		if (c != m_flags.m_unk0x01) {
			int offset = m_unk0x0e;
			if (c != 0) {
				offset = m_unk0x16;
			}

			int i = 0;
			unsigned short* src = m_edges + offset;
			m_flags.m_unk0x01 = c;
			if (m_width > 0) {
				do {
					unsigned short v = *src;
					src++;
					m_data[i].m_height = v;
					i++;
				} while (i < m_width);
			}
		}

		c = p_flags->m_unk0x03;
		if (c != m_flags.m_unk0x03) {
			int offset = m_unk0x12;
			if (c != 0) {
				offset = m_unk0x1a;
			}

			m_flags.m_unk0x03 = c;
			int w = m_width;
			unsigned short* src = m_edges + offset;
			int i = 0;
			if (w > 0) {
				do {
					unsigned short v = *src;
					w = (m_height - 1) * w + i;
					i++;
					src++;
					m_data[w].m_height = v;
					w = m_width;
				} while (i < w);
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4cb470
void cTerrain2::FUN_004cb470()
{
	int count = m_tileCount;
	float diagonal = 0.0f;
	float flat = 0.0f;
	if (count > 0) {
		float* p = &m_tiles->m_min.m_x;
		do {
			float dx = p[0x1c] - p[0];
			float dy = p[0x1d] - p[1];
			float dz = p[0x1e] - p[2];
			float z2 = dz * dz;
			float x2 = dx * dx;
			float len = (float) sqrt(dy * dy + x2 + z2);
			if (diagonal < len) {
				diagonal = len;
			}

			len = (float) sqrt(x2 + z2);
			if (flat < len) {
				flat = len;
			}

			p += 0x48;
			count--;
		} while (count != 0);
	}

	m_unk0x1f4 = flat;
	float half = diagonal * 0.5f;
	m_unk0x1f0 = diagonal;
	m_unk0x1ec = -half;
	FUN_004cb530();
}

// GLOBAL: LEGORACERS2 0x5367fc
const float g_terrain2Base = 68.0f;

// FUNCTION: LEGORACERS2 0x4cb530
void cTerrain2::FUN_004cb530()
{
	float size = g_renderer->VTable0x58(max(m_scaleX, m_scaleZ), 1.0f);
	int detail = g_renderer->m_unk0x4d0;
	float scale;
	if (detail >= 8) {
		scale = (detail - 8) * 30.0f + g_terrain2Base; // 0x53156c (legocar.cpp)
	}
	else {
		scale = g_terrain2Base - (8 - detail) * 8.0f;
	}

	float result = size / (2.0f / scale);
	float minimum = m_unk0x1f0 * 0.5f;
	minimum = minimum * 1.1f;
	if (minimum > result) {
		result = minimum;
	}

	m_unk0x1dc[0] = result;
	float* p = &m_unk0x1dc[1];
	int i = 3;
	do {
		i--;
		*p = p[-1] + p[-1];
		p++;
	} while (i != 0);

	i = 4;
	p = m_unk0x1dc;
	do {
		i--;
		*p = *p * *p;
		p++;
	} while (i != 0);
}

// FUNCTION: LEGORACERS2 0x4cb630
sTerrainPoint* cTerrain2::FUN_004cb630(int p_x, int p_y)
{
	sTerrainTile* tile = FUN_004cb680(p_x, p_y);
	sTerrainMip* mip = &tile->m_mip[0];
	int dx = p_x - tile->m_originX;
	int dy = p_y - tile->m_originY;
	mip->FUN_004cb340(&g_terrainNoEdges);
	return &mip->m_data[mip->m_width * dy + dx];
}

// FUNCTION: LEGORACERS2 0x4cb680
sTerrainTile* cTerrain2::FUN_004cb680(int p_x, int p_y)
{
	int tx = m_tilesX * p_x / m_width;
	return &m_tiles[tx * m_tilesY + m_tilesY * p_y / m_height];
}

// A cUnk0x54 virtual (slot 3 of vtable 0x536744): the surface under a sphere, built from the texture
// layers of the cells it covers.
// FUNCTION: LEGORACERS2 0x4cb6d0
sSurface cTerrain2::VTable0x0c(int p_pos, int p_radius)
{
	sSurface result;
	sVec3 local = *(sVec3*) p_pos;
	sVec3* origin = cObject::m_unk0x54->VTable0x14();
	local.m_x = local.m_x - origin->m_x;
	local.m_y = local.m_y - origin->m_y;
	local.m_z = local.m_z - origin->m_z;
	local.FUN_004a4e50(*cObject::m_unk0x54->VTable0x18());
	int xMin, zMin, xMax, zMax;
	if (FUN_004c4d30(&local, *(float*) &p_radius, &xMin, &zMin, &xMax, &zMax) != 0) {
		FUN_004cb780(xMin, zMin, xMax, zMax, &result);
	}

	return result;
}

// FUNCTION: LEGORACERS2 0x4cb780
void cTerrain2::FUN_004cb780(int p_xMin, int p_zMin, int p_xMax, int p_zMax, sSurface* p_out)
{
	float nx = 0.0f;
	float ny = 0.0f;
	float nz = 0.0f;
	float red = 0.0f;
	float green = 0.0f;
	float blue = 0.0f;
	int bestId = 0;
	float flagClear0 = 0.0f;
	float flagSet0 = 0.0f;
	float flagClear1 = 0.0f;
	float flagSet1 = 0.0f;
	float total = 0.0f;
	float best = -1.0f;
	int x = p_xMin;
	if (p_xMin <= p_xMax) {
		do {
			int z = p_zMin;
			while (z <= p_zMax) {
				sTerrainPoint* point = FUN_004cb630(x, z);
				sTerrainTile* tile = FUN_004cb680(x, z);
				int i = 0;
				do {
					int layer = tile->m_layers[i];
					if (layer == -1) {
						break;
					}

					unsigned int nibble;
					switch (i) {
					case 0:
						nibble = *(unsigned char*) &point->m_nibbles & 0xf;
						break;
					case 1:
						nibble = (*(unsigned char*) &point->m_nibbles >> 4) & 0xf;
						break;
					case 2:
						nibble = (point->m_nibbles >> 8) & 0xf;
						break;
					case 3:
						nibble = point->m_nibbles >> 12;
					}

					float weight = (float) (int) nibble;
					total = weight + total;
					sSurface* surface = ((cSurfaceManagerBase*) g_surfaceManager)->GetSurface(m_unk0x4a90[layer]);
					nx = weight * surface->m_unk0x00 + nx;
					ny = weight * surface->m_unk0x04 + ny;
					nz = weight * surface->m_unk0x08 + nz;
					red = (float) surface->m_unk0x0c * weight + red;
					green = (float) surface->m_unk0x0d * weight + green;
					blue = (float) surface->m_unk0x0e * weight + blue;
					if ((surface->m_unk0x12 & 1) == 0) {
						flagClear0 = weight + flagClear0;
					} else {
						flagSet0 = weight + flagSet0;
					}

					if ((surface->m_unk0x12 & 2) == 0) {
						flagClear1 = weight + flagClear1;
					} else {
						flagSet1 = weight + flagSet1;
					}

					if (best < weight) {
						bestId = surface->m_unk0x10;
						best = weight;
					}

					i++;
				} while (i < 4);

				z++;
			}

			x++;
		} while (x <= p_xMax);

		if (0.0001f <= total) {
			float inv = 1.0f / total;
			p_out->m_unk0x00 = inv * nx;
			p_out->m_unk0x04 = inv * ny;
			p_out->m_unk0x08 = inv * nz;
			p_out->m_unk0x0c = (unsigned char) FUN_inline_FloatToInt(inv * red);
			p_out->m_unk0x0d = (unsigned char) FUN_inline_FloatToInt(inv * green);
			p_out->m_unk0x0e = (unsigned char) FUN_inline_FloatToInt(inv * blue);
			p_out->m_unk0x10 = (short) bestId;
			p_out->m_flags.m_bit0 = (flagSet0 > flagClear0);
			p_out->m_flags.m_bit1 = (flagSet1 > flagClear1);
			return;
		}
	}

	sSurface fallback;
	fallback.m_unk0x00 = 1.0f;
	fallback.m_unk0x04 = 0.0f;
	fallback.m_unk0x08 = 0.0f;
	fallback.m_unk0x0c = 0;
	fallback.m_unk0x0d = 0;
	fallback.m_unk0x0e = 0;
	fallback.m_unk0x0f = 0;
	fallback.m_unk0x10 = 0;
	fallback.m_unk0x12 = 2;
	*p_out = fallback;
}

// FUNCTION: LEGORACERS2 0x4cbaa0
void cTerrain2::FUN_004cbaa0(sTgaImage* p_image, int p_index, unsigned char p_value)
{
	int tilesX = m_tilesX;
	int width = p_image->m_width;
	unsigned int w = (width - 1) / tilesX;
	int h = (p_image->m_height - 1) / m_tilesY;
	unsigned char* p = (unsigned char*) ((p_index / tilesX) * w + (int) p_image->m_data + width * (p_index % tilesX) * h);
	if (h > 0) {
		p_index = h;
		do {
			if ((int) w > 0) {
				memset(p, p_value, w);
			}

			p += p_image->m_width;
			p_index--;
		} while (p_index != 0);
	}
}

// FUNCTION: LEGORACERS2 0x4cbb50
int FUN_004cbb50(unsigned short* p_value, short p_delta)
{
	int sum = *p_value + p_delta;
	if (sum < 0) {
		return 0;
	}

	if (sum > 0xffff) {
		sum = 0xffff;
	}

	return sum;
}

// FUNCTION: LEGORACERS2 0x4cbb80
void cTerrain2::FUN_004cbb80()
{
	sFileName path;
	m_dir.FUN_004a2480(&path, "ModData.hmd");
	if (m_unk0x4adc != 0) {
		path.FUN_004a2380();
	}

	int size = m_width * m_height * 2;
	m_unk0x4a88 = (unsigned short*) cMemManager::GetInstance()->Alloc(size, "Terrain Mod Data");
	int result = 1;
	cFile file(path.m_name, 0, &result);
	if (result != 0) {
		file.FUN_004a2290(m_unk0x4a88, size, 1);
		int x = 0;
		if (m_width > 0) {
			do {
				int y = 0;
				if (m_height > 0) {
					do {
						int index = m_width * y + x;
						unsigned short* point = &m_points[index].m_height;
						*point = (unsigned short) FUN_004cbb50(point, m_unk0x4a88[index]);
						y++;
					} while (y < m_height);
				}

				x++;
			} while (x < m_width);
		}
	}
	else {
		if (FUN_0049a760()->VTable0x14() != 0) {
			unsigned short* p = m_unk0x4a88;
			int x = 0;
			if (m_width > 0) {
				do {
					int y = 0;
					if (m_height > 0) {
						do {
							*p = 0;
							p++;
							y++;
						} while (y < m_height);
					}

					x++;
				} while (x < m_width);
			}
		}
	}

	if (FUN_0049a760()->VTable0x14() == 0) {
		cMemManager* mm = cMemManager::GetInstance();
		mm->Free(m_unk0x4a88);
		m_unk0x4a88 = 0;
	}
}

// GLOBAL: LEGORACERS2 0x536800
const float g_terrain2Inv765 = 1.0f / 765.0f;

// FUNCTION: LEGORACERS2 0x4cbd10
void cTerrain2::FUN_004cbd10()
{
	sFileName path;
	m_dir.FUN_004a2480(&path, "newholes.tga");
	if (m_unk0x4ae0 != 0) {
		path.FUN_004a2380();
	}

	sTgaImage image;
	if (image.FUN_004f54a0(path.m_name, 0) == 0) {
		int x = 0;
		if (m_width > 0) {
			do {
				int y = 0;
				if (m_height > 0) {
					do {
						unsigned char* flags = &m_points[m_width * y + x].m_flags;
						y++;
						*flags = *flags & 0x7e;
					} while (y < m_height);
				}

				x++;
			} while (x < m_width);
		}
	}
	else {
		int w = m_width;
		int xScale = (w - 1) / image.m_width;
		int h = m_height;
		int yScale = (h - 1) / image.m_height;
		if (xScale == 8) {
			m_unk0x1d8 = 3;
		}
		else if (xScale == 4) {
			m_unk0x1d8 = 2;
		}
		else if (xScale == 2) {
			m_unk0x1d8 = 1;
		}

		int x = 0;
		if (w > 0) {
			do {
				int y = 0;
				if (h > 0) {
					do {
						sTerrainPoint* point = &m_points[m_width * y + x];
						unsigned char flags;
						if (x == 0 || y == 0) {
							flags = point->m_flags & 0x7e;
						}
						else {
							unsigned char pixel[4];
							unsigned char* rgba = image.FUN_004f5cc0(pixel, (x - 1) / xScale, (y - 1) / yScale);
							flags = point->m_flags;
							if ((float) (rgba[2] + rgba[1] + rgba[0]) * g_terrain2Inv765 * ((float) rgba[3] * (1.0f / 255.0f)) < 0.5f) {
								flags = flags & 0x7e;
							}
							else {
								flags = flags | 0x81;
							}
						}

						point->m_flags = flags;
						h = m_height;
						y++;
					} while (y < h);
				}

				x++;
			} while (x < m_width);
		}
	}
}

// Writes TerrData.tdf: the pre-computed terrain (mip data, tile table, vertex buffers).
// FUNCTION: LEGORACERS2 0x4cbf30
void cTerrain2::FUN_004cbf30()
{
	sFileName path;
	m_dir.FUN_004a2480(&path, "TerrData.tdf");
	cFile file(path.m_name, 1, 0);

	int magic = 0x31464454;
	file.Write(&magic, 4);
	file.Write(&m_unk0x134, 4);
	file.Write(&m_width, 4);
	file.Write(&m_height, 4);
	float ratio = m_scaleY / m_unk0x154;
	file.Write(&ratio, 4);
	file.Write(&m_unk0x4aec, 4);
	file.Write(&m_unk0x1d4, 4);
	file.Write(&m_unk0x4ae8, 4);

	int levelData[4] = {(int) m_unk0x4ae4, 0, 0, 0};
	file.Write(m_unk0x4ae4, ((m_height / m_tilesY) + 1) * ((m_width / m_tilesX) + 1) * m_tileCount * 8);

	int i = 1;
	if (i < m_unk0x4aec) {
		int* slot = &levelData[1];
		do {
			sTerrainMip* mip = &m_tiles->m_mip[i];
			sTerrainMip* prev = &m_tiles->m_mip[i - 1];
			*slot = (int) mip->m_data;
			file.Write(mip->m_data, (((prev->m_height - 1) / 2 + 1) * ((prev->m_width - 1) / 2 + 1)) * m_tileCount * 8);
			i++;
			slot++;
		} while (i < m_unk0x4aec);
	}

	int edgeData[4] = {0, 0, 0, 0};
	int offset = 0;
	int k = 0;
	int* edgeSlot = edgeData;
	do {
		k++;
		if (m_unk0x1d4 <= k) {
			break;
		}

		sTerrainTile* tile = m_tiles;
		sTerrainMip* mip = (sTerrainMip*) ((char*) tile + offset + 0x90);
		int edges = (int) mip->m_edges;
		*edgeSlot = edges;
		file.Write(mip->m_edges, (mip->m_height + mip->m_width) * m_tileCount * 4);
		offset += 0x20;
		edgeSlot++;
	} while (offset < 0x80);

	int j;
	for (j = 0; j < m_unk0x1d4; j++) {
		int data = levelData[j];
		int edges = edgeData[j];
		sTerrainMip* mip = &m_tiles->m_mip[j];
		int t;
		for (t = 0; t < m_tileCount; t++) {
			*(int*) &mip->m_data -= data;
			*(int*) &mip->m_edges -= edges;
			mip = (sTerrainMip*) ((char*) mip + 0x120);
		}
	}

	file.Write(m_tiles, m_tileCount * 0x120);

	for (j = 0; j < m_unk0x1d4; j++) {
		int data = levelData[j];
		int edges = edgeData[j];
		sTerrainMip* mip = &m_tiles->m_mip[j];
		int t;
		for (t = 0; t < m_tileCount; t++) {
			*(int*) &mip->m_data += data;
			*(int*) &mip->m_edges += edges;
			mip = (sTerrainMip*) ((char*) mip + 0x120);
		}
	}

	int base = (int) m_tiles;
	int* table = (int*) m_unk0x4a7c;
	for (j = 0; j < m_tileCount; j++) {
		table[j] = table[j] - base;
	}

	file.Write(m_unk0x4a7c, m_tileCount << 2);

	base = (int) m_tiles;
	table = (int*) m_unk0x4a7c;
	for (j = 0; j < m_tileCount; j++) {
		table[j] = table[j] + base;
	}

	sTerrainMeshSlot* slot = m_meshes;
	for (j = 0x100; j != 0; j--) {
		cVertexBufferView* vb = slot->m_mesh.m_unk0x0c;
		vb->VTable0x4c(0);
		int v = 0;
		if (vb->VTable0x30() > 0) {
			do {
				file.Write(vb->VTable0x58(), 0xc);
				file.Write(vb->VTable0x60(), 0xc);
				file.Write(vb->VTable0x70(0), 8);
				vb->VTable0x50();
				v++;
			} while (v < vb->VTable0x30());
		}

		slot++;
	}
}

// Loads TerrData.tdf (the file written by FUN_004cbf30) and builds the tiles and the meshes from it.
// FUNCTION: LEGORACERS2 0x4cc300
void cTerrain2::FUN_004cc300()
{
	int levelData[4] = {0, 0, 0, 0};
	sFileName path;
	m_dir.FUN_004a2480(&path, "TerrData.tdf");
	cFile file(path.m_name, 0, 0);

	int magic = 0;
	file.FUN_004a2290(&magic, 4, 1);
	file.FUN_004a2290(&m_unk0x134, 4, 1);
	file.FUN_004a2290(&m_width, 4, 1);
	file.FUN_004a2290(&m_height, 4, 1);
	m_unk0x164 = (float) (m_width >> 1);
	m_unk0x168 = (float) (m_height >> 1);
	m_tileW = (m_width - 1) / m_tilesX + 1;
	m_tileH = (m_height - 1) / m_tilesY + 1;
	float ratio;
	file.FUN_004a2290(&ratio, 4, 1);
	*(sVec3*) &m_unk0x150 = *(sVec3*) &m_scaleX;
	ratio = ratio * m_scaleY;
	m_scaleY = ratio;
	m_unk0x148 = 1.0f / ratio;
	file.FUN_004a2290(&m_unk0x4aec, 4, 1);
	file.FUN_004a2290(&m_unk0x1d4, 4, 1);
	file.FUN_004a2290(&m_unk0x4ae8, 4, 1);

	int tilesSize = m_tileCount * 0x120;
	m_tiles = new sTerrainTile[m_tileCount];

	int mip0Size = ((m_height / m_tilesY) + 1) * ((m_width / m_tilesX) + 1) * m_tileCount * 8;
	m_unk0x4ae4 = cMemManager::GetInstance()->Alloc(mip0Size, "Mip0 sHMapPoint Data - loaded");
	m_unk0x4a7c = cMemManager::GetInstance()->Alloc(m_tileCount * 4, "Texture ordering for terrain - loaded");

	int w = m_width / m_tilesX + 1;
	int h = m_height / m_tilesY + 1;
	int k = 1;
	if (k < m_unk0x4aec) {
		int* slot = &levelData[1];
		do {
			w = (w - 1) / 2 + 1;
			h = (h - 1) / 2 + 1;
			*slot = (int) cMemManager::GetInstance()->Alloc(m_tileCount * h * w * 8, "MipX sHMapPoint Data - loaded");
			k++;
			slot++;
		} while (k < m_unk0x4aec);
	}

	levelData[0] = (int) m_unk0x4ae4;
	file.FUN_004a2290(m_unk0x4ae4, mip0Size, 1);

	k = 1;
	w = m_width / m_tilesX + 1;
	h = m_height / m_tilesY + 1;
	if (k < m_unk0x4aec) {
		int* slot = &levelData[1];
		do {
			w = (w - 1) / 2 + 1;
			h = (h - 1) / 2 + 1;
			file.FUN_004a2290((void*) *slot, m_tileCount * h * w * 8, 1);
			k++;
			slot++;
		} while (k < m_unk0x4aec);
	}

	w = m_width / m_tilesX;
	int edgeData[4] = {0, 0, 0, 0};
	h = m_height / m_tilesY;
	w++;
	h++;
	int* edgeSlot = edgeData;
	k = 0;
	do {
		k++;
		if (m_unk0x1d4 <= k) {
			break;
		}

		int size = (w + h) * m_tileCount * 4;
		void* edges = cMemManager::GetInstance()->Alloc(size, "Terrain Edge Mip Data - loaded");
		*edgeSlot = (int) edges;
		file.FUN_004a2290(edges, size, 1);
		w = (w - 1) / 2 + 1;
		h = (h - 1) / 2 + 1;
		edgeSlot++;
	} while (k < 4);

	file.FUN_004a2290(m_tiles, tilesSize, 1);

	int j;
	for (j = 0; j < m_unk0x1d4; j++) {
		int data = levelData[j];
		int edges = edgeData[j];
		sTerrainMip* mip = &m_tiles->m_mip[j];
		int t;
		for (t = 0; t < m_tileCount; t++) {
			*(int*) &mip->m_data += data;
			*(int*) &mip->m_edges += edges;
			mip = (sTerrainMip*) ((char*) mip + 0x120);
		}
	}

	file.FUN_004a2290(m_unk0x4a7c, m_tileCount * 4, 1);
	int base = (int) m_tiles;
	int* table = (int*) m_unk0x4a7c;
	for (j = 0; j < m_tileCount; j++) {
		table[j] = table[j] + base;
	}

	FUN_004c9fa0(&file);
}

// FUNCTION: LEGORACERS2 0x4cc7b0
int cTerrain2::FUN_004cc7b0()
{
	sFileName path;
	m_dir.FUN_004a2480(&path, "TerrData.tdf");
	return cFile::FUN_004a2300(path.m_name);
}

// Keep the terrain heights as they were before the mod data is applied: height minus the mod
// offset, clamped to 16 bits (editor only).
// FUNCTION: LEGORACERS2 0x4f6df0
void cTerrain2::FUN_004f6df0()
{
	if (FUN_0049a760()->VTable0x14() != 0) {
		int size = m_width * m_height * 2;
		m_unk0x4a8c = cMemManager::GetInstance()->Alloc(size, "Pre Offset Terrain Height Data");
		int x = 0;
		if (m_width > 0) {
			do {
				int y = 0;
				if (m_height > 0) {
					do {
						int index = m_width * y + x;
						int value = (int) m_points[index].m_height - (int) (short) m_unk0x4a88[index];
						if (value < 0) {
							value = 0;
						}
						else if (value > 0xffff) {
							value = 0xffff;
						}
						y++;
						((short*) m_unk0x4a8c)[index] = (short) value;
					} while (y < m_height);
				}

				x++;
			} while (x < m_width);
		}
	}
}

// Write the terrain mod data (ModData.hmd) to disk (editor only).
// FUNCTION: LEGORACERS2 0x4f6eb0
void cTerrain2::FUN_004f6eb0(int p_a)
{
	if (p_a != 0) {
		m_unk0x4adc = 0;
	}

	sFileName path;
	m_dir.FUN_004a2480(&path, "ModData.hmd");
	if (m_unk0x4adc != 0) {
		path.FUN_004a2380();
	}

	int size = m_height * m_width * 2;
	cFile file(path.m_name, 1, 0);
	file.Write(m_unk0x4a88, size);
}

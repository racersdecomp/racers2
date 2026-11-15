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
cTerrain2Factory g_terrain2Factory("cTerrain2");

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
	*(sVec3*) ((char*) this + 0x49f8) = *(sVec3*) &desc->m_unk0xf4[0];
	*(int*) ((char*) this + 0x4a04) = desc->m_unk0xf4[3];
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

// STUB: LEGORACERS2 0x4c95b0
void cTerrain2::FUN_004c95b0(unsigned char** p_levels)
{
}

// STUB: LEGORACERS2 0x4c9fa0
void cTerrain2::FUN_004c9fa0(int p_a)
{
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

// STUB: LEGORACERS2 0x4ca880
void cTerrain2::FUN_004ca880(cSourceVertexBuffer* p_out, int p_level, int p_x, int p_y, int* p_width, int* p_height)
{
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
	int level = 0;

	do {
		int next = level + 1;
		if (m_unk0x1d4 <= next) {
			break;
		}

		short height = ((sTerrainMip*) ((char*) m_tiles + 0x90 + offset))->m_height;
		level = height + ((sTerrainMip*) ((char*) m_tiles + 0x90 + offset))->m_width;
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

		offset += 0x20;
	} while (offset < 0x80);

	m_unk0x4ae8 = level;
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
		scale = (detail - 8) * g_unk0x53156c + g_terrain2Base; // 0x53156c (legocar.cpp)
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
	file.Write(m_unk0x4ae4, ((m_height / m_tileH) + 1) * ((m_width / m_tileW) + 1) * m_tileCount * 8);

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
	int* edgeSlot = edgeData;
	do {
		i++;
		if (m_unk0x1d4 <= i) {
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

// STUB: LEGORACERS2 0x4cc300
void cTerrain2::FUN_004cc300()
{
}

// FUNCTION: LEGORACERS2 0x4cc7b0
int cTerrain2::FUN_004cc7b0()
{
	sFileName path;
	m_dir.FUN_004a2480(&path, "TerrData.tdf");
	return cFile::FUN_004a2300(path.m_name);
}

// STUB: LEGORACERS2 0x4f6eb0
void cTerrain2::FUN_004f6eb0(int p_a)
{
}

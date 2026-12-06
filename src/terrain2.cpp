// Out-of-line cRenderObject constructor in this unit only (0x4c8e90; modelinstance.h).
#define LR2_UNK0X48_CTOR_OUTOFLINE
#include "speedconv.h"
#include "terrain2.h"
#include "vec3init.h"

#include "engineconsts.h"
#include "file.h"
#include "maths.h"
#include "memmanager.h"
#include "model.h"
#include "app.h"
#include "name.h"
#include "profile.h"
#include "asmmem.h"
#include "tgargba.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

// Unit 0x4c8160 - 0x4cc800: the static initialisers are the 2 pi pair (0x4c8160 / 0x4c8170) and the
// factory (0x4c8180 / 0x4c8190). The shared trivial virtuals are folded in the original.

// The terrain's description (an sObjectDesc followed by the terrain's own fields, 0x164 bytes
// at least). Read through a cast of the sObjectDesc.
struct sTerrainDesc {
	char m_head[0x5c];            // 0x00 sObjectDesc head
	sFileName m_dir;              // 0x5c
	char m_unk0xdc[4];            // 0xdc
	float m_scale[3];             // 0xe0
	int m_tilesX;                 // 0xec
	int m_tilesY;                 // 0xf0
	int m_unk0xf4[4];             // 0xf4
	sMaterialParams m_material;   // 0x104
	unsigned int m_flags;         // 0x120
	int m_unk0x124[16];           // 0x124
};

// GLOBAL: LEGORACERS2 0x67b670
cRegisterTerrain2 g_terrain2Factory = cRegisterTerrain2("cTerrain2");

// GLOBAL: LEGORACERS2 0x5367e8
const float g_terrain2HeightScale = 0.015564915f;

// GLOBAL: LEGORACERS2 0x5367ec
const float g_terrain2HeightSum = 7.138562f;

// 16 bytes copied as one block (cTerrain2::m_unk0x49f8 from the description).
struct sTerrainInt4 {
	int m_v[4];
};

// FUNCTION: LEGORACERS2 0x4c81e0
cTerrain2::cTerrain2(sObjectDesc* p_desc)
	: cObject(9, p_desc, this), cUnk0x54(this, &p_desc->m_placement), m_unk0x16c(-1), m_unk0x170(-1), m_unk0x1d8(-1),
	  m_unk0x4a08(0), m_unk0x4a0c(-1), m_unk0x4a10(-1), m_unk0x4a14(-1), m_unk0x4a58(-1), m_unk0x4a80(0), m_unk0x4a84(0),
	  m_unk0x4a88(0), m_unk0x4a8c(0), m_unk0x4ad0(0), m_unk0x4ad4(0), m_unk0x4ad8(0)
{
	sTerrainDesc* desc = (sTerrainDesc*) p_desc;

	cUnk0x54::SetPos(&p_desc->m_placement.m_pos);
	cUnk0x54::SetRot(&p_desc->m_placement.m_rot);

	// scale and its reciprocal are vectors in the original (a struct copy, then a vector temporary)
	*(Vector*) &m_scaleX = *(Vector*) desc->m_scale;
	*(Vector*) &m_unk0x144 = Vector(1.0f / m_scaleX, 1.0f / m_scaleY, 1.0f / m_scaleZ);
	m_tilesX = desc->m_tilesX;
	m_tilesY = desc->m_tilesY;
	m_tileCount = m_tilesY * m_tilesX;
	*(sTerrainInt4*) m_unk0x49f8 = *(sTerrainInt4*) desc->m_unk0xf4;
	m_dir = desc->m_dir;
	(sMaterialParams&) m_material = desc->m_material;
	m_material.m_blend = (m_material.m_opacity != 0.0f);
	m_unk0x4adc = desc->m_flags & 1;
	m_unk0x4ae0 = (desc->m_flags >> 2) & 1;
	for (int i = 0; i < 16; i++) {
		m_unk0x4a90[i] = desc->m_unk0x124[i];
	}
}

// A rotation from its vector part and w (the original builds the identity from a zero vector temporary,
// as legobrick.cpp, hud.cpp and legocar.cpp do).
struct sTerrainQuatC : public Quaternion {
	sTerrainQuatC(const Vector& p_v, float p_w)
	{
		*(Vector*) this = p_v;
		m_w = p_w;
	}
};

inline cRenderTerrain::cRenderTerrain(cObject* p_owner, const char* p_name, int p_flag)
	: cRenderObject(p_owner, sFileName(p_name), Vector(0.0f, 0.0f, 0.0f), sTerrainQuatC(Vector(0.0f, 0.0f, 0.0f), 1.0f), p_flag), m_unk0xe4(p_owner)
{
}

inline sTerrainPoint* FUN_inline_Point(cTerrain2* p_t, int p_x, int p_y)
{
	return &p_t->m_points[p_y * p_t->m_width + p_x];
}

inline int FUN_inline_LoadTexture(const char* p_name)
{
	return g_renderer->LoadTexture(p_name, 0, -1, 1, 1);
}

inline void FUN_inline_Probe(const char* p_name, int* p_found)
{
	cFile(p_name, 0, p_found);
}

static inline float FUN_inline_TerrainAbs(float p_value)
{
	unsigned int bits = *(unsigned int*) &p_value & 0x7fffffff;
	return *(float*) &bits;
}

// match-only: the original stops expanding the nested sUnk0x08 constructor inside `new cRenderGroup` (it calls
// 0x43b860 in the four-element loop), which needs at least eight more inline call sites later in 0x4c84c0
// (I2 nested share). These helpers are code-neutral where they are used; WHICH statements the original wrote
// through helpers is inferred (index clamps, min / max tracking, vector copies), not known.
static inline void FUN_inline_ClampLow(int& p_v)
{
	if (p_v < 0) {
		p_v = 0;
	}
}

static inline void FUN_inline_ClampHigh(int& p_v, int p_n)
{
	if (p_v >= p_n) {
		p_v = p_n - 1;
	}
}

static inline void FUN_inline_Lower(int& p_min, int p_v)
{
	if (p_v < p_min) {
		p_min = p_v;
	}
}

static inline void FUN_inline_Raise(int& p_max, int p_v)
{
	if (p_v > p_max) {
		p_max = p_v;
	}
}

static inline void FUN_inline_VecCopy(Vector& p_dst, const Vector& p_src)
{
	p_dst = p_src;
}

// FUNCTION: LEGORACERS2 0x4c84c0
void cTerrain2::InitialiseObject()
{
	if ((m_flags & 0x800000) == 0) {
		sFileName path;
		char name[0x80];
		m_unk0x48 = new cRenderTerrain(this, g_unk0x553888, 0);

		m_unk0x4a0c = g_renderer->FUN_004be050(&m_material, 1);
		m_unk0x4a08 = new cRenderGroup;
		m_unk0x4a08->FUN_inline_SetMaterial(m_unk0x4a0c);

		int load = 1;
		if (GetApp()->VTable0x14() != 0) {
			load = 0;
		}

		if (DataFileExists() == 0) {
			load = 0;
		}

		if (load != 0) {
			ReadTerrainData();
		} else {
			int found = 1;
			m_unk0x134 = 0;
			while (1) {
				sprintf(name, "Texture%i.tga", m_unk0x134 + 1);
				m_dir.GetFileName(&path, name);
				FUN_inline_Probe(path.m_name, &found);

				if (found == 0) {
					break;
				}

				sprintf(name, "Alpha%i.tga", m_unk0x134 + 1);
				m_dir.GetFileName(&path, name);
				FUN_inline_Probe(path.m_name, &found);

				if (found == 0) {
					break;
				}

				m_unk0x134++;
			}

			if (m_unk0x134 < 1) {
				Fatal("NumTexLayers < 1");
			}
		}

		m_dir.GetFileName(&path, "DRILLER_ROCK.TGA");
		m_unk0x4a58 = FUN_inline_LoadTexture(path.m_name);

		for (int i = 0; i < m_unk0x134; i++) {
			sprintf(name, "Texture%i.tga", i + 1);
			m_dir.GetFileName(&path, name);
			m_layerIds[i] = FUN_inline_LoadTexture(path.m_name);
		}

		m_unk0x4a08->m_layers.FUN_inline_AddLayer(0, m_layerIds[0], 0, 0);

		cUnk0x54* body;
		if (load != 0) {
			cUnk0x4fa8f0* shell = FUN_004b98b0((int) this);
			body = cObject::m_unk0x54;
			m_unk0x4a80 = shell;
			body->m_unk0x08 = FUN_004b9810((int) shell, body);
			cObject::UpdateCollObjectPosition();

			sFileName occName;
			m_dir.GetFileName(&occName, "Occlusion Data");
			cOcclusionDeterminer* occ = new cOcclusionDeterminer(occName.m_name, this, 0x20, 0);
			m_unk0x4a84 = occ;
			SetupMipDists();
		}
		else {
			cTGABitmap tga;
			sFileName mapName;
			m_dir.GetFileName(&mapName, "HeightMap.tga");
			tga.LoadFile(mapName.m_name, 1);
			m_height = tga.m_height;
			m_width = tga.m_width;
			m_unk0x164 = (float) (m_width >> 1);
			m_unk0x168 = (float) (m_height >> 1);
			cMemorySystem* mm = cMemorySystem::GetMemorySys();
			m_points = (sTerrainPoint*) mm->GetMemoryHigh(m_height * m_width * 8, "Terrain Height Data");

			unsigned char* pixels = tga.m_data;
			int x;
			for (x = 0; x < m_width; x++) {
				int y;
				for (y = 0; y < m_height; y++) {
					int sum = 0;
					int dx;
					for (dx = -1; dx < 2; dx++) {
						int cx = dx + x;
						FUN_inline_ClampLow(cx);
						FUN_inline_ClampHigh(cx, m_width);

						int dy;
						for (dy = -1; dy < 2; dy++) {
							int cy = dy + y;
							FUN_inline_ClampLow(cy);
							FUN_inline_ClampHigh(cy, m_height);

							sum += pixels[cy * m_height + cx];
						}
					}

					float average = (float) sum * g_terrain2HeightSum;
					int h = FUN_inline_FloatToInt(average);
					FUN_inline_Point(this, x, y)->m_height = (unsigned short) (h + 0x1fff);
				}
			}

			float scaleY = g_terrain2HeightScale * m_scaleY;
			FUN_inline_VecCopy(*(Vector*) &m_unk0x150, *(Vector*) &m_scaleX);
			m_scaleY = scaleY;
			m_unk0x148 = 1.0f / scaleY;
			ApplyOffsetHeights();

			Vector normal;
			for (x = 0; x < m_width; x++) {
				int y;
				for (y = 0; y < m_height; y++) {
					CalcSurfaceNormal(&normal, x, y);
					normal *= 127.0f;
					sTerrainPoint* point = FUN_inline_Point(this, x, y);
					point->m_unk0x02 = (char) (int) normal.m_x;
					point->m_unk0x03 = (char) (int) normal.m_y;
					point->m_unk0x04 = (char) (int) normal.m_z;
				}
			}

			GetTerrainHoles();

			unsigned char* levels[16];
			int size = m_height * m_width;
			int k = 16;
			unsigned char** level = levels;
			do {
				*level = (unsigned char*) cMemorySystem::GetMemorySys()->GetMemoryHigh(size, "Temp Alpha Levels");
				level++;
				k--;
			} while (k != 0);

			CreateLayerAlphaTempInf(levels);
			CreateGridInfo(levels);
			m_unk0x1d4 = 1;
			eInitEditorData();

			level = &levels[15];
			k = 16;
			do {
				mm = cMemorySystem::GetMemorySys();
				mm->Free(*level);
				level--;
				k--;
			} while (k != 0);

			mm = cMemorySystem::GetMemorySys();
			mm->Free(m_points);
			m_points = 0;
			SetupMipDists();
			CreateMipLevels();
			CreateMipEdges();
			CreateMip4Accels(0);

			cUnk0x4fa8f0* shell = FUN_004b98b0((int) this);
			body = cObject::m_unk0x54;
			m_unk0x4a80 = shell;
			body->m_unk0x08 = FUN_004b9810((int) shell, body);
			cObject::UpdateCollObjectPosition();

			sFileName occName;
			m_dir.GetFileName(&occName, "Occlusion Data");
			cOcclusionDeterminer* occ = new cOcclusionDeterminer(occName.m_name, this, 0x20, 0);
			m_unk0x4a84 = occ;
			WriteTerrainData();
		}

		m_unk0x1b4 = 1.0f / ((float) (m_tileW - 1) * m_scaleX);
		m_unk0x1b8 = 1.0f / ((float) (m_tileH - 1) * m_scaleZ);
		m_matrix.Transpose(*cObject::m_unk0x54->GetMatrix());
		m_offset.m_y = 0.0f;
		m_offset.m_x = (float) (m_tileW - 1) * m_tilesX * m_scaleX * 0.5f;
		m_offset.m_z = (float) (m_tileH - 1) * m_tilesY * m_scaleZ * 0.5f;

		Quaternion* rot = cObject::m_unk0x54->GetRot();
		float w = rot->m_w;
		int axisAligned = (w == 1.0f && FUN_inline_TerrainAbs(-rot->m_x) <= 0.0001f && FUN_inline_TerrainAbs(-rot->m_y) <= 0.0001f && FUN_inline_TerrainAbs(-rot->m_z) <= 0.0001f) ? 1 : 0;

		m_rotated = (axisAligned == 0);
		if (m_rotated == 1) {
			FUN_inline_VecCopy(m_origin, m_offset);
			g_renderer->AddTerrainToShadowList(this);
		} else {
			Vector* pos = cObject::m_unk0x54->GetPos();
			FUN_inline_VecCopy(m_origin, *pos);
			m_origin -= m_offset;
			g_renderer->AddTerrainToShadowList(this);
		}
	}

	cObject::InitialiseObject();
	FUN_004b9850(cUnk0x54::m_unk0x08);
	m_unk0x16c = 10000000;
	m_unk0x170 = 0xff676980;
	int x;
	for (x = 0; x < m_width; x++) {
		int y;
		for (y = 0; y < m_height; y++) {
			sTerrainPoint* point = GetHeightmapPoint(x, y);
			FUN_inline_Lower(m_unk0x16c, point->m_height);
			FUN_inline_Raise(m_unk0x170, point->m_height);
		}
	}
}

// The out-of-line copy of cRenderObject's constructor (expanded in every other unit; modelinstance.h).
// FUNCTION: LEGORACERS2 0x4c8e90
cRenderObject::cRenderObject(cObject* p_owner, const sFileName& p_name, const Vector& p_pos, const Quaternion& p_rot, int p_flag)
	: cUnk0x48Place(p_owner, p_name, p_pos, p_rot), cUnk0x48Draw(p_flag)
{
}

// FUNCTION: LEGORACERS2 0x4c8fe0
void cTerrain2::ShutDownObject()
{
	cObject::ShutDownObject();
	if ((m_flags & 1) == 0) {
		g_renderer->RemoveTerrainFromShadowList(this);
		sTerrainFreed* shell = m_unk0x4a84;
		if (shell != 0) {
			delete shell;
			m_unk0x4a84 = 0;
		}

		if (m_unk0x4a80 == 0) {
			Fatal("Terrain should have a collision shell.");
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

		g_renderer->UnloadMaterial(m_unk0x4a10);
		m_meshes[0].m_mesh.m_unk0x10->VTable0x00();
		m_meshes[0].m_mesh.m_unk0x10 = 0;
		int& cnt = m_unk0x4ae8;
		i = cnt - 1;
		if (i >= 0) {
			int offset = i * 0x20;
			int count = i + 1;
			do {
				sMapGrid* mip = (sMapGrid*) ((char*) m_tiles + offset + 0x90);
				cMemorySystem* mm = cMemorySystem::GetMemorySys();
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
				cMemorySystem::GetMemorySys()->Free(*(void**) ((char*) m_tiles + offset + 0x90));
				offset -= 0x20;
				count--;
			} while (count != 0);
		}

		cMemorySystem* mm = cMemorySystem::GetMemorySys();
		mm->Free(m_unk0x4a7c);
		mm = cMemorySystem::GetMemorySys();
		mm->Free(m_unk0x4ae4);
		delete m_tiles;
		i = m_unk0x134 - 1;
		if (i >= 0) {
			int* id = &m_layerIds[i];
			int count = i + 1;
			do {
				g_renderer->UnloadTexture(*id, 1);
				id--;
				count--;
			} while (count != 0);
		}

		g_renderer->UnloadTexture(m_unk0x4a58, 1);
		if (m_unk0x4a8c != 0) {
			if (m_unk0x4ad8 != 0) {
				eWriteDataToDisk(0);
			}

			mm = cMemorySystem::GetMemorySys();
			mm->Free(m_unk0x4a8c);
			m_unk0x4a8c = 0;
		}

		if (m_unk0x4a88 != 0) {
			mm = cMemorySystem::GetMemorySys();
			mm->Free(m_unk0x4a88);
			m_unk0x4a88 = 0;
		}

		cRenderGroup* mesh = m_unk0x4a08;
		if (mesh != 0) {
			delete mesh;
		}

		g_renderer->UnloadMaterial(m_unk0x4a0c);
	}

	DeleteRenderObject();
}

// FUNCTION: LEGORACERS2 0x4c9210
cTerrain2::~cTerrain2()
{
}

// FUNCTION: LEGORACERS2 0x4c9260
void cTerrain2::CalcSurfaceNormal(Vector* p_out, unsigned int p_x, int p_y)
{
	sTerrainPoint* point = m_points + (m_width * p_y + p_x);
	unsigned int centre = point->m_height;
	unsigned int left;
	unsigned int up;
	unsigned int right;

	if (p_x == 0) {
		left = centre;
	}
	else {
		left = point[-1].m_height;
	}

	if (p_y == 0) {
		up = centre;
	}
	else {
		up = point[-m_height].m_height;
	}

	if (p_x == m_width - 1) {
		right = centre;
	}
	else {
		right = point[1].m_height;
	}

	// Its own `down` local (not centre reassigned), like left / up / right: the extra range is what puts p_y in
	// ebx and p_x in edi (deep10: the reassigned centre made `up` outrank p_x by one priority point).
	unsigned int down;
	if (p_y == m_height - 1) {
		down = centre;
	}
	else {
		down = point[m_height].m_height;
	}

	int dz = down - up;
	int dx = right - left;
	// The edge along x is built before the edge along z: its fields number first, so the cross product
	// loads the x edge's y first (X16 whole-id leaf order).
	Vector edgeX(m_scaleX + m_scaleX, (float) dx * m_scaleY, 0.0f);
	Vector edgeZ(0.0f, (float) dz * m_scaleY, m_scaleZ + m_scaleZ);
	p_out->FUN_inline_Cross(edgeZ, edgeX);
	p_out->Normalise();
	if (p_out->m_y < 0.0f) {
		Fatal("Negative y?");
	}
}

// FUNCTION: LEGORACERS2 0x4c9370
void cTerrain2::CreateLayerAlphaTempInf(unsigned char** p_out)
{
	cTGABitmap layers[16];
	int i;
	for (i = 0; i < m_unk0x134; i++) {
		char name[0x80];
		sprintf(name, "Alpha%i.tga", i + 1);
		sFileName path;
		m_dir.GetFileName(&path, name);
		layers[i].LoadFile(path.m_name, 1);
	}

	for (int x = 0; x < m_width; x++) {
		for (int y = 0; y < m_height; y++) {
			float weights[16];
			int j;
			for (j = 0; j < 16; j++) {
				weights[j] = 0.0f;
			}

			int count = m_unk0x134;
			for (int layer = 0; layer < count; layer++) {
				// Level 0 through the mip-level inline: its single-level test survives as a dead compare in the original.
				unsigned int index = layers[layer].FUN_inline_Level(0)[m_width * y + x];
				unsigned char* palette = layers[layer].m_palette;
				float value = ((float) (palette[index * 4 + 2] + palette[index * 4 + 1] + palette[index * 4]) * (1.0f / 3.0f)) * (1.0f / 255.0f);
				weights[layer] = value;
				float inv = 1.0f - value;
				for (int n = 0; n < layer; n++) {
					weights[n] = inv * weights[n];
				}
			}

			for (j = 0; j < 16; j++) {
				p_out[j][m_width * y + x] = (unsigned char) (weights[j] * 15.5f);
			}
		}
	}
}

// Builds the tiles from the height map: bounds, per-tile texture layers, the level 0 mip data, and
// the tile order (tiles with the same layers are grouped). p_levels are the 16 alpha level buffers.
// FUNCTION: LEGORACERS2 0x4c95b0
void cTerrain2::CreateGridInfo(unsigned char** p_levels)
{
	int overflow = 0;
	sTerrainTile* tiles = new sTerrainTile[m_tileCount];
	m_tiles = tiles;
	int lastX = m_width - 1;
	int lastZ = m_height - 1;
	int cellsX = lastX / m_tilesX;
	int cellsZ = lastZ / m_tilesY;
	int index = 0;

	cTGABitmap alpha;
	char path[0x200];
	strcpy(path, m_dir.m_name);
	strcat(path, "\\alpha1.tga");
	alpha.LoadFile(path, 1);
	unsigned int i;
	for (i = 0; i <= 4; i++) {
		sMaterialColour colour;
		unsigned char value = (unsigned char) (i * 30);
		colour.m_r = value;
		colour.m_g = value;
		colour.m_b = value;
		colour.m_a = 0xff;
		((sMaterialColour*) alpha.m_palette)[i] = colour;
	}

	for (; i < 0x10; i++) {
		sMaterialColour colour;
		colour.m_r = 0;
		colour.m_g = 0;
		colour.m_b = (unsigned char) (i * 30);
		colour.m_a = 0xff;
		((sMaterialColour*) alpha.m_palette)[i] = colour;
	}

	int tileW = cellsX + 1;
	m_tileW = tileW;
	int tileH = cellsZ + 1;
	m_tileH = tileH;

	int x;
	int z;
	for (x = 0; x < lastX; x += cellsX) {
		for (z = 0; z < lastZ; z += cellsZ) {
			tiles[index].m_originX = (short) x;
			tiles[index].m_originY = (short) z;
			tiles[index].m_level = 7;
			index++;
		}
	}

	sTerrainTile* tile = m_tiles;
	unsigned int t;
	for (t = 0; t < (unsigned int) m_tileCount; t++, tile++) {
		unsigned short maxH = 0;
		unsigned short minH = 0xffff;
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
					tile->m_level = m_unk0x1d8;
				}
			}
		}

		GetVertexPos(tile->m_originX, tile->m_originY, minH, (Vector*) &tile->m_corner[0].m_pos);
		GetVertexPos(tile->m_originX, tile->m_originY, maxH, (Vector*) &tile->m_corner[1].m_pos);
		GetVertexPos(tile->m_originX + cellsX, tile->m_originY, minH, (Vector*) &tile->m_corner[2].m_pos);
		GetVertexPos(tile->m_originX + cellsX, tile->m_originY, maxH, (Vector*) &tile->m_corner[3].m_pos);
		GetVertexPos(tile->m_originX, tile->m_originY + cellsZ, minH, (Vector*) &tile->m_corner[4].m_pos);
		GetVertexPos(tile->m_originX, tile->m_originY + cellsZ, maxH, (Vector*) &tile->m_corner[5].m_pos);
		GetVertexPos(tile->m_originX + cellsX, tile->m_originY + cellsZ, minH, (Vector*) &tile->m_corner[6].m_pos);
		GetVertexPos(tile->m_originX + cellsX, tile->m_originY + cellsZ, maxH, (Vector*) &tile->m_corner[7].m_pos);
		GetVertexPos(m_tileW / 2 + tile->m_originX, m_tileH / 2 + tile->m_originY, (minH + maxH) / 2, &tile->m_centre);
	}

	int cells = tileH * tileW;
	tile = m_tiles;
	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	sTerrainPoint* data = (sTerrainPoint*) mm->GetMemory(cells * m_tileCount * 8, "Mip0 sHMapPoint Data");
	m_unk0x4ae4 = data;
	int total = 0;
	for (t = 0; t < (unsigned int) m_tileCount; t++, tile++) {
		int used[16];
		memset(used, 0, sizeof(used));
		int l;
		for (x = tile->m_originX; x < tile->m_originX + m_tileW; x++) {
			for (z = tile->m_originY; z < tile->m_originY + m_tileH; z++) {
				for (l = 0; l < m_unk0x134; l++) {
					if (p_levels[l][z * m_width + x] > 1) {
						used[l] = 1;
					}
				}
			}
		}

		*(int*) tile->m_layers = -1;
		int count = 0;
		for (l = 0; l < m_unk0x134; l++) {
			if (used[l] != 0) {
				if (count >= 4) {
					overflow++;
				}
				else {
					tile->m_layers[count] = (signed char) l;
				}

				count++;
			}
		}

		if (count > 4) {
			MyPrintf("Too many layers in grid box %d:", t);
			for (l = 0; l < m_unk0x134; l++) {
				if (used[l] != 0) {
					MyPrintf("\tlayer %d", l);
				}
			}
		}

		GetSurfaceProps(&alpha, t, count);
		sTerrainPoint* dest = &data[t * cells];
		tile->m_mip[0].m_data = dest;
		total += count;
		tile->m_mip[0].m_width = (short) m_tileW;
		tile->m_mip[0].m_height = (short) m_tileH;
		for (z = tile->m_originY; z < tile->m_originY + m_tileH; z++) {
			for (x = tile->m_originX; x < tile->m_originX + m_tileW; x++) {
				*dest = m_points[z * m_width + x];
				for (lastX = 0; lastX < 4; lastX++) {		// the layer index reuses lastX (one variable in the original; res5, ilsolve E1)
					int layer = tile->m_layers[lastX];
					if (layer == -1) {
						break;
					}

					unsigned char* pixel = p_levels[layer] + z * m_width + x;
					switch (lastX) {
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
				}

				dest++;
			}
		}
	}

	char savePath[0x200];
	strcpy(savePath, m_dir.m_name);
	strcat(savePath, "\\terrain layers.tga");
	alpha.LoadHeader(savePath);
	if (overflow > 0) {
		FUN_004e7b50("Too many layers in a grid");
	}

	alpha.FUN_004f59c0();

	// Texture order: tiles with the same layers next to each other.
	sTerrainTile* first = m_tiles;
	mm = cMemorySystem::GetMemorySys();
	sTerrainTile** order = (sTerrainTile**) mm->GetMemory(m_tileCount * 4, "Texture ordering for terrain");
	m_unk0x4a7c = order;
	order[0] = first;
	for (i = 0; i < (unsigned int) m_tileCount; i++) {
		((sTerrainTile**) m_unk0x4a7c)[i] = &m_tiles[i];
	}

	unsigned int k;
	for (i = 0; i < (unsigned int) m_tileCount - 1; i++) {
		sTerrainTile** table = (sTerrainTile**) m_unk0x4a7c;
		sTerrainTile* previous = table[i];
		unsigned int b;
		for (b = i + 1; b < (unsigned int) m_tileCount; b++) {
			sTerrainTile* other = table[b];
			for (k = 0; k < 4; k++) {
				if (previous->m_layers[k] != other->m_layers[k]) {
					break;
				}
			}

			if (k == 4) {
				break;
			}
		}

		if (b < (unsigned int) m_tileCount && b != i + 1) {
			sTerrainTile* swap = table[b];
			sTerrainTile* other = table[i + 1];
			table[i + 1] = swap;
			((sTerrainTile**) m_unk0x4a7c)[b] = other;
		}
	}

	sTerrainTile* head = ((sTerrainTile**) m_unk0x4a7c)[0];
	head->m_same = 0;
	for (k = 0; k < 4; k++) {
		if (head->m_layers[k] == -1) {
			break;
		}
	}
	head->m_layerCount = (unsigned char) k;

	for (unsigned int u = 1; u < (unsigned int) m_tileCount; u++) {
		sTerrainTile* previous = ((sTerrainTile**) m_unk0x4a7c)[u - 1];
		sTerrainTile* current = ((sTerrainTile**) m_unk0x4a7c)[u];
		for (k = 0; k < 4; k++) {
			if (previous->m_layers[k] != current->m_layers[k]) {
				break;
			}
		}
		current->m_same = k == 4 ? -1 : 0;
		for (k = 0; k < 4; k++) {
			if (current->m_layers[k] == -1) {
				break;
			}
		}
		current->m_layerCount = (unsigned char) k;
	}
}

// A material colour built in a temporary and copied as one dword (the orig's byte stores to one
// stack slot, then a dword copy).
// rrh3: rule S29 - the vertex count is read through an inline returning unsigned short
// (`mov ax,[m]; and eax,0xffff`).
static inline unsigned short FUN_inline_VertexCount(cRenderGroup* p_mesh)
{
	return p_mesh->m_unk0x02;
}

inline sMaterialColour FUN_inline_MaterialColour(unsigned char p_r, unsigned char p_g, unsigned char p_b, unsigned char p_a)
{
	sMaterialColour c;
	c.m_r = p_r;
	c.m_g = p_g;
	c.m_b = p_b;
	c.m_a = p_a;
	return c;
}

// FUNCTION: LEGORACERS2 0x4c9fa0
void cTerrain2::CreateMip4Accels(cFile* p_file)
{
	int a;
	int b;
	int sx = m_tilesX / 16;
	int sy = m_tilesY / 16;
	sTerrainMeshSlot* q = m_meshes;
	for (a = 0; a < 16; a++) {
		for (b = 0; b < 16; b++) {
			q->m_rect[0] = sx * a;
			q->m_rect[1] = b * sy;
			q->m_rect[2] = q->m_rect[0] + sx;
			q->m_rect[3] = q->m_rect[1] + sy;
			q++;
		}
	}

	int cols = ((m_width / 16) / 8) + 1;
	int rows = ((m_height / 16) / 8) + 1;
	sTerrainMeshSlot* slot = m_meshes;
	int indexCount = (cols * 2 + 1) * (rows - 1) - 1;
	cIndexBufferView* ib = g_renderer->VTable0x100(1, indexCount);
	short* indices = (short*) cMemorySystem::GetMemorySys()->GetMemoryHigh(indexCount * 2, "Temp Mip4Accel PrimBuffer");

	int written = 0;
	int rowPairs = rows >> 1;
	short* p = indices;
	a = 0;
	sy = cols;
	while (rowPairs > 0) {
		if (cols > 0) {
			written += cols * 2;
			int n = cols;
			do {
				*p++ = (short) a;
				a++;
				*p++ = (short) sy;
				sy++;
				n--;
			} while (n != 0);
		}

		*p = p[-1];
		p++;
		written++;
		sy = (sy - 1) & 0xffff;
		a = (cols + sy) & 0xffff;
		if (cols > 0) {
			written += cols * 2;
			int n = cols;
			do {
				*p++ = (short) sy;
				sy--;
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
		sy = (cols + a) & 0xffff;
		rowPairs--;
	}

	if (written != indexCount) {
		Fatal("Wrong amount of indices allocated");
	}

	ib->VTable0x04(0, 0, 1);
	int bytes = indexCount * 2;
	short* dest = ib->m_unk0x14;
	COPY_VARS(dest, indices, bytes, copyIndices);
	ib->m_unk0x14 += indexCount;
	ib->VTable0x08(1, 1);
	cMemorySystem::GetMemorySys()->Free(indices);

	sMaterialParams params;
	params.m_blend = 0;
	params.m_diffuse = FUN_inline_MaterialColour(0, 0, 0, 0);
	params.m_ambient = FUN_inline_MaterialColour(0x70, 0x70, 0x70, 0x70);
	params.m_specular = FUN_inline_MaterialColour(0, 0, 0, 0);
	params.m_emissive = 0.0f;
	params.m_power = 0.0f;
	params.m_opacity = 0.0f;
	m_unk0x4a10 = g_renderer->FUN_004be050(&params, 0);

	char fileName[0x80];
	strcpy(fileName, "TerrainMipped.tga");
	sFileName path;
	m_dir.GetFileName(&path, fileName);

	char* cursor = 0;
	char* data = 0;
	if (p_file != 0) {
		int size = rows * cols << 13;
		cursor = (char*) cMemorySystem::GetMemorySys()->GetMemoryHigh(size, "Temporary file Mip4 data");
		p_file->FUN_004a2290(cursor, size, 1);
		data = cursor;
	}

	int vertexCount = rows * cols;
	int quadCount = indexCount - 2;
	int n = 0x100;
	do {
		slot->m_mesh.m_unk0x02 = (short) vertexCount;
		slot->m_mesh.m_unk0x00 = (short) quadCount;
		int material = m_unk0x4a10;
		slot->m_mesh.m_unk0x04 = material;
		cRenderGroup* mesh = &slot->m_mesh;
		mesh->m_unk0x0c = g_renderer->VTable0x44(0xb, FUN_inline_VertexCount(mesh), 1, 0);
		mesh->m_unk0x10 = ib;
		mesh->m_layers.m_mask = 0;
		mesh->m_layers.m_count = 0;
		mesh->m_layers.m_unk0x07 = 1;
		mesh->m_layers.FUN_inline_AddLayer(0, m_unk0x4a14, 0, 0);

		cVertexBufferView* vb = mesh->m_unk0x0c;
		vb->VTable0x04(0, 0, 1, 0);
		vb->VTable0x4c(0);
		int ci;
		for (ci = 0; ci < cols; ci++) {
			int ri;
			for (ri = 0; ri < rows; ri++) {
				if (p_file == 0) {
					int tx = slot->m_rect[0];
					a = slot->m_rect[1];
					int xi = ci;
					int zi = ri;
					sTerrainTile* tile;
					int ok;
					while (1) {
						tile = GetGridInfo(tx, a);
						int w = tile->m_mip[3].m_width;
						ok = 1;
						if (xi >= w) {
							tx++;
							xi += 1 - w;
							ok = 0;
						}

						int h = tile->m_mip[3].m_height;
						if (zi >= h) {
							a++;
							zi += 1 - h;
							continue;
						}

						if (ok == 0) {
							continue;
						}

						break;
					}

					sTerrainPoint* point = tile->m_mip[3].m_data + tile->m_mip[3].m_width * zi + xi;
					indexCount = tile->m_originX + xi * 8;
					rowPairs = tile->m_originY + zi * 8;
					Vector pos;
					GetVertexPos(indexCount, rowPairs, point->m_height, &pos);
					vb->VTable0x78(&pos);
					Vector normal;
					normal.m_x = (float) point->m_unk0x02 * 127.0f;
					normal.m_y = (float) point->m_unk0x03 * 127.0f;
					normal.m_z = (float) point->m_unk0x04 * 127.0f;
					normal.Normalise();
					vb->VTable0x80(&normal);
					float uv[2];
					uv[0] = (float) indexCount / m_width;
					uv[1] = (float) rowPairs / m_height;
					vb->VTable0x90(0, uv);
				} else {
					Vector pos;
					Vector normal;
					float uv[2];
					void* dst = &pos;
					COPY_VARS(dst, cursor, 0xc, copyPos);
					cursor += 0xc;
					dst = &normal;
					COPY_VARS(dst, cursor, 0xc, copyNormal);
					cursor += 0xc;
					dst = uv;
					COPY_VARS(dst, cursor, 8, copyUv);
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
		cMemorySystem::GetMemorySys()->Free(data);
	}
}

// FUNCTION: LEGORACERS2 0x4ca630
void cTerrain2::GetVertexPos(int p_x, int p_y, unsigned short p_height, Vector* p_out)
{
	p_out->m_x = (float) (p_x - (m_width >> 1));
	p_out->m_z = (float) (p_y - (m_height >> 1));
	p_out->m_y = (float) p_height;
	p_out->m_x = m_scaleX * p_out->m_x;
	p_out->m_y = (float) p_height * m_scaleY;
	p_out->m_z = m_scaleZ * p_out->m_z;
}

// FUNCTION: LEGORACERS2 0x4ca6a0
void cTerrain2::CreateMipLevels()
{
	int level;
	for (level = 1; level < 4; level++) {
		sMapGrid* prev = &m_tiles[0].m_mip[level - 1];
		if ((prev->m_width - 1) * (prev->m_height - 1) <= 4) {
			m_unk0x4aec = level;
			return;
		}

		if (level >= m_unk0x1d4) {
			m_unk0x1d4 = level + 1;
		}

		int mipWidth = (prev->m_width - 1) / 2 + 1;
		int mipHeight = (prev->m_height - 1) / 2 + 1;
		cMemorySystem* mm = cMemorySystem::GetMemorySys();
		sTerrainPoint* data = (sTerrainPoint*) mm->GetMemory(mipHeight * mipWidth * m_tileCount * 8, "MipX sHMapPoint Data");
		sTerrainTile* tile = m_tiles;
		for (int tileIndex = 0; tileIndex < m_tileCount; tileIndex++, tile++) {
			sMapGrid* mip = &tile->m_mip[level];
			mip->m_data = &data[tileIndex * mipHeight * mipWidth];
			sMapGrid* src = &tile->m_mip[level - 1];
			mip->m_width = (short) mipWidth;
			mip->m_height = (short) mipHeight;
			mip->m_edges = 0;
			for (int edge = 0; edge < 4; edge++) {
				(&mip->m_unk0x14)[edge] = 0;
				(&mip->m_unk0x0c)[edge] = 0;
			}
			for (int x = 0; x < mipWidth; x++) {
				for (int y = 0; y < mipHeight; y++) {
					CreateMipVertex(mip, src, x, y);
				}
			}
		}
	}

	m_unk0x4aec = level;
}

// FUNCTION: LEGORACERS2 0x4ca850
sTerrainTile* cTerrain2::GetGridInfo(int p_x, int p_y)
{
	return &m_tiles[m_tilesY * p_x + p_y];
}

// FUNCTION: LEGORACERS2 0x4ca880
void cTerrain2::GetGridVertices(cSourceVertexBuffer* p_out, int p_level, int p_x, int p_y, int* p_width, int* p_height)
{
	// Writes the positions of one tile's height points (or, for level -1, of its four corners) into p_out.
	sTerrainTile* tile = GetGridInfo(p_x, p_y);
	unsigned int level = p_level & ((p_level < 0) - 1);
	sMapGrid* mip = &tile->m_mip[level];
	int originX = tile->m_originX - (m_width >> 1);
	unsigned short* points = (unsigned short*) mip->m_data;
	int originZ = tile->m_originY - (m_height >> 1);
	*p_width = mip->m_width;
	*p_height = mip->m_height;
	p_out->m_cursor = p_out->m_data;
	if (p_level == -1) {
		*(Vector*) (p_out->m_posOffset + (int) p_out->m_cursor) = Vector((float) originX * m_scaleX, (float) *(unsigned short*) mip->m_data * m_scaleY, (float) originZ * m_scaleZ);
		p_out->m_cursor += p_out->m_stride;

		*(Vector*) (p_out->m_posOffset + (int) p_out->m_cursor) = Vector(
			(float) (originX - 1 + *p_width) * m_scaleX,
			(float) *(unsigned short*) ((char*) mip->m_data - 8 + *p_width * 8) * m_scaleY,
			(float) originZ * m_scaleZ
		);
		p_out->m_cursor += p_out->m_stride;

		*(Vector*) (p_out->m_posOffset + (int) p_out->m_cursor) = Vector(
			(float) originX * m_scaleX,
			(float) *(unsigned short*) ((char*) mip->m_data + (*p_height - 1) * *p_width * 8) * m_scaleY,
			(float) (*p_height - 1 + originZ) * m_scaleZ
		);
		p_out->m_cursor += p_out->m_stride;

		*(Vector*) (p_out->m_posOffset + (int) p_out->m_cursor) = Vector(
			(float) (*p_width - 1 + originX) * m_scaleX,
			(float) *(unsigned short*) ((char*) mip->m_data - 8 + *p_height * *p_width * 8) * m_scaleY,
			(float) (*p_height - 1 + originZ) * m_scaleZ
		);
		return;
	}

	for (int z = 0; z < *p_height; z++) {
		for (int x = 0; x < *p_width; x++, points += 4) {
			unsigned short height = *points;
			*(Vector*) (p_out->m_posOffset + (int) p_out->m_cursor) = Vector((float) ((x << level) + originX) * m_scaleX, (float) height * m_scaleY, (float) ((z << level) + originZ) * m_scaleZ);
			p_out->m_cursor += p_out->m_stride;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4cab90
void CreateMipVertex(sMapGrid* p_dst, sMapGrid* p_src, int p_x, int p_y)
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
			if (px >= 0 && py >= 0 && px < p_src->m_width && py < p_src->m_height
				&& ((p_x != 0 && p_x != p_dst->m_width - 1) || dx == 1)
				&& ((p_y != 0 && p_y != p_dst->m_height - 1) || dy == 1)) {
				if (dx == 1 && dy == 1) {
					centre = count;
				}

				points[count] = &p_src->m_data[p_src->m_width * py + px];
				weights[count] = kernel[dy + dx * 3];
				count++;
			}

		}
	}

	InterpolateHMapPoints(&p_dst->m_data[p_dst->m_width * p_y + p_x], points, weights, count, centre);
}

// FUNCTION: LEGORACERS2 0x4cace0
void InterpolateHMapPoints(sTerrainPoint* p_out, sTerrainPoint** p_points, int* p_weights, int p_count, int p_centre)
{
	int sumHeight = 0;
	int total = 0;
	int sum2 = 0;
	int sum3 = 0;
	int sum4 = 0;
	int weighted0 = 0;
	int weighted1 = 0;
	int weighted2 = 0;
	int weighted3 = 0;

	for (int i = 0; i < p_count; i++) {
		int weight = p_weights[i];
		sTerrainPoint* pt = p_points[i];
		total += weight;
		sumHeight += pt->m_height * weight;
		sum2 += pt->m_unk0x02 * weight;
		sum3 += pt->m_unk0x03 * weight;
		sum4 += pt->m_unk0x04 * weight;
		weighted0 += pt->m_bits.m_n0 * weight;
		weighted1 += pt->m_bits.m_n1 * weight;
		weighted2 += pt->m_bits.m_n2 * weight;
		weighted3 += pt->m_bits.m_n3 * weight;
	}

	p_out->m_height = (unsigned short) (sumHeight / total);
	p_out->m_unk0x02 = (char) (sum2 / total);
	p_out->m_unk0x03 = (char) (sum3 / total);
	p_out->m_unk0x04 = (char) (sum4 / total);
	p_out->m_bits.m_n0 = weighted0 / total;
	p_out->m_bits.m_n1 = weighted1 / total;
	p_out->m_bits.m_n2 = weighted2 / total;
	p_out->m_bits.m_n3 = weighted3 / total;
	p_out->m_flags = (p_points[p_centre]->m_flags ^ p_out->m_flags) & 0x7f ^ p_points[p_centre]->m_flags;
}

// FUNCTION: LEGORACERS2 0x4cae70
void FUN_004cae70(unsigned short* p_out, const unsigned short* p_in, const int* p_weights, int p_count, int p_centre)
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
void cTerrain2::CreateMipEdges()
{
	int i;
	for (i = 0; i < 4; i++) {
		sTerrainTile* tiles = m_tiles;
		if (i + 1 >= m_unk0x1d4) {
			break;
		}

		int x = tiles->m_mip[i].m_width;
		int height = tiles->m_mip[i].m_height;
		int perTile = (x + height) * 2;
		int count = m_tileCount;
		int level = x + tiles->m_mip[i].m_height;
		unsigned short* edges =
			(unsigned short*) cMemorySystem::GetMemorySys()->GetMemory(count * perTile * 2, "Terrain Edge Mip Data");
		int tileIndex = 0;
		for (x = 0; x < m_tilesX; x++) {
			for (int y = 0; y < m_tilesY; y++, tileIndex++) {
				sTerrainTile* tile = &m_tiles[tileIndex];
				GetGridInfo(x, y);
				sMapGrid* left = 0;
				sMapGrid* up = 0;
				if (x > 0) {
					left = &GetGridInfo(x - 1, y)->m_mip[i];
				}

				if (y > 0) {
					up = &GetGridInfo(x, y - 1)->m_mip[i];
				}

				sMapGrid* mip = &tile->m_mip[i];
				mip->m_unk0x12 = height;
				mip->m_unk0x16 = -1;
				mip->m_unk0x14 = -1;
				mip->m_unk0x0e = -1;
				mip->m_unk0x0c = -1;
				mip->m_edges = &edges[tileIndex * perTile];
				mip->m_unk0x18 = level;
				mip->m_unk0x10 = 0;
				mip->m_unk0x1a = level + height;
				if (left) {
					mip->m_unk0x0c = &left->m_edges[left->m_unk0x10] - mip->m_edges;
					mip->m_unk0x14 = &left->m_edges[left->m_unk0x18] - mip->m_edges;
				}

				if (up) {
					mip->m_unk0x0e = &up->m_edges[up->m_unk0x12] - mip->m_edges;
					mip->m_unk0x16 = &up->m_edges[up->m_unk0x1a] - mip->m_edges;
				}

				mip->CreateMipEdgeData(&tile->m_mip[i + 1]);
			}
		}
	}

	m_unk0x4ae8 = i;
}

// FUNCTION: LEGORACERS2 0x4cb100
void sMapGrid::CreateMipEdgeData(sMapGrid* p_next)
{
	int i = 0;
	m_flags.m_unk0x03 = 0;
	m_flags.m_unk0x02 = 0;
	m_flags.m_unk0x01 = 0;
	m_flags.m_unk0x00 = 0;
	for (i = 0; i < m_height; i++) {
		m_edges[m_unk0x10 + i] = m_data[m_width * (i + 1) - 1].m_height;
	}

	for (i = 0; i < m_width; i++) {
		m_edges[m_unk0x12 + i] = m_data[(m_height - 1) * m_width + i].m_height;
	}

	unsigned short* edge = m_edges + m_unk0x18;
	for (i = 0; i < m_height; i += 2) {
		short value = p_next->m_data[(i / 2 + 1) * p_next->m_width - 1].m_height;
		edge[i] = value;
		if (i != 0 && i + 2 < m_height) {
			edge[i] = value + 1;
		}
	}

	for (i = 1; i < m_height; i += 2) {
		int weights[2];
		unsigned short pair[2];
		weights[0] = 1;
		weights[1] = 1;
		pair[0] = p_next->m_data[(i / 2 + 1) * p_next->m_width - 1].m_height;
		pair[1] = p_next->m_data[((i + 1) / 2 + 1) * p_next->m_width - 1].m_height;
		FUN_004cae70(&edge[i], pair, weights, 2, 1);
		edge[i] = edge[i] + 1;
	}

	unsigned short* edge2 = m_edges + m_unk0x1a;
	for (i = 0; i < m_width; i += 2) {
		short value = p_next->m_data[(p_next->m_height - 1) * p_next->m_width + i / 2].m_height;
		edge2[i] = value;
		if (i != 0 && i + 2 < m_width) {
			edge2[i] = value + 1;
		}
	}

	for (i = 1; i < m_width; i += 2) {
		int weights[2];
		unsigned short pair[2];
		int row = (p_next->m_height - 1) * p_next->m_width;
		weights[0] = 1;
		weights[1] = 1;
		pair[0] = p_next->m_data[i / 2 + row].m_height;
		pair[1] = p_next->m_data[(i + 1) / 2 + row].m_height;
		FUN_004cae70(&edge2[i], pair, weights, 2, 1);
		edge2[i] = edge2[i] + 1;
	}
}

// FUNCTION: LEGORACERS2 0x4cb340
void sMapGrid::SetMipEdges(const sTerrainEdgeFlags* p_flags)
{
	if (*(const int*) p_flags != *(const int*) &m_flags) {
		int i;
		unsigned short* src;
		char flag;

		flag = p_flags->m_unk0x00;
		if (flag != m_flags.m_unk0x00) {
			int offset = m_unk0x0c;
			if (flag != 0) {
				offset = m_unk0x14;
			}
			src = m_edges + offset;
			m_flags.m_unk0x00 = flag;
			for (i = 0; i < m_height; i++, src++) {
				m_data[m_width * i].m_height = *src;
			}
		}

		flag = p_flags->m_unk0x02;
		if (flag != m_flags.m_unk0x02) {
			int offset = m_unk0x10;
			if (flag != 0) {
				offset = m_unk0x18;
			}
			src = m_edges + offset;
			m_flags.m_unk0x02 = flag;
			for (i = 0; i < m_height; i++, src++) {
				m_data[m_width * (i + 1) - 1].m_height = *src;
			}
		}

		flag = p_flags->m_unk0x01;
		if (flag != m_flags.m_unk0x01) {
			int offset = m_unk0x0e;
			if (flag != 0) {
				offset = m_unk0x16;
			}
			src = m_edges + offset;
			m_flags.m_unk0x01 = flag;
			for (i = 0; i < m_width; i++, src++) {
				m_data[i].m_height = *src;
			}
		}

		flag = p_flags->m_unk0x03;
		if (flag != m_flags.m_unk0x03) {
			int offset = m_unk0x12;
			if (flag != 0) {
				offset = m_unk0x1a;
			}
			src = m_edges + offset;
			m_flags.m_unk0x03 = flag;
			for (i = 0; i < m_width; i++, src++) {
				m_data[(m_height - 1) * m_width + i].m_height = *src;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4cb470
void cTerrain2::SetupMipDists()
{
	int count = m_tileCount;
	float diagonal = 0.0f;
	float flat = 0.0f;
	if (count > 0) {
		float* p = &m_tiles->m_corner[0].m_pos.m_x;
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
	SetupDynamicMipDists();
}

// GLOBAL: LEGORACERS2 0x5367fc
const float g_terrain2Base = 68.0f;

// FUNCTION: LEGORACERS2 0x4cb530
void cTerrain2::SetupDynamicMipDists()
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
	float* dist = &m_unk0x1dc[1];
	int i = 3;
	do {
		i--;
		*dist = dist[-1] + dist[-1];
		dist++;
	} while (i != 0);

	i = 4;
	dist = m_unk0x1dc;
	do {
		i--;
		*dist = *dist * *dist;
		dist++;
	} while (i != 0);
}

// FUNCTION: LEGORACERS2 0x4cb630
sTerrainPoint* cTerrain2::GetHeightmapPoint(int p_x, int p_y)
{
	sTerrainTile* tile = GetHeightMapGrid(p_x, p_y);
	sMapGrid* mip = &tile->m_mip[0];
	int dx = p_x - tile->m_originX;
	int dy = p_y - tile->m_originY;
	mip->SetMipEdges(&g_terrainNoEdges);
	return &mip->m_data[mip->m_width * dy + dx];
}

// FUNCTION: LEGORACERS2 0x4cb680
sTerrainTile* cTerrain2::GetHeightMapGrid(int p_x, int p_y)
{
	int tx = m_tilesX * p_x / m_width;
	return &m_tiles[tx * m_tilesY + m_tilesY * p_y / m_height];
}

// A cUnk0x54 virtual (slot 3 of vtable 0x536744): the surface under a sphere, built from the texture
// layers of the cells it covers.
// FUNCTION: LEGORACERS2 0x4cb6d0
void cTerrain2::GetSurfacePropsAtPos(sSurface* p_out, int p_pos, int p_radius)
{
	Vector local = *(Vector*) p_pos;
	Vector* origin = cObject::m_unk0x54->GetPos();
	local.m_x = local.m_x - origin->m_x;
	local.m_y = local.m_y - origin->m_y;
	local.m_z = local.m_z - origin->m_z;
	local.TransposedMatMul(*cObject::m_unk0x54->GetMatrix());
	int xMin, zMin, xMax, zMax;
	if (GetTerrainCoverage(&local, *(float*) &p_radius, &xMin, &zMin, &xMax, &zMax) != 0) {
		GetSurfacePropsCoverage(xMin, zMin, xMax, zMax, p_out);
	}
}

// FUNCTION: LEGORACERS2 0x4cb780
void cTerrain2::GetSurfacePropsCoverage(int p_xMin, int p_zMin, int p_xMax, int p_zMax, sSurface* p_out)
{
	float nx = 0.0f;
	float ny = 0.0f;
	float nz = 0.0f;
	float red = 0.0f;
	float green = 0.0f;
	float blue = 0.0f;
	int bestId = 0;
	float flagSet0 = 0.0f;
	float flagSet1 = 0.0f;
	float flagClear0 = 0.0f;
	float flagClear1 = 0.0f;
	float total = 0.0f;
	float best = -1.0f;
	for (int x = p_xMin; x <= p_xMax; x++) {
		for (int z = p_zMin; z <= p_zMax; z++) {
			sTerrainPoint* point = GetHeightmapPoint(x, z);
			sTerrainTile* tile = GetHeightMapGrid(x, z);
			for (int i = 0; i < 4; i++) {
				int layer = tile->m_layers[i];
				if (layer == -1) {
					break;
				}

				unsigned int nibble;
				switch (i) {
				case 0:
					nibble = point->m_bits.m_n0;
					break;
				case 1:
					nibble = point->m_bits.m_n1;
					break;
				case 2:
					nibble = point->m_bits.m_n2;
					break;
				case 3:
					nibble = point->m_bits.m_n3;
				}

				float weight = (float) (int) nibble;
				total = weight + total;
				sSurface* surface = ((cSurfaceManagerBase*) g_surfaceManager)->GetpSurface(m_unk0x4a90[layer]);
				nx = weight * surface->m_unk0x00 + nx;
				ny = weight * surface->m_unk0x04 + ny;
				nz = weight * surface->m_unk0x08 + nz;
				red = (float) surface->m_unk0x0c * weight + red;
				green = (float) surface->m_unk0x0d * weight + green;
				blue = (float) surface->m_unk0x0e * weight + blue;
				if (surface->m_unk0x12 & 1) {
					flagSet0 = weight + flagSet0;
				}
				else {
					flagClear0 = weight + flagClear0;
				}

				if (surface->m_unk0x12 & 2) {
					flagSet1 = weight + flagSet1;
				}
				else {
					flagClear1 = weight + flagClear1;
				}

				if (weight > best) {
					best = weight;
					bestId = surface->m_unk0x10;
				}
			}
		}
	}

	if (total < 0.0001f) {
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
		return;
	}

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
}

// FUNCTION: LEGORACERS2 0x4cbaa0
void cTerrain2::GetSurfaceProps(cTGABitmap* p_image, int p_index, int p_value)
{
	int tilesX = m_tilesX;
	int width = p_image->m_width;
	int cellWidth = (width - 1) / tilesX;
	int cellHeight = (p_image->m_height - 1) / m_tilesY;
	int col = p_index % tilesX;
	int row = p_index / tilesX;
	// Level(0): its `m_unk0x0d == 1` test is the original's dead `cmp cl,1` (b103).
	unsigned char* dst = p_image->FUN_inline_Level(0) + p_image->m_width * col * cellHeight + row * cellWidth;
	for (int y = 0; y < cellHeight; y++) {
		if (cellWidth > 0) {
			memset(dst, p_value, cellWidth);
		}
		dst += p_image->m_width;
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
void cTerrain2::ApplyOffsetHeights()
{
	sFileName path;
	m_dir.GetFileName(&path, "ModData.hmd");
	if (m_unk0x4adc != 0) {
		path.MakeNameTemporary();
	}

	int size = m_width * m_height * 2;
	m_unk0x4a88 = (unsigned short*) cMemorySystem::GetMemorySys()->GetMemory(size, "Terrain Mod Data");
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
						unsigned short* point;
						point = &m_points[m_width * y + x].m_height;
						unsigned short value = m_unk0x4a88[m_width * y + x];
						*point = (unsigned short) FUN_004cbb50(point, value);
						y++;
					} while (y < m_height);
				}

				x++;
			} while (x < m_width);
		}
	}
	else {
		if (GetApp()->VTable0x14() != 0) {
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

	if (GetApp()->VTable0x14() == 0) {
		cMemorySystem* mm = cMemorySystem::GetMemorySys();
		mm->Free(m_unk0x4a88);
		m_unk0x4a88 = 0;
	}
}

// GLOBAL: LEGORACERS2 0x536800
const float g_terrain2Inv765 = 1.0f / 765.0f;

// Brightness (mean of the colour channels) scaled by alpha, 0..1.
inline float FUN_inline_Coverage(const sTgaRgba& p_colour)
{
	return ((float) (p_colour.m_b + p_colour.m_g + p_colour.m_r) * g_terrain2Inv765) * ((float) p_colour.m_a * (1.0f / 255.0f));
}

// FUNCTION: LEGORACERS2 0x4cbd10
void cTerrain2::GetTerrainHoles()
{
	sFileName path;
	m_dir.GetFileName(&path, "newholes.tga");
	if (m_unk0x4ae0 != 0) {
		path.MakeNameTemporary();
	}

	cTGABitmap image;
	if (image.LoadFile(path.m_name, 0) == 0) {
		int x = 0;
		if (m_width > 0) {
			do {
				int y = 0;
				if (m_height > 0) {
					do {
						sTerrainPoint* point = &m_points[m_width * y + x];
						point->m_flags &= 0x7e;
						y++;
					} while (y < m_height);
				}

				x++;
			} while (x < m_width);
		}
	}
	else {
		int gridWidth = m_width;
		int xScale = (gridWidth - 1) / image.m_width;
		int gridHeight = m_height;
		int yScale = (gridHeight - 1) / image.m_height;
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
		if (gridWidth > 0) {
			do {
				int y = 0;
				if (gridHeight > 0) {
					do {
						sTerrainPoint* point = &m_points[m_width * y + x];
						if (x == 0 || y == 0) {
							point->m_flags &= 0x7e;
						}
						else {
							if (FUN_inline_Coverage(image.FUN_004f5cc0((x - 1) / xScale, (y - 1) / yScale)) < 0.5f) {
								point->m_flags &= 0x7e;
							}
							else {
								point->m_flags |= 0x81;
							}
						}

						gridHeight = m_height;
						y++;
					} while (y < gridHeight);
				}

				x++;
			} while (x < m_width);
		}
	}
}

// Writes TerrData.tdf: the pre-computed terrain (mip data, tile table, vertex buffers).
// FUNCTION: LEGORACERS2 0x4cbf30
void cTerrain2::WriteTerrainData()
{
	int levelData[4];
	sFileName path;
	m_dir.GetFileName(&path, "TerrData.tdf");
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

	memset(levelData, 0, sizeof(levelData));
	levelData[0] = (int) m_unk0x4ae4;
	file.Write(m_unk0x4ae4, ((m_height / m_tilesY) + 1) * ((m_width / m_tilesX) + 1) * m_tileCount * 8);

	int i;
	for (i = 1; i < m_unk0x4aec; i++) {
		sMapGrid* prev = &m_tiles->m_mip[i - 1];
		void* data = m_tiles->m_mip[i].m_data;
		levelData[i] = (int) data;
		file.Write(data, (((prev->m_height - 1) / 2 + 1) * ((prev->m_width - 1) / 2 + 1)) * m_tileCount * 8);
	}

	int edgeData[4];
	memset(edgeData, 0, sizeof(edgeData));
	for (i = 0; i < 4; i++) {
		if (i + 1 >= m_unk0x1d4) {
			break;
		}

		sTerrainTile* tiles = m_tiles;
		edgeData[i] = (int) tiles->m_mip[i].m_edges;
		file.Write(tiles->m_mip[i].m_edges, (tiles->m_mip[i].m_height + tiles->m_mip[i].m_width) * m_tileCount * 4);
	}

	int j;
	int t;
	for (j = 0; j < m_unk0x1d4; j++) {
		int edges = edgeData[j];
		int data = levelData[j];
		sTerrainTile* tiles = m_tiles;
		for (t = 0; t < m_tileCount; t++) {
			sMapGrid& mip = tiles[t].m_mip[j];
			*(int*) &mip.m_data -= data;
			*(int*) &mip.m_edges -= edges;
		}
	}

	file.Write(m_tiles, m_tileCount * 0x120);

	for (j = 0; j < m_unk0x1d4; j++) {
		int edges = edgeData[j];
		int data = levelData[j];
		sTerrainTile* tiles = m_tiles;
		for (t = 0; t < m_tileCount; t++) {
			sMapGrid& mip = tiles[t].m_mip[j];
			*(int*) &mip.m_data += data;
			*(int*) &mip.m_edges += edges;
		}
	}

	int base = (int) m_tiles;
	for (j = 0; j < m_tileCount; j++) {
		((int*) m_unk0x4a7c)[j] -= base;
	}

	file.Write(m_unk0x4a7c, m_tileCount << 2);

	base = (int) m_tiles;
	for (j = 0; j < m_tileCount; j++) {
		((int*) m_unk0x4a7c)[j] += base;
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

// Loads TerrData.tdf (the file written by WriteTerrainData) and builds the tiles and the meshes from it.
// FUNCTION: LEGORACERS2 0x4cc300
void cTerrain2::ReadTerrainData()
{
	int levelData[4];
	int k;
	for (k = 0; k < 4; k++) {
		levelData[k] = 0;
	}
	sFileName path;
	m_dir.GetFileName(&path, "TerrData.tdf");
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
	*(Vector*) &m_unk0x150 = *(Vector*) &m_scaleX;
	m_scaleY = ratio * m_scaleY;
	m_unk0x148 = 1.0f / m_scaleY;
	file.FUN_004a2290(&m_unk0x4aec, 4, 1);
	file.FUN_004a2290(&m_unk0x1d4, 4, 1);
	file.FUN_004a2290(&m_unk0x4ae8, 4, 1);

	int tilesSize = m_tileCount * 0x120;
	m_tiles = new sTerrainTile[m_tileCount];

	int mip0Size = ((m_height / m_tilesY) + 1) * ((m_width / m_tilesX) + 1) * m_tileCount * 8;
	m_unk0x4ae4 = cMemorySystem::GetMemorySys()->GetMemory(mip0Size, "Mip0 sHMapPoint Data - loaded");
	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	m_unk0x4a7c = mm->GetMemory(m_tileCount * 4, "Texture ordering for terrain - loaded");

	int w = m_width / m_tilesX + 1;
	int h = m_height / m_tilesY + 1;
	for (k = 1; k < m_unk0x4aec; k++) {
		w = (w - 1) / 2 + 1;
		h = (h - 1) / 2 + 1;
		int size = m_tileCount * h * w * 8;
		levelData[k] = (int) cMemorySystem::GetMemorySys()->GetMemory(size, "MipX sHMapPoint Data - loaded");
	}

	levelData[0] = (int) m_unk0x4ae4;
	file.FUN_004a2290(m_unk0x4ae4, mip0Size, 1);

	w = m_width / m_tilesX + 1;
	h = m_height / m_tilesY + 1;
	for (k = 1; k < m_unk0x4aec; k++) {
		w = (w - 1) / 2 + 1;
		h = (h - 1) / 2 + 1;
		file.FUN_004a2290((void*) levelData[k], m_tileCount * h * w * 8, 1);
	}

	int edgeData[4];
	for (k = 0; k < 4; k++) {
		edgeData[k] = 0;
	}
	w = m_width / m_tilesX;
	h = m_height / m_tilesY;
	w++;
	h++;
	for (k = 0; k < 4; k++) {
		if (k + 1 >= m_unk0x1d4) {
			break;
		}
		int size = (w + h) * m_tileCount * 4;
		void* edges = cMemorySystem::GetMemorySys()->GetMemory(size, "Terrain Edge Mip Data - loaded");
		edgeData[k] = (int) edges;
		file.FUN_004a2290(edges, size, 1);
		w = (w - 1) / 2 + 1;
		h = (h - 1) / 2 + 1;
	}

	file.FUN_004a2290(m_tiles, tilesSize, 1);

	int j;
	for (j = 0; j < m_unk0x1d4; j++) {
		int edges = edgeData[j];
		int data = levelData[j];
		sTerrainTile* tile = m_tiles;
		for (int t = 0; t < m_tileCount; t++) {
			sMapGrid* mip = &tile[t].m_mip[j];
			*(int*) &mip->m_data += data;
			*(int*) &mip->m_edges += edges;
		}
	}

	file.FUN_004a2290(m_unk0x4a7c, m_tileCount * 4, 1);
	int base = (int) m_tiles;
	for (j = 0; j < m_tileCount; j++) {
		((int*) m_unk0x4a7c)[j] += base;
	}

	CreateMip4Accels(&file);
}

// FUNCTION: LEGORACERS2 0x4cc7b0
int cTerrain2::DataFileExists()
{
	sFileName path;
	m_dir.GetFileName(&path, "TerrData.tdf");
	return cFile::FileExists(path.m_name);
}

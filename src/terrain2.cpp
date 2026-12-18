#include "speedconv.h"
#include "terrain2.h"

#include "file.h"
#include "maths.h"
#include "memmanager.h"
#include "model.h"
#include "occlusion.h"
#include "unk679e34.h"
#include "app.h"
#include "name.h"
#include "profile.h"
#include "asmmem.h"
#include "tgargba.h"

#include <math.h>
#include <stdio.h>
#include <string.h>
#include "surfacemanager.h"
#include "image.h"
#include "d3dbuffer.h"
#include "debug.h"
#include "platform.h"

// The terrain object: loading or building the tiles, their mip levels and meshes, and surface queries.

// GLOBAL: LEGORACERS2 0x67b670
cRegisterTerrain2 RegisterTerrain2 = cRegisterTerrain2("cTerrain2");

// GLOBAL: LEGORACERS2 0x5367e8
const float g_terrain2HeightScale = 0.015564915f;

// GLOBAL: LEGORACERS2 0x5367ec
const float g_terrain2HeightSum = 7.138562f;

// FUNCTION: LEGORACERS2 0x4c81e0
cTerrain2::cTerrain2(sInitTerrain2* p_desc)
	: cObject(tGeneral, (sObjectDesc*) p_desc, this), cAtomPhysics(this, &p_desc->m_placement), m_minHeight(-1), m_maxHeight(-1), m_holeMaxLevel(-1),
	  m_unk0x4a08(0), m_materialId(-1), m_mipMaterialId(-1), m_unk0x4a14(-1), m_rockTextureId(-1), m_collisionShell(0), m_occlusion(0),
	  m_heightMods(0), m_preOffsetHeights(0), m_unk0x4ad0(0), m_unk0x4ad4(0), m_unk0x4ad8(0)
{

	cAtomPhysics::SetPos(p_desc->m_placement.m_pos);
	cAtomPhysics::SetRot(p_desc->m_placement.m_rot);

	m_scale = p_desc->m_scale;
	m_invScale = Vector(1.0f / m_scale.m_x, 1.0f / m_scale.m_y, 1.0f / m_scale.m_z);
	m_tilesX = p_desc->m_tilesX;
	m_tilesY = p_desc->m_tilesY;
	m_tileCount = m_tilesY * m_tilesX;
	memcpy(m_textureRect, p_desc->m_unk0xf4, sizeof(m_textureRect));
	m_dir = p_desc->m_dir;
	m_material = p_desc->m_material;
	m_material.m_blend = (eTransparencyType) (m_material.m_opacity != 0.0f);
	m_useTempModData = p_desc->m_flags & 1;
	m_useTempHoles = (p_desc->m_flags >> 2) & 1;
	for (int i = 0; i < 16; i++) {
		m_surfacePropsCoverage[i] = p_desc->m_unk0x124[i];
	}
}

// Identity position and rotation; the terrain is placed by its own matrix.

inline cRenderTerrain::cRenderTerrain(cObject* p_owner, const char* p_name)
	: cRenderObject(p_owner, sFileName(p_name), &Vector(0.0f, 0.0f, 0.0f), &Quaternion(Vector(0.0f, 0.0f, 0.0f), 1.0f), 0), m_terrain(p_owner)
{
}

// match-only INLINE-PAD: stands in for missing real inline sites; with them cTextureBlend's constructor stays out of
// line inside `new cRenderGroup`, as in the original (notes/classes/cTerrain2.md).
static inline void FUN_inline_PadSites() {}

// FUNCTION: LEGORACERS2 0x4c84c0
void cTerrain2::InitialiseObject()
{
	if (!GetControl().GetMemAlloced()) {
		sFileName path;
		char name[0x80];
		m_pRenderObject = new cRenderTerrain(this, g_emptyName);

		m_materialId = gpRenderer->LoadMaterial(m_material, 1);
		m_unk0x4a08 = new cRenderGroup;
		m_unk0x4a08->FUN_inline_SetMaterial(m_materialId);

		int load = 1;
		if (cApplication::GetApp()->IsEditor()) {
			load = 0;
		}

		if (DataFileExists() == 0) {
			load = 0;
		}

		if (load != 0) {
			ReadTerrainData();
		} else {
			int found = 1;
			m_numTexLayers = 0;
			FUN_inline_PadSites(); FUN_inline_PadSites(); FUN_inline_PadSites(); FUN_inline_PadSites(); FUN_inline_PadSites(); FUN_inline_PadSites(); // match-only INLINE-PAD x6
			while (1) {
				sprintf(name, "Texture%i.tga", m_numTexLayers + 1);
				m_dir.GetFileName(path, name);
				cFile(path.m_name, tFileRead, &found);

				if (found == 0) {
					break;
				}

				sprintf(name, "Alpha%i.tga", m_numTexLayers + 1);
				m_dir.GetFileName(path, name);
				cFile(path.m_name, tFileRead, &found);

				if (found == 0) {
					break;
				}

				m_numTexLayers++;
			}

			if (m_numTexLayers < 1) {
				Fatal("NumTexLayers < 1");
			}
		}

		m_dir.GetFileName(path, "DRILLER_ROCK.TGA");
		m_rockTextureId = gpRenderer->LoadTexture(path.m_name, tMapTypeBase, -1, 1, 1);

		for (int i = 0; i < m_numTexLayers; i++) {
			sprintf(name, "Texture%i.tga", i + 1);
			m_dir.GetFileName(path, name);
			m_layerIds[i] = gpRenderer->LoadTexture(path.m_name, tMapTypeBase, -1, 1, 1);
		}

		m_unk0x4a08->FUN_inline_GetLayers()->FUN_inline_AddLayer(0, m_layerIds[0], 0, 0);

		cAtomPhysics* body;
		if (load != 0) {
			cCollisionShell* shell = cCollisionSystem::AddTerrain(this);
			body = cObject::m_pPhysicsObject;
			m_collisionShell = shell;
			body->m_pCollObject = cCollisionSystem::Add((cCollisionShell*) shell, body);
			cObject::UpdateCollObjectPosition();

			sFileName occName;
			m_dir.GetFileName(occName, "Occlusion Data");
			cOcclusionDeterminer* occ = new cOcclusionDeterminer(occName.m_name, *this, 0x20, 0);
			m_occlusion = occ;
			SetupMipDists();
		}
		else {
			cTGABitmap tga;
			sFileName mapName;
			m_dir.GetFileName(mapName, "HeightMap.tga");
			tga.LoadFile(mapName.m_name, 1);
			m_width = tga.GetWidth();
			m_height = tga.GetHeight();
			m_halfWidth = (float) (m_width >> 1);
			m_halfHeight = (float) (m_height >> 1);
			cMemorySystem* mm = cMemorySystem::GetMemorySys();
			m_points = (sHMapPoint*) mm->GetMemoryHigh(m_height * m_width * 8, "Terrain Height Data");

			unsigned char* pixels = tga.GetMipMapData(0);
			int x;
			for (x = 0; x < m_width; x++) {
				int y;
				for (y = 0; y < m_height; y++) {
					int sum = 0;
					int height = m_height;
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
							if (cy >= height) {
								cy = height - 1;
							}

							sum += pixels[cy * height + cx];
						}
					}

					float average = (float) sum * g_terrain2HeightSum;
					int h = FloatToInt(average);
					GetPoint(x, y)->m_height = (unsigned short) (h + 0x1fff);
				}
			}

			float sy = m_scale.m_y;
			float scaleY = g_terrain2HeightScale * sy;
			m_baseScale = m_scale;
			m_scale.m_y = scaleY;
			m_invScale.m_y = 1.0f / scaleY;
			ApplyOffsetHeights();

			Vector normal;
			for (x = 0; x < m_width; x++) {
				int y;
				for (y = 0; y < m_height; y++) {
					CalcSurfaceNormal(normal, x, y);
					normal *= 127.0f;
					sHMapPoint* point = GetPoint(x, y);
					point->m_normalX = (char) (int) normal.m_x;
					point->m_normalY = (char) (int) normal.m_y;
					point->m_normalZ = (char) (int) normal.m_z;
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
			m_numLodLevels = 1;
			eInitEditorData();

			level = &levels[15];
			k = 16;
			do {
				mm = cMemorySystem::GetMemorySys();
				mm->FreeMemory(*level);
				level--;
				k--;
			} while (k != 0);

			mm = cMemorySystem::GetMemorySys();
			mm->FreeMemory(m_points);
			m_points = 0;
			SetupMipDists();
			CreateMipLevels();
			CreateMipEdges();
			CreateMip4Accels(0);

			cCollisionShell* shell = cCollisionSystem::AddTerrain(this);
			body = cObject::m_pPhysicsObject;
			m_collisionShell = shell;
			body->m_pCollObject = cCollisionSystem::Add((cCollisionShell*) shell, body);
			cObject::UpdateCollObjectPosition();

			sFileName occName;
			m_dir.GetFileName(occName, "Occlusion Data");
			cOcclusionDeterminer* occ = new cOcclusionDeterminer(occName.m_name, *this, 0x20, 0);
			m_occlusion = occ;
			WriteTerrainData();
		}

		m_invTileSizeX = 1.0f / ((float) (m_tileW - 1) * m_scale.m_x);
		m_invTileSizeZ = 1.0f / ((float) (m_tileH - 1) * m_scale.m_z);
		m_matrix.Transpose(*cObject::m_pPhysicsObject->GetRotationMat());
		m_offset.m_y = 0.0f;
		m_offset.m_x = (float) (m_tileW - 1) * m_tilesX * m_scale.m_x * 0.5f;
		m_offset.m_z = (float) (m_tileH - 1) * m_tilesY * m_scale.m_z * 0.5f;

		Quaternion* rot = cObject::m_pPhysicsObject->GetQuaternion();
		float w = rot->R;
		int axisAligned = (w == 1.0f && AbsBits(-rot->V.m_x) <= 0.0001f && AbsBits(-rot->V.m_y) <= 0.0001f && AbsBits(-rot->V.m_z) <= 0.0001f) ? 1 : 0;

		m_rotated = (axisAligned == 0);
		if (m_rotated == 1) {
			m_origin = m_offset;
			gpRenderer->AddTerrainToShadowList(this);
		} else {
			Vector* pos = cObject::m_pPhysicsObject->GetPosition();
			m_origin = *pos;
			m_origin -= m_offset;
			gpRenderer->AddTerrainToShadowList(this);
		}
	}

	cObject::InitialiseObject();
	cCollisionSystem::EnableCollisions(GetCollisionObject());
	m_minHeight = 10000000;
	m_maxHeight = 0xff676980;
	int x;
	for (x = 0; x < m_width; x++) {
		int y;
		for (y = 0; y < m_height; y++) {
			sHMapPoint* point = GetHeightmapPoint(x, y);
			if (point->m_height < m_minHeight) {
				m_minHeight = point->m_height;
			}
			if (point->m_height > m_maxHeight) {
				m_maxHeight = point->m_height;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4c8fe0
void cTerrain2::ShutDownObject()
{
	cObject::ShutDownObject();
	if (!GetControl().GetNeedsIniting()) {
		gpRenderer->RemoveTerrainFromShadowList(this);
		sTerrainFreed* shell = m_occlusion;
		if (shell != 0) {
			delete shell;
			m_occlusion = 0;
		}

		if (m_collisionShell == 0) {
			Fatal("Terrain should have a collision shell.");
		}

		cCollisionSystem::Delete(cObject::m_pPhysicsObject->m_pCollObject);
		cCollisionSystem::FreeMemory(m_collisionShell);
		int i;
		for (i = 1; i < 0x100; i++) {
			m_meshes[i].m_mesh.m_pPrimitiveBuffer = 0;
		}

		for (i = 0xff; i >= 0; i--) {
			m_meshes[i].m_mesh.m_pVertexBuffer->Delete();
			m_meshes[i].m_mesh.m_pVertexBuffer = 0;
		}

		gpRenderer->UnloadMaterial(m_mipMaterialId);
		m_meshes[0].m_mesh.m_pPrimitiveBuffer->Delete();
		m_meshes[0].m_mesh.m_pPrimitiveBuffer = 0;
		int& cnt = m_numEdgeMips; // UNSURE-REF: reference local reproduces original order; author intent unverified
		for (i = cnt - 1; i >= 0; i--) {
			sMapGrid* mip = &m_tiles->m_mip[i];
			cMemorySystem* mm = cMemorySystem::GetMemorySys();
			mm->FreeMemory(mip->m_edges);
		}

		for (i = m_numMips - 1; i >= 1; i--) {
			cMemorySystem::GetMemorySys()->FreeMemory(m_tiles->m_mip[i].m_data);
		}

		cMemorySystem* mm = cMemorySystem::GetMemorySys();
		mm->FreeMemory(m_textureOrder);
		mm = cMemorySystem::GetMemorySys();
		mm->FreeMemory(m_mip0Data);
		delete[] m_tiles;
		for (i = m_numTexLayers - 1; i >= 0; i--) {
			gpRenderer->UnloadTexture(m_layerIds[i], 1);
		}

		gpRenderer->UnloadTexture(m_rockTextureId, 1);
		if (m_preOffsetHeights != 0) {
			if (m_unk0x4ad8 != 0) {
				eWriteDataToDisk(0);
			}

			mm = cMemorySystem::GetMemorySys();
			mm->FreeMemory(m_preOffsetHeights);
			m_preOffsetHeights = 0;
		}

		if (m_heightMods != 0) {
			mm = cMemorySystem::GetMemorySys();
			mm->FreeMemory(m_heightMods);
			m_heightMods = 0;
		}

		cRenderGroup* mesh = m_unk0x4a08;
		if (mesh != 0) {
			delete mesh;
		}

		gpRenderer->UnloadMaterial(m_materialId);
	}

	DeleteRenderObject();
}

// FUNCTION: LEGORACERS2 0x4c9210
cTerrain2::~cTerrain2()
{
}

// FUNCTION: LEGORACERS2 0x4c9260
void cTerrain2::CalcSurfaceNormal(Vector& p_out, int p_x, int p_y)
{
	sHMapPoint* point = m_points + (m_width * p_y + p_x);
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

	// A separate `down` local, like left / up / right (reassigning centre changes register allocation).
	unsigned int down;
	if (p_y == m_height - 1) {
		down = centre;
	}
	else {
		down = point[m_height].m_height;
	}

	int dz = down - up;
	int dx = right - left;
	// The edge along x is built before the edge along z (the order affects the cross product's load order).
	Vector edgeX(m_scale.m_x + m_scale.m_x, (float) dx * m_scale.m_y, 0.0f);
	Vector edgeZ(0.0f, (float) dz * m_scale.m_y, m_scale.m_z + m_scale.m_z);
	p_out.Cross(edgeZ, edgeX);
	p_out.Normalise();
	if (p_out.m_y < 0.0f) {
		Fatal("Negative y?");
	}
}

// FUNCTION: LEGORACERS2 0x4c9370
void cTerrain2::CreateLayerAlphaTempInf(unsigned char** p_out)
{
	cTGABitmap layers[16];
	int i;
	for (i = 0; i < m_numTexLayers; i++) {
		char name[0x80];
		sprintf(name, "Alpha%i.tga", i + 1);
		sFileName path;
		m_dir.GetFileName(path, name);
		layers[i].LoadFile(path.m_name, 1);
	}

	for (int x = 0; x < m_width; x++) {
		for (int y = 0; y < m_height; y++) {
			float weights[16];
			int j;
			for (j = 0; j < 16; j++) {
				weights[j] = 0.0f;
			}

			int count = m_numTexLayers;
			for (int layer = 0; layer < count; layer++) {
				// Level 0 through GetMipMapData(0): its single-level test remains as a dead compare.
				unsigned int index = layers[layer].GetMipMapData(0)[m_width * y + x];
				unsigned char* palette = layers[layer].GetPalette();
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
		((sMaterialColour*) alpha.GetPalette())[i] = colour;
	}

	for (; i < 0x10; i++) {
		sMaterialColour colour;
		colour.m_r = 0;
		colour.m_g = 0;
		colour.m_b = (unsigned char) (i * 30);
		colour.m_a = 0xff;
		((sMaterialColour*) alpha.GetPalette())[i] = colour;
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
				sHMapPoint* point = &m_points[z * m_width + x];
				unsigned short h = point->m_height;
				if (h > maxH) {
					maxH = h;
				}

				if (h < minH) {
					minH = h;
				}

				if (x != tile->m_originX && z != tile->m_originY && (point->m_flags & 0x80) != 0) {
					tile->m_level = m_holeMaxLevel;
				}
			}
		}

		GetVertexPos(tile->m_originX, tile->m_originY, minH, *((Vector*) &tile->m_corner[0].m_pos));
		GetVertexPos(tile->m_originX, tile->m_originY, maxH, *((Vector*) &tile->m_corner[1].m_pos));
		GetVertexPos(tile->m_originX + cellsX, tile->m_originY, minH, *((Vector*) &tile->m_corner[2].m_pos));
		GetVertexPos(tile->m_originX + cellsX, tile->m_originY, maxH, *((Vector*) &tile->m_corner[3].m_pos));
		GetVertexPos(tile->m_originX, tile->m_originY + cellsZ, minH, *((Vector*) &tile->m_corner[4].m_pos));
		GetVertexPos(tile->m_originX, tile->m_originY + cellsZ, maxH, *((Vector*) &tile->m_corner[5].m_pos));
		GetVertexPos(tile->m_originX + cellsX, tile->m_originY + cellsZ, minH, *((Vector*) &tile->m_corner[6].m_pos));
		GetVertexPos(tile->m_originX + cellsX, tile->m_originY + cellsZ, maxH, *((Vector*) &tile->m_corner[7].m_pos));
		GetVertexPos(m_tileW / 2 + tile->m_originX, m_tileH / 2 + tile->m_originY, (minH + maxH) / 2, tile->m_centre);
	}

	int cells = tileH * tileW;
	tile = m_tiles;
	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	sHMapPoint* data = (sHMapPoint*) mm->GetMemory(cells * m_tileCount * 8, "Mip0 sHMapPoint Data");
	m_mip0Data = data;
	int total = 0;
	for (t = 0; t < (unsigned int) m_tileCount; t++, tile++) {
		int used[16];
		memset(used, 0, sizeof(used));
		int l;
		for (x = tile->m_originX; x < tile->m_originX + m_tileW; x++) {
			for (z = tile->m_originY; z < tile->m_originY + m_tileH; z++) {
				for (l = 0; l < m_numTexLayers; l++) {
					if (p_levels[l][z * m_width + x] > 1) {
						used[l] = 1;
					}
				}
			}
		}

		tile->m_layerWord = -1;
		int count = 0;
		for (l = 0; l < m_numTexLayers; l++) {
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
			for (l = 0; l < m_numTexLayers; l++) {
				if (used[l] != 0) {
					MyPrintf("\tlayer %d", l);
				}
			}
		}

		GetSurfaceProps(&alpha, t, count);
		sHMapPoint* dest = &data[t * cells];
		tile->m_mip[0].m_data = dest;
		total += count;
		tile->m_mip[0].m_width = (short) m_tileW;
		tile->m_mip[0].m_height = (short) m_tileH;
		for (z = tile->m_originY; z < tile->m_originY + m_tileH; z++) {
			for (x = tile->m_originX; x < tile->m_originX + m_tileW; x++) {
				*dest = m_points[z * m_width + x];
				for (lastX = 0; lastX < 4; lastX++) {		// the layer index reuses the lastX variable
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
		ShowErrorBox("Too many layers in a grid");
	}

	alpha.ReleaseBitmap();

	// Texture order: tiles with the same layers next to each other.
	sTerrainTile* first = m_tiles;
	mm = cMemorySystem::GetMemorySys();
	sTerrainTile** order = (sTerrainTile**) mm->GetMemory(m_tileCount * 4, "Texture ordering for terrain");
	m_textureOrder = order;
	order[0] = first;
	for (i = 0; i < (unsigned int) m_tileCount; i++) {
		m_textureOrder[i] = &m_tiles[i];
	}

	unsigned int k;
	for (i = 0; i < (unsigned int) m_tileCount - 1; i++) {
		sTerrainTile** table = m_textureOrder;
		sTerrainTile* previous = table[i];
		unsigned int next = i + 1;
		unsigned int b;
		for (b = next; b < (unsigned int) m_tileCount; b++) {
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

		if (b < (unsigned int) m_tileCount && b != next) {
			sTerrainTile* swap = table[b];
			sTerrainTile* other = table[next];
			table[next] = swap;
			m_textureOrder[b] = other;
		}
	}

	sTerrainTile* head = m_textureOrder[0];
	head->m_same = 0;
	for (k = 0; k < 4; k++) {
		if (head->m_layers[k] == -1) {
			break;
		}
	}
	head->m_layerCount = (unsigned char) k;

	for (unsigned int u = 1; u < (unsigned int) m_tileCount; u++) {
		sTerrainTile* previous = m_textureOrder[u - 1];
		sTerrainTile* current = m_textureOrder[u];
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

// A material colour from its four channels.
inline sMaterialColour MakeMaterialColour(unsigned char p_r, unsigned char p_g, unsigned char p_b, unsigned char p_a)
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
			q->m_rect[0] = a * sx;
			q->m_rect[1] = sy * b;
			q->m_rect[2] = q->m_rect[0] + sx;
			q->m_rect[3] = q->m_rect[1] + sy;
			q++;
		}
	}

	int cols = ((m_width / 16) / 8) + 1;
	int rows = ((m_height / 16) / 8) + 1;
	sTerrainMeshSlot* slot = m_meshes;
	int indexCount = (cols * 2 + 1) * (rows - 1) - 1;
	cPrimitiveBuffer* ib = gpRenderer->CreatePrimitiveBuffer(tTriangleStripPrimitive, indexCount);
	unsigned short* indices = (unsigned short*) cMemorySystem::GetMemorySys()->GetMemoryHigh(indexCount * 2, "Temp Mip4Accel PrimBuffer");

	int written = 0;
	unsigned short* p = indices;
	int v0 = 0;
	int v1 = cols;
	for (a = rows >> 1; a > 0; a--) {
		for (int i = 0; i < cols; i++) {
			*p++ = (short) v0;
			v0++;
			*p++ = (short) v1;
			v1++;
			written += 2;
		}

		*p = p[-1];
		p++;
		written++;
		v0 = (unsigned short) (v1 - 1);
		v1 = (unsigned short) (v0 + cols);
		for (int j = 0; j < cols; j++) {
			*p++ = (short) v0;
			v0--;
			*p++ = (short) v1;
			v1--;
			written += 2;
		}

		if (a == 1) {
			*p = p[-1];
			p++;
			written++;
		}

		v0 = (unsigned short) (v1 + 1);
		v1 = (unsigned short) (v0 + cols);
	}

	if (written != indexCount) {
		Fatal("Wrong amount of indices allocated");
	}

	ib->Open(0, 0, 1);
	int bytes = indexCount * 2;
	unsigned short* dest = ib->m_currentIndices;
	COPY_VARS(dest, indices, bytes, copyIndices);
	ib->m_currentIndices += indexCount;
	ib->Close(1, 1);
	cMemorySystem::GetMemorySys()->FreeMemory(indices);

	cShadeProps params;
	params.m_blend = tNotTransparent;
	params.m_diffuse = MakeMaterialColour(0, 0, 0, 0);
	params.m_ambient = MakeMaterialColour(0x70, 0x70, 0x70, 0x70);
	params.m_specular = MakeMaterialColour(0, 0, 0, 0);
	params.m_emissive = 0.0f;
	params.m_power = 0.0f;
	params.m_opacity = 0.0f;
	m_mipMaterialId = gpRenderer->LoadMaterial(params, 0);

	char fileName[0x80];
	strcpy(fileName, "TerrainMipped.tga");
	sFileName path;
	m_dir.GetFileName(path, fileName);

	char* cursor = 0;
	char* data = 0;
	if (p_file != 0) {
		int size = rows * cols << 13;
		cursor = (char*) cMemorySystem::GetMemorySys()->GetMemoryHigh(size, "Temporary file Mip4 data");
		p_file->Read(cursor, size, 1);
		data = cursor;
	}

	int vertexCount = rows * cols;
	int quadCount = indexCount - 2;
	for (int i = 0; i < 0x100; i++) {
		slot->m_mesh.m_numVertices = (short) vertexCount;
		slot->m_mesh.m_numFaces = (short) quadCount;
		int material = m_mipMaterialId;
		slot->m_mesh.m_material = material;
		cRenderGroup* mesh = &slot->m_mesh;
		mesh->m_pVertexBuffer = gpRenderer->CreateVertexBuffer(0xb, mesh->FUN_inline_GetNumVertices(), 1, 0);
		mesh->m_pPrimitiveBuffer = ib;
		mesh->FUN_inline_GetLayers()->m_effects = 0;
		mesh->FUN_inline_GetLayers()->m_numEffects = 0;
		mesh->FUN_inline_GetLayers()->m_numCoords = 1;
		mesh->FUN_inline_GetLayers()->FUN_inline_AddLayer(0, m_unk0x4a14, 0, 0);

		cVertexBuffer* vb = mesh->m_pVertexBuffer;
		vb->Open(0, 0, 1, 0);
		vb->SetVertex(0);
		for (int ci = 0; ci < cols; ci++) {
			for (int ri = 0; ri < rows; ri++) {
				if (p_file == 0) {
					int tx = slot->m_rect[0];
					int tz = slot->m_rect[1];
					int xi = ci;
					int zi = ri;
					sTerrainTile* tile;
					int ok;
					while (1) {
						tile = GetGridInfo(tx, tz);
						int w = tile->m_mip[3].m_width;
						ok = 1;
						if (xi >= w) {
							tx++;
							xi += 1 - w;
							ok = 0;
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

					sHMapPoint* point = tile->m_mip[3].m_data + tile->m_mip[3].m_width * zi + xi;
					int x = tile->m_originX + xi * 8;
					int z = tile->m_originY + zi * 8;
					Vector pos;
					GetVertexPos(x, z, point->m_height, pos);
					vb->SetVector(pos);
					Vector normal;
					normal.m_x = (float) point->m_normalX * 127.0f;
					normal.m_y = (float) point->m_normalY * 127.0f;
					normal.m_z = (float) point->m_normalZ * 127.0f;
					normal.Normalise();
					vb->SetNormal(normal);
					cTextureUV uv;
					uv.m_u = (float) x / m_width;
					uv.m_v = (float) z / m_height;
					vb->SetTextureCoord(0, uv);
				} else {
					Vector pos;
					Vector normal;
					cTextureUV uv;
					void* dp = &pos;
					COPY_VARS(dp, cursor, 0xc, copyPos);
					cursor += 0xc;
					void* dn = &normal;
					COPY_VARS(dn, cursor, 0xc, copyNormal);
					cursor += 0xc;
					void* du = &uv;
					COPY_VARS(du, cursor, 8, copyUv);
					cursor += 8;
					vb->SetVector(pos);
					vb->SetNormal(normal);
					vb->SetTextureCoord(0, uv);
				}

				vb->SetNextVertex();
			}
		}

		vb->Close(1);
		gpRenderer->FinaliseRenderGroup(*mesh);
		slot++;
	}

	if (p_file != 0) {
		cMemorySystem::GetMemorySys()->FreeMemory(data);
	}
}

// FUNCTION: LEGORACERS2 0x4ca630
void cTerrain2::GetVertexPos(int p_x, int p_y, unsigned short p_height, Vector& p_out)
{
	p_out.m_x = (float) (p_x - (m_width >> 1));
	p_out.m_z = (float) (p_y - (m_height >> 1));
	p_out.m_y = (float) p_height;
	p_out.m_x = m_scale.m_x * p_out.m_x;
	p_out.m_y = (float) p_height * m_scale.m_y;
	p_out.m_z = m_scale.m_z * p_out.m_z;
}

// FUNCTION: LEGORACERS2 0x4ca6a0
void cTerrain2::CreateMipLevels()
{
	int level;
	for (level = 1; level < 4; level++) {
		sMapGrid* prev = &m_tiles[0].m_mip[level - 1];
		if ((prev->m_width - 1) * (prev->m_height - 1) <= 4) {
			m_numMips = level;
			return;
		}

		if (level >= m_numLodLevels) {
			m_numLodLevels = level + 1;
		}

		int mipWidth = (prev->m_width - 1) / 2 + 1;
		int mipHeight = (prev->m_height - 1) / 2 + 1;
		cMemorySystem* mm = cMemorySystem::GetMemorySys();
		sHMapPoint* data = (sHMapPoint*) mm->GetMemory(mipHeight * mipWidth * m_tileCount * 8, "MipX sHMapPoint Data");
		sTerrainTile* tile = m_tiles;
		for (int tileIndex = 0; tileIndex < m_tileCount; tileIndex++, tile++) {
			sMapGrid* mip = &tile->m_mip[level];
			mip->m_data = &data[tileIndex * mipHeight * mipWidth];
			sMapGrid* src = &tile->m_mip[level - 1];
			mip->m_width = (short) mipWidth;
			mip->m_height = (short) mipHeight;
			mip->m_edges = 0;
			for (int edge = 0; edge < 4; edge++) {
				(&mip->m_minXCoarseEdge)[edge] = 0;
				(&mip->m_minXEdge)[edge] = 0;
			}
			for (int x = 0; x < mipWidth; x++) {
				for (int y = 0; y < mipHeight; y++) {
					CreateMipVertex(mip, src, x, y);
				}
			}
		}
	}

	m_numMips = level;
}

// FUNCTION: LEGORACERS2 0x4ca850
sTerrainTile* cTerrain2::GetGridInfo(int p_x, int p_y)
{
	return &m_tiles[m_tilesY * p_x + p_y];
}

// FUNCTION: LEGORACERS2 0x4ca880
void cTerrain2::GetGridVertices(cSourceVertexBuffer* p_out, int p_level, int p_x, int p_y, int& p_width, int& p_height)
{
	// Writes the positions of one tile's height points (or, for level -1, of its four corners) into p_out.
	sTerrainTile* tile = GetGridInfo(p_x, p_y);
	unsigned int level = p_level & ((p_level < 0) - 1);
	sMapGrid* mip = &tile->m_mip[level];
	int originX = tile->m_originX - (m_width >> 1);
	sHMapPoint* points = mip->m_data;
	int originZ = tile->m_originY - (m_height >> 1);
	p_width = mip->m_width;
	p_height = mip->m_height;
	p_out->m_cursor = p_out->m_data;
	if (p_level == -1) {
		*p_out->GetVector() = Vector((float) originX * m_scale.m_x, (float) mip->m_data[0].m_height * m_scale.m_y, (float) originZ * m_scale.m_z);
		p_out->m_cursor += p_out->m_stride;

		*p_out->GetVector() = Vector(
			(float) (originX - 1 + p_width) * m_scale.m_x,
			(float) mip->m_data[p_width - 1].m_height * m_scale.m_y,
			(float) originZ * m_scale.m_z
		);
		p_out->m_cursor += p_out->m_stride;

		*p_out->GetVector() = Vector(
			(float) originX * m_scale.m_x,
			(float) mip->m_data[(p_height - 1) * p_width].m_height * m_scale.m_y,
			(float) (p_height - 1 + originZ) * m_scale.m_z
		);
		p_out->m_cursor += p_out->m_stride;

		*p_out->GetVector() = Vector(
			(float) (p_width - 1 + originX) * m_scale.m_x,
			(float) mip->m_data[p_height * p_width - 1].m_height * m_scale.m_y,
			(float) (p_height - 1 + originZ) * m_scale.m_z
		);
		return;
	}

	for (int z = 0; z < p_height; z++) {
		for (int x = 0; x < p_width; x++, points++) {
			unsigned short height = points->m_height;
			*p_out->GetVector() = Vector((float) ((x << level) + originX) * m_scale.m_x, (float) height * m_scale.m_y, (float) ((z << level) + originZ) * m_scale.m_z);
			p_out->m_cursor += p_out->m_stride;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4cab90
void CreateMipVertex(sMapGrid* p_dst, sMapGrid* p_src, int p_x, int p_y)
{
	int kernel[9];
	int weights[9];
	sHMapPoint* points[9];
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
void InterpolateHMapPoints(sHMapPoint* p_out, sHMapPoint** p_points, int* p_weights, int p_count, int p_centre)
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
		sHMapPoint* pt = p_points[i];
		total += weight;
		sumHeight += pt->m_height * weight;
		sum2 += pt->m_normalX * weight;
		sum3 += pt->m_normalY * weight;
		sum4 += pt->m_normalZ * weight;
		weighted0 += pt->m_bits.m_n0 * weight;
		weighted1 += pt->m_bits.m_n1 * weight;
		weighted2 += pt->m_bits.m_n2 * weight;
		weighted3 += pt->m_bits.m_n3 * weight;
	}

	p_out->m_height = (unsigned short) (sumHeight / total);
	p_out->m_normalX = (char) (sum2 / total);
	p_out->m_normalY = (char) (sum3 / total);
	p_out->m_normalZ = (char) (sum4 / total);
	p_out->m_bits.m_n0 = weighted0 / total;
	p_out->m_bits.m_n1 = weighted1 / total;
	p_out->m_bits.m_n2 = weighted2 / total;
	p_out->m_bits.m_n3 = weighted3 / total;
	p_out->m_flags = (p_points[p_centre]->m_flags ^ p_out->m_flags) & 0x7f ^ p_points[p_centre]->m_flags;
}

// FUNCTION: LEGORACERS2 0x4cae70
void InterpolateHMapHeights(unsigned short* p_out, const unsigned short* p_in, const int* p_weights, int p_count, int p_centre)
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
		if (i + 1 >= m_numLodLevels) {
			break;
		}

		int x = tiles->m_mip[i].m_width;
		int height = tiles->m_mip[i].m_height;
		// Each tile's edge buffer holds four runs: the X edge (height entries), the Z edge (width entries) and the
		// same two again for the next mip. The Z edge starts at height; the fine and the coarse pair are width +
		// height entries each.
		int zEdge = tiles->m_mip[i].m_height; // UNSURE-FORM: second read of m_height (start of the Z edge run)
		int level = x + height;
		int coarse = x + height; // UNSURE-FORM: second local with the same sum (entries of the coarse pair)
		int perTile = level + coarse;
		int count = m_tileCount;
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
				mip->m_maxZEdge = zEdge;
				mip->m_minZCoarseEdge = -1;
				mip->m_minXCoarseEdge = -1;
				mip->m_minZEdge = -1;
				mip->m_minXEdge = -1;
				mip->m_edges = &edges[tileIndex * perTile];
				mip->m_maxXCoarseEdge = level;
				mip->m_maxXEdge = 0;
				mip->m_maxZCoarseEdge = coarse + height;
				if (left) {
					mip->m_minXEdge = &left->m_edges[left->m_maxXEdge] - mip->m_edges;
					mip->m_minXCoarseEdge = &left->m_edges[left->m_maxXCoarseEdge] - mip->m_edges;
				}

				if (up) {
					mip->m_minZEdge = &up->m_edges[up->m_maxZEdge] - mip->m_edges;
					mip->m_minZCoarseEdge = &up->m_edges[up->m_maxZCoarseEdge] - mip->m_edges;
				}

				mip->CreateMipEdgeData(&tile->m_mip[i + 1]);
			}
		}
	}

	m_numEdgeMips = i;
}

// FUNCTION: LEGORACERS2 0x4cb100
void sMapGrid::CreateMipEdgeData(sMapGrid* p_next)
{
	int i = 0;
	m_flags.m_maxZ = 0;
	m_flags.m_maxX = 0;
	m_flags.m_minZ = 0;
	m_flags.m_minX = 0;
	for (i = 0; i < m_height; i++) {
		m_edges[m_maxXEdge + i] = m_data[m_width * (i + 1) - 1].m_height;
	}

	for (i = 0; i < m_width; i++) {
		m_edges[m_maxZEdge + i] = m_data[(m_height - 1) * m_width + i].m_height;
	}

	unsigned short* edge = m_edges + m_maxXCoarseEdge;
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
		InterpolateHMapHeights(&edge[i], pair, weights, 2, 1);
		edge[i] = edge[i] + 1;
	}

	unsigned short* edge2 = m_edges + m_maxZCoarseEdge;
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
		InterpolateHMapHeights(&edge2[i], pair, weights, 2, 1);
		edge2[i] = edge2[i] + 1;
	}
}

// FUNCTION: LEGORACERS2 0x4cb340
void sMapGrid::SetMipEdges(signed char* p_edges)
{
	sTerrainEdgeFlags* p_flags = (sTerrainEdgeFlags*) p_edges; // UNSURE-TYPE: PS2 takes signed char* (the four side flags)
	if (p_flags->m_all != m_flags.m_all) {
		int i;
		unsigned short* src;
		char flag;

		flag = p_flags->m_minX;
		if (flag != m_flags.m_minX) {
			int offset = m_minXEdge;
			if (flag != 0) {
				offset = m_minXCoarseEdge;
			}
			src = m_edges + offset;
			m_flags.m_minX = flag;
			for (i = 0; i < m_height; i++, src++) {
				m_data[m_width * i].m_height = *src;
			}
		}

		flag = p_flags->m_maxX;
		if (flag != m_flags.m_maxX) {
			int offset = m_maxXEdge;
			if (flag != 0) {
				offset = m_maxXCoarseEdge;
			}
			src = m_edges + offset;
			m_flags.m_maxX = flag;
			for (i = 0; i < m_height; i++, src++) {
				m_data[m_width * (i + 1) - 1].m_height = *src;
			}
		}

		flag = p_flags->m_minZ;
		if (flag != m_flags.m_minZ) {
			int offset = m_minZEdge;
			if (flag != 0) {
				offset = m_minZCoarseEdge;
			}
			src = m_edges + offset;
			m_flags.m_minZ = flag;
			for (i = 0; i < m_width; i++, src++) {
				m_data[i].m_height = *src;
			}
		}

		flag = p_flags->m_maxZ;
		if (flag != m_flags.m_maxZ) {
			int offset = m_maxZEdge;
			if (flag != 0) {
				offset = m_maxZCoarseEdge;
			}
			src = m_edges + offset;
			m_flags.m_maxZ = flag;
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
	for (int i = 0; i < count; i++) {
		Vector d(
			m_tiles[i].m_corner[7].m_pos.m_x - m_tiles[i].m_corner[0].m_pos.m_x,
			m_tiles[i].m_corner[7].m_pos.m_y - m_tiles[i].m_corner[0].m_pos.m_y,
			m_tiles[i].m_corner[7].m_pos.m_z - m_tiles[i].m_corner[0].m_pos.m_z);
		float len = d.GetLength();
		if (diagonal < len) {
			diagonal = len;
		}

		d.m_y = 0.0f;
		len = d.GetLength();
		if (flat < len) {
			flat = len;
		}
	}

	m_unk0x1f4 = flat;
	float half = diagonal * 0.5f;
	m_tileDiagonal = diagonal;
	m_negTileRadius = -half;
	SetupDynamicMipDists();
}

// GLOBAL: LEGORACERS2 0x5367fc
const float g_terrain2Base = 68.0f;

// FUNCTION: LEGORACERS2 0x4cb530
void cTerrain2::SetupDynamicMipDists()
{
	float size = gpRenderer->GetProjectedSize(max(m_scale.m_x, m_scale.m_z), 1.0f);
	int detail = gpRenderer->m_detailLevel;
	float scale;
	if (detail >= 8) {
		scale = (detail - 8) * 30.0f + g_terrain2Base; // 0x53156c (legocar.cpp)
	}
	else {
		scale = g_terrain2Base - (8 - detail) * 8.0f;
	}

	float result = size / (2.0f / scale);
	float minimum = m_tileDiagonal * 0.5f;
	minimum = minimum * 1.1f;
	if (minimum > result) {
		result = minimum;
	}

	m_mipDistsSq[0] = result;
	float* dist = &m_mipDistsSq[1];
	int i = 3;
	do {
		i--;
		*dist = dist[-1] + dist[-1];
		dist++;
	} while (i != 0);

	i = 4;
	dist = m_mipDistsSq;
	do {
		i--;
		*dist = *dist * *dist;
		dist++;
	} while (i != 0);
}

// FUNCTION: LEGORACERS2 0x4cb630
sHMapPoint* cTerrain2::GetHeightmapPoint(int p_x, int p_y) const
{
	sTerrainTile* tile = GetHeightMapGrid(p_x, p_y);
	sMapGrid* mip = &tile->m_mip[0];
	int dx = p_x - tile->m_originX;
	int dy = p_y - tile->m_originY;
	mip->SetMipEdges((signed char*) &g_terrainNoEdges);
	return &mip->m_data[mip->m_width * dy + dx];
}

// FUNCTION: LEGORACERS2 0x4cb680
sTerrainTile* cTerrain2::GetHeightMapGrid(int p_x, int p_y) const
{
	int tx = m_tilesX * p_x / m_width;
	return &m_tiles[tx * m_tilesY + m_tilesY * p_y / m_height];
}

// The surface under a sphere, blended from the texture layers of the cells it covers (cAtomPhysics virtual).
// FUNCTION: LEGORACERS2 0x4cb6d0
void cTerrain2::GetSurfacePropsAtPos(sPhysicalSurfaceProps& p_out, const Vector& p_pos, float p_radius)
{
	Vector local = p_pos;
	Vector* origin = cObject::m_pPhysicsObject->GetPos();
	local.m_x = local.m_x - origin->m_x;
	local.m_y = local.m_y - origin->m_y;
	local.m_z = local.m_z - origin->m_z;
	local.TransposedMatMul(*cObject::m_pPhysicsObject->GetMatrix());
	int xMin, zMin, xMax, zMax;
	if (GetTerrainCoverage(local, p_radius, xMin, zMin, xMax, zMax) != 0) {
		GetSurfacePropsCoverage(xMin, zMin, xMax, zMax, p_out);
	}
}

// FUNCTION: LEGORACERS2 0x4cb780
void cTerrain2::GetSurfacePropsCoverage(int p_xMin, int p_zMin, int p_xMax, int p_zMax, sPhysicalSurfaceProps& p_out)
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
			sHMapPoint* point = GetHeightmapPoint(x, z);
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
				sPhysicalSurfaceProps* surface = ((cSurfaceManagerBase*) cSurfaceManagerBase::pSurfaceManager)->GetpSurface(m_surfacePropsCoverage[layer]);
				nx = weight * surface->m_grip + nx;
				ny = weight * surface->m_unk0x04 + ny;
				nz = weight * surface->m_effectScale + nz;
				red = (float) surface->m_colour.m_r * weight + red;
				green = (float) surface->m_colour.m_g * weight + green;
				blue = (float) surface->m_colour.m_b * weight + blue;
				if (surface->m_flagsWord & 1) {
					flagSet0 = weight + flagSet0;
				}
				else {
					flagClear0 = weight + flagClear0;
				}

				if (surface->m_flagsWord & 2) {
					flagSet1 = weight + flagSet1;
				}
				else {
					flagClear1 = weight + flagClear1;
				}

				if (weight > best) {
					best = weight;
					bestId = surface->m_type;
				}
			}
		}
	}

	if (total < 0.0001f) {
		p_out = sPhysicalSurfaceProps();
		return;
	}

	float inv = 1.0f / total;
	p_out.m_grip = inv * nx;
	p_out.m_unk0x04 = inv * ny;
	p_out.m_effectScale = inv * nz;
	p_out.m_colour.m_r = (unsigned char) FloatToInt(inv * red);
	p_out.m_colour.m_g = (unsigned char) FloatToInt(inv * green);
	p_out.m_colour.m_b = (unsigned char) FloatToInt(inv * blue);
	p_out.m_type = (short) bestId;
	p_out.m_flags.m_bit0 = (flagSet0 > flagClear0);
	p_out.m_flags.m_bit1 = (flagSet1 > flagClear1);
}

// FUNCTION: LEGORACERS2 0x4cbaa0
void cTerrain2::GetSurfaceProps(cTGABitmap* p_image, int p_index, int p_value)
{
	int tilesX = m_tilesX;
	int width = p_image->GetWidth();
	int cellWidth = (width - 1) / tilesX;
	int cellHeight = (p_image->GetHeight() - 1) / m_tilesY;
	int col = p_index % tilesX;
	int row = p_index / tilesX;
	// GetMipMapData(0): its single-level test remains as a dead compare.
	unsigned char* dst = p_image->GetMipMapData(0) + p_image->GetWidth() * col * cellHeight + row * cellWidth;
	for (int y = 0; y < cellHeight; y++) {
		if (cellWidth > 0) {
			memset(dst, p_value, cellWidth);
		}
		dst += p_image->GetWidth();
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
	m_dir.GetFileName(path, "ModData.hmd");
	if (m_useTempModData != 0) {
		path.MakeNameTemporary();
	}

	int size = m_width * m_height * 2;
	m_heightMods = (unsigned short*) cMemorySystem::GetMemorySys()->GetMemory(size, "Terrain Mod Data");
	int result = 1;
	cFile file(path.m_name, tFileRead, &result);
	if (result != 0) {
		file.Read(m_heightMods, size, 1);
		int x = 0;
		if (m_width > 0) {
			do {
				int y = 0;
				if (m_height > 0) {
					do {
						unsigned short* point;
						point = &m_points[m_width * y + x].m_height;
						unsigned short value = m_heightMods[m_width * y + x];
						*point = (unsigned short) FUN_004cbb50(point, value);
						y++;
					} while (y < m_height);
				}

				x++;
			} while (x < m_width);
		}
	}
	else {
		if (cApplication::GetApp()->IsEditor()) {
			unsigned short* p = m_heightMods;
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

	if (!cApplication::GetApp()->IsEditor()) {
		cMemorySystem* mm = cMemorySystem::GetMemorySys();
		mm->FreeMemory(m_heightMods);
		m_heightMods = 0;
	}
}

// GLOBAL: LEGORACERS2 0x536800
const float g_terrain2Inv765 = 1.0f / 765.0f;

// Brightness (mean of the colour channels) scaled by alpha, 0..1.
inline float Coverage(const sTgaRgba& p_colour)
{
	return ((float) (p_colour.m_b + p_colour.m_g + p_colour.m_r) * g_terrain2Inv765) * ((float) p_colour.m_a * (1.0f / 255.0f));
}

// FUNCTION: LEGORACERS2 0x4cbd10
void cTerrain2::GetTerrainHoles()
{
	sFileName path;
	m_dir.GetFileName(path, "newholes.tga");
	if (m_useTempHoles != 0) {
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
						sHMapPoint* point = &m_points[m_width * y + x];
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
		int xScale = (gridWidth - 1) / image.GetWidth();
		int gridHeight = m_height;
		int yScale = (gridHeight - 1) / image.GetHeight();
		if (xScale == 8) {
			m_holeMaxLevel = 3;
		}
		else if (xScale == 4) {
			m_holeMaxLevel = 2;
		}
		else if (xScale == 2) {
			m_holeMaxLevel = 1;
		}

		int x = 0;
		if (gridWidth > 0) {
			do {
				int y = 0;
				if (gridHeight > 0) {
					do {
						sHMapPoint* point = &m_points[m_width * y + x];
						if (x == 0 || y == 0) {
							point->m_flags &= 0x7e;
						}
						else {
							if (Coverage(image.GetPixelRGBA((x - 1) / xScale, (y - 1) / yScale)) < 0.5f) {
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
	m_dir.GetFileName(path, "TerrData.tdf");
	cFile file(path.m_name, tFileWrite, 0);

	int magic = 0x31464454;
	file.Write(&magic, 4);
	file.Write(&m_numTexLayers, 4);
	file.Write(&m_width, 4);
	file.Write(&m_height, 4);
	float ratio = m_scale.m_y / m_baseScale.m_y;
	file.Write(&ratio, 4);
	file.Write(&m_numMips, 4);
	file.Write(&m_numLodLevels, 4);
	file.Write(&m_numEdgeMips, 4);

	memset(levelData, 0, sizeof(levelData));
	levelData[0] = (int) m_mip0Data;
	file.Write(m_mip0Data, ((m_height / m_tilesY) + 1) * ((m_width / m_tilesX) + 1) * m_tileCount * 8);

	int i;
	for (i = 1; i < m_numMips; i++) {
		sMapGrid* prev = &m_tiles->m_mip[i - 1];
		void* data = m_tiles->m_mip[i].m_data;
		levelData[i] = (int) data;
		file.Write(data, (((prev->m_height - 1) / 2 + 1) * ((prev->m_width - 1) / 2 + 1)) * m_tileCount * 8);
	}

	int edgeData[4];
	memset(edgeData, 0, sizeof(edgeData));
	for (i = 0; i < 4; i++) {
		if (i + 1 >= m_numLodLevels) {
			break;
		}

		sTerrainTile* tiles = m_tiles;
		edgeData[i] = (int) tiles->m_mip[i].m_edges;
		file.Write(tiles->m_mip[i].m_edges, (tiles->m_mip[i].m_height + tiles->m_mip[i].m_width) * m_tileCount * 4);
	}

	int j;
	int t;
	for (j = 0; j < m_numLodLevels; j++) {
		int edges = edgeData[j];
		int data = levelData[j];
		sTerrainTile* tiles = m_tiles;
		for (t = 0; t < m_tileCount; t++) {
			sMapGrid& mip = tiles[t].m_mip[j]; // UNSURE-REF: reference local reproduces original order; author intent unverified
			*(int*) &mip.m_data -= data;
			*(int*) &mip.m_edges -= edges;
		}
	}

	file.Write(m_tiles, m_tileCount * 0x120);

	for (j = 0; j < m_numLodLevels; j++) {
		int edges = edgeData[j];
		int data = levelData[j];
		sTerrainTile* tiles = m_tiles;
		for (t = 0; t < m_tileCount; t++) {
			sMapGrid& mip = tiles[t].m_mip[j]; // UNSURE-REF: reference local reproduces original order; author intent unverified
			*(int*) &mip.m_data += data;
			*(int*) &mip.m_edges += edges;
		}
	}

	int base = (int) m_tiles;
	for (j = 0; j < m_tileCount; j++) {
		((int*) m_textureOrder)[j] -= base;
	}

	file.Write(m_textureOrder, m_tileCount << 2);

	base = (int) m_tiles;
	for (j = 0; j < m_tileCount; j++) {
		((int*) m_textureOrder)[j] += base;
	}

	sTerrainMeshSlot* slot = m_meshes;
	for (j = 0x100; j != 0; j--) {
		cVertexBuffer* vb = slot->m_mesh.m_pVertexBuffer;
		vb->SetVertex(0);
		int v = 0;
		if (vb->GetNumVertices() > 0) {
			do {
				file.Write(vb->GetVector(), 0xc);
				file.Write(vb->GetNormal(), 0xc);
				file.Write(vb->GetTextureCoord(0), 8);
				vb->SetNextVertex();
				v++;
			} while (v < vb->GetNumVertices());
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
	m_dir.GetFileName(path, "TerrData.tdf");
	cFile file(path.m_name, tFileRead, 0);

	int magic = 0;
	file.Read(&magic, 4, 1);
	file.Read(&m_numTexLayers, 4, 1);
	file.Read(&m_width, 4, 1);
	file.Read(&m_height, 4, 1);
	m_halfWidth = (float) (m_width >> 1);
	m_halfHeight = (float) (m_height >> 1);
	m_tileW = (m_width - 1) / m_tilesX + 1;
	m_tileH = (m_height - 1) / m_tilesY + 1;
	float ratio;
	file.Read(&ratio, 4, 1);
	m_baseScale = m_scale;
	m_scale.m_y = ratio * m_scale.m_y;
	m_invScale.m_y = 1.0f / m_scale.m_y;
	file.Read(&m_numMips, 4, 1);
	file.Read(&m_numLodLevels, 4, 1);
	file.Read(&m_numEdgeMips, 4, 1);

	int tilesSize = m_tileCount * 0x120;
	m_tiles = new sTerrainTile[m_tileCount];

	int mip0Size = ((m_height / m_tilesY) + 1) * ((m_width / m_tilesX) + 1) * m_tileCount * 8;
	m_mip0Data = cMemorySystem::GetMemorySys()->GetMemory(mip0Size, "Mip0 sHMapPoint Data - loaded");
	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	m_textureOrder = (sTerrainTile**) mm->GetMemory(m_tileCount * 4, "Texture ordering for terrain - loaded");

	int w = m_width / m_tilesX + 1;
	int h = m_height / m_tilesY + 1;
	for (k = 1; k < m_numMips; k++) {
		w = (w - 1) / 2 + 1;
		h = (h - 1) / 2 + 1;
		int size = m_tileCount * h * w * 8;
		levelData[k] = (int) cMemorySystem::GetMemorySys()->GetMemory(size, "MipX sHMapPoint Data - loaded");
	}

	levelData[0] = (int) m_mip0Data;
	file.Read(m_mip0Data, mip0Size, 1);

	w = m_width / m_tilesX + 1;
	h = m_height / m_tilesY + 1;
	for (k = 1; k < m_numMips; k++) {
		w = (w - 1) / 2 + 1;
		h = (h - 1) / 2 + 1;
		file.Read((void*) levelData[k], m_tileCount * h * w * 8, 1);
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
		if (k + 1 >= m_numLodLevels) {
			break;
		}
		int size = (w + h) * m_tileCount * 4;
		void* edges = cMemorySystem::GetMemorySys()->GetMemory(size, "Terrain Edge Mip Data - loaded");
		edgeData[k] = (int) edges;
		file.Read(edges, size, 1);
		w = (w - 1) / 2 + 1;
		h = (h - 1) / 2 + 1;
	}

	file.Read(m_tiles, tilesSize, 1);

	int j;
	for (j = 0; j < m_numLodLevels; j++) {
		int edges = edgeData[j];
		int data = levelData[j];
		sTerrainTile* tile = m_tiles;
		for (int t = 0; t < m_tileCount; t++) {
			sMapGrid* mip = &tile[t].m_mip[j];
			*(int*) &mip->m_data += data;
			*(int*) &mip->m_edges += edges;
		}
	}

	file.Read(m_textureOrder, m_tileCount * 4, 1);
	int base = (int) m_tiles;
	for (j = 0; j < m_tileCount; j++) {
		((int*) m_textureOrder)[j] += base;
	}

	CreateMip4Accels(&file);
}

// FUNCTION: LEGORACERS2 0x4cc7b0
int cTerrain2::DataFileExists()
{
	sFileName path;
	m_dir.GetFileName(path, "TerrData.tdf");
	return cFile::FileExists(path.m_name);
}

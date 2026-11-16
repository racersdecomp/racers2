#include "maths.h"
#include "sea.h"

#include "memmanager.h"
#include <math.h>

// VC6 leaks the variable of a for loop into the enclosing scope.
#define for if (0) {} else for

// Compilation unit 0x4fdd20 - 0x4ff8f0 (0x4fdd10 jmp thunk / 0x4fdd20: compiler-generated dynamic
// initialiser of this unit's copy of g_twoPi, from maths.h; not annotated). 0x4ff840 is the empty
// destructor wrapper of the function-local static in FUN_004fed90, 0x4ff850 (jmp thunk) /
// 0x4ff860 is the static initialiser of g_seaFactory. 0x4ff8e0 / 0x4ff8f0 already belong to the
// next unit (the pi initialiser of the sound unit).

extern float g_unk0x579128; // 30 / frame rate (mobilebody.cpp)

// Terrain tile fields the sea reads, by offset (the tile layout is not known in full).
static inline float TileFloat(sTerrainTile* p_tile, int p_offset)
{
	return *(float*) ((char*) p_tile + p_offset);
}

// Appends one vertex at the write pointer of the batch.
// 95.0f, a constant of an earlier unit (stubs_game.cpp) that the original loads from there.
extern const float g_unk0x535d04;

// Texture coordinates of a sea vertex (copied as a pair).
struct sSeaUv {
	float m_u;
	float m_v;
};

// Appends one vertex at the write cursor: position, colour, texture coordinates (struct copies).
static inline void AddVertex(cSea* p_sea, const sVec3& p_pos, const sSeaUv& p_uv)
{
	*(sVec3*) p_sea->m_unk0x25c = p_pos;
	*(int*) (p_sea->m_unk0x25c + p_sea->m_unk0x250) = *(int*) p_sea->m_unk0x240;
	*(sSeaUv*) (p_sea->m_unk0x25c + p_sea->m_unk0x254) = p_uv;
	p_sea->m_unk0x25c += p_sea->m_unk0x258;
}

// FUNCTION: LEGORACERS2 0x4fdd30
cSea::cSea(sObjectDesc* p_desc)
	: cObject(9, p_desc, 0),
	  m_desc(sObjectFlags(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), sName24("NoName"), sName24(g_unk0x553888))
{
	m_desc = *(sSeaDesc*) p_desc;
	m_unk0x1b4 = 0;
	m_unk0x1b8 = 0;
	m_unk0x1bc = 0;
	m_unk0x248 = 0;
}

// FUNCTION: LEGORACERS2 0x4fde10
void cSea::FUN_004a2f10()
{
	sSeaMaterial material;

	cObject::FUN_004a2f10();
	m_unk0x22c = 0.0f;
	m_unk0x234 = 2.0f;
	m_unk0x240[2] = m_desc.m_colour[0];
	m_unk0x240[1] = m_desc.m_colour[1];
	m_unk0x240[0] = m_desc.m_colour[2];
	m_unk0x240[3] = m_desc.m_colour[3];
	m_unk0x240[3] = 0xff;
	m_unk0x24c = 1;
	m_unk0x1e4[0].m_columns = 3;
	m_unk0x1e4[0].m_rows = 3;
	if (g_renderer->m_unk0x4d0 <= 2) {
		m_unk0x1e4[1].m_columns = 3;
		m_unk0x1e4[1].m_rows = 3;
		m_unk0x24c = 0;
	}
	else {
		m_unk0x1e4[1].m_columns = 9;
		m_unk0x1e4[1].m_rows = 9;
	}

	int columns = m_unk0x1e4[1].m_columns;
	m_unk0x1e4[0].m_vertices = 9;
	int vertices = columns * m_unk0x1e4[1].m_rows;
	int rows = m_unk0x1e4[1].m_rows - 1;
	int indices = (columns * 2 + 1) * rows;
	m_unk0x1e4[1].m_indices = indices;
	m_unk0x1e4[0].m_stepX = 0.5f;
	m_unk0x1e4[1].m_vertices = vertices;
	float step = 1.0f / (float) (columns - 1);
	m_unk0x220 = indices * 16;
	m_unk0x1e4[0].m_indices = 14;
	m_unk0x1e4[0].m_stepY = 0.5f;
	m_unk0x214 = 0;
	m_unk0x218 = vertices * 16;
	m_unk0x21c = 0;
	m_unk0x224 = 0.015625f;
	m_unk0x1e4[1].m_stepX = step;
	m_unk0x1e4[1].m_stepY = 1.0f / (float) rows;
	FUN_004fed90();

	material.m_diffuse = sSeaColourValue(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_ambient = sSeaColourValue(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_specular = sSeaColourValue(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_emissive = sSeaColourValue(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_power = 0;
	material.m_unk0x48 = 1;
	cSeaRenderer* renderer;
	m_unk0x1d8 = ((cUnk0x549dfcView*) g_unk0x549dfc)->FUN_004c0770((sMaterialInfo*) &material, 1);
	m_unk0x1e0 = -1;
	m_unk0x1dc = -1;
	m_unk0x1dc = g_renderer->FUN_004c0b70((const char*) &m_desc.m_texture, 0, -1, 1, 1);
	if (m_desc.m_texture2.m_name[0]) {
		m_unk0x1e0 = g_renderer->FUN_004c0b70((const char*) &m_desc.m_texture2, 4, m_unk0x1dc, 1, 1);
	}

	sModelMesh* mesh = new sModelMesh;
	m_unk0x1bc = mesh;
	mesh->m_unk0x04 = (short) m_unk0x1d8;
	m_unk0x1bc->m_unk0x00 = 0;
	m_unk0x1bc->m_unk0x02 = 0;
	renderer = (cSeaRenderer*) g_unk0x549dfc;
	m_unk0x1bc->m_unk0x0c = (cVertexBufferView*) renderer->VTable0x44(0xd, m_unk0x218, 1, 1);
	renderer = (cSeaRenderer*) g_unk0x549dfc;
	m_unk0x1bc->m_unk0x10 = (cIndexBufferView*) renderer->VTable0x100(1, m_unk0x220);
	sModelMeshLayers* layers = &m_unk0x1bc->m_layers;
	layers->m_mask = 0;
	layers->m_count = 0;
	layers->m_unk0x07 = 1;

	sUnk0x08 layer;
	layer.m_unk0x00 = 0;
	layer.m_unk0x04.m_unk0x00 = (short) m_unk0x1dc;
	layer.m_unk0x04.m_unk0x02 = 0;
	layer.m_unk0x04.m_unk0x03 = 3;
	m_unk0x1bc->m_layers.FUN_inline_Add(layer);
	if (m_unk0x1e0 != -1) {
		layer.m_unk0x00 = 4;
		layer.m_unk0x04.m_unk0x00 = (short) m_unk0x1e0;
		layer.m_unk0x04.m_unk0x02 = 0;
		layer.m_unk0x04.m_unk0x03 = 3;
		m_unk0x1bc->m_layers.FUN_inline_Add(layer);
	}

	m_unk0x1bc->m_flags.m_unk0 |= 0x40;
	renderer = (cSeaRenderer*) g_unk0x549dfc;
	renderer->VTable0x48(m_unk0x1bc);
	cSeaVertexBuffer* vb = (cSeaVertexBuffer*) m_unk0x1bc->m_unk0x0c;
	m_unk0x1c0 = vb;
	m_unk0x1c4 = (cSeaIndexBuffer*) m_unk0x1bc->m_unk0x10;
	int colourEnd = vb->VTable0x44();
	int start = vb->VTable0x3c();
	vb = m_unk0x1c0;
	m_unk0x250 = colourEnd - start;
	int uvEnd = vb->VTable0x48();
	start = vb->VTable0x3c();
	m_unk0x254 = uvEnd - start;
	m_unk0x258 = m_unk0x1c0->VTable0x2c();
	if (m_unk0x1c0->VTable0x04(0, 1, 0, 0) == 1) {
		m_unk0x1c0->VTable0x4c(0);
		m_unk0x1c0->VTable0x88(m_unk0x240);
		int* colour = m_unk0x1c0->VTable0x68();
		*(int*) m_unk0x240 = *colour;
		m_unk0x1c0->VTable0x08(0);
	}

	VTable0x18(0.0f);
}

// FUNCTION: LEGORACERS2 0x4fe320
void cSea::FUN_004a2fe0()
{
	sModelMesh* mesh = m_unk0x1bc;
	if (mesh) {
		delete mesh;
		m_unk0x1bc = 0;
	}

	g_renderer->FUN_004c0ee0(m_unk0x1e0, 1);
	g_renderer->FUN_004c0ee0(m_unk0x1dc, 1);
	g_renderer->FUN_004c1050(m_unk0x1d8);
	if (m_unk0x1b4) {
		delete m_unk0x1b4;
		m_unk0x1b4 = 0;
	}

	cObject::FUN_004a2fe0();
}

// GLOBAL: LEGORACERS2 0x537300
const float g_unk0x537300 = 0.075f;

// FUNCTION: LEGORACERS2 0x4fe3b0
int cSea::VTable0x18(float p_time)
{
	float phase = g_unk0x579128 * 0.02f + m_unk0x22c;
	m_unk0x22c = phase;
	if (phase > g_pi + g_pi) {
		m_unk0x22c = phase - (g_pi + g_pi);
	}

	m_unk0x230 = (float) sin(m_unk0x22c) * m_desc.m_depth;
	phase = m_unk0x22c; // match-only: the original reloads the phase and takes sin() again
	m_unk0x238 = (float) sin(phase) * g_unk0x537300;
	m_unk0x23c = (float) sin(m_unk0x22c + 1.0f) * 0.15f;
	return 0;
}

// FUNCTION: LEGORACERS2 0x4fe440
void cSea::FUN_004aa790()
{
	if (m_unk0x248) {
		cSeaMeshRenderer* sub = (cSeaMeshRenderer*) g_renderer->m_unk0x7c;
		sub->VTable0x00(5, 0, this, (sub->m_unk0x1c - 3) << sub->m_unk0x14);
	}
}

// FUNCTION: LEGORACERS2 0x4fe480
void cSea::VTable0x34(int p_a)
{
	cTerrain2* terrain = m_unk0x248;
	sTerrainFreed* shell = terrain->m_unk0x4a84;
	m_unk0x214 = 0;
	m_unk0x21c = 0;
	m_unk0x1c0->VTable0x1c(1);
	m_unk0x1c4->VTable0x10(1);
	m_unk0x1c0->VTable0x04(0, 0, 1, 0);
	m_unk0x1c4->VTable0x04(0, 0, 1);
	cSeaVertexBuffer* vb = m_unk0x1c0;
	char* data = vb->VTable0x38(0);
	int start = vb->VTable0x3c();
	m_unk0x25c = data + start;
	m_unk0x244 = m_unk0x1c4->m_unk0x10;
	sSeaCell* cell = m_unk0x1b4;
	if (!shell) {
		for (int i = 0; i < m_unk0x1c8; i++, cell++) {
			FUN_004fe700(cell);
		}
	}
	else {
		for (int i = 0; i < m_unk0x1c8; i++, cell++) {
			unsigned int hidden = 0xffffffff;
			if ((cell->m_flags & 0x20) == 0) {
				FUN_004fe700(cell);
			}
			else {
				for (int j = 0; j < 4; j++) {
					hidden &= shell->FUN_004d42e0((j & 1) + cell->m_tileX, (j >> 1) + cell->m_tileY);
				}

				if ((hidden & 6) == 0) {
					FUN_004fe700(cell);
				}
			}
		}
	}

	FUN_004fe600();
	m_unk0x1c4->VTable0x08(1, 0);
	m_unk0x1c0->VTable0x08(1);
	m_unk0x1c4->VTable0x10(0);
	m_unk0x1c0->VTable0x1c(0);
}

// FUNCTION: LEGORACERS2 0x4fe600
void cSea::FUN_004fe600()
{
	if (m_unk0x21c > 0) {
		m_unk0x1c4->VTable0x08(1, 0);
		m_unk0x1c0->VTable0x08(1);
		m_unk0x1bc->m_unk0x02 = m_unk0x214;
		m_unk0x1bc->m_unk0x00 = m_unk0x21c - 3;
		sMatrix33* matrix = m_unk0x248->cObject::m_unk0x54->VTable0x18();
		((cSeaRenderer*) g_unk0x549dfc)->VTable0x30(matrix, ((cUnk0x54&) *m_unk0x248).VTable0x14());
		((cSeaRenderer*) g_unk0x549dfc)->VTable0x4c(m_unk0x1bc);
		m_unk0x1c0->VTable0x04(0, 0, 1, 0);
		m_unk0x1c4->VTable0x04(0, 0, 1);
	}

	cSeaVertexBuffer* vb = m_unk0x1c0;
	m_unk0x214 = 0;
	m_unk0x21c = 0;
	char* data = vb->VTable0x38(0);
	int start = vb->VTable0x3c();
	m_unk0x25c = data + start;
	m_unk0x244 = m_unk0x1c4->m_unk0x10;
}

// FUNCTION: LEGORACERS2 0x4fe700
void cSea::FUN_004fe700(sSeaCell* p_cell)
{
	int type = p_cell->m_type;
	sSeaGrid* grid;
	if (type == 0) {
		grid = &m_unk0x1e4[1];
	}
	else {
		grid = &m_unk0x1e4[0];
	}

	if (m_unk0x214 + grid->m_vertices > m_unk0x218 || m_unk0x21c + 2 + grid->m_indices > m_unk0x220) {
		FUN_004fe600();
	}

	sVec3 pos;
	pos.m_y = m_unk0x230 + m_desc.m_level;
	int addVertices = grid->m_vertices;
	int addIndices = grid->m_indices;
	sSeaUv cellUv = *(sSeaUv*) &p_cell->m_u;
	float stepX = p_cell->m_width * grid->m_stepX;
	pos.m_z = p_cell->m_z;
	int columns = grid->m_columns;
	float stepZ = p_cell->m_depth * grid->m_stepY;
	cellUv.m_u += m_unk0x238;
	sSeaUv uv;
	uv.m_v = cellUv.m_v + m_unk0x23c;
	float du = stepX * m_unk0x224;
	float dv = stepZ * m_unk0x224;
	if (type < 2) {
		if (p_cell->m_flags & 0x10) {
			int tileX = p_cell->m_tileX;
			int tileY = p_cell->m_tileY;
			int halfColumns = columns >> 1;
			int halfRows = grid->m_rows >> 1;
			int stride = *(short*) ((char*) m_unk0x248->FUN_004ca850(0, 0) + 0xd4);
			for (int pass = 0; pass < 2; pass++) {
				unsigned short* heights[2];
				heights[0] = *(unsigned short**) ((char*) m_unk0x248->FUN_004ca850(tileX, tileY) + 0xd0);
				heights[1] = *(unsigned short**) ((char*) m_unk0x248->FUN_004ca850(tileX + 1, tileY) + 0xd0);
				int rowOffset = 0;
				for (int row = 0; row < halfRows; row++) {
					pos.m_x = p_cell->m_x;
					uv.m_u = cellUv.m_u;
					for (int half = 0; half < 2; half++) {
						unsigned short* height = (unsigned short*) ((char*) heights[half] + rowOffset);
						for (int column = halfColumns; column > 0; column--) {
							float depth = pos.m_y - (float) *height * m_unk0x228;
							if (((unsigned int&) depth & 0x80000000) != 0) {
								m_unk0x240[3] = 0x40;
							}
							else if (depth > m_unk0x234) {
								m_unk0x240[3] = 0xff;
							}
							else {
								depth = depth * g_unk0x535d04;
								int alpha = FUN_inline_FloatToInt(depth);
								m_unk0x240[3] = (char) alpha + 0x40;
							}

							AddVertex(this, pos, uv);
							pos.m_x += stepX;
							uv.m_u += du;
							height += 4;
						}

						halfColumns++;
					}

					halfColumns -= 2;
					pos.m_z += stepZ;
					uv.m_v += dv;
					rowOffset += stride * 8;
				}

				halfRows++;
				tileY++;
			}
		}
		else {
			m_unk0x240[3] = 0xff;
			for (int row = grid->m_rows; row > 0; row--) {
				pos.m_x = p_cell->m_x;
				uv.m_u = cellUv.m_u;
				for (int column = columns; column > 0; column--) {
					AddVertex(this, pos, uv);
					pos.m_x += stepX;
					uv.m_u += du;
				}

				pos.m_z += stepZ;
				uv.m_v += dv;
			}
		}
	}
	else {
		unsigned char c0 = p_cell->m_colour[0];
		unsigned char c1 = p_cell->m_colour[1];
		unsigned char c2 = p_cell->m_colour[2];
		unsigned char c3 = p_cell->m_colour[3];
		int right = c1 << 16;
		int left = c0 << 16;
		int dLeft = FUN_inline_FloatToInt((float) ((c2 - c0) << 16) * grid->m_stepY);
		int dRight = FUN_inline_FloatToInt((float) ((c3 - c1) << 16) * grid->m_stepY);
		for (int row = grid->m_rows; row > 0; row--) {
			uv.m_u = cellUv.m_u;
			pos.m_x = p_cell->m_x;
			int dAlpha = FUN_inline_FloatToInt((float) (right - left) * grid->m_stepX);
			int alpha = left;
			for (int column = columns; column > 0; column--) {
				m_unk0x240[3] = (unsigned char) (alpha >> 16);
				AddVertex(this, pos, uv);
				pos.m_x += stepX;
				alpha += dAlpha;
				uv.m_u += du;
			}

			pos.m_z += stepZ;
			left += dLeft;
			right += dRight;
			uv.m_v += dv;
		}
	}

	unsigned short base = (unsigned short) m_unk0x214;
	unsigned int index = base;
	if (m_unk0x21c != 0) {
		*m_unk0x244 = m_unk0x244[-1];
		m_unk0x244++;
		*m_unk0x244 = base;
		m_unk0x244++;
		addIndices += 2;
	}

	for (int strips = (grid->m_rows - 1) >> 1; strips > 0; strips--) {
		int other = columns + index;
		for (int column = columns; column > 0; column--) {
			*m_unk0x244 = (short) index;
			index++;
			m_unk0x244++;
			*m_unk0x244 = (short) other;
			other++;
			m_unk0x244++;
		}

		*m_unk0x244 = m_unk0x244[-1];
		m_unk0x244++;
		other--;
		int back = other;
		other = columns + other;
		for (int column = columns; column > 0; column--) {
			*m_unk0x244 = (short) back;
			back--;
			m_unk0x244++;
			*m_unk0x244 = (short) other;
			other--;
			m_unk0x244++;
		}

		*m_unk0x244 = m_unk0x244[-1];
		index = other + 1;
		m_unk0x244++;
	}

	m_unk0x214 += addVertices;
	m_unk0x21c += addIndices;
}

// FUNCTION: LEGORACERS2 0x4fed90
void cSea::FUN_004fed90()
{
	float level = m_desc.m_level;
	float depth = m_desc.m_depth;
	m_unk0x1d4 = 0;
	m_unk0x1d0 = 0;
	m_unk0x1cc = 0;
	float top = m_desc.m_depth + m_desc.m_level;
	m_unk0x1c8 = 0;
	if (m_desc.m_terrainName.m_name[0]) {
		m_unk0x248 = (cTerrain2*) FUN_004a37f0(&m_desc.m_terrainName, 1, 0);
		if (m_unk0x248) {
			int tilesY = m_unk0x248->m_tilesY >> 1;
			int tilesX = m_unk0x248->m_tilesX >> 1;
			int size = tilesY * tilesX * 4;
			unsigned int* list = (unsigned int*) cMemManager::GetInstance()->FUN_004a40d0(size, "Sea level testing");
			sTerrainFreed* shell = m_unk0x248->m_unk0x4a84;
			cUnk0x54* body = m_unk0x248;
			float terrainY = body->VTable0x14()->m_y;
			sTerrainTile* tile = 0;
			m_unk0x228 = m_unk0x248->m_scaleY;
			for (int ty = 0; ty < m_unk0x248->m_tilesY; ty += 2) {
				for (int tx = 0; tx < m_unk0x248->m_tilesX; tx += 2) {
					int found = 0;
					for (int dy = 0; dy < 2 && !found; dy++) {
						for (int dx = 0; dx < 2 && !found; dx++) {
							tile = m_unk0x248->FUN_004ca850(dx + tx, dy + ty);
							float* heights = (float*) ((char*) tile + 0x14);
							for (int k = 0; k < 8; k++, heights += 4) {
								if (*heights < top) {
									list[m_unk0x1cc] = ty << 16 | tx;
									m_unk0x1cc++;
									found = 1;
									break;
								}
							}
						}
					}
				}
			}

			int edge = tilesY + 4;
			int edgeCells = m_unk0x1d0 + (edge + tilesX) * 4;
			int skirtCells = m_unk0x1d4 + (edge + tilesX) * 2 + 0xc;
			m_unk0x1d0 = edgeCells;
			m_unk0x1d4 = skirtCells;
			int total = m_unk0x1c8 + skirtCells + edgeCells + m_unk0x1cc;
			m_unk0x1c8 = total;
			sSeaCell* cells = (sSeaCell*) operator new(total * 0x20);
			m_unk0x1b4 = cells;
			float cellWidth = TileFloat(tile, 0x70) - TileFloat(tile, 0x10);
			float cellDepth = TileFloat(tile, 0x78) - TileFloat(tile, 0x18);
			cellWidth = cellWidth + cellWidth;
			cellDepth = cellDepth + cellDepth;
			for (int i = 0; i < m_unk0x1cc; i++) {
				unsigned int entry = list[i];
				int ty = (int) entry >> 16;
				unsigned int tx = entry & 0xffff;
				tile = m_unk0x248->FUN_004ca850(tx, ty);
				float cellZ = TileFloat(tile, 0x18);
				cells->m_x = TileFloat(tile, 0x10);
				cells->m_width = cellWidth;
				cells->m_z = cellZ;
				cells->m_depth = cellDepth;
				unsigned char flags = 0;
				for (int k = 0; k < 4; k++) {
					sTerrainTile* corner = m_unk0x248->FUN_004ca850((k & 1) + tx, (k >> 1) + ty);
					if ((level - depth) - TileFloat(corner, 0x24) < m_unk0x234) {
						if (k < 4 && m_unk0x24c == 1) {
							flags = 0x10;
						}

						break;
					}
				}

				cells->m_flags = flags;
				if (shell != 0) {
					float highest = -2.1474836e+09f;
					static sSeaCorners s_corners;
					for (int k = 0; k < 4; k++) {
						shell->FUN_004d5c30((k & 1) + tx, (k >> 1) + ty, (float*) s_corners.m_points);
						for (int e = 0; e < 8; e++) {
							if (highest < s_corners.m_points[e].m_y) {
								highest = s_corners.m_points[e].m_y;
							}
						}
					}

					if (top + terrainY < highest) {
						cells->m_flags |= 0x20;
					}
				}

				cells->m_tileY = (signed char) (entry >> 16);
				cells->m_tileX = (signed char) tx;
				cells->m_type = 0;
				cells++;
			}

			cMemManager::GetInstance()->Free(list);
			int countX = m_unk0x248->m_tilesX >> 1;
			int countY = m_unk0x248->m_tilesY >> 1;

			// The rim of the terrain: two rows / columns of cells outside each side.
			tile = m_unk0x248->FUN_004ca850(0, 0);
			float startX = TileFloat(tile, 0x10);
			float z = TileFloat(tile, 0x18);
			for (int row = 0; row < 2; row++) {
				z = z - cellDepth;
				float x = startX;
				for (int i = 0; i < countX; i++, cells++) {
					cells->m_tileX = -1;
					cells->m_x = x;
					cells->m_width = cellWidth;
					cells->m_z = z;
					cells->m_depth = cellDepth;
					cells->m_type = 1;
					cells->m_flags = 3;
					x += cellWidth;
				}
			}

			tile = m_unk0x248->FUN_004ca850(0, countY * 2 - 2);
			startX = TileFloat(tile, 0x10);
			z = TileFloat(tile, 0x18);
			for (int row = 0; row < 2; row++) {
				z = z + cellDepth;
				float x = startX;
				for (int i = 0; i < countX; i++, cells++) {
					cells->m_tileX = -1;
					cells->m_x = x;
					cells->m_width = cellWidth;
					cells->m_z = z;
					cells->m_depth = cellDepth;
					cells->m_type = 1;
					cells->m_flags = 0xc;
					x += cellWidth;
				}
			}

			countY += 4;
			tile = m_unk0x248->FUN_004ca850(0, 0);
			float x = TileFloat(tile, 0x10);
			float zStart = TileFloat(tile, 0x18);
			for (int column = 0; column < 2; column++) {
				x = x - cellWidth;
				z = (zStart - cellDepth) - cellDepth;
				for (int i = 0; i < countY; i++, cells++) {
					cells->m_x = x;
					cells->m_z = z;
					cells->m_width = cellWidth;
					cells->m_depth = cellDepth;
					cells->m_tileX = -1;
					cells->m_type = 1;
					cells->m_flags = 5;
					z += cellDepth;
				}
			}

			tile = m_unk0x248->FUN_004ca850(countX * 2 - 2, 0);
			x = TileFloat(tile, 0x10);
			zStart = TileFloat(tile, 0x18);
			for (int column = 0; column < 2; column++) {
				x = x + cellWidth;
				z = (zStart - cellDepth) - cellDepth;
				for (int i = 0; i < countY; i++, cells++) {
					cells->m_x = x;
					cells->m_z = z;
					cells->m_width = cellWidth;
					cells->m_depth = cellDepth;
					cells->m_tileX = -1;
					cells->m_type = 1;
					cells->m_flags = 10;
					z += cellDepth;
				}
			}

			// The skirt: a border of m_desc.m_border around the rim that fades out.
			countX += 4;
			tile = m_unk0x248->FUN_004ca850(0, 0);
			float twoWidth = cellWidth + cellWidth;
			float lowX = TileFloat(tile, 0x10) - twoWidth;
			float twoDepth = cellDepth + cellDepth;
			float lowZ = (TileFloat(tile, 0x18) - twoDepth) - m_desc.m_border;
			float cornerX0 = lowX - m_desc.m_border;
			for (int i = 0; i < countX; i++, cells++) {
				cells->m_x = lowX;
				cells->m_z = lowZ;
				cells->m_width = cellWidth;
				cells->m_depth = m_desc.m_border;
				cells->m_tileX = -1;
				cells->m_type = 2;
				cells->m_flags = 0x13;
				cells->m_colour[0] = 0;
				cells->m_colour[1] = 0;
				cells->m_colour[2] = 0xff;
				cells->m_colour[3] = 0xff;
				lowX += cellWidth;
			}

			float cornerX1 = lowX;
			tile = m_unk0x248->FUN_004ca850(0, m_unk0x248->m_tilesY - 2);
			lowX = TileFloat(tile, 0x10) - twoWidth;
			float highZ = cellDepth * 3.0f + TileFloat(tile, 0x18);
			float cornerX2 = lowX - m_desc.m_border;
			for (int i = 0; i < countX; i++, cells++) {
				cells->m_x = lowX;
				cells->m_z = highZ;
				cells->m_width = cellWidth;
				cells->m_depth = m_desc.m_border;
				cells->m_tileX = -1;
				cells->m_type = 2;
				cells->m_flags = 0x1c;
				cells->m_colour[0] = 0xff;
				cells->m_colour[1] = 0xff;
				cells->m_colour[2] = 0;
				cells->m_colour[3] = 0;
				lowX += cellWidth;
			}

			tile = m_unk0x248->FUN_004ca850(0, 0);
			float tileX0 = TileFloat(tile, 0x10);
			float border = m_desc.m_border;
			float stripZ = TileFloat(tile, 0x18) - twoDepth;
			for (int i = 0; i < countY; i++, cells++) {
				cells->m_x = (tileX0 - twoWidth) - border;
				cells->m_z = stripZ;
				cells->m_width = m_desc.m_border;
				cells->m_depth = cellDepth;
				cells->m_tileX = -1;
				cells->m_type = 2;
				cells->m_flags = 0x15;
				cells->m_colour[0] = 0;
				cells->m_colour[1] = 0xff;
				cells->m_colour[2] = 0;
				cells->m_colour[3] = 0xff;
				stripZ += cellDepth;
			}

			tile = m_unk0x248->FUN_004ca850(m_unk0x248->m_tilesX - 2, 0);
			float tileX1 = TileFloat(tile, 0x10);
			float wide = cellWidth * 3.0f;
			stripZ = TileFloat(tile, 0x18) - twoDepth;
			for (int i = 0; i < countY; i++, cells++) {
				cells->m_x = wide + tileX1;
				cells->m_z = stripZ;
				cells->m_width = m_desc.m_border;
				cells->m_depth = cellDepth;
				cells->m_tileX = -1;
				cells->m_type = 2;
				cells->m_flags = 0x1a;
				cells->m_colour[0] = 0xff;
				cells->m_colour[1] = 0;
				cells->m_colour[2] = 0xff;
				cells->m_colour[3] = 0;
				stripZ += cellDepth;
			}

			cells[0].m_x = cornerX0;
			cells[0].m_z = lowZ;
			cells[0].m_width = m_desc.m_border;
			cells[0].m_depth = m_desc.m_border;
			cells[0].m_tileX = -1;
			cells[0].m_type = 2;
			cells[0].m_flags = 0x10;
			cells[0].m_colour[0] = 0;
			cells[0].m_colour[1] = 0;
			cells[0].m_colour[2] = 0;
			cells[0].m_colour[3] = 0xff;
			cells[1].m_x = cornerX1;
			cells[1].m_z = lowZ;
			cells[1].m_width = m_desc.m_border;
			cells[1].m_depth = m_desc.m_border;
			cells[1].m_tileX = -1;
			cells[1].m_type = 2;
			cells[1].m_flags = 0x10;
			cells[1].m_colour[0] = 0;
			cells[1].m_colour[1] = 0;
			cells[1].m_colour[2] = 0xff;
			cells[1].m_colour[3] = 0;
			cells[2].m_x = cornerX2;
			cells[2].m_z = highZ;
			cells[2].m_width = m_desc.m_border;
			cells[2].m_depth = m_desc.m_border;
			cells[2].m_tileX = -1;
			cells[2].m_type = 2;
			cells[2].m_flags = 0x10;
			cells[2].m_colour[0] = 0;
			cells[2].m_colour[1] = 0xff;
			cells[2].m_colour[2] = 0;
			cells[2].m_colour[3] = 0;
			cells[3].m_x = lowX;
			cells[3].m_z = highZ;
			cells[3].m_width = m_desc.m_border;
			cells[3].m_depth = m_desc.m_border;
			cells[3].m_tileX = -1;
			cells[3].m_type = 2;
			cells[3].m_flags = 0x10;
			cells[3].m_colour[0] = 0xff;
			cells[3].m_colour[1] = 0;
			cells[3].m_colour[2] = 0;
			cells[3].m_colour[3] = 0;

			// Texture coordinates of every cell: its corner in 1/65536 units.
			cells = m_unk0x1b4;
			for (int i = 0; i < m_unk0x1c8; i++, cells++) {
				short u = (short) FUN_inline_FloatToInt(m_unk0x224 * cells->m_x * 65536.0f);
				short w = (short) FUN_inline_FloatToInt(cells->m_z * m_unk0x224 * 65536.0f);
				cells->m_u = (float) (int) u * 1.52587890625e-05f;
				cells->m_v = (float) (int) w * 1.52587890625e-05f;
			}
		}
	}
}

// GLOBAL: LEGORACERS2 0x6f9ac0
cSeaFactory g_seaFactory = cSeaFactory("cSea");

// GLOBAL: LEGORACERS2 0x54b9ac
cObjectFactory* g_unk0x54b9ac = &g_seaFactory;

// FUNCTION: LEGORACERS2 0x4ff880
cObject* cSeaFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	return new cSea(p_desc);
}

// FUNCTION: LEGORACERS2 0x4ff8b0
int cSeaFactory::VTable0x0c(void* p_buffer, int* p_size, int p_c, unsigned int p_bufferSize)
{
	if (p_c < 2) {
		sObjectDesc* desc = (sObjectDesc*) p_buffer;
		desc->m_parentName = ((sSeaDesc*) desc)->m_terrainName;
		return 1;
	}

	return 0;
}

// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x5372a4
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "speedconv.h"
#include "maths.h"
#include "sea.h"
#include "overlay.h" // sVec2

#include "memmanager.h"
#include <math.h>


// VC6 leaks the variable of a for loop into the enclosing scope.
#define for if (0) {} else for

// Compilation unit 0x4fdd20 - 0x4ff8f0 (0x4fdd10 jmp thunk / 0x4fdd20: compiler-generated dynamic
// initialiser of this unit's copy of DOUBLE_PI, from maths.h; not annotated). 0x4ff840 is the empty
// destructor wrapper of the function-local static in CreateRequiredGrids, 0x4ff850 (jmp thunk) /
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

// One sample of a terrain tile's height grid, 8 bytes; only the height is read here.
struct sSeaHeight {
	unsigned short m_height; // 0x00
	char m_unk0x02[6];       // 0x02
};

// Texture coordinates of a sea vertex (copied as a pair).
struct sSeaUv {
	float m_u;
	float m_v;
};

// Appends one vertex at the write cursor: position, colour, texture coordinates (struct copies).
static inline void AddVertex(cSea* p_sea, const Vector& p_pos, const sSeaUv& p_uv)
{
	int* colour = (int*) p_sea->m_unk0x240; // match-only: numbers this+0x240 before this+0x25c (operand-order tie)
	const sSeaUv* uv = &p_uv;                // match-only: same, for the uv address
	*(Vector*) p_sea->m_unk0x25c = p_pos;
	*(int*) (p_sea->m_unk0x25c + p_sea->m_unk0x250) = *colour;
	*(sSeaUv*) (p_sea->m_unk0x25c + p_sea->m_unk0x254) = *uv;
	p_sea->m_unk0x25c += p_sea->m_unk0x258;
}

// FUNCTION: LEGORACERS2 0x4fdd30
cSea::cSea(sObjectDesc* p_desc)
	: cObject(9, p_desc, 0),
	  m_desc(sObjectFlags(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), String24("NoName"), String24(g_unk0x553888))
{
	m_desc = *(sSeaDesc*) p_desc;
	m_unk0x1b4 = 0;
	m_unk0x1b8 = 0;
	m_unk0x1bc = 0;
	m_unk0x248 = 0;
}

static inline void FUN_inline_SwapRedBlue(unsigned char* p_dst, const unsigned char* p_src)
{
	p_dst[2] = p_src[0];
	p_dst[1] = p_src[1];
	p_dst[0] = p_src[2];
	p_dst[3] = p_src[3];
}

// FUNCTION: LEGORACERS2 0x4fde10
void cSea::InitialiseObject()
{
	sSeaMaterial material;

	cObject::InitialiseObject();
	m_unk0x22c = 0.0f;
	m_unk0x234 = 2.0f;
	FUN_inline_SwapRedBlue(m_unk0x240, m_desc.m_colour);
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

	m_unk0x1e4[0].m_vertices = 9;
	m_unk0x1e4[1].m_vertices = m_unk0x1e4[1].m_columns * m_unk0x1e4[1].m_rows;
	m_unk0x1e4[0].m_indices = 14;
	m_unk0x1e4[1].m_indices = (m_unk0x1e4[1].m_columns * 2 + 1) * (m_unk0x1e4[1].m_rows - 1);
	*(sVec2*) &m_unk0x1e4[0].m_stepX = sVec2(0.5f, 0.5f);
	*(sVec2*) &m_unk0x1e4[1].m_stepX =
		sVec2(1.0f / (float) (m_unk0x1e4[1].m_columns - 1), 1.0f / (float) (m_unk0x1e4[1].m_rows - 1));
	m_unk0x214 = 0;
	m_unk0x218 = m_unk0x1e4[1].m_vertices * 16;
	m_unk0x21c = 0;
	m_unk0x220 = m_unk0x1e4[1].m_indices * 16;
	m_unk0x224 = 0.015625f;
	CreateRequiredGrids();

	material.m_diffuse = sSeaColourValue(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_ambient = sSeaColourValue(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_specular = sSeaColourValue(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_emissive = sSeaColourValue(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_power = 0.0f;
	material.m_unk0x48 = 1;
	cSeaRenderer* renderer;
	m_unk0x1d8 = ((cRenderer*) gpRenderer)->FUN_004c0770((sMaterialInfo*) &material, 1);
	m_unk0x1e0 = -1;
	m_unk0x1dc = -1;
	m_unk0x1dc = g_renderer->LoadTexture((const char*) &m_desc.m_texture, 0, -1, 1, 1);
	if (m_desc.m_texture2.m_name[0]) {
		m_unk0x1e0 = g_renderer->LoadTexture((const char*) &m_desc.m_texture2, 4, m_unk0x1dc, 1, 1);
	}

	m_unk0x1bc = new cRenderGroup;
	m_unk0x1bc->FUN_inline_SetMaterial(m_unk0x1d8);
	m_unk0x1bc->FUN_inline_SetNumPrims(0);
	m_unk0x1bc->FUN_inline_SetNumVertices(0);
	renderer = (cSeaRenderer*) gpRenderer;
	m_unk0x1bc->FUN_inline_SetVertices((cVertexBufferView*) renderer->VTable0x44(0xd, m_unk0x218, 1, 1));
	renderer = (cSeaRenderer*) gpRenderer;
	m_unk0x1bc->FUN_inline_SetIndices((cIndexBufferView*) renderer->VTable0x100(1, m_unk0x220));
	m_unk0x1bc->m_layers.FUN_inline_Reset(1);
	m_unk0x1bc->m_layers.FUN_inline_AddLayer(0, m_unk0x1dc, 0, 3);
	if (m_unk0x1e0 != -1) {
		m_unk0x1bc->m_layers.FUN_inline_AddLayer(4, m_unk0x1e0, 0, 3);
	}

	m_unk0x1bc->FUN_inline_SetFlag(0x40);
	renderer = (cSeaRenderer*) gpRenderer;
	renderer->VTable0x48(m_unk0x1bc);
	m_unk0x1c0 = (cSeaVertexBuffer*) m_unk0x1bc->FUN_inline_GetVertices();
	m_unk0x1c4 = (cSeaIndexBuffer*) m_unk0x1bc->FUN_inline_GetIndices();
	cSeaVertexBuffer* vb = m_unk0x1c0;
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
void cSea::ShutDownObject()
{
	cRenderGroup* mesh = m_unk0x1bc;
	if (mesh) {
		delete mesh;
		m_unk0x1bc = 0;
	}

	g_renderer->UnloadTexture(m_unk0x1e0, 1);
	g_renderer->UnloadTexture(m_unk0x1dc, 1);
	g_renderer->UnloadMaterial(m_unk0x1d8);
	if (m_unk0x1b4) {
		delete m_unk0x1b4;
		m_unk0x1b4 = 0;
	}

	cObject::ShutDownObject();
}

// GLOBAL: LEGORACERS2 0x537300
const float g_unk0x537300 = 0.075f;

// FUNCTION: LEGORACERS2 0x4fe3b0
int cSea::VTable0x18(float p_time)
{
	float phase = g_unk0x579128 * 0.02f + m_unk0x22c;
	m_unk0x22c = phase;
	if (phase > c_pi + c_pi) {
		m_unk0x22c = phase - (c_pi + c_pi);
	}

	m_unk0x230 = (float) sin(m_unk0x22c) * m_desc.m_depth;
	phase = m_unk0x22c; // match-only: the original reloads the phase and takes sin() again
	m_unk0x238 = (float) sin(phase) * g_unk0x537300;
	m_unk0x23c = (float) sin(m_unk0x22c + 1.0f) * 0.15f;
	return 0;
}

// FUNCTION: LEGORACERS2 0x4fe440
void cSea::Render()
{
	if (m_unk0x248) {
		cSeaMeshRenderer* sub = (cSeaMeshRenderer*) g_renderer->m_unk0x7c;
		cUnk0x549dfc* renderer = gpRenderer;
		((cSeaMeshRenderer*) ((cRenderer*) renderer)->m_unk0x7c)->VTable0x00(5, 0, this, (sub->m_unk0x1c - 3) << sub->m_unk0x14);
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
	m_unk0x25c = vb->VTable0x38(0) + vb->VTable0x3c();
	m_unk0x244 = m_unk0x1c4->m_unk0x10;
	if (shell) {
		sSeaCell* cell = m_unk0x1b4;
		for (int i = 0; i < m_unk0x1c8; i++, cell++) {
			unsigned int hidden = 0xffffffff;
			if ((cell->m_flags & 0x20) == 0) {
				RenderGrid(cell);
			}
			else {
				for (int j = 0; j < 4; j++) {
					hidden &= shell->GetTerrainGridVisibility((j & 1) + cell->m_tileX, (j >> 1) + cell->m_tileY);
				}

				if ((hidden & 6) == 0) {
					RenderGrid(cell);
				}
			}
		}
	}
	else {
		sSeaCell* cell = m_unk0x1b4;
		for (int i = 0; i < m_unk0x1c8; i++, cell++) {
			RenderGrid(cell);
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
		m_unk0x1bc->FUN_inline_SetNumVertices(m_unk0x214);
		m_unk0x1bc->FUN_inline_SetNumPrims(m_unk0x21c - 3);
		Matrix* matrix = m_unk0x248->cObject::m_unk0x54->GetMatrix();
		((cSeaRenderer*) gpRenderer)->VTable0x30(matrix, m_unk0x248->GetPos());
		((cSeaRenderer*) gpRenderer)->VTable0x4c(m_unk0x1bc);
		m_unk0x1c0->VTable0x04(0, 0, 1, 0);
		m_unk0x1c4->VTable0x04(0, 0, 1);
	}

	cSeaVertexBuffer* vb = m_unk0x1c0;
	m_unk0x214 = 0;
	m_unk0x21c = 0;
	m_unk0x25c = vb->VTable0x38(0) + vb->VTable0x3c();
	m_unk0x244 = m_unk0x1c4->m_unk0x10;
}

// FUNCTION: LEGORACERS2 0x4fe700
void cSea::RenderGrid(sSeaCell* p_cell)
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

	Vector pos;
	pos.m_y = m_unk0x230 + m_desc.m_level;
	int addVertices = grid->m_vertices;
	int addIndices = grid->m_indices;
	sSeaUv cellUv = *(sSeaUv*) &p_cell->m_u;
	Vector step;
	step.m_x = p_cell->m_size.m_x * grid->m_stepX;
	pos.m_z = p_cell->m_pos.m_z;
	int columns = grid->m_columns;
	step.m_y = p_cell->m_size.m_z * grid->m_stepY;
	cellUv.m_u += m_unk0x238;
	sSeaUv uv;
	uv.m_v = cellUv.m_v + m_unk0x23c;
	sSeaUv duv;
	duv.m_u = step.m_x * m_unk0x224;
	duv.m_v = step.m_y * m_unk0x224;
	if (type < 2) {
		if (p_cell->m_flags & 0x10) {
			int tileX = p_cell->m_tileX;
			int tileY = p_cell->m_tileY;
			int halfColumns = columns >> 1;
			int halfRows = grid->m_rows >> 1;
			int stride = m_unk0x248->GetGridInfo(0, 0)->m_mip[2].m_width;
			for (int pass = 0; pass < 2; pass++) {
				sSeaHeight* heights[2];
				heights[0] = (sSeaHeight*) m_unk0x248->GetGridInfo(tileX, tileY + pass)->m_mip[2].m_data;
				heights[1] = (sSeaHeight*) m_unk0x248->GetGridInfo(tileX + 1, tileY + pass)->m_mip[2].m_data;
				for (int row = 0; row < halfRows; row++) {
					pos.m_x = p_cell->m_pos.m_x;
					uv.m_u = cellUv.m_u;
					for (int half = 0; half < 2; half++, halfColumns++) {
						sSeaHeight* height = &heights[half][row * stride];
						for (int column = 0; column < halfColumns; column++) {
							float depth = pos.m_y - (float) height[column].m_height * m_unk0x228;
							if (((unsigned int&) depth & 0x80000000) != 0) {
								m_unk0x240[3] = 0x40;
							}
							else if (depth > m_unk0x234) {
								m_unk0x240[3] = 0xff;
							}
							else {
								float scaled = depth * g_unk0x535d04;
								int alpha = FUN_inline_FloatToInt(scaled);
								m_unk0x240[3] = (char) alpha + 0x40;
							}

							AddVertex(this, pos, uv);
							pos.m_x += step.m_x;
							uv.m_u += duv.m_u;
						}
					}

					halfColumns -= 2;
					pos.m_z += step.m_y;
					uv.m_v += duv.m_v;
				}

				halfRows++;
			}
		}
		else {
			m_unk0x240[3] = 0xff;
			for (int row = grid->m_rows; row > 0; row--) {
				pos.m_x = p_cell->m_pos.m_x;
				uv.m_u = cellUv.m_u;
				for (int column = columns; column > 0; column--) {
					AddVertex(this, pos, uv);
					pos.m_x += step.m_x;
					uv.m_u += duv.m_u;
				}

				pos.m_z += step.m_y;
				uv.m_v += duv.m_v;
			}
		}
	}
	else {
		int left = p_cell->m_colour[0] << 16;
		int right = p_cell->m_colour[1] << 16;
		int dLeft = FUN_inline_FloatToInt((float) ((p_cell->m_colour[2] - p_cell->m_colour[0]) << 16) * grid->m_stepY);
		int dRight = FUN_inline_FloatToInt((float) ((p_cell->m_colour[3] - p_cell->m_colour[1]) << 16) * grid->m_stepY);
		for (int row = grid->m_rows; row > 0; row--) {
			uv.m_u = cellUv.m_u;
			pos.m_x = p_cell->m_pos.m_x;
			int alpha = left;
			int dAlpha = FUN_inline_FloatToInt((float) (right - left) * grid->m_stepX);
			for (int column = columns; column > 0; column--) {
				m_unk0x240[3] = (unsigned char) (alpha >> 16);
				AddVertex(this, pos, uv);
				pos.m_x += step.m_x;
				alpha += dAlpha;
				uv.m_u += duv.m_u;
			}

			pos.m_z += step.m_y;
			left += dLeft;
			right += dRight;
			uv.m_v += duv.m_v;
		}
	}

	unsigned short index = (unsigned short) m_unk0x214;
	unsigned short other = columns + index;
	if (m_unk0x21c != 0) {
		*m_unk0x244 = m_unk0x244[-1];
		m_unk0x244++;
		*m_unk0x244 = index;
		m_unk0x244++;
		addIndices += 2;
	}

	for (int strips = (grid->m_rows - 1) >> 1; strips > 0; strips--) {
		for (int column = columns; column > 0; column--) {
			*m_unk0x244 = index;
			m_unk0x244++;
			index++;
			*m_unk0x244 = other;
			m_unk0x244++;
			other++;
		}

		*m_unk0x244 = m_unk0x244[-1];
		m_unk0x244++;
		unsigned short top = other - 1;
		unsigned short back = columns + top;
		for (int column = columns; column > 0; column--) {
			*m_unk0x244 = top;
			m_unk0x244++;
			top--;
			*m_unk0x244 = back;
			m_unk0x244++;
			back--;
		}

		*m_unk0x244 = m_unk0x244[-1];
		m_unk0x244++;
		index = back + 1;
		other = columns + index;
	}

	m_unk0x214 += addVertices;
	m_unk0x21c += addIndices;
}

// FUNCTION: LEGORACERS2 0x4fed90
void cSea::CreateRequiredGrids()
{
	float low = m_desc.m_level - m_desc.m_depth;
	m_unk0x1d4 = 0;
	m_unk0x1d0 = 0;
	float top = m_desc.m_depth + m_desc.m_level;
	m_unk0x1cc = 0;
	m_unk0x1c8 = 0;
	if (m_desc.m_terrainName.m_name[0]) {
		m_unk0x248 = (cTerrain2*) FUN_004a37f0(&m_desc.m_terrainName, 1, 0);
		if (m_unk0x248) {
			int tilesX = m_unk0x248->m_tilesX >> 1;
			int tilesY = m_unk0x248->m_tilesY >> 1;
			unsigned int* list =
				(unsigned int*) cMemorySystem::GetMemorySys()->GetMemoryHigh(tilesY * tilesX * 4, "Sea level testing");
			sTerrainFreed* shell = m_unk0x248->m_unk0x4a84;
			cUnk0x54* body = (cUnk0x54*) ((char*) m_unk0x248 + 0x58); // the cUnk0x54 base, without the null test of a conversion
			float seaTop = top + body->GetPos()->m_y;
			sTerrainTile* tile;
			m_unk0x228 = m_unk0x248->m_scaleY;

			// The tiles (in steps of two) that have a corner below the top of the waves.
			int i;
			int j;
			for (j = 0; j < m_unk0x248->m_tilesY; j += 2) {
				for (i = 0; i < m_unk0x248->m_tilesX; i += 2) {
					int found = 0;
					for (int dy = 0; dy < 2; dy++) {
						for (int dx = 0; dx < 2; dx++) {
							tile = m_unk0x248->GetGridInfo(dx + i, dy + j);
							for (int k = 0; k < 8; k++) {
								if (tile->m_corner[k].m_pos.m_y < top) {
									list[m_unk0x1cc] = j << 16 | i;
									m_unk0x1cc++;
									found = 1;
									break;
								}
							}

							if (found) {
								break;
							}
						}

						if (found) {
							break;
						}
					}
				}
			}

			tilesY += 4;
			m_unk0x1d0 += (tilesY + tilesX) * 4;
			m_unk0x1d4 += (tilesY + tilesX) * 2 + 0xc;
			m_unk0x1c8 += m_unk0x1d4 + m_unk0x1d0 + m_unk0x1cc;
			m_unk0x1b4 = new sSeaCell[m_unk0x1c8];
			sSeaCell* cells = m_unk0x1b4;
			j = 0;
			sSeaVec2 size;
			size = sSeaVec2(tile->m_corner[6].m_pos.m_x, tile->m_corner[6].m_pos.m_z);
			size -= sSeaVec2(tile->m_corner[0].m_pos.m_x, tile->m_corner[0].m_pos.m_z);
			size *= 2.0f; // a cell spans two tiles
			for (; j < m_unk0x1cc; j++) {
				unsigned int entry = list[j];
				int tx = entry & 0xffff;
				int ty = (int) entry >> 16;
				tile = m_unk0x248->GetGridInfo(tx, ty);
				cells->m_pos = sSeaVec2(tile->m_corner[0].m_pos.m_x, tile->m_corner[0].m_pos.m_z);
				cells->m_size = size;
				for (i = 0; i < 4; i++) {
					if (low - m_unk0x248->GetGridInfo((i & 1) + tx, (i >> 1) + ty)->m_corner[1].m_pos.m_y <
						m_unk0x234) {
						break;
					}
				}

				cells->m_flags = i < 4 && m_unk0x24c == 1 ? 0x10 : 0;

				if (shell != 0) {
					float highest = -2.1474836e+09f;
					static sSeaCorners s_corners;
					for (i = 0; i < 4; i++) {
						shell->GetWorldGridCoordinates((i & 1) + tx, (i >> 1) + ty, (float*) s_corners.m_points);
						for (int e = 0; e < 8; e++) {
							if (highest < s_corners.m_points[e].m_y) {
								highest = s_corners.m_points[e].m_y;
							}
						}
					}

					if (seaTop < highest) {
						cells->m_flags |= 0x20;
					}
				}

				cells->m_tileY = ty;
				cells->m_tileX = tx;
				cells->m_type = 0;
				cells++;
			}

			cMemorySystem::GetMemorySys()->Free(list);
			tilesX = m_unk0x248->m_tilesX >> 1;
			tilesY = m_unk0x248->m_tilesY >> 1;

			// The rim of the terrain: two rows / columns of cells outside each side.
			tile = m_unk0x248->GetGridInfo(0, 0);
			sSeaVec2 pos(tile->m_corner[0].m_pos.m_x, tile->m_corner[0].m_pos.m_z);
			sSeaVec2 start = pos;
			pos.m_z -= size.m_z;
			for (int row = 0; row < 2; row++) {
				pos.m_x = start.m_x;
				for (i = 0; i < tilesX; i++) {
					cells->m_pos = pos;
					pos.m_x += size.m_x;
					cells->m_size = size;
					cells->m_tileX = -1;
					cells->m_type = 1;
					cells->m_flags = 3;
					cells++;
				}

				pos.m_z -= size.m_z;
			}

			tile = m_unk0x248->GetGridInfo(0, tilesY * 2 - 2);
			start = sSeaVec2(tile->m_corner[0].m_pos.m_x, tile->m_corner[0].m_pos.m_z);
			start.m_z += size.m_z;
			pos.m_z = start.m_z;
			for (int row = 0; row < 2; row++) {
				pos.m_x = start.m_x;
				for (i = 0; i < tilesX; i++) {
					cells->m_pos = pos;
					pos.m_x += size.m_x;
					cells->m_size = size;
					cells->m_tileX = -1;
					cells->m_type = 1;
					cells->m_flags = 0xc;
					cells++;
				}

				pos.m_z += size.m_z;
			}

			tilesY += 4;
			tile = m_unk0x248->GetGridInfo(0, 0);
			start = sSeaVec2(tile->m_corner[0].m_pos.m_x, tile->m_corner[0].m_pos.m_z);
			start.m_x -= size.m_x;
			start.m_z = start.m_z - size.m_z - size.m_z;
			pos.m_x = start.m_x;
			for (int column = 0; column < 2; column++) {
				pos.m_z = start.m_z;
				for (i = 0; i < tilesY; i++) {
					cells->m_pos = pos;
					pos.m_z += size.m_z;
					cells->m_size = size;
					cells->m_tileX = -1;
					cells->m_type = 1;
					cells->m_flags = 5;
					cells++;
				}

				pos.m_x -= size.m_x;
			}

			tile = m_unk0x248->GetGridInfo(tilesX * 2 - 2, 0);
			start = sSeaVec2(tile->m_corner[0].m_pos.m_x, tile->m_corner[0].m_pos.m_z);
			start.m_x += size.m_x;
			start.m_z = start.m_z - size.m_z - size.m_z;
			pos.m_x = start.m_x;
			for (int column = 0; column < 2; column++) {
				pos.m_z = start.m_z;
				for (i = 0; i < tilesY; i++) {
					cells->m_pos = pos;
					pos.m_z += size.m_z;
					cells->m_size = size;
					cells->m_tileX = -1;
					cells->m_type = 1;
					cells->m_flags = 10;
					cells++;
				}

				pos.m_x += size.m_x;
			}

			// The skirt: a border of m_desc.m_border around the rim that fades out.
			tilesX += 4;
			tile = m_unk0x248->GetGridInfo(0, 0);
			start = sSeaVec2(tile->m_corner[0].m_pos.m_x, tile->m_corner[0].m_pos.m_z);
			float twoWidth = size.m_x + size.m_x;
			start.m_x = start.m_x - twoWidth;
			float twoDepth = size.m_z + size.m_z;
			start.m_z = start.m_z - twoDepth - m_desc.m_border;
			sSeaVec2 corner0 = start;
			corner0.m_x = start.m_x - m_desc.m_border;
			for (i = 0; i < tilesX; i++) {
				cells->m_pos = start;
				cells->m_size = sSeaVec2(size.m_x, m_desc.m_border);
				cells->m_tileX = -1;
				cells->m_type = 2;
				cells->m_flags = 0x13;
				cells->m_colour[0] = 0;
				cells->m_colour[1] = 0;
				cells->m_colour[2] = 0xff;
				cells->m_colour[3] = 0xff;
				start.m_x += size.m_x;
				cells++;
			}

			sSeaVec2 corner1 = start;
			tile = m_unk0x248->GetGridInfo(0, m_unk0x248->m_tilesY - 2);
			start = sSeaVec2(tile->m_corner[0].m_pos.m_x, tile->m_corner[0].m_pos.m_z);
			start.m_x = start.m_x - twoWidth;
			start.m_z = size.m_z * 3.0f + start.m_z;
			sSeaVec2 corner2 = start;
			corner2.m_x = start.m_x - m_desc.m_border;
			for (i = 0; i < tilesX; i++) {
				cells->m_pos = start;
				cells->m_size = sSeaVec2(size.m_x, m_desc.m_border);
				cells->m_tileX = -1;
				cells->m_type = 2;
				cells->m_flags = 0x1c;
				cells->m_colour[0] = 0xff;
				cells->m_colour[1] = 0xff;
				cells->m_colour[2] = 0;
				cells->m_colour[3] = 0;
				start.m_x += size.m_x;
				cells++;
			}

			sSeaVec2 corner3 = start;
			tile = m_unk0x248->GetGridInfo(0, 0);
			start = sSeaVec2(tile->m_corner[0].m_pos.m_x, tile->m_corner[0].m_pos.m_z);
			start.m_x = start.m_x - twoWidth - m_desc.m_border;
			start.m_z = start.m_z - twoDepth;
			for (i = 0; i < tilesY; i++) {
				cells->m_pos = start;
				cells->m_size = sSeaVec2(m_desc.m_border, size.m_z);
				cells->m_tileX = -1;
				cells->m_type = 2;
				cells->m_flags = 0x15;
				cells->m_colour[0] = 0;
				cells->m_colour[1] = 0xff;
				cells->m_colour[2] = 0;
				cells->m_colour[3] = 0xff;
				start.m_z += size.m_z;
				cells++;
			}

			tile = m_unk0x248->GetGridInfo(m_unk0x248->m_tilesX - 2, 0);
			start = sSeaVec2(tile->m_corner[0].m_pos.m_x, tile->m_corner[0].m_pos.m_z);
			start.m_x = size.m_x * 3.0f + start.m_x;
			start.m_z = start.m_z - twoDepth;
			for (i = 0; i < tilesY; i++) {
				cells->m_pos = start;
				cells->m_size = sSeaVec2(m_desc.m_border, size.m_z);
				cells->m_tileX = -1;
				cells->m_type = 2;
				cells->m_flags = 0x1a;
				cells->m_colour[0] = 0xff;
				cells->m_colour[1] = 0;
				cells->m_colour[2] = 0xff;
				cells->m_colour[3] = 0;
				start.m_z += size.m_z;
				cells++;
			}

			// The four corners of the skirt.
			cells->m_pos = corner0;
			cells->m_size = sSeaVec2(m_desc.m_border, m_desc.m_border);
			cells->m_tileX = -1;
			cells->m_type = 2;
			cells->m_flags = 0x10;
			cells->m_colour[0] = 0;
			cells->m_colour[1] = 0;
			cells->m_colour[2] = 0;
			cells->m_colour[3] = 0xff;
			cells++;
			cells->m_pos = corner1;
			cells->m_size = sSeaVec2(m_desc.m_border, m_desc.m_border);
			cells->m_tileX = -1;
			cells->m_type = 2;
			cells->m_flags = 0x10;
			cells->m_colour[0] = 0;
			cells->m_colour[1] = 0;
			cells->m_colour[2] = 0xff;
			cells->m_colour[3] = 0;
			cells++;
			cells->m_pos = corner2;
			cells->m_size = sSeaVec2(m_desc.m_border, m_desc.m_border);
			cells->m_tileX = -1;
			cells->m_type = 2;
			cells->m_flags = 0x10;
			cells->m_colour[0] = 0;
			cells->m_colour[1] = 0xff;
			cells->m_colour[2] = 0;
			cells->m_colour[3] = 0;
			cells++;
			cells->m_pos = corner3;
			cells->m_size = sSeaVec2(m_desc.m_border, m_desc.m_border);
			cells->m_tileX = -1;
			cells->m_type = 2;
			cells->m_flags = 0x10;
			cells->m_colour[0] = 0xff;
			cells->m_colour[1] = 0;
			cells->m_colour[2] = 0;
			cells->m_colour[3] = 0;

			// Texture coordinates of every cell: its corner in 1/65536 units.
			cells = m_unk0x1b4;
			for (i = 0; i < m_unk0x1c8; i++, cells++) {
				short u = (short) FUN_inline_FloatToInt(m_unk0x224 * cells->m_pos.m_x * 65536.0f);
				short w = (short) FUN_inline_FloatToInt(cells->m_pos.m_z * m_unk0x224 * 65536.0f);
				cells->m_u = (float) u * 1.52587890625e-05f;
				cells->m_v = (float) w * 1.52587890625e-05f;
			}
		}
	}
}

// GLOBAL: LEGORACERS2 0x6f9ac0
cRegisterSea g_seaFactory = cRegisterSea("cSea");

// GLOBAL: LEGORACERS2 0x54b9ac
cObjectFactory* g_unk0x54b9ac = &g_seaFactory;

// FUNCTION: LEGORACERS2 0x4ff880
cObject* cRegisterSea::MakeGameObj(int p_unused, sObjectDesc* p_desc)
{
	return new cSea(p_desc);
}

// FUNCTION: LEGORACERS2 0x4ff8b0
int cRegisterSea::VTable0x0c(void* p_buffer, int* p_size, int p_c, unsigned int p_bufferSize)
{
	if (p_c < 2) {
		sObjectDesc* desc = (sObjectDesc*) p_buffer;
		desc->m_parentName = ((sSeaDesc*) desc)->m_terrainName;
		return 1;
	}

	return 0;
}

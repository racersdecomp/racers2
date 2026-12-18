#include "speedconv.h"
#include "maths.h"
#include "sea.h"
#include "primitivebuffer.h"
#include "terrain2.h"
#include "occlusion.h"

#include "memmanager.h"
#include "textureuv.h"
#include <math.h>


// VC6 leaks the variable of a for loop into the enclosing scope.
#define for if (0) {} else for

// Compilation unit 0x4fdd20 - 0x4ff8f0. 0x4fdd10 / 0x4fdd20 (the DOUBLE_PI initialiser from maths.h),
// 0x4ff840 (destructor of the static in CreateRequiredGrids) and 0x4ff850 / 0x4ff860 (initialiser of
// g_seaFactory) are compiler-generated and not annotated.


// Appends one vertex at the write cursor: position, colour, texture coordinates (struct copies).
static inline void AddVertex(cSea* p_sea, const Vector& p_pos, const cTextureUV& p_uv)
{
	*(Vector*) p_sea->m_vertexCursor = p_pos;
	*(int*) (p_sea->m_vertexCursor + p_sea->m_colourOffset) = *(int*) &p_sea->m_vertexColour;
	*(cTextureUV*) (p_sea->m_vertexCursor + p_sea->m_uvOffset) = p_uv;
	p_sea->m_vertexCursor += p_sea->m_vertexSize;
}

// FUNCTION: LEGORACERS2 0x4fdd30
cSea::cSea(sInitSea* p_desc)
	: cObject(tGeneral, p_desc, 0)
{
	m_desc = *p_desc;
	m_cells = 0;
	m_unk0x1b8 = 0;
	m_renderGroup = 0;
	m_terrain = 0;
}

// FUNCTION: LEGORACERS2 0x4fde10
void cSea::InitialiseObject()
{
	cMaterialProps material;

	cObject::InitialiseObject();
	m_wavePhase = 0.0f;
	m_fadeDepth = 2.0f;
	m_vertexColour.FUN_inline_SetRGBA(m_desc.m_colour);
	m_vertexColour.m_alpha = 0xff;
	m_depthFadeEnabled = 1;
	m_outerGrid.m_columns = 3;
	m_outerGrid.m_rows = 3;
	if (gpRenderer->m_detailLevel <= 2) {
		m_innerGrid.m_columns = 3;
		m_innerGrid.m_rows = 3;
		m_depthFadeEnabled = 0;
	}
	else {
		m_innerGrid.m_columns = 9;
		m_innerGrid.m_rows = 9;
	}

	m_outerGrid.m_vertices = m_outerGrid.m_columns * m_outerGrid.m_rows;
	m_innerGrid.m_vertices = m_innerGrid.m_columns * m_innerGrid.m_rows;
	m_outerGrid.m_indices = (m_outerGrid.m_columns * 2 + 1) * (m_outerGrid.m_rows - 1);
	m_innerGrid.m_indices = (m_innerGrid.m_columns * 2 + 1) * (m_innerGrid.m_rows - 1);
	m_outerGrid.m_step =
		sPoint(1.0f / (float) (m_outerGrid.m_columns - 1), 1.0f / (float) (m_outerGrid.m_rows - 1));
	m_innerGrid.m_step =
		sPoint(1.0f / (float) (m_innerGrid.m_columns - 1), 1.0f / (float) (m_innerGrid.m_rows - 1));
	m_numBatchVertices = 0;
	m_maxBatchVertices = m_innerGrid.m_vertices * 16;
	m_numBatchIndices = 0;
	m_maxBatchIndices = m_innerGrid.m_indices * 16;
	m_textureScale = 0.015625f;
	CreateRequiredGrids();

	material.m_diffuse = sMaterialColourValue(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_ambient = sMaterialColourValue(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_specular = sMaterialColourValue(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_emissive = sMaterialColourValue(0.0f, 0.0f, 0.0f, 0.0f);
	material.m_power = 0.0f;
	material.m_transparencyType = tAdditiveAlpha;
	cRenderer* renderer;
	m_materialIndex = gpRenderer->LoadMaterial(material, 1);
	m_texture2Index = -1;
	m_textureIndex = -1;
	m_textureIndex = gpRenderer->LoadTexture(m_desc.m_texture.m_name, tMapTypeBase, -1, 1, 1);
	if (m_desc.m_texture2.m_name[0]) {
		m_texture2Index = gpRenderer->LoadTexture(m_desc.m_texture2.m_name, tMapTypeAdd, m_textureIndex, 1, 1);
	}

	m_renderGroup = new cRenderGroup;
	m_renderGroup->FUN_inline_SetMaterial(m_materialIndex);
	m_renderGroup->FUN_inline_SetNumPrims(0);
	m_renderGroup->FUN_inline_SetNumVertices(0);
	renderer = gpRenderer;
	m_renderGroup->FUN_inline_SetVertices(renderer->CreateVertexBuffer(0xd, m_maxBatchVertices, 1, 1));
	renderer = gpRenderer;
	m_renderGroup->FUN_inline_SetIndices(renderer->CreatePrimitiveBuffer(tTriangleStripPrimitive, m_maxBatchIndices));
	m_renderGroup->FUN_inline_GetLayers()->FUN_inline_Reset(1);
	m_renderGroup->FUN_inline_GetLayers()->FUN_inline_AddLayer(0, m_textureIndex, 0, 3);
	if (m_texture2Index != -1) {
		m_renderGroup->FUN_inline_GetLayers()->FUN_inline_AddLayer(4, m_texture2Index, 0, 3);
	}

	m_renderGroup->FUN_inline_SetFlag(0x40);
	renderer = gpRenderer;
	renderer->FinaliseRenderGroup(*m_renderGroup);
	m_vertexBuffer = m_renderGroup->FUN_inline_GetVertices();
	m_indexBuffer = m_renderGroup->FUN_inline_GetIndices();
	cVertexBuffer* vb = m_vertexBuffer;
	int colourEnd = vb->GetColourOffset();
	int start = vb->GetVectorOffset();
	vb = m_vertexBuffer;
	m_colourOffset = colourEnd - start;
	int uvEnd = vb->GetTextureCoordsOffset();
	start = vb->GetVectorOffset();
	m_uvOffset = uvEnd - start;
	m_vertexSize = m_vertexBuffer->GetVertexSize();
	if (m_vertexBuffer->Open(0, 1, 0, 0) == 1) {
		m_vertexBuffer->SetVertex(0);
		m_vertexBuffer->SetColour(m_vertexColour);
		m_vertexColour = *m_vertexBuffer->GetColour();
		m_vertexBuffer->Close(0);
	}

	UpdateObject(0.0f);
}

// FUNCTION: LEGORACERS2 0x4fe320
void cSea::ShutDownObject()
{
	cRenderGroup* mesh = m_renderGroup;
	if (mesh) {
		delete mesh;
		m_renderGroup = 0;
	}

	gpRenderer->UnloadTexture(m_texture2Index, 1);
	gpRenderer->UnloadTexture(m_textureIndex, 1);
	gpRenderer->UnloadMaterial(m_materialIndex);
	if (m_cells) {
		delete m_cells;
		m_cells = 0;
	}

	cObject::ShutDownObject();
}

// GLOBAL: LEGORACERS2 0x537300
const float g_unk0x537300 = 0.075f;

// FUNCTION: LEGORACERS2 0x4fe3b0
int cSea::UpdateObject(float p_time)
{
	float phase = cAtomPhysics::Physics30FPSRatio * 0.02f + m_wavePhase;
	m_wavePhase = phase;
	if (phase > g_pi + g_pi) {
		m_wavePhase = phase - (g_pi + g_pi);
	}

	m_waveHeight = (float) (sin((double) m_wavePhase) * m_desc.m_depth);
	m_textureScroll.m_x = sinf(m_wavePhase) * g_unk0x537300;
	m_textureScroll.m_y = sinf(m_wavePhase + 1.0f) * 0.15f;
	return 0;
}

// FUNCTION: LEGORACERS2 0x4fe440
void cSea::Render()
{
	if (m_terrain) {
		cRenderGroupCache* sub = gpRenderer->m_caches[0];
		cRenderer* renderer = gpRenderer;
		renderer->m_caches[0]->Add(tGenericObject, 0, this, (sub->m_tableSize - 3) << sub->m_shift);
	}
}

// FUNCTION: LEGORACERS2 0x4fe480
void cSea::RenderDirectly(void* p_a)
{
	cTerrain2* terrain = m_terrain;
	sTerrainFreed* shell = terrain->m_occlusion;
	m_numBatchVertices = 0;
	m_numBatchIndices = 0;
	m_vertexBuffer->SetDirectAccess(1);
	m_indexBuffer->SetDirectAccess(1);
	m_vertexBuffer->Open(0, 0, 1, 0);
	m_indexBuffer->Open(0, 0, 1);
	cVertexBuffer* vb = m_vertexBuffer;
	m_vertexCursor = vb->GetVertexOffset(0) + vb->GetVectorOffset();
	m_indexCursor = m_indexBuffer->m_vertexIndices;
	if (shell) {
		sSeaCell* cell;
		int i;
		for (i = 0, cell = m_cells; i < m_numCells; i++, cell++) {
			unsigned int hidden = 0xffffffff;
			if (cell->m_flags & 0x20) {
				for (int j = 0; j < 4; j++) {
					hidden &= shell->GetTerrainGridVisibility((j & 1) + cell->m_tileX, (j >> 1) + cell->m_tileY);
				}

				if ((hidden & 6) == 0) {
					RenderGrid(cell);
				}
			}
			else {
				RenderGrid(cell);
			}
		}
	}
	else {
		sSeaCell* cell;
		int i;
		for (i = 0, cell = m_cells; i < m_numCells; i++, cell++) {
			RenderGrid(cell);
		}
	}

	FlushVertexBatch();
	m_indexBuffer->Close(1, 0);
	m_vertexBuffer->Close(1);
	m_indexBuffer->SetDirectAccess(0);
	m_vertexBuffer->SetDirectAccess(0);
}

// FUNCTION: LEGORACERS2 0x4fe600
void cSea::FlushVertexBatch()
{
	if (m_numBatchIndices > 0) {
		m_indexBuffer->Close(1, 0);
		m_vertexBuffer->Close(1);
		m_renderGroup->FUN_inline_SetNumVertices(m_numBatchVertices);
		m_renderGroup->FUN_inline_SetNumPrims(m_numBatchIndices - 3);
		Matrix* matrix = m_terrain->cObject::m_pPhysicsObject->GetMatrix();
		gpRenderer->SetWorldMatrix(matrix, m_terrain->GetPos());
		gpRenderer->ProcessAndRenderGeometry(*m_renderGroup);
		m_vertexBuffer->Open(0, 0, 1, 0);
		m_indexBuffer->Open(0, 0, 1);
	}

	m_numBatchVertices = 0;
	m_numBatchIndices = 0;
	m_vertexCursor = m_vertexBuffer->GetVertexOffset(0) + m_vertexBuffer->GetVectorOffset();
	m_indexCursor = m_indexBuffer->m_vertexIndices;
}

// FUNCTION: LEGORACERS2 0x4fe700
void cSea::RenderGrid(sSeaCell* p_cell)
{
	int type = p_cell->m_type;
	sSeaGrid* grid;
	int row;
	int column;
	int alpha;
	if (type == 0) {
		grid = &m_innerGrid;
	}
	else {
		grid = &m_outerGrid;
	}

	if (m_numBatchVertices + grid->m_vertices > m_maxBatchVertices) {
		FlushVertexBatch();
	}
	else if (m_numBatchIndices + 2 + grid->m_indices > m_maxBatchIndices) {
		FlushVertexBatch();
	}

	Vector pos;
	Vector step;
	int addVertices = grid->m_vertices;
	int addIndices = grid->m_indices;
	pos.m_y = m_waveHeight + m_desc.m_level;
	pos.m_z = p_cell->m_pos.m_z;
	cTextureUV cellUv = p_cell->m_uv;
	step.m_x = p_cell->m_size.m_x * grid->m_step.m_x;
	int columns = grid->m_columns;
	step.m_y = p_cell->m_size.m_z * grid->m_step.m_y;
	cellUv.m_u += m_textureScroll.m_x;
	cTextureUV uv;
	uv.m_v = cellUv.m_v + m_textureScroll.m_y;
	cTextureUV duv;
	duv.m_u = step.m_x * m_textureScale;
	duv.m_v = step.m_y * m_textureScale;
	if (type < 2) {
		if (p_cell->m_flags & 0x10) {
			int tileX = p_cell->m_tileX;
			int tileY = p_cell->m_tileY;
			int halfColumns = columns >> 1;
			int halfRows = grid->m_rows >> 1;
			int stride = m_terrain->GetGridInfo(0, 0)->m_mip[2].m_width;
			for (int pass = 0; pass < 2; pass++) {
				sHMapPoint* heights[2];
				sMapGrid* mip = &m_terrain->GetGridInfo(tileX, tileY + pass)->m_mip[2];
				heights[0] = (sHMapPoint*) mip->m_data;
				mip = &m_terrain->GetGridInfo(tileX + 1, tileY + pass)->m_mip[2];
				heights[1] = (sHMapPoint*) mip->m_data;
				for (row = 0; row < halfRows; row++) {
					pos.m_x = p_cell->m_pos.m_x;
					uv.m_u = cellUv.m_u;
					for (int half = 0; half < 2; half++, halfColumns++) {
						sHMapPoint* line = &heights[half][row * stride];
						for (column = 0; column < halfColumns; column++) {
							float depth = pos.m_y - (float) line[column].m_height * m_terrainHeightScale;
							if (((unsigned int&) depth & 0x80000000) != 0) {
								m_vertexColour.m_alpha = 0x40;
							}
							else if (depth > m_fadeDepth) {
								m_vertexColour.m_alpha = 0xff;
							}
							else {
								// Keep the literal: it is shared with overlay.cpp's pulse constant.
								float scaled = depth * 95.0f;
								alpha = FloatToInt(scaled);
								m_vertexColour.m_alpha = (char) alpha + 0x40;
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
			m_vertexColour.m_alpha = 0xff;
			for (row = grid->m_rows; row > 0; row--) {
				pos.m_x = p_cell->m_pos.m_x;
				uv.m_u = cellUv.m_u;
				for (column = columns; column > 0; column--) {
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
		int dLeft = FloatToInt((float) ((p_cell->m_colour[2] - p_cell->m_colour[0]) << 16) * grid->m_step.m_y);
		int dRight = FloatToInt((float) ((p_cell->m_colour[3] - p_cell->m_colour[1]) << 16) * grid->m_step.m_y);
		for (row = grid->m_rows; row > 0; row--) {
			pos.m_x = p_cell->m_pos.m_x;
			uv.m_u = cellUv.m_u;
			alpha = left;
			int dAlpha = FloatToInt((float) (right - left) * grid->m_step.m_x);
			for (column = columns; column > 0; column--) {
				m_vertexColour.m_alpha = (unsigned char) (alpha >> 16);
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

	unsigned short index = (unsigned short) m_numBatchVertices;
	unsigned short other = columns + index;
	if (m_numBatchIndices != 0) {
		*m_indexCursor = m_indexCursor[-1];
		m_indexCursor++;
		*m_indexCursor = index;
		m_indexCursor++;
		addIndices += 2;
	}

	for (int strips = (grid->m_rows - 1) >> 1; strips > 0; strips--) {
		for (column = columns; column > 0; column--) {
			*m_indexCursor = index;
			m_indexCursor++;
			index++;
			*m_indexCursor = other;
			m_indexCursor++;
			other++;
		}

		*m_indexCursor = m_indexCursor[-1];
		m_indexCursor++;
		unsigned short top = other - 1;
		unsigned short back = columns + top;
		for (column = columns; column > 0; column--) {
			*m_indexCursor = top;
			m_indexCursor++;
			top--;
			*m_indexCursor = back;
			m_indexCursor++;
			back--;
		}

		*m_indexCursor = m_indexCursor[-1];
		m_indexCursor++;
		index = back + 1;
		other = columns + index;
	}

	m_numBatchVertices += addVertices;
	m_numBatchIndices += addIndices;
}

// FUNCTION: LEGORACERS2 0x4fed90
void cSea::CreateRequiredGrids()
{
	float low = m_desc.m_level - m_desc.m_depth;
	m_numSkirtCells = 0;
	m_numEdgeCells = 0;
	float top = m_desc.m_depth + m_desc.m_level;
	m_numInnerCells = 0;
	m_numCells = 0;
	if (m_desc.m_terrainName.m_name[0]) {
		m_terrain = (cTerrain2*) cObject::GetcObject(m_desc.m_terrainName, 1, 0);
		if (m_terrain) {
			int tilesX = m_terrain->m_tilesX >> 1;
			int tilesY = m_terrain->m_tilesY >> 1;
			unsigned int* list =
				(unsigned int*) cMemorySystem::GetMemorySys()->GetMemoryHigh(tilesY * tilesX * 4, "Sea level testing");
			sTerrainFreed* shell = m_terrain->m_occlusion;
			cAtomPhysics& body = *m_terrain; // a reference: a pointer conversion would add a null test
			float seaTop = top + body.GetPos()->m_y;
			sTerrainTile* tile;
			m_terrainHeightScale = m_terrain->m_scale.m_y;

			// The tiles (in steps of two) that have a corner below the top of the waves.
			int i;
			int j;
			for (j = 0; j < m_terrain->m_tilesY; j += 2) {
				for (i = 0; i < m_terrain->m_tilesX; i += 2) {
					int found = 0;
					for (int dy = 0; dy < 2; dy++) {
						for (int dx = 0; dx < 2; dx++) {
							tile = m_terrain->GetGridInfo(dx + i, dy + j);
							for (int k = 0; k < 8; k++) {
								if (tile->m_corner[k].m_pos.m_y < top) {
									list[m_numInnerCells] = j << 16 | i;
									m_numInnerCells++;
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
			m_numEdgeCells += tilesX * 4;
			m_numEdgeCells += tilesY * 4;
			m_numSkirtCells += (tilesX + 4) * 2;
			m_numSkirtCells += tilesY * 2;
			m_numSkirtCells += 4;
			m_numCells += m_numInnerCells;
			m_numCells += m_numEdgeCells;
			m_numCells += m_numSkirtCells;
			m_cells = new sSeaCell[m_numCells];
			sSeaCell* cells = m_cells;
			j = 0;
			sSeaVec2 size;
			size = sSeaVec2(tile->m_corner[6].m_pos.m_x, tile->m_corner[6].m_pos.m_z);
			size -= sSeaVec2(tile->m_corner[0].m_pos.m_x, tile->m_corner[0].m_pos.m_z);
			size *= 2.0f; // a cell spans two tiles
			for (; j < m_numInnerCells; j++) {
				unsigned int entry = list[j];
				int tx = entry & 0xffff;
				int ty = (int) entry >> 16;
				tile = m_terrain->GetGridInfo(tx, ty);
				cells->m_pos = sSeaVec2(tile->m_corner[0].m_pos.m_x, tile->m_corner[0].m_pos.m_z);
				cells->m_size = size;
				for (i = 0; i < 4; i++) {
					if (low - m_terrain->GetGridInfo((i & 1) + tx, (i >> 1) + ty)->m_corner[1].m_pos.m_y <
						m_fadeDepth) {
						break;
					}
				}

				cells->m_flags = i < 4 && m_depthFadeEnabled == 1 ? 0x10 : 0;

				if (shell != 0) {
					float highest = -2.1474836e+09f;
					static sSeaCorners corners;
					for (i = 0; i < 4; i++) {
						shell->GetWorldGridCoordinates((i & 1) + tx, (i >> 1) + ty, corners.m_points);
						for (int e = 0; e < 8; e++) {
							if (highest < corners.m_points[e].m_y) {
								highest = corners.m_points[e].m_y;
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

			cMemorySystem::GetMemorySys()->FreeMemory(list);
			tilesX = m_terrain->m_tilesX >> 1;
			tilesY = m_terrain->m_tilesY >> 1;

			// The rim of the terrain: two rows / columns of cells outside each side.
			tile = m_terrain->GetGridInfo(0, 0);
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

			tile = m_terrain->GetGridInfo(0, tilesY * 2 - 2);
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
			tile = m_terrain->GetGridInfo(0, 0);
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

			tile = m_terrain->GetGridInfo(tilesX * 2 - 2, 0);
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
			tile = m_terrain->GetGridInfo(0, 0);
			start = sSeaVec2(tile->m_corner[0].m_pos.m_x, tile->m_corner[0].m_pos.m_z);
			float twoWidth = size.m_x + size.m_x;
			start.m_x = start.m_x - twoWidth;
			float twoDepth = size.m_z + size.m_z;
			start.m_z -= twoDepth;
			start.m_z -= m_desc.m_border;
			sSeaVec2 corner0 = start;
			corner0.m_x -= m_desc.m_border;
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
			int rows = m_terrain->m_tilesY;
			tile = m_terrain->GetGridInfo(0, rows - 2);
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
			tile = m_terrain->GetGridInfo(0, 0);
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

			int cols = m_terrain->m_tilesX;
			tile = m_terrain->GetGridInfo(cols - 2, 0);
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
			cells = m_cells;
			for (i = 0; i < m_numCells; i++, cells++) {
				short u = (short) FloatToInt(m_textureScale * cells->m_pos.m_x * 65536.0f);
				short w = (short) FloatToInt(cells->m_pos.m_z * m_textureScale * 65536.0f);
				cells->m_uv.m_u = (float) u * 1.52587890625e-05f;
				cells->m_uv.m_v = (float) w * 1.52587890625e-05f;
			}
		}
	}
}

// GLOBAL: LEGORACERS2 0x6f9ac0
cRegisterSea g_seaFactory = cRegisterSea("cSea");

// GLOBAL: LEGORACERS2 0x54b9ac
cObjectFactory* pRegisterSea = &g_seaFactory;


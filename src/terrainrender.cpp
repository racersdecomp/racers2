#include "speedconv.h"
#include "terrainrender.h"

#include "app.h"
#include "camera.h"
#include "checkpoint.h"
#include "display.h"
#include "maths.h"
#include "model.h"
#include "terrain2.h"

#include <string.h>

// The thunk at 0x4ea530 and the 2 pi initialiser at 0x4ea540 are compiler-generated.

// Raw access to the members of cTerrain2 and its tiles that terrain2.h does not name.
#define FIELD(p_type, p_base, p_offset) (*(p_type*) ((char*) (p_base) + (p_offset)))
#define TILE_LOD(p_tile) FIELD(signed char, p_tile, 0x11c)

// One terrain vertex, 0x24 bytes.
struct sTerrainVertex {
	float m_x;           // 0x00
	float m_y;           // 0x04
	float m_z;           // 0x08
	float m_nx;          // 0x0c
	float m_ny;          // 0x10
	float m_nz;          // 0x14
	unsigned int m_diffuse; // 0x18
	float m_u;           // 0x1c
	float m_v;           // 0x20
};

// GLOBAL: LEGORACERS2 0x54b07c
const unsigned int g_unk0x54b07c[16] = {0xff000000, 0xff101010, 0xff202020, 0xff303030, 0xff404040, 0xff505050,
										0xff606060, 0xff707070, 0xff808080, 0xff909090, 0xffa0a0a0, 0xffb0b0b0,
										0xffc0c0c0, 0xffd0d0d0, 0xffe0e0e0, 0xfff0f0f0};

// GLOBAL: LEGORACERS2 0x54b0bc
const unsigned int g_unk0x54b0bc[16] = {0xff000000, 0xff101010, 0xff202020, 0xff303030, 0xff404040, 0xff505050,
										0xff606060, 0xff707070, 0xff808080, 0xff909090, 0xffa0a0a0, 0xffb0b0b0,
										0xffc0c0c0, 0xffd0d0d0, 0xffe0e0e0, 0xfff0f0f0};

// GLOBAL: LEGORACERS2 0x6e4518
float g_unk0x6e4518;

// GLOBAL: LEGORACERS2 0x6e451c
float g_unk0x6e451c;

// GLOBAL: LEGORACERS2 0x6e4520
float g_unk0x6e4520;

// GLOBAL: LEGORACERS2 0x6e4524
float g_unk0x6e4524;

// GLOBAL: LEGORACERS2 0x6e4528
float g_unk0x6e4528;

// GLOBAL: LEGORACERS2 0x6e452c
float g_unk0x6e452c;

// GLOBAL: LEGORACERS2 0x6e4530
float g_unk0x6e4530;

// GLOBAL: LEGORACERS2 0x6e4534
float g_unk0x6e4534;

// GLOBAL: LEGORACERS2 0x6e4538
float g_unk0x6e4538;

// GLOBAL: LEGORACERS2 0x6e453c
float g_unk0x6e453c;

// GLOBAL: LEGORACERS2 0x6e4540
float g_unk0x6e4540;

// GLOBAL: LEGORACERS2 0x6e4544
float g_unk0x6e4544;

// GLOBAL: LEGORACERS2 0x6e4548
float g_unk0x6e4548;

// GLOBAL: LEGORACERS2 0x6e454c
float g_unk0x6e454c;

// FUNCTION: LEGORACERS2 0x4ea550
void FUN_004ea550(cTerrain2* p_terrain)
{
	int x = 0;
	int rows = p_terrain->m_tilesY;
	char* tile = (char*) p_terrain->m_tiles;
	int tilesY = rows;
	sTerrainEdgeFlags flags;

	if (0 < p_terrain->m_tilesX) {
		do {
			int y = 0;

			if (0 < rows) {
				do {
					int lod = TILE_LOD(tile);

					if (lod != -1 && lod < p_terrain->m_unk0x1d4 - 1) {
						int other;

						*(int*) &flags = 0;

						if (0 < x) {
							other = TILE_LOD(tile - tilesY * 0x120);

							if (other != -1 && other > lod) {
								flags.m_unk0x00 = 1;
							}
						}

						if (x < p_terrain->m_tilesX - 1) {
							other = TILE_LOD(tile + tilesY * 0x120);

							if (other != -1 && other > lod) {
								flags.m_unk0x02 = 1;
							}
						}

						if (0 < y) {
							other = TILE_LOD(tile - 0x120);

							if (other != -1 && other > lod) {
								flags.m_unk0x01 = 1;
							}
						}

						if (y < rows - 1) {
							other = TILE_LOD(tile + 0x120);

							if (other != -1 && other > lod) {
								flags.m_unk0x03 = 1;
							}
						}

						((sMapGrid*) (tile + 0x90 + lod * 0x20))->SetMipEdges(&flags);
					}

					rows = p_terrain->m_tilesY;
					y++;
					tile += 0x120;
				} while (y < rows);
			}

			x++;
		} while (x < p_terrain->m_tilesX);
	}
}

// Binds the Direct3D texture of the cDisplay texture slot p_index to stage 0, unless it is already bound.
inline void FUN_inline_BindTexture(cDisplay* p_display, int p_index)
{
	IDirect3DBaseTexture8** stage = &p_display->m_stageTextures[0];
	if ((int) *stage != p_index) {
		*stage = (IDirect3DBaseTexture8*) p_index;
		p_display->m_device->SetTexture(0, p_display->m_textures[p_index].m_d3dTextures[1]);
	}
}

// The vertex scale of the terrain vertex set-up (by-value floats: the original loads z, y, x and stores x, y, z).
inline void FUN_inline_SetVertexScale(float p_x, float p_y, float p_z)
{
	g_unk0x6e4518 = p_x;
	g_unk0x6e451c = p_y;
	g_unk0x6e4520 = p_z;
}

// The vertex source / shader set-up 0x4e0d40, expanded inline here as in the original (the same body as
// displayrender.cpp's twin; other units call the out-of-line copy).
inline void cDisplay::FUN_inline_SetSource(int p_buffer, int p_stride, int p_shader)
{
	if (p_buffer == 0) {
		m_unk0xc761c = 0;
		if (m_unk0xc7620 != p_shader) {
			m_unk0xc7620 = p_shader;
			m_device->SetVertexShader(p_shader);
		}
	}
	else if (m_unk0xc761c != p_buffer) {
		m_unk0xc761c = p_buffer;
		m_device->SetStreamSource(0, (IDirect3DVertexBuffer8*) p_buffer, p_stride);
		if (m_unk0xc7620 != p_shader) {
			m_unk0xc7620 = p_shader;
			m_device->SetVertexShader(p_shader);
		}
	}
}

// Sets all four components to one value. The double parameter keeps the value on the FPU: the original
// loads it once and stores it with `fst` x3 + `fstp` (a float parameter gives integer moves).
static inline void FUN_inline_SetAll4(sFloat4* p_v, double p_value)
{
	p_v->m_v[0] = p_value;
	p_v->m_v[1] = p_value;
	p_v->m_v[2] = p_value;
	p_v->m_v[3] = p_value;
}

// The point count of one mip grid. The original reads the height through the full address and the width
// through the materialised grid pointer (`lea` + [+4]): the inline parameter (rule AM1).
static inline int FUN_inline_GridSize(sMapGrid* p_grid)
{
	return p_grid->m_height * p_grid->m_width;
}

// Draws the visible tiles of the terrain: chooses a level of detail for each tile, then batches the tiles
// that share a texture layer into the vertex and index buffers and draws them once per layer.
// FUNCTION: LEGORACERS2 0x4ea690
void cDisplay::FUN_004ea690(cTerrain2* p_terrain)
{
	sFloat4 saved = *(sFloat4*) m_unk0x24578;
	// The light state passed to VTable0x03c: a mask, then a direction (floats: the original stores 0.0f
	// immediates, not the cached integer zero).
	struct {
		unsigned int m_mask;
		float m_dir[3];
	} light;
	float diffuse[4];
	int layerIds[16];
	char* batch[32];
	int i;

	light.m_mask = -1;
	light.m_dir[0] = 0.0f;
	light.m_dir[1] = 0.0f;
	light.m_dir[2] = 0.0f;
	diffuse[3] = 1.0f;
	diffuse[0] = (float) p_terrain->m_material.m_diffuse.m_r * 0.003921569f;
	diffuse[1] = (float) p_terrain->m_material.m_diffuse.m_g * 0.003921569f;
	diffuse[2] = (float) p_terrain->m_material.m_diffuse.m_b * 0.003921569f;

	Vector* pos = p_terrain->cObject::m_unk0x54->GetPos();
	Matrix* rot = p_terrain->cObject::m_unk0x54->GetMatrix();
	VTable0x030(rot, pos);
	VTable0x068();
	FUN_004dd0b0(m_unk0xc7ed8);
	FUN_004dfec0(diffuse);
	VTable0x098(1);
	SetRenderState((D3DRENDERSTATETYPE) 0x93, 1);
	SetRenderState((D3DRENDERSTATETYPE) 0x91, 1);
	SetRenderState((D3DRENDERSTATETYPE) 0x8d, 1);
	FUN_inline_SetSource((int) m_unk0xc7ee0, 0x24, 0x152);

	// The device is read before the index buffer call (the original keeps it in the parameter slot across it).
	// match-only: one pointer variable holds the device here and the batch end below (frame 0x150 as orig).
	char** batchEnd = (char**) m_device;
	((IDirect3DDevice8*) batchEnd)->SetIndices((IDirect3DIndexBuffer8*) m_unk0xc7ee8->VTable0x18(), 0);
	FUN_004e1e60(-1);

	for (i = 0; i < 8; i++) {
		SetTextureStageState(i, (D3DTEXTURESTAGESTATETYPE) 0xd, 1);
		SetTextureStageState(i, (D3DTEXTURESTAGESTATETYPE) 0xe, 1);
	}

	cCamera* camera = gpCurrentCamera;
	Vector* eye = camera->GetPos();
	VTable0x03c(eye, 1000.0f, 0, &light.m_mask);

	if (IsHardwareTnL() == 0) {
		float intensity = FUN_004bf860();
		sFloat4 material;

		material.m_v[0] = 1.0f;
		material.m_v[1] = 1.0f;
		material.m_v[2] = 1.0f;
		material.m_v[3] = 1.0f;
		sUnk0x4c06d0* mat = ((cRenderer*) this)->GetMaterial(m_unk0xc7ed8);

		if (intensity > 1.0f) {
			FUN_inline_SetAll4(&material, intensity);
		}

		*(sFloat4*) ((char*) mat + 0x10) = material;
	}

	FUN_inline_SetVertexScale(p_terrain->m_scaleX, p_terrain->m_scaleY, p_terrain->m_scaleZ);
	g_unk0x6e4524 = 0;
	// Both tile extents are loaded before the first divide in the original; the offsets are zeroed
	// before the scales (the original stores them between the extent conversions).
	int width = p_terrain->m_tileW - 1;
	int height = p_terrain->m_tileH - 1;
	g_unk0x6e4530 = 0;
	g_unk0x6e4534 = 0;
	g_unk0x6e4528 = 1.0f / (float) width;
	g_unk0x6e452c = 1.0f / (float) height;
	g_unk0x6e4528 = (FIELD(float, p_terrain, 0x4a00) - FIELD(float, p_terrain, 0x49f8)) * g_unk0x6e4528;
	g_unk0x6e452c = (FIELD(float, p_terrain, 0x4a04) - FIELD(float, p_terrain, 0x49fc)) * g_unk0x6e452c;
	g_unk0x6e4538 = 0.007874016f;
	g_unk0x6e453c = 0.007874016f;
	g_unk0x6e4540 = 0.007874016f;
	g_unk0x6e4544 = 0;

	int visible = 0;
	// One pointer local: the visibility grid here, reused below as the cursor over the tile order list (the
	// original shares the symbol across the two types; il_targets res5 E1).
	sTerrainVisibility* grid = (sTerrainVisibility*) p_terrain->m_unk0x4a84;
	int lodBias = 0;
	char* tile = (char*) p_terrain->m_tiles;
	int indexLimit = m_unk0xc7ee8->m_count;
	int maxLod = p_terrain->m_unk0x1d4 - 1;
	float bias = p_terrain->m_unk0x1ec; // X3: the original loads the terrain bias first
	float depthBias = m_matrices[5].m_m[14] - bias;
	float* thresholds = (float*) ((char*) p_terrain + 0x1d8 + maxLod * 4);
	char* cursor = tile;

	p_terrain->SetupDynamicMipDists();

	if (m_unk0x4d0 <= 3) {
		maxLod--;
		thresholds--;
		indexLimit = indexLimit >> 3;
		lodBias = 1;
	}

	int lod;
	i = 0;
	if (0 < p_terrain->m_tileCount) {
		do {
			// match-only DOUBLE-PAREN: likely a fully parenthesized DOT3 macro (every argument in parens); the
			// three cursor-read layers move the x87 schedule (dp1 91.51 -> 91.70), the matrix-read layers are no-ops
			float depth = (((((float*) cursor)[1]) * (g_display.m_matrices[5].m_m[6]) + (((float*) cursor)[0]) * (g_display.m_matrices[5].m_m[2])) + (((float*) cursor)[2]) * (g_display.m_matrices[5].m_m[10])) +
						  depthBias;

			if (((*(unsigned int*) &depth & 0x80000000) == 0) &&
				(grid->GetTerrainGridVisibility(i >> grid->m_log2Height, grid->m_unk0xec & i) & 7) == 0) {
				float distance[3];
				lod = maxLod;
				float* f = thresholds;

				VTable0x05c((float*) cursor, distance);
				float distSq = (distance[2] * distance[2] + distance[1] * distance[1]) + distance[0] * distance[0]; // X1: orig squares [1] first

				while (distSq < *f) {
					lod--;
					f--;

					if (lod <= 0) {
						break;
					}
				}

				signed char level = (signed char) (lodBias + lod);
				signed char maxLevel = FIELD(signed char, cursor, 0x11e) >> 1;

				if (level >= maxLevel) {
					level = maxLevel;
				}

				TILE_LOD(cursor) = level;
				visible++;
			}
			else {
				TILE_LOD(cursor) = -1;
			}

			i++;
			cursor += 0x120;
		} while (i < p_terrain->m_tileCount);

		if (0 < visible) {
			FUN_004ea550(p_terrain);

			char** list = (char**) p_terrain->m_unk0x4a7c;
			lod = p_terrain->m_tileCount;
			int halfWidth = p_terrain->m_width >> 1;
			int maxVertices = m_numVertices - 0x121;
			int halfHeight = p_terrain->m_height >> 1;
			int mode = -1;
			int count = 0;
			int indexPos = 0;
			int vertexBase = 0;
			int vertexCount = 0;
			int n;

			if (0 < p_terrain->m_unk0x134) {
				memcpy(layerIds, p_terrain->m_layerIds, p_terrain->m_unk0x134 * 4);
			}

			i = 0;
			if (lod >= 0) {
				grid = (sTerrainVisibility*) list;

				do {
					if (i < lod) {
						cursor = *(char**) grid;

						if (TILE_LOD(cursor) < 0) {
							mode = mode & ((signed char) (FIELD(char, cursor, 0x11e) << 7) >> 7);
							goto next;
						}

						if (mode == -1) {
							mode = (signed char) (FIELD(char, cursor, 0x11e) << 7) >> 7;
						}

						if (mode == 0 || count == 0x20 || vertexCount > maxVertices) {
							goto flush;
						}

						goto add;
					}

				flush:
					if (0 < count) {
						int layerCount = FIELD(signed char, batch[0], 0x11f);
						batchEnd = batch + count;
						char** it;

						if (m_unk0xc7ee8->VTable0x04(0, indexLimit, 1) == 1) {
							FUN_inline_BindTexture(this, m_unk0x22cdc[layerIds[FIELD(signed char, batch[0], 0x118)]]);
							char* data;
							char* write;

							if (m_unk0xc7ee0->Lock(0, vertexCount * 0x24, (BYTE**) &data, 0x2800) == 0) {
								write = data;

								for (it = batch; it < batchEnd; it++) {
									char* t = *it;

									g_unk0x6e4548 = (float) (FIELD(short, t, 0xc) - halfWidth);
									g_unk0x6e454c = (float) (FIELD(short, t, 0xe) - halfHeight);
									FUN_004eb530(&write, (sMapGrid*) (t + TILE_LOD(t) * 0x20 + 0x90), TILE_LOD(t), &indexPos, &vertexBase,
												 FIELD(signed char, t, 0x11e) >> 1);
								}

								m_unk0xc7ee0->Unlock();
							}

							m_unk0xc7ee8->VTable0x08(1, 1);
							int primitives = indexPos - 3;

							if (0 < primitives) {
								int k;
								// Named by the two hand-written shade loops below (kept in memory by the original).
								char* vertex;
								sTerrainPoint* point;
								int shift;

								if (IsHardwareTnL() == 1) {
									SetRenderState((D3DRENDERSTATETYPE) 0x1b, 0);
									m_device->DrawIndexedPrimitive(D3DPT_TRIANGLESTRIP, 0, vertexBase, 0, primitives);
									SetRenderState((D3DRENDERSTATETYPE) 0x1b, 1);

									for (k = 1; k < layerCount; k++) {
										// The nibble shift of this layer, read by the asm shade loop.
										shift = k * 4;
										FUN_inline_BindTexture(this, m_unk0x22cdc[layerIds[FIELD(signed char, batch[0], 0x118 + k)]]);

										if (m_unk0xc7ee0->Lock(0, vertexCount * 0x24, (BYTE**) &data, 0x800) == 0) {
											write = data;

											for (it = batch; it < batchEnd; it++) {
												sMapGrid* mip = (sMapGrid*) (*it + TILE_LOD(*it) * 0x20 + 0x90);
												point = mip->m_data;
												char* end = write + mip->m_height * mip->m_width * 0x24;

												while (write < end) {
													vertex = write;
													// original hand-written asm: diffuse = shade table[(nibbles >> shift) & 0xf]
													__asm {
														mov edx, point
														mov ecx, shift
														mov ax, word ptr [edx + 6]
														mov edx, vertex
														shr eax, cl
														and eax, 0xf
														mov eax, dword ptr g_unk0x54b07c[eax * 4]
														mov dword ptr [edx + 0x18], eax
													}
													write += 0x24;
													point++;
												}
											}

											m_unk0xc7ee0->Unlock();
											m_device->DrawIndexedPrimitive(D3DPT_TRIANGLESTRIP, 0, vertexBase, 0, primitives);
										}
									}
								}
								else {
									m_device->ProcessVertices(0, 0, vertexBase, (IDirect3DVertexBuffer8*) m_unk0xc7ee4, 0);
									FUN_inline_SetSource((int) m_unk0xc7ee4, 0x1c, 0x144);
									SetRenderState((D3DRENDERSTATETYPE) 0x14, 1);
									m_device->DrawIndexedPrimitive(D3DPT_TRIANGLESTRIP, 0, vertexBase, 0, primitives);
									SetRenderState((D3DRENDERSTATETYPE) 0x14, 2);

									for (k = 1; k < layerCount; k++) {
										shift = k * 4;
										FUN_inline_BindTexture(this, m_unk0x22cdc[layerIds[FIELD(signed char, batch[0], 0x118 + k)]]);

										if (m_unk0xc7ee4->Lock(0, vertexCount * 0x1c, (BYTE**) &data, 0x800) == 0) {
											vertex = data;

											for (it = batch; it < batchEnd; it++) {
												sMapGrid* mip = (sMapGrid*) (*it + TILE_LOD(*it) * 0x20 + 0x90);
												point = mip->m_data;
												char* end = vertex + mip->m_height * mip->m_width * 0x1c;

												while (vertex < end) {
													// original hand-written asm: specular alpha byte = (nibbles >> shift) << 4
													__asm {
														mov edx, point
														mov ecx, shift
														mov ax, word ptr [edx + 6]
														mov edx, vertex
														shr eax, cl
														shl eax, 4
														mov byte ptr [edx + 0x13], al
													}
													vertex += 0x1c;
													point++;
												}
											}

											m_unk0xc7ee4->Unlock();
											m_device->DrawIndexedPrimitive(D3DPT_TRIANGLESTRIP, 0, vertexBase, 0, primitives);
										}
									}

									FUN_inline_SetSource((int) m_unk0xc7ee0, 0x24, 0x152);
								}

								if (GetApp()->VTable0x30() != 0) {
									SetRenderState((D3DRENDERSTATETYPE) 8, 2);
									// Yellow as one dword (the original pushes it from a register; a byte-wise
									// sColour4 local costs a frame slot it does not have).
									unsigned int wire = 0xff00ffff;
									VTable0x0c0(*(sColour4*) &wire);
									FUN_004dd0b0(m_unk0xc7ed8);
									SetRenderState((D3DRENDERSTATETYPE) 0x1b, 0);
									FUN_inline_BindTexture(this, m_unk0x22cd8);
									VTable0x09c(2);
									m_device->DrawIndexedPrimitive(D3DPT_TRIANGLESTRIP, 0, vertexBase, 0, primitives);
									VTable0x09c(0);
									VTable0x0c4();
									FUN_004dd0b0(m_unk0xc7ed8);
									SetRenderState((D3DRENDERSTATETYPE) 0x8d, 1);
									VTable0x098(1);
									SetRenderState((D3DRENDERSTATETYPE) 8, m_fillMode);
								}
							}
						}

						count = 0;
						vertexCount = 0;
						vertexBase = 0;
						indexPos = 0;
					}

					mode = -1;

				add:
					batch[count] = cursor;
					count++;
					vertexCount += FUN_inline_GridSize((sMapGrid*) (cursor + TILE_LOD(cursor) * 0x20 + 0x90));

				next:
					i++;
					grid = (sTerrainVisibility*) ((char**) grid + 1);
				} while (i <= lod);
			}
		}
	}

	VTable0x0c8(0);
	SetRenderState((D3DRENDERSTATETYPE) 0x93, 0);
	SetRenderState((D3DRENDERSTATETYPE) 0x91, 0);
	SetRenderState((D3DRENDERSTATETYPE) 0x8d, 0);
	FUN_004dfec0((float*) &saved);
}

// One vertex from one height-field point: u and x from the column, y from the height, the normal from
// the three signed bytes, diffuse from the 16-entry colour table (index = low nibble).
// original hand-written asm (x87 interleaved with fxch; the only `fild word` users in the game).
inline void FUN_inline_TerrainVertexTable(sTerrainVertex* p_v, sTerrainPoint* p_point, int p_col)
{
	int nx;
	int ny;
	int nz;

	__asm {
		mov ecx, p_point
		fild word ptr [ecx]
		movsx eax, byte ptr [ecx + 2]
		fmul g_unk0x6e451c
		mov nx, eax
		fild p_col
		movsx eax, byte ptr [ecx + 3]
		mov edx, p_v
		mov ny, eax
		fld st(0)
		fadd g_unk0x6e4548
		fxch st(1)
		fmul g_unk0x6e4528
		fxch st(1)
		fmul g_unk0x6e4520
		fxch st(1)
		fstp dword ptr [edx + 0x1c]
		movsx eax, byte ptr [ecx + 4]
		fstp dword ptr [edx]
		mov nz, eax
		fstp dword ptr [edx + 4]
		mov ax, word ptr [ecx + 6]
		fild nx
		fmul g_unk0x6e4538
		fild ny
		fmul g_unk0x6e453c
		fild nz
		fmul g_unk0x6e4540
		fxch st(1)
		fstp dword ptr [edx + 0x10]
		and eax, 0xf
		fstp dword ptr [edx + 0x14]
		mov eax, dword ptr g_unk0x54b0bc[eax * 4]
		fstp dword ptr [edx + 0xc]
		mov dword ptr [edx + 0x18], eax
	}
}

// The same with the nibble as alpha over white (no hardware transform and lighting).
// original hand-written asm
inline void FUN_inline_TerrainVertexAlpha(sTerrainVertex* p_v, sTerrainPoint* p_point, int p_col)
{
	int nx;
	int ny;
	int nz;

	__asm {
		mov ecx, p_point
		fild word ptr [ecx]
		movsx eax, byte ptr [ecx + 2]
		fmul g_unk0x6e451c
		mov nx, eax
		fild p_col
		movsx eax, byte ptr [ecx + 3]
		mov edx, p_v
		mov ny, eax
		fld st(0)
		fadd g_unk0x6e4548
		fxch st(1)
		fmul g_unk0x6e4528
		fxch st(1)
		fmul g_unk0x6e4520
		fxch st(1)
		fstp dword ptr [edx + 0x1c]
		movsx eax, byte ptr [ecx + 4]
		fstp dword ptr [edx]
		mov nz, eax
		fstp dword ptr [edx + 4]
		mov ax, word ptr [ecx + 6]
		fild nx
		fmul g_unk0x6e4538
		fild ny
		fmul g_unk0x6e453c
		fild nz
		fmul g_unk0x6e4540
		fxch st(1)
		fstp dword ptr [edx + 0x10]
		shl eax, 0x1c
		fstp dword ptr [edx + 0x14]
		or eax, 0xffffff
		fstp dword ptr [edx + 0xc]
		mov dword ptr [edx + 0x18], eax
	}
}

// The per-row values shared by a row of terrain vertices (depth and v coordinate).
// original hand-written asm
inline void FUN_inline_TerrainRow(sTerrainVertex* p_v, int p_row)
{
	__asm {
		fild p_row
		mov edx, p_v
		fld st(0)
		fadd g_unk0x6e454c
		fxch st(1)
		fmul g_unk0x6e452c
		fxch st(1)
		fmul g_unk0x6e4520
		fxch st(1)
		fstp dword ptr [edx + 0x20]
		fstp dword ptr [edx + 8]
	}
}

// Writes the vertices and the triangle strip indices of one terrain tile (level p_level) at the write
// cursors; p_mode is the tile's flag byte shifted right once (7 = regular grid strip).
// FUNCTION: LEGORACERS2 0x4eb530
void cDisplay::FUN_004eb530(char** p_cursor, sMapGrid* p_mip, int p_level, int* p_indexPos, int* p_vertexBase, int p_mode)
{
	int width = p_mip->m_width;
	int height = p_mip->m_height;
	int count = height * width;
	int lastRow = height - 1;
	unsigned short base = (unsigned short) *p_vertexBase;
	unsigned short next = width + base;
	unsigned short* indices = (unsigned short*) ((char*) m_unk0xc7ee8->m_data + *p_indexPos * 2);
	sTerrainPoint* point = p_mip->m_data;
	int step = 1 << p_level;
	int rows = height << p_level;
	int cols = width << p_level;
	sTerrainVertex rowVertex;
	int row;
	int col;

	if (IsHardwareTnL() == 1) {
		for (row = 0; row < rows; row += step) {
			FUN_inline_TerrainRow(&rowVertex, row);

			for (col = 0; col < cols; col += step, *p_cursor += 0x24, point++) {
				FUN_inline_TerrainVertexTable((sTerrainVertex*) *p_cursor, point, col);








				((sTerrainVertex*) *p_cursor)->m_z = rowVertex.m_z;
				((sTerrainVertex*) *p_cursor)->m_v = rowVertex.m_v;
			}
		}
	}
	else {
		for (row = 0; row < rows; row += step) {
			FUN_inline_TerrainRow(&rowVertex, row);

			for (col = 0; col < cols; col += step, *p_cursor += 0x24, point++) {
				FUN_inline_TerrainVertexAlpha((sTerrainVertex*) *p_cursor, point, col);








				((sTerrainVertex*) *p_cursor)->m_z = rowVertex.m_z;
				((sTerrainVertex*) *p_cursor)->m_v = rowVertex.m_v;
			}
		}
	}

	int prefix;

	if (*p_indexPos != 0) {
		*indices = indices[-1];
		indices++;
		*indices++ = base;
		prefix = 2;
	}
	else {
		prefix = 0;
	}

	if (p_mode != 7) {
		// Triangle strip over the cells, skipping the cells whose flag (bit 7 of byte 5) is set: a run of
		// skipped cells is bridged with degenerate triangles.
		unsigned short* limit;

		if (prefix == 0) {
			limit = indices;
		}
		else {
			limit = indices - 1;
		}

		unsigned short* start = indices;
		sTerrainPoint* cell = p_mip->m_data + p_mip->m_width + 1;
		unsigned int prev = cell->m_flags >> 7;

		if (lastRow > 0) {
			int rowsLeft = lastRow;

			do {
				if (width - 1 > 0) {
					int n = width - 1;

					do {
						unsigned int flag = cell->m_flags >> 7;

						if (prev != (cell->m_flags >> 7)) {
							prev = flag;

							if (prev == 0) {
								if (indices > limit) {
									*indices = indices[-1];
									indices++;
									*indices++ = base;
									*indices++ = base;
									*indices++ = base;
								}
							}
							else {
								*indices++ = base;
								*indices++ = next;
							}
						}

						if (prev == 0) {
							*indices++ = base;
							*indices++ = next;
						}

						cell++;
						base++;
						next++;
						n--;
					} while (n != 0);
				}

				if (prev == 0) {
					*indices++ = base;
					*indices++ = next;
				}

				cell++;
				base++;
				prev = 1;
				next++;
				rowsLeft--;
			} while (rowsLeft != 0);
		}

		int emitted = indices - start;

		if (emitted > 0) {
			*indices = indices[-1];
			indices++;
			*indices = indices[-1];
			prefix += emitted + 2;
		}
		else {
			prefix = 0;
		}
	}
	else {
		// Regular grid: one strip, a row pair at a time (forward, then back), written as dword pairs.
		prefix += (width * 2 + 1) * lastRow;
		__asm {
			movzx eax, base
			movzx ebx, next
			mov edi, indices
			mov edx, lastRow
			shr edx, 1
			mov ecx, width
		forward:
			mov dword ptr [edi], eax
			mov dword ptr [edi + 2], ebx
			add edi, 4
			inc eax
			inc ebx
			dec ecx
			jne forward
			dec ebx
			mov ecx, width
			mov dword ptr [edi], ebx
			add edi, 2
			mov eax, ebx
			add ebx, ecx
		back:
			mov dword ptr [edi], eax
			mov dword ptr [edi + 2], ebx
			add edi, 4
			dec eax
			dec ebx
			dec ecx
			jne back
			inc ebx
			mov ecx, width
			mov dword ptr [edi], ebx
			add edi, 2
			mov eax, ebx
			add ebx, ecx
			dec edx
			jne forward
		}
	}

	*p_indexPos += prefix;
	*p_vertexBase += count;
}

// Moves a world-space point into the terrain's own space (the name is unknown).
// match-only: the original calls the vector subtraction 0x43d230 here; a body defined under inline_depth(0)
// is itself inlined but its own call sites are not (I4).
#pragma inline_depth(0)
inline void FUN_inline_TerrainLocal(cTerrain2* p_terrain, Vector& p_v)
{
	if (p_terrain->m_rotated == 1) {
		Vector* pos = p_terrain->cObject::m_unk0x54->GetPos();

		p_v.m_x = p_v.m_x - pos->m_x;
		p_v.m_y = p_v.m_y - pos->m_y;
		p_v.m_z = p_v.m_z - pos->m_z;
		p_v.FUN_004a4e00(p_terrain->m_matrix);
	}

	p_v -= p_terrain->m_origin;
}
#pragma inline_depth()

// Builds a triangle list of the terrain cells under the bounding box of p_count points into the vertex
// and index buffers of p_call, and returns in p_out the point of the terrain below the box's centre.
// FUNCTION: LEGORACERS2 0x4eb9d0
void cDisplay::FUN_004eb9d0(cTerrain2* p_terrain, float* p_out, const float* p_points, int p_count, sDrawCall* p_call, int p_mode)
{
	int vertexCount = 0;
	int halfWidth = p_terrain->m_width >> 1;
	int halfHeight = p_terrain->m_height >> 1;
	Vector min;
	Vector max;

	min.m_x = 2147483648.0f;
	min.m_y = 2147483648.0f;
	min.m_z = 2147483648.0f;
	max.m_x = -2147483648.0f;
	max.m_y = -2147483648.0f;
	max.m_z = -2147483648.0f;

	Vector scale = *(Vector*) &p_terrain->m_scaleX;
	cRenderSource* source = p_call->m_source;
	char* indexObject = (char*) p_call->m_indices;
	int capacity = source->VTable0x30();
	int stride = source->VTable0x2c();

	p_call->m_unk0x00 = 0;
	p_call->m_unk0x02 = 0;

	unsigned short* out = FIELD(unsigned short*, indexObject, 0x10);
	unsigned short* indices = out;
	sTerrainTile* origin = p_terrain->GetGridInfo(0, 0);
	float invX = 1.0f / (origin->m_corner[2].m_pos.m_x - origin->m_min.m_x);
	float invZ = 1.0f / (origin->m_corner[4].m_pos.m_z - origin->m_min.m_z);

	Vector v;

	for (int i = 0; i < p_count; i++) {
		{
			v = ((const Vector*) p_points)[i];
			FUN_inline_TerrainLocal(p_terrain, v);

			if (min.m_x > v.m_x) {
				min.m_x = v.m_x;
			}

			if (min.m_y > v.m_y) {
				min.m_y = v.m_y;
			}

			if (min.m_z > v.m_z) {
				min.m_z = v.m_z;
			}

			if (max.m_x < v.m_x) {
				max.m_x = v.m_x;
			}

			if (max.m_y < v.m_y) {
				max.m_y = v.m_y;
			}

			if (max.m_z < v.m_z) {
				max.m_z = v.m_z;
			}
		}
	}

	int lowInside = 1;
	int x0 = FUN_inline_FloatToInt(min.m_x * p_terrain->m_unk0x1b4 - 0.5f);
	int z0 = FUN_inline_FloatToInt(min.m_z * p_terrain->m_unk0x1b8 - 0.5f);

	if (x0 < 0) {
		x0 = 0;
		lowInside = 0;
	}
	else if (x0 >= p_terrain->m_tilesX) {
		x0 = p_terrain->m_tilesX - 1;
		lowInside = 0;
	}

	if (z0 < 0) {
		z0 = 0;
		lowInside = 0;
	}
	else if (z0 >= p_terrain->m_tilesY) {
		z0 = p_terrain->m_tilesY - 1;
		lowInside = 0;
	}

	int highInside = 1;
	int x1 = FUN_inline_FloatToInt(max.m_x * p_terrain->m_unk0x1b4 - 0.5f);
	// The height lift of the centre point: 0.01 once a tile is processed; when none is (all hidden)
	// the original reads the stack slot it shares with this conversion's argument.
	float lift;
	int z1 = FUN_inline_FloatToInt(max.m_z * p_terrain->m_unk0x1b8 - 0.5f);

	if (x1 < 0) {
		x1 = 0;
		highInside = 0;
	}
	else if (x1 >= p_terrain->m_tilesX) {
		x1 = p_terrain->m_tilesX - 1;
		highInside = 0;
	}

	if (z1 < 0) {
		z1 = 0;
		highInside = 0;
	}
	else if (z1 >= p_terrain->m_tilesY) {
		z1 = p_terrain->m_tilesY - 1;
		highInside = 0;
	}

	if (highInside | lowInside) {
		Vector centre = min;
		sTerrainTile* tile;
		sTerrainPoint* point;
		int lastX;
		int lastZ;
		int cx0;
		int cz0;
		float ox;
		float oy;
		float vz;

		centre.m_x = max.m_x + centre.m_x;
		centre.m_z += max.m_z;
		centre.m_x *= 0.5f;
		centre.m_z *= 0.5f;
		min.m_x -= p_terrain->m_offset.m_x;
		min.m_z -= p_terrain->m_offset.m_z;
		max.m_x -= p_terrain->m_offset.m_x;
		max.m_z -= p_terrain->m_offset.m_z;

		for (int tz = z0; tz <= z1; tz++) {
			for (int tx = x0; tx <= x1; tx++) {
				tile = p_terrain->GetGridInfo(tx, tz);
				int level;

				if (p_mode == 1) {
					level = 0;
				}
				else {
					level = TILE_LOD(tile);

					if (level <= -1) {
						continue;
					}
				}

				sMapGrid* mip = &tile->m_mip[level];
				lastX = mip->m_width - 1;
				lastZ = mip->m_height - 1;
				cx0 = FUN_inline_FloatToInt((((min.m_x - tile->m_min.m_x) * invX) * (float) lastX) - 0.5f);
				cz0 = FUN_inline_FloatToInt((((min.m_z - tile->m_min.m_z) * invZ) * (float) lastZ) - 0.5f);
				int cx1 = FUN_inline_FloatToInt((((max.m_x - tile->m_min.m_x) * invX) * (float) lastX) + 0.5f);
				int cz1 = FUN_inline_FloatToInt((((max.m_z - tile->m_min.m_z) * invZ) * (float) lastZ) + 0.5f);

				lift = 0.01f;

				ox = (float) (tile->m_originX - halfWidth);
				oy = (float) (tile->m_originY - halfHeight);

				if (cx0 < 0) {
					cx0 = 0;
				}

				if (cz0 < 0) {
					cz0 = 0;
				}

				if (cx1 > lastX) {
					cx1 = lastX;
				}

				if (cz1 > lastZ) {
					cz1 = lastZ;
				}

				int dx = cx1 - cx0;
				int needed = ((cz1 - cz0) + 1) * ((cx1 - cx0) + 1) + vertexCount;

				if (needed <= capacity) {
					float* vertex = source->VTable0x54(vertexCount);
					int step = 1 << level;
					int xFirst = cx0 << level;
					int xLast = cx1 << level;

					source->VTable0x4c(vertexCount);

					int z;

					for (z = cz0; z <= cz1; z++) {
						point = mip->m_data + (mip->m_width * z + cx0);
						int t;

						// original hand-written asm: one row of vertices (x, height + lift, z).
						__asm {
							mov eax, z
							mov ecx, level
							shl eax, cl
							mov t, eax
							fild t
							fadd oy
							fmul scale.m_z
							fstp vz
							mov edx, vertex
							mov ebx, xFirst
							mov ecx, point
						nextVertex:
							mov t, ebx
							mov eax, vz
							fild t
							fadd ox
							fild word ptr [ecx]
							fmul scale.m_y
							fadd lift
							fstp dword ptr [edx + 4]
							fmul scale.m_x
							fstp dword ptr [edx]
							mov dword ptr [edx + 8], eax
							add ebx, step
							add edx, stride
							add ecx, 8
							cmp ebx, xLast
							jle nextVertex
							mov vertex, edx
						}
					}

					if ((tile->m_flags & 0xfe) != 0xe) {
						for (z = cz0; z < cz1; ) {
							int w = dx + 1;
							int a = (z - cz0) * w + vertexCount;
							int b = w + a;
							int zn = z + 1;

							sTerrainPoint* next = mip->m_data + (mip->m_width * zn + cx0) + 1;

							if (cx0 < cx1) {
								int a1 = a + 1;
								int n = dx;

								do {
									if ((next->m_flags & 0x80) == 0) {
										*out++ = (unsigned short) a;
										*out++ = (unsigned short) b;
										*out++ = (unsigned short) a1;
										*out++ = (unsigned short) b;
										*out++ = (unsigned short) (b + 1);
										*out++ = (unsigned short) a1;
									}

									a++;
									a1++;
									b++;
									next++;
								} while (--n);
							}

							z = zn;
						}
					}
					else {
						for (z = cz0; z < cz1; z++) {
							int w = dx + 1;
							int a = (z - cz0) * w + vertexCount;
							int b = w + a;

							if (z & 1) {
								if (cx0 < cx1) {
									int n = dx;

									do {
										*out++ = (unsigned short) a;
										*out++ = (unsigned short) b;
										b++;
										*out++ = (unsigned short) b;
										*out++ = (unsigned short) a;
										a++;
										*out++ = (unsigned short) b;
										*out++ = (unsigned short) a;
									} while (--n);
								}
							}
							else if (cx0 < cx1) {
								int n = dx;

								do {
									*out++ = (unsigned short) a;
									a++;
									*out++ = (unsigned short) b;
									*out++ = (unsigned short) a;
									*out++ = (unsigned short) b;
									b++;
									*out++ = (unsigned short) b;
									*out++ = (unsigned short) a;
								} while (--n);
							}
						}
					}

					vertexCount = needed;
				}
			}
		}

		p_call->m_unk0x00 = (unsigned short) ((out - indices) / 3);
		p_call->m_unk0x02 = (unsigned short) vertexCount;

		int cx = FUN_inline_FloatToInt(centre.m_x * p_terrain->m_unk0x1b4 - 0.5f);
		int cz = FUN_inline_FloatToInt(centre.m_z * p_terrain->m_unk0x1b8 - 0.5f);

		if (cx < 0) {
			cx = 0;
		}
		else if (cx >= p_terrain->m_tilesX) {
			cx = p_terrain->m_tilesX - 1;
		}

		if (cz < 0) {
			cz = 0;
		}
		else if (cz >= p_terrain->m_tilesY) {
			cz = p_terrain->m_tilesY - 1;
		}

		tile = p_terrain->GetGridInfo(cx, cz);
		centre.m_x -= p_terrain->m_offset.m_x;
		centre.m_z -= p_terrain->m_offset.m_z;
		lastX = tile->m_mip[0].m_width - 1;
		lastZ = tile->m_mip[0].m_height - 1;
		cx0 = FUN_inline_FloatToInt(((centre.m_x - tile->m_min.m_x) * invX) * (float) lastX);
		cz0 = FUN_inline_FloatToInt(((centre.m_z - tile->m_min.m_z) * invZ) * (float) lastZ);
		ox = (float) (tile->m_originX - halfWidth);
		oy = (float) (tile->m_originY - halfHeight);

		if (cx0 < 0) {
			cx0 = 0;
		}

		if (cz0 < 0) {
			cz0 = 0;
		}

		if (cx0 > lastX) {
			cx0 = lastX;
		}

		if (cz0 > lastZ) {
			cz0 = lastZ;
		}

		point = tile->m_mip[0].m_data + (tile->m_mip[0].m_width * cz0 + cx0);

		// original hand-written asm: the same vertex code for the one centre point.
		__asm {
			fild cz0
			fadd oy
			fmul scale.m_z
			fstp vz
			mov edx, p_out
			mov ecx, point
			mov eax, vz
			fild cx0
			fadd ox
			fild word ptr [ecx]
			fmul scale.m_y
			fadd lift
			fstp dword ptr [edx + 4]
			fmul scale.m_x
			fstp dword ptr [edx]
			mov dword ptr [edx + 8], eax
		}
	}
}

// FUNCTION: LEGORACERS2 0x4ec2c0
void cDisplay::FUN_004ec2c0(int p_value)
{
	if (p_value == 1) {
		sMaterialInfo material; // the inline constructor clears 0x48, 0x54 and 0x4c
		sMaterialParams params;

		unsigned char black = FUN_inline_FloatToInt(0.0f);
		params.m_diffuse.m_a = black;
		params.m_diffuse.m_b = black;
		params.m_diffuse.m_g = black;
		params.m_diffuse.m_r = black;
		*(int*) &params.m_ambient = -1;
		params.m_emissive = 0.0f;
		params.m_power = 0.0f;
		black = FUN_inline_FloatToInt(0.0f);
		params.m_specular.m_a = black;
		params.m_specular.m_b = black;
		params.m_specular.m_g = black;
		params.m_specular.m_r = black;
		params.m_opacity = 0.0f;
		params.m_blend = (IsHardwareTnL() == 1) ? 4 : 3;
		material.Convert(params);
		m_unk0xc7ed8 = ((cRenderer*) this)->LoadMaterial(&material, 0);
		m_numVertices = 0x2420;
		m_unk0xc7ee8 = FUN_004e9e10((void*) 1, 0x4a60);
		m_unk0xc7ee8->FUN_004e9fa0(1);
	}
	else {
		m_unk0xc7ee8->FUN_004e9fa0(0);
		m_unk0xc7ee8->VTable0x00();
	}
}

#include "speedconv.h"
#include "maths.h"
#include "terrain2.h"
#include "mathmacros.h"

#include "hullmodel.h"

#include <math.h>

// Compilation unit 0x4c3f20 - 0x4c4e90 (cTerrain2 collision queries): 0x4c3f20 (jmp thunk) /
// 0x4c3f30: compiler-generated initialiser of this unit's DOUBLE_PI (from maths.h), not annotated.
// 0x4c4140, 0x4c41a0, 0x4c4200 and 0x4c4cb0 are cTerrain2 members (PS2 Terrain Collision.cpp: GetPmin,
// GetPmax, GetSupportPoint, BuildCollisionTerrain).

// Per-vertex "hole" flags of the patch built by BuildCollisionVertices, one per vertex. At most 90: this unit's
// DOUBLE_PI copy (maths.h) follows at 0x67a684.
// GLOBAL: LEGORACERS2 0x67a51c
int g_unk0x67a51c[0x5a];

// Edge flags with nothing set, passed to sMapGrid::SetMipEdges.
// GLOBAL: LEGORACERS2 0x67a688
sTerrainEdgeFlags g_unk0x67a688;

// GLOBAL: LEGORACERS2 0x67a68c
sTerrainEdgeFlags g_unk0x67a68c;

// Converts with the FPU's current rounding mode (hand-written fistp).
inline int FUN_inline_TerrainFloatToInt(float p_f)
{
	int i;
	__asm fld p_f
	__asm fistp i
	return i;
}

// Absolute value through the float's bits (the original's and-mask on a copy, not fabs).
inline float FUN_inline_TerrainAbs(float p_x)
{
	unsigned int bits = *(unsigned int*) &p_x & 0x7fffffff;
	return *(float*) &bits;
}

static inline sTerrainPoint* FUN_inline_MipPoint(sMapGrid* p_grid, int p_x, int p_z)
{
	return &p_grid->m_data[p_z * p_grid->m_width + p_x];
}

// FUNCTION: LEGORACERS2 0x4c3f40
int cTerrain2::GetCornerPoints(int p_x, int p_z, float* p_out)
{
	if (p_x < 0) {
		return 0;
	}

	if (p_z < 0) {
		return 0;
	}

	if (p_x >= m_width - 1) {
		return 0;
	}

	if (p_z >= m_height - 1) {
		return 0;
	}

	sTerrainTile* tile = GetHeightMapGrid(p_x, p_z);

	if ((p_x - tile->m_originX) + 1 >= m_tileW || (p_z - tile->m_originY) + 1 >= m_tileH) {
		tile = 0;
	}

	float x0 = ((float) p_x - m_unk0x164) * m_scaleX;
	float x1 = x0 + m_scaleX;
	float z0 = ((float) p_z - m_unk0x168) * m_scaleZ;
	float z1 = z0 + m_scaleZ;
	// The four corners as ONE local array: elements 0, 2 and 3 live in registers, element 1 in its own slot;
	// the frame keeps all 16 bytes (rule AGG-FRAME).
	sTerrainPoint* corners[4];

	if (tile == 0) {
		corners[0] = GetHeightmapPoint(p_x, p_z);
		corners[1] = GetHeightmapPoint(p_x, p_z + 1);
		corners[2] = GetHeightmapPoint(p_x + 1, p_z);
		corners[3] = GetHeightmapPoint(p_x + 1, p_z + 1);
	} else {
		sMapGrid* mip = &tile->m_mip[0];
		p_x = p_x - tile->m_originX;
		p_z = p_z - tile->m_originY;
		mip->SetMipEdges(&g_unk0x67a688);
		corners[0] = FUN_inline_MipPoint(mip, p_x, p_z);
		corners[1] = FUN_inline_MipPoint(mip, p_x, p_z + 1);
		corners[2] = FUN_inline_MipPoint(mip, p_x + 1, p_z);
		corners[3] = FUN_inline_MipPoint(mip, p_x + 1, p_z + 1);
	}

	p_out[0] = x0;
	p_out[2] = z0;
	p_out[1] = (float) corners[0]->m_height * m_scaleY;
	p_out += 3;
	p_out[0] = x0;
	p_out[2] = z1;
	p_out[1] = (float) corners[1]->m_height * m_scaleY;
	p_out += 3;
	p_out[0] = x1;
	p_out[2] = z0;
	p_out[1] = (float) corners[2]->m_height * m_scaleY;
	p_out += 3;
	p_out[0] = x1;
	p_out[2] = z1;
	p_out[1] = (float) corners[3]->m_height * m_scaleY;
	return !(corners[3]->m_flags & 1);
}

// The terrain's lowest corner.
// FUNCTION: LEGORACERS2 0x4c4140
Vector* cTerrain2::GetPmin(Vector* p_out)
{
	cTerrain2* terrain = this;
	float z = (float) -((terrain->m_height + 1) / 2) * terrain->m_scaleZ;
	float y = (float) terrain->m_unk0x16c * terrain->m_scaleY;
	float x = (float) -((terrain->m_width + 1) / 2) * terrain->m_scaleX;
	p_out->m_x = x;
	p_out->m_y = y;
	p_out->m_z = z;
	return p_out;
}

// The terrain's highest corner.
// FUNCTION: LEGORACERS2 0x4c41a0
Vector* cTerrain2::GetPmax(Vector* p_out)
{
	cTerrain2* terrain = this;
	float z = (float) ((terrain->m_height + 1) / 2) * terrain->m_scaleZ;
	float y = (float) terrain->m_unk0x170 * terrain->m_scaleY;
	float x = (float) ((terrain->m_width + 1) / 2) * terrain->m_scaleX;
	p_out->m_x = x;
	p_out->m_y = y;
	p_out->m_z = z;
	return p_out;
}

// The terrain surface under a point: p_a gets the point moved onto the surface, p_b the surface
// normal (both in world space); returns 1, or 0 (p_a the point itself, p_b up) off the terrain or
// over a hole.
// Back from the terrain's local frame: rotate the point and the normal, move the point.
static inline void FUN_inline_ToWorld(cTerrain2* terrain, Vector* p_a, Vector* p_b)
{
	p_a->FUN_004a4e00(*terrain->cObject::m_unk0x54->GetMatrix());
	*p_a += *terrain->cObject::m_unk0x54->GetPos();
	p_b->FUN_004a4e00(*terrain->cObject::m_unk0x54->GetMatrix());
}

// FUNCTION: LEGORACERS2 0x4c4200
int cTerrain2::GetSupportPoint(const Vector* p_pos, Vector* p_a, Vector* p_b)
{
	cTerrain2* terrain = this;
	Vector pos = *p_pos;
	pos -= *terrain->cObject::m_unk0x54->GetPos();
	pos.TransposedMatMul(*terrain->cObject::m_unk0x54->GetMatrix());

	int xMin;
	int zMin;
	int xMax;
	int zMax;

	if (!terrain->GetTerrainCoverage(&pos, 0.0f, &xMin, &zMin, &xMax, &zMax)) {
		*p_a = pos;
		*p_b = Vector(0.0f, 1.0f, 0.0f);
		FUN_inline_ToWorld(terrain, p_a, p_b);
		return 0;
	}

	sTerrainPoint* points[4];
	Vector verts[4];
	sTerrainPoint** pp = points;
	Vector* v = verts;

	for (int x = xMin; x <= xMin + 1; x++) {
		for (int z = zMin; z <= zMin + 1; z++) {
			sTerrainPoint* point = terrain->GetHeightmapPoint(x, z);
			*pp = point;
			v->m_x = ((float) x - terrain->m_unk0x164) * terrain->m_scaleX;
			v->m_y = (float) point->m_height * terrain->m_scaleY;
			v->m_z = ((float) z - terrain->m_unk0x168) * terrain->m_scaleZ;
			pp++;
			v++;
		}
	}

	if (points[3]->m_flags & 1) {
		*p_a = pos;
		*p_b = Vector(0.0f, 1.0f, 0.0f);
		FUN_inline_ToWorld(terrain, p_a, p_b);
		return 0;
	}

	if (pos.m_x - verts[0].m_x <= 0.0001f
		|| (pos.m_z - verts[0].m_z) / (pos.m_x - verts[0].m_x)
			<= (verts[3].m_z - verts[0].m_z) / (verts[3].m_x - verts[0].m_x)) {
		verts[1] = verts[3];
	}
	else {
		verts[2] = verts[3];
	}

	Vector a = verts[1];
	a -= verts[0];
	Vector b = verts[2];
	b -= verts[1];
	Vector n;
	n.FUN_inline_Cross(a, b);

	float zero; // match-only: ZERO-STORE-EARLY the original stores the shared dword 0 before the height check and schedules it early
	*(int*) &zero = 0;
	double ny = n.m_y;
	if (FUN_inline_TerrainAbs((float) ny) < 0.00001f) {
		return 0;
	}

	float ny0 = n.m_y; // b329: the plane height dot reads its own copy of n.m_y (IL target deep11)
	// match-only: NAMED-PRODUCT the first product is a named local so its temp is numbered before the pos dot (X16/X17)
	float nyProd = ny0 * verts[0].m_y;
	*p_a = pos;
	// match-only: the original adds a zero it stored as a dword ONCE (`mov [esp+0x1c],0`) and loads
	// for both x and z (`fld [esp+0x1c]; fadd [edi]`); every natural 0.0f form is folded away
	// (L4 ~30 forms, b116 6 more). Natural form not found (UNVERIFIED).
	*p_a += Vector(
		zero,
		((nyProd + n.m_z * verts[0].m_z) + n.m_x * verts[0].m_x // match-only DOUBLE-PAREN: macro guess (FMUL on first mul; full DOT3 drops 97.70 -> 96.89)
		 - ((pos.m_y * n.m_y + n.m_z * pos.m_z) + n.m_x * pos.m_x))
			/ (float) ny,
		zero
	);
	n.Normalise();
	*p_b = n;
	FUN_inline_ToWorld(terrain, p_a, p_b);
	return 1;
}

// Builds the vertices of the patch x0..x1, z0..z1 into the hull's mesh and the hole flags into
// g_unk0x67a51c. Fails if the patch lies entirely below p_minY or has fewer than three open vertices.
// FUNCTION: LEGORACERS2 0x4c46e0
int cTerrain2::BuildCollisionVertices(scTerrain* p_hull, int p_x0, int p_z0, int p_x1, int p_z1, float p_minY)
{
	sMapGrid* mip;
	sTerrainTile* tile;
	sTerrainTile* prevTile;
	sMapGrid* prevMip;
	float maxY = -2147483648.0f;
	int* flag = g_unk0x67a51c;
	int open;
	sHullVertex* vert;
	int x;
	int z;

	p_hull->m_mesh.m_numVerts = (p_x1 - p_x0 + 1) * (p_z1 - p_z0 + 1);
	vert = p_hull->m_mesh.m_verts;
	float scaleX = m_scaleX;
	float scaleY = m_scaleY;
	float scaleZ = m_scaleZ;
	open = 0;
	prevTile = 0;
	prevMip = 0;
	tile = 0;
	mip = 0;

	for (x = p_x0; x <= p_x1; x++) {
		float fx = (float) x;
		for (z = p_z0; z <= p_z1; z++) {
			if (tile != 0) {
				if (x < tile->m_originX || x >= tile->m_originX + m_tileW || z < tile->m_originY
					|| z >= tile->m_originY + m_tileH) {
					// original: the second-last tile's z range is tested with the tile WIDTH (m_tileW)
					// The miss arm is written out twice (no prevTile / prevTile does not hold the point).
					if (prevTile != 0) {
						if (x >= prevTile->m_originX && x < prevTile->m_originX + m_tileW
							&& z >= prevTile->m_originY && z < prevTile->m_originY + m_tileW) {
							sTerrainTile* t = prevTile;
							prevTile = tile;
							tile = t;
							sMapGrid* m = prevMip;
							prevMip = mip;
							mip = m;
						}
						else {
							prevTile = tile;
							prevMip = mip;
							tile = 0;
						}
					}
					else {
						prevTile = tile;
						prevMip = mip;
						tile = 0;
					}
				}
			}

			if (tile == 0) {
				tile = GetHeightMapGrid(x, z);
				mip = &tile->m_mip[0];
				mip->SetMipEdges(&g_unk0x67a68c);
			}

			sTerrainPoint* pt = mip->m_data + ((z - tile->m_originY) * mip->m_width - tile->m_originX + x);
			*flag = pt->m_flags & 1;

			if (*flag == 0) {
				open++;
			}

			vert->m_unk0x00.m_x = (fx - m_unk0x164) * scaleX;
			vert->m_unk0x00.m_y = (float) pt->m_height * scaleY;
			vert->m_unk0x00.m_z = ((float) z - m_unk0x168) * scaleZ;
			Vector* normal = &vert->m_unk0x0c;
			normal->m_x = (float) pt->m_unk0x02 * 0.007874016f;
			normal->m_y = (float) pt->m_unk0x03 * 0.007874016f;
			normal->m_z = (float) pt->m_unk0x04 * 0.007874016f;

			if (vert->m_unk0x00.m_y > maxY) {
				maxY = vert->m_unk0x00.m_y;
			}

			vert++;
			flag++;
		}
	}

	if (p_minY > maxY) {
		return 0;
	}

	return open >= 3;
}

// Builds the two triangles of every cell of the (p_nx x p_nz) patch BuildCollisionVertices left in the
// hull's mesh, skipping the cells whose far corner is a hole.
// FUNCTION: LEGORACERS2 0x4c4970
void cTerrain2::BuildCollisionTriangles(scTerrain* p_hull, int p_nx, int p_nz, float p_unused)
{
	int stride = p_nz + 2;
	scTriangle* tri = p_hull->m_mesh.m_tris;
	sHullVertex* v00 = p_hull->m_mesh.m_verts;
	sHullVertex* v01 = v00 + 1;
	sHullVertex* v11 = v01 + stride - 1;
	sHullVertex* v10 = v11 - 1;
	int* flag = &g_unk0x67a51c[stride];
	p_hull->m_mesh.m_numTris = p_nx * p_nz * 2;
	int i;
	int j;

	for (i = p_nx; i > 0; i--) {
		for (j = p_nz; j > 0; j--) {
			if (*flag != 0) {
				p_hull->m_mesh.m_numTris -= 2;
			} else {
				float x0 = v00->m_unk0x00.m_x;
				float y0 = v00->m_unk0x00.m_y;
				float z0 = v00->m_unk0x00.m_z;
				float ax = v10->m_unk0x00.m_x - x0;
				float ay = v10->m_unk0x00.m_y - y0;
				float az = v10->m_unk0x00.m_z - z0;
				float bx = v01->m_unk0x00.m_x - x0;
				float by = v01->m_unk0x00.m_y - y0;
				float bz = v01->m_unk0x00.m_z - z0;
				float cx = v11->m_unk0x00.m_x - x0;
				float cy = v11->m_unk0x00.m_y - y0;
				float cz = v11->m_unk0x00.m_z - z0;
				float nx;
				float ny;
				float nz;
				float inv;

				tri->m_verts[0] = v00;
				tri->m_verts[1] = v01;
				tri->m_verts[2] = v11;
				nx = cz * by - cy * bz;
				ny = cx * bz - cz * bx;
				nz = cy * bx - cx * by;
				inv = 1.0f / (float) sqrt((nz * nz + ny * ny) + nx * nx);
				nx = inv * nx;
				ny = inv * ny;
				nz = inv * nz;
				tri->m_d = (nz * z0 + ny * y0) + nx * x0;
				tri->m_normal.m_x = nx;
				tri->m_normal.m_y = ny;
				tri->m_normal.m_z = nz;
				tri++;

				tri->m_verts[0] = v00;
				tri->m_verts[1] = v11;
				tri->m_verts[2] = v10;
				nx = cy * az - cz * ay;
				ny = cz * ax - cx * az;
				nz = cx * ay - cy * ax;
				inv = 1.0f / (float) sqrt((nz * nz + ny * ny) + nx * nx);
				nx = inv * nx;
				ny = inv * ny;
				nz = inv * nz;
				tri->m_d = (nz * z0 + ny * y0) + nx * x0;
				tri->m_normal.m_x = nx;
				tri->m_normal.m_y = ny;
				tri->m_normal.m_z = nz;
				tri++;
			}

			v00++;
			v01++;
			v11++;
			v10++;
			flag++;
		}

		v00++;
		v01++;
		v11++;
		v10++;
		flag++;
	}
}

// Builds the triangles of the cells x0..x1, z0..z1 (at most 9 x 8 of them) into the hull's mesh.
// FUNCTION: LEGORACERS2 0x4c4bf0
void cTerrain2::BuildCollisionMesh(scTerrain* p_hull, int p_x0, int p_z0, int p_x1, int p_z1, float p_minY)
{
	p_hull->m_mesh.m_numTris = 0;
	p_hull->m_mesh.m_numVerts = 0;
	int nx = p_x1 - p_x0;
	int nz = p_z1 - p_z0;

	if (nx * nz > 0x48) {
		if (nx > 9) {
			nx = 9;
			p_x0 = (p_x1 + -9 + p_x0) / 2;
			p_x1 = p_x0 + 9;
		}

		if (nz > 8) {
			nz = 8;
			p_z0 = (p_z0 + -8 + p_z1) / 2;
			p_z1 = p_z0 + 8;
		}
	}

	if (!BuildCollisionVertices(p_hull, p_x0, p_z0, p_x1, p_z1, p_minY)) {
		p_hull->m_mesh.m_numVerts = 0;
		p_hull->m_mesh.m_numTris = 0;
		return;
	}

	BuildCollisionTriangles(p_hull, nx, nz, p_minY);
}

// Builds the terrain triangles under a sphere (centre p_a, radius in p_b's bits) into the hull.
// FUNCTION: LEGORACERS2 0x4c4cb0
void cTerrain2::BuildCollisionTerrain(scTerrain* p_hull, void* p_centre, int p_radiusBits)
{
	cTerrain2* terrain = this;
	const Vector* pos = (const Vector*) p_centre;
	float radius = *(float*) &p_radiusBits;
	int xMin;
	int zMin;
	int xMax;
	int zMax;

	terrain->GetTerrainCoverage(pos, radius, &xMin, &zMin, &xMax, &zMax);

	if (xMax > xMin && zMax > zMin) {
		terrain->BuildCollisionMesh(p_hull, xMin, zMin, xMax, zMax, pos->m_y - radius);
		return;
	}

	p_hull->m_mesh.m_numVerts = 0; p_hull->m_mesh.m_numTris = 0;
}

// The grid range (in cells, clamped to the terrain) covered by a circle around a point; false if it
// does not touch the terrain.
// FUNCTION: LEGORACERS2 0x4c4d30
int cTerrain2::GetTerrainCoverage(const Vector* p_pos, float p_radius, int* p_xMin, int* p_zMin, int* p_xMax, int* p_zMax)
{
	Vector pos = *p_pos;
	float cx = (pos.m_x * m_unk0x144) + m_unk0x164;
	float cz = pos.m_z * m_unk0x14c + m_unk0x168;
	float rx = p_radius * m_unk0x144;
	float rz = p_radius * m_unk0x14c;
	int outside;

	*p_xMin = FUN_inline_TerrainFloatToInt((cx - rx) - 0.5f);
	*p_xMax = FUN_inline_TerrainFloatToInt((rx + cx) + 0.5f);
	*p_zMin = FUN_inline_TerrainFloatToInt((cz - rz) - 0.5f);
	*p_zMax = FUN_inline_TerrainFloatToInt((rz + cz) + 0.5f);

	if (*p_xMax > 0 && *p_zMax > 0) {
		outside = 0;
	} else {
		outside = 1;
	}

	if (*p_xMin < 0) {
		*p_xMin = 0;
	}

	if (*p_zMin < 0) {
		*p_zMin = 0;
	}

	if (*p_xMax >= m_width) {
		*p_xMax = m_width - 1;
	}

	if (*p_zMax >= m_height) {
		*p_zMax = m_height - 1;
	}

	int bad;
	if (*p_xMin < m_width - 1 && *p_zMin < m_height - 1) {
		bad = 0;
	} else {
		bad = 1;
	}

	return !(bad | outside);
}

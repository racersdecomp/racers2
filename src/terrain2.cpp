#include "terrain2.h"

#include "file.h"
#include "maths.h"
#include "memmanager.h"
#include "model.h"
#include "profile.h"

// Unit 0x4c8160 - 0x4cc800: the static initialisers are the 2 pi pair (0x4c8160 / 0x4c8170) and the
// factory (0x4c8180 / 0x4c8190). The shared trivial virtuals are folded in the original.

// STUB: LEGORACERS2 0x4c81e0
cTerrain2::cTerrain2(sObjectDesc* p_desc)
	: cObject(9, p_desc, this), cUnk0x54(this, &p_desc->m_placement)
{
}

// STUB: LEGORACERS2 0x4c84c0
void cTerrain2::FUN_004a2f10()
{
}

// STUB: LEGORACERS2 0x4c8fe0
void cTerrain2::FUN_004a2fe0()
{
}

// FUNCTION: LEGORACERS2 0x4c8f90
void cTerrain2Unk0x5367f0::FUN_004c8f90()
{
	sName24 name(m_unk0xe4->m_name.m_name);
	int handle = FUN_004e71c0(name);
	g_renderer->VTable0xf8(m_unk0xe4);
	FUN_004e77f0(handle);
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

	float sx = m_scaleX + m_scaleX;
	float sz = m_scaleZ + m_scaleZ;
	p_out->m_z = -((float) (int) (centre - up) * m_scaleY * sx);
	p_out->m_x = -((float) (int) (right - p_x) * m_scaleY * sz);
	p_out->m_y = sz * sx;
	p_out->FUN_004a4c80();
	if (p_out->m_y < 0.0f) {
		FUN_004ab2a0("Negative y?");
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
	int dx = 0;
	do {
		int dy = 0;
		do {
			int px = dx - 1 + p_x * 2;
			int py = dy - 1 + p_y * 2;
			if (px > -1 && py > -1 && px < p_src->m_width && py < p_src->m_height
				&& ((p_x != 0 && p_x != p_dst->m_width - 1) || dx == 1)
				&& ((p_y != 0 && p_y != p_dst->m_height - 1) || dy == 1)) {
				if (dx == 1 && dy == 1) {
					centre = count;
				}

				points[count] = &p_src->m_data[p_src->m_width * py + dx - 1 + p_x * 2];
				weights[count] = kernel[dy + dx * 3];
				count++;
			}

			dy++;
		} while (dy < 3);

		dx++;
	} while (dx < 3);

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
			unsigned short nib = pt->m_nibbles;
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

// FUNCTION: LEGORACERS2 0x4cc7b0
void cTerrain2::FUN_004cc7b0()
{
	sFileName path;
	m_dir.FUN_004a2480(&path, "TerrData.tdf");
	cFile::FUN_004a2300(path.m_name);
}

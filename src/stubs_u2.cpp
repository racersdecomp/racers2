// Placeholders for code outside unit u2 (0x4d2c90 - 0x4d62a0) that occlusion.cpp calls.

#include "occlusion.h"
#include "terrain2.h"

// STUB: LEGORACERS2 0x4b5f10
// Real body (from the decompilation): lays out the vertex format and sets the stride.
cSourceVertexBuffer::cSourceVertexBuffer(unsigned short p_flags, short p_count, int p_unk, int p_align)
{
	m_stride = 0;
	m_count = p_count;
	m_unk0x14 = p_unk;
	m_flags = p_flags;
	if (p_flags & 1) {
		m_posOffset = 0;
		m_stride = 0xc;
	}
	unsigned int mask = ~(p_align - 1U);
	unsigned int offset = p_align - 1 + m_stride & mask;
	m_stride = offset;
	if (p_flags & 2) {
		m_unk0x04 = offset;
		m_stride = offset + 0xc;
	}
	offset = p_align - 1 + m_stride & mask;
	m_stride = offset;
	if (p_align == 0x10) {
		if (p_flags & 0x14) {
			m_unk0x08 = offset - 4;
		}
	}
	else {
		if (p_flags & 0x14) {
			m_unk0x08 = offset;
			m_stride = offset + 4;
		}
		offset = p_align - 1 + m_stride & mask;
		m_stride = offset;
	}
	if ((p_flags & 8) && 0 < p_unk) {
		m_unk0x0c = offset;
		m_stride = offset + p_unk * 8;
	}
	m_stride = p_align - 1 + m_stride & mask;
}

// STUB: LEGORACERS2 0x4c3f40
int cTerrain2::FUN_004c3f40(int p_x, int p_y, float* p_quad)
{
	return 0;
}

// STUB: LEGORACERS2 0x4f8470
int __cdecl FUN_004f8470(float* p_start, float* p_dir, float* p_v0, float* p_v1, float* p_v2, float* p_t, float* p_out2, float* p_out1)
{
	return 0;
}

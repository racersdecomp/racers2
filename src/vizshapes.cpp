#include "vizshapes.h"
#include "maths.h"

#include <string.h>

// FUNCTION: LEGORACERS2 0x501e70
int FUN_00501e70(sVizVertex* p_vertices, int* p_vertexCount, unsigned short* p_indices, int* p_indexCount)
{
	static sVizVertex s_vertices[8] = {
		sVizVertex(-1.0f, -1.0f, -1.0f),
		sVizVertex(1.0f, -1.0f, -1.0f),
		sVizVertex(1.0f, -1.0f, 1.0f),
		sVizVertex(-1.0f, -1.0f, 1.0f),
		sVizVertex(-1.0f, 1.0f, -1.0f),
		sVizVertex(1.0f, 1.0f, -1.0f),
		sVizVertex(1.0f, 1.0f, 1.0f),
		sVizVertex(-1.0f, 1.0f, 1.0f),
	};
	// GLOBAL: LEGORACERS2 0x54bacc
	static const unsigned short s_indices[36] = {
		0, 1, 2, 2, 3, 0, 6, 5, 4, 7, 6, 4, 2, 6, 7, 2, 7, 3,
		4, 5, 1, 0, 4, 1, 5, 6, 2, 5, 2, 1, 4, 3, 7, 0, 3, 4,
	};

	int i;
	*p_indexCount = 0x24;
	*p_vertexCount = 8;
	for (i = 0; i < *p_vertexCount; i++) {
		p_vertices[i] = s_vertices[i];
	}

	memcpy(p_indices, s_indices, (*p_indexCount / 2) * 4);

	return 1;
}

// FUNCTION: LEGORACERS2 0x5028d0
void cVizBatch::FUN_005028d0(int p_count, void* p_data, int p_stride)
{
	m_count = p_count;
	m_data = p_data;
	m_stride = p_stride;
}

// FUNCTION: LEGORACERS2 0x5028f0
void cVizVertexBatch::FUN_005028f0(int p_a, sVizColour p_colour, cVizTransform* p_transform, cVizTransform* p_transform2)
{
	if (FUN_inline_Buffer()->FUN_004e9770(p_a, m_count, 1, 0) == 1) {
		sVizColour colour;
		colour.m_b2 = p_colour.m_b0;
		colour.m_b1 = p_colour.m_b1;
		colour.m_b0 = p_colour.m_b2;
		colour.m_b3 = p_colour.m_b3;
		char* data = (char*) m_data;
		FUN_inline_Buffer()->VTable0x4c(p_a);
		for (int i = 0; i < m_count; i++) {
			sVec3 position = *(sVec3*) data;
			if (p_transform2) {
				p_transform2->FUN_00502c40(&position);
			}
			p_transform->FUN_00502c40(&position);
			FUN_inline_Buffer()->VTable0x78(&position);
			FUN_inline_Buffer()->VTable0x88(&colour);
			sVizUV uv = {0, 0};
			FUN_inline_Buffer()->VTable0x90(0, &uv);
			FUN_inline_Buffer()->VTable0x50();
			data += m_stride;
		}
		FUN_inline_Buffer()->FUN_004e9810(1);
	}
}

// FUNCTION: LEGORACERS2 0x5029f0
cVizBatch::cVizBatch()
{
	FUN_005028d0(0, 0, 0);
}

// FUNCTION: LEGORACERS2 0x502a10
void cVizBatch::FUN_00502a10(void* p_buffer)
{
	m_buffer = p_buffer;
}

// FUNCTION: LEGORACERS2 0x502a20
void cVizIndexBatch::FUN_00502a20(int p_a, int p_count, int p_flip)
{
	if (p_count + m_count <= FUN_inline_Buffer()->m_unk0x04 / 3) {
		if (FUN_inline_Buffer()->VTable0x04(0, (p_count + m_count) * 3, 1) == 1) {
			FUN_inline_Buffer()->FUN_00502a90((short*) m_data, m_count, p_a, m_stride, p_flip);
			FUN_inline_Buffer()->VTable0x08(1, 1);
		}
	}
}

// FUNCTION: LEGORACERS2 0x502a90
void cVizIndexBuffer::FUN_00502a90(short* p_indices, int p_count, short p_base, int p_stride, int p_flip)
{
	short* indices = p_indices + 1;
	for (int i = p_count; i > 0; i--) {
		if (p_flip == 0) {
			*m_cursor++ = indices[-1] + p_base;
			*m_cursor++ = indices[0] + p_base;
			*m_cursor = indices[1] + p_base;
		}
		else {
			*m_cursor++ = indices[-1] + p_base;
			*m_cursor++ = indices[1] + p_base;
			*m_cursor = indices[0] + p_base;
		}

		indices = (short*) ((char*) indices + p_stride);
		m_cursor++;
	}
}

// FUNCTION: LEGORACERS2 0x502b30
cVizTransform::cVizTransform(const sVec3& p_translation, const sMatrix33& p_rotation, const sVec3& p_scale)
	: m_translation(p_translation), m_rotation(p_rotation), m_scale(p_scale)
{
}

// FUNCTION: LEGORACERS2 0x502b80
void cVizTransform::FUN_00502b80(sVec3* p_vector, sMatrix33* p_matrix)
{
	p_vector->m_x = m_scale.m_x * p_vector->m_x;
	p_vector->m_y = m_scale.m_y * p_vector->m_y;
	p_vector->m_z = m_scale.m_z * p_vector->m_z;
	p_vector->FUN_004a4e00(m_rotation);
	p_vector->m_x = p_vector->m_x + m_translation.m_x;
	p_vector->m_y = m_translation.m_y + p_vector->m_y;
	p_vector->m_z = m_translation.m_z + p_vector->m_z;
	sMatrix33 copy = *p_matrix;
	p_matrix->FUN_004a4ea0(m_rotation, copy);
}

// FUNCTION: LEGORACERS2 0x502bf0
void cVizTransform::FUN_00502bf0(sVec3* p_vector)
{
	p_vector->m_x = p_vector->m_x - m_translation.m_x;
	p_vector->m_y = p_vector->m_y - m_translation.m_y;
	p_vector->m_z = p_vector->m_z - m_translation.m_z;
	p_vector->FUN_004a4e50(m_rotation);
	p_vector->m_x = p_vector->m_x / m_scale.m_x;
	p_vector->m_y = p_vector->m_y / m_scale.m_y;
	p_vector->m_z = p_vector->m_z / m_scale.m_z;
}

// FUNCTION: LEGORACERS2 0x502c40
void cVizTransform::FUN_00502c40(sVec3* p_vector)
{
	p_vector->m_x = m_scale.m_x * p_vector->m_x;
	p_vector->m_y = m_scale.m_y * p_vector->m_y;
	p_vector->m_z = m_scale.m_z * p_vector->m_z;
	p_vector->FUN_004a4e00(m_rotation);
	p_vector->m_x = p_vector->m_x + m_translation.m_x;
	p_vector->m_y = m_translation.m_y + p_vector->m_y;
	p_vector->m_z = m_translation.m_z + p_vector->m_z;
}

// FUNCTION: LEGORACERS2 0x502c90
int cVizVertexBatch::FUN_00502c90(int p_count)
{
	return m_count + p_count > FUN_inline_Buffer()->VTable0x30();
}

// FUNCTION: LEGORACERS2 0x502cc0
int cVizIndexBatch::FUN_00502cc0(int p_count)
{
	return m_count + p_count > FUN_inline_Buffer()->m_unk0x04 / 3;
}

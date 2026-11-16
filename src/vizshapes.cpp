#include "vizshapes.h"
#include "engineconsts.h"
#include "maths.h"

#include <math.h>
#include <string.h>

// This unit's pi in .rdata (maths.h g_pi as emitted here); match-only name so reccmp pairs it (rule D3).
// GLOBAL: LEGORACERS2 0x537508
static const float c_pi = 3.1415927f;

// The vertex and index tables of the shapes (zeroed data at the addresses below), their sizes and
// the pointers the visualisation code reads them through (initialised data).
// GLOBAL: LEGORACERS2 0x6fb5f0
sVizVertex g_unk0x6fb5f0[34];

// GLOBAL: LEGORACERS2 0x6f9be8
sVizVertex g_unk0x6f9be8[18];

// GLOBAL: LEGORACERS2 0x6fc100
sVizVertex g_unk0x6fc100[8];

// GLOBAL: LEGORACERS2 0x6fb8a0
sVizVertex g_unk0x6fb8a0[144];

// GLOBAL: LEGORACERS2 0x6f9cc0
sVizVertex g_unk0x6f9cc0[10];

// GLOBAL: LEGORACERS2 0x6fbf78
unsigned short g_unk0x6fbf78[0xc0];

// GLOBAL: LEGORACERS2 0x6fb78c
unsigned short g_unk0x6fb78c[86];

// GLOBAL: LEGORACERS2 0x6fb5a4
unsigned short g_unk0x6fb5a4[38];

// GLOBAL: LEGORACERS2 0x6f9da0
unsigned short g_unk0x6f9da0[0xc00];

// GLOBAL: LEGORACERS2 0x6f9d38
unsigned short g_unk0x6f9d38[48];

// GLOBAL: LEGORACERS2 0x54baa4
void* g_unk0x54baa4 = g_unk0x6fb5f0;

// GLOBAL: LEGORACERS2 0x54baa8
void* g_unk0x54baa8 = g_unk0x6fbf78;

// GLOBAL: LEGORACERS2 0x54baac
void* g_unk0x54baac = g_unk0x6f9be8;

// GLOBAL: LEGORACERS2 0x54bab0
void* g_unk0x54bab0 = g_unk0x6fb78c;

// GLOBAL: LEGORACERS2 0x54bab4
void* g_unk0x54bab4 = g_unk0x6fc100;

// GLOBAL: LEGORACERS2 0x54bab8
void* g_unk0x54bab8 = g_unk0x6fb5a4;

// GLOBAL: LEGORACERS2 0x54babc
void* g_unk0x54babc = g_unk0x6fb8a0;

// GLOBAL: LEGORACERS2 0x54bac0
void* g_unk0x54bac0 = g_unk0x6f9da0;

// GLOBAL: LEGORACERS2 0x54bac4
void* g_unk0x54bac4 = g_unk0x6f9cc0;

// GLOBAL: LEGORACERS2 0x54bac8
void* g_unk0x54bac8 = g_unk0x6f9d38;

// GLOBAL: LEGORACERS2 0x6fc160
int g_unk0x6fc160;

// GLOBAL: LEGORACERS2 0x6fc164
int g_unk0x6fc164;

// GLOBAL: LEGORACERS2 0x6fc168
int g_unk0x6fc168;

// GLOBAL: LEGORACERS2 0x6fc16c
int g_unk0x6fc16c;

// GLOBAL: LEGORACERS2 0x6fc170
int g_unk0x6fc170;

// GLOBAL: LEGORACERS2 0x6fc174
int g_unk0x6fc174;

// GLOBAL: LEGORACERS2 0x6fc178
int g_unk0x6fc178;

// GLOBAL: LEGORACERS2 0x6fc17c
int g_unk0x6fc17c;

// GLOBAL: LEGORACERS2 0x6fc180
int g_unk0x6fc180;

// GLOBAL: LEGORACERS2 0x6fc184
int g_unk0x6fc184;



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

	// hand-written dword copy (the count goes through a local in a dead parameter slot)
	int n = *p_indexCount / 2;
	__asm mov ecx, n
	__asm mov edi, p_indices
	__asm mov esi, offset s_indices
	__asm rep movsd

	return 1;
}

// A cone: a ring of 8 vertices, the apex above and the centre of the base, 8 side and 8 base
// triangles.
// FUNCTION: LEGORACERS2 0x502000
int FUN_00502000(sVizVertex* p_vertices, int* p_vertexCount, unsigned short* p_indices, int* p_indexCount)
{
	float angle = 0.0f;
	*p_indexCount = 0;
	*p_vertexCount = 0;
	do {
		sVizVertex* vertex = &p_vertices[*p_vertexCount];
		(*p_vertexCount)++;
		vertex->m_x = (float) cos(angle);
		vertex->m_y = g_unk0x52f2f0;
		vertex->m_z = (float) sin(angle);
		angle = c_pi * 0.25f + angle;
	} while (*p_vertexCount < 8);

	if (*p_vertexCount + 2 > 10) {
		FUN_004ab2a0("Wrong Number Of Vertices.");
	}

	sVizVertex apex(0.0f, 1.0f, 0.0f);
	p_vertices[*p_vertexCount] = apex;
	(*p_vertexCount)++;
	sVizVertex centre(0.0f, 0.0f, 0.0f);
	p_vertices[*p_vertexCount] = centre;
	(*p_vertexCount)++;

	int i = 0;
	do {
		if (*p_indexCount + 6 > 0x30) {
			FUN_004ab2a0("Wrong Number Of Indices.");
		}

		p_indices[(*p_indexCount)++] = (unsigned short) i;
		int next = (i + 1) % 8;
		p_indices[(*p_indexCount)++] = (unsigned short) next;
		p_indices[(*p_indexCount)++] = 8;
		p_indices[(*p_indexCount)++] = (unsigned short) next;
		p_indices[(*p_indexCount)++] = (unsigned short) i;
		p_indices[(*p_indexCount)++] = 9;
		i++;
	} while (i < 8);

	return 1;
}

// A sphere: 9 rings of 16 vertices, as 128 quads.
// FUNCTION: LEGORACERS2 0x502180
int FUN_00502180(sVizVertex* p_vertices, int* p_vertexCount, unsigned short* p_indices, int* p_indexCount)
{
	int ring;
	int segment;
	float segmentStep = (3.1415927f + c_pi) * 0.0625f;
	float ringStep = c_pi * 0.125f;
	*p_indexCount = 0;
	*p_vertexCount = 0;
	for (ring = 0; ring < 9; ring++) {
		float ringAngle = (float) ring * ringStep;
		float ringSin = (float) sin(ringAngle);
		float ringCos = (float) cos(ringAngle);
		for (segment = 0; segment < 16; segment++) {
			float angle = (float) segment * segmentStep;
			sVizVertex* vertex = &p_vertices[*p_vertexCount];
			vertex->m_x = (float) sin(angle) * ringSin;
			vertex->m_y = -ringCos;
			vertex->m_z = -(float) cos(angle) * ringSin;
			(*p_vertexCount)++;
			if (*p_vertexCount > 0x90) {
				FUN_004ab2a0("Wrong Number Of Vertices.");
			}
		}
	}

	for (ring = 0; ring < 8; ring++) {
		short nextRing = (short) ((ring + 1) * 16);
		for (segment = 0; segment < 16; segment++) {
			int next = (segment + 1) % 16;
			if (*p_indexCount + 6 > 0xc00) {
				FUN_004ab2a0("Too Many Indices in VizSphere.");
			}

			short base = (short) (ring << 4);
			short a = base + (short) segment;
			p_indices[(*p_indexCount)++] = a;
			short b = nextRing + (short) next;
			p_indices[(*p_indexCount)++] = b;
			p_indices[(*p_indexCount)++] = (short) next + base;
			p_indices[(*p_indexCount)++] = a;
			p_indices[(*p_indexCount)++] = (short) segment + nextRing;
			p_indices[(*p_indexCount)++] = b;
		}
	}

	return 1;
}

// A cone on top of a box (the arrow shape): the cone scaled and moved up, the box scaled.
// FUNCTION: LEGORACERS2 0x502340
int FUN_00502340(sVizVertex* p_vertices, int* p_vertexCount, unsigned short* p_indices, int* p_indexCount)
{
	sVizVertex coneVertices[10];
	unsigned short coneIndices[48];
	sVizVertex boxVertices[8];
	unsigned short boxIndices[36];
	int coneVertexCount = 0;
	int coneIndexCount = 0;
	int boxVertexCount = 0;
	int boxIndexCount = 0;
	int i;

	FUN_00502000(coneVertices, &coneVertexCount, coneIndices, &coneIndexCount);
	FUN_00501e70(boxVertices, &boxVertexCount, boxIndices, &boxIndexCount);
	*p_vertexCount = 0;
	for (i = 0; i < coneVertexCount; i++) {
		coneVertices[i].m_x = coneVertices[i].m_x * 0.05f;
		coneVertices[i].m_y = coneVertices[i].m_y * 0.2f;
		coneVertices[i].m_z = coneVertices[i].m_z * 0.05f;
		coneVertices[i].m_y = coneVertices[i].m_y + 0.8f;
		p_vertices[*p_vertexCount].m_x = coneVertices[i].m_x;
		p_vertices[*p_vertexCount].m_z = coneVertices[i].m_z;
		p_vertices[*p_vertexCount].m_y = coneVertices[i].m_y;
		(*p_vertexCount)++;
	}

	int boxBase = *p_vertexCount;
	for (i = 0; i < boxVertexCount; i++) {
		boxVertices[i].m_x = boxVertices[i].m_x * 0.01f;
		boxVertices[i].m_y = boxVertices[i].m_y * 0.4f;
		boxVertices[i].m_z = boxVertices[i].m_z * 0.01f;
		boxVertices[i].m_y = boxVertices[i].m_y + 0.4f;
		p_vertices[*p_vertexCount].m_x = boxVertices[i].m_x;
		p_vertices[*p_vertexCount].m_z = boxVertices[i].m_z;
		p_vertices[*p_vertexCount].m_y = boxVertices[i].m_y;
		(*p_vertexCount)++;
	}

	*p_indexCount = 0;
	for (i = 0; i < coneIndexCount; i++) {
		p_indices[*p_indexCount] = coneIndices[i];
		(*p_indexCount)++;
	}

	for (i = 0; i < boxIndexCount; i++) {
		p_indices[*p_indexCount] = boxIndices[i] + (unsigned short) boxBase;
		if (*p_vertexCount < (int) (unsigned int) p_indices[i]) {
			FUN_004ab2a0("Wrong Index.");
		}

		(*p_indexCount)++;
	}

	return 1;
}

// A cylinder: two rings of 16 vertices (the top one 1 above the bottom) and the two centres, the
// side as 16 quads and the two ends as 16 triangles each.
// FUNCTION: LEGORACERS2 0x502550
int FUN_00502550(sVizVertex* p_vertices, int* p_vertexCount, unsigned short* p_indices, int* p_indexCount)
{
	float angle = g_unk0x52f2f0;
	*p_indexCount = 0;
	*p_vertexCount = 0;
	int last;
	do {
		sVizVertex* vertex = &p_vertices[*p_vertexCount];
		vertex->m_x = (float) cos(angle);
		vertex->m_y = g_unk0x52f2f0;
		last = *p_vertexCount;
		vertex->m_z = (float) sin(angle);
		p_vertices[*p_vertexCount + 0x10] = p_vertices[*p_vertexCount];
		p_vertices[*p_vertexCount + 0x10].m_y = p_vertices[*p_vertexCount + 0x10].m_y + 1.0f;
		(*p_vertexCount)++;
		angle = c_pi * 0.125f + angle;
	} while (*p_vertexCount < 0x10);

	*p_vertexCount = last + 0x11;
	sVizVertex bottom(0.0f, 0.0f, 0.0f);
	p_vertices[*p_vertexCount] = bottom;
	(*p_vertexCount)++;
	sVizVertex top(0.0f, 1.0f, 0.0f);
	p_vertices[*p_vertexCount] = top;
	(*p_vertexCount)++;

	int i = 0;
	do {
		if (*p_indexCount + 6 > 0xc0) {
			FUN_004ab2a0("Too Many Indices in VizCylinder.");
		}

		int next = (i + 1) % 16;
		p_indices[*p_indexCount] = (unsigned short) next;
		(*p_indexCount)++;
		p_indices[*p_indexCount] = (unsigned short) i;
		(*p_indexCount)++;
		p_indices[*p_indexCount] = (unsigned short) (i + 0x10);
		(*p_indexCount)++;
		p_indices[*p_indexCount] = (unsigned short) (i + 0x10);
		(*p_indexCount)++;
		p_indices[*p_indexCount] = (unsigned short) (next + 0x10);
		(*p_indexCount)++;
		p_indices[*p_indexCount] = (unsigned short) next;
		(*p_indexCount)++;
		i++;
	} while (i < 16);

	i = 0;
	do {
		if (*p_indexCount + 6 > 0xc0) {
			FUN_004ab2a0("Too Many Indices in VizCylinder.");
		}

		p_indices[*p_indexCount] = (unsigned short) i;
		(*p_indexCount)++;
		int next = (i + 1) % 16;
		p_indices[*p_indexCount] = (unsigned short) next;
		(*p_indexCount)++;
		p_indices[*p_indexCount] = 0x20;
		(*p_indexCount)++;
		p_indices[*p_indexCount] = (unsigned short) (next + 0x10);
		(*p_indexCount)++;
		p_indices[*p_indexCount] = (unsigned short) (i + 0x10);
		(*p_indexCount)++;
		p_indices[*p_indexCount] = 0x21;
		(*p_indexCount)++;
		i++;
	} while (i < 16);

	return 1;
}

// Each shape builds its tables when the program starts.
// GLOBAL: LEGORACERS2 0x6fb5a0
int g_unk0x6fb5a0 = FUN_00501e70((sVizVertex*) g_unk0x54bab4, &g_unk0x6fc170, (unsigned short*) g_unk0x54bab8, &g_unk0x6fc174);

// GLOBAL: LEGORACERS2 0x6fbf60
int g_unk0x6fbf60 = FUN_00502550((sVizVertex*) g_unk0x54baa4, &g_unk0x6fc160, (unsigned short*) g_unk0x54baa8, &g_unk0x6fc164);

// GLOBAL: LEGORACERS2 0x6fc0f8
int g_unk0x6fc0f8 = FUN_00502180((sVizVertex*) g_unk0x54babc, &g_unk0x6fc178, (unsigned short*) g_unk0x54bac0, &g_unk0x6fc17c);

// GLOBAL: LEGORACERS2 0x6f9d98
int g_unk0x6f9d98 = FUN_00502000((sVizVertex*) g_unk0x54bac4, &g_unk0x6fc180, (unsigned short*) g_unk0x54bac8, &g_unk0x6fc184);

// GLOBAL: LEGORACERS2 0x6fb788
int g_unk0x6fb788 = FUN_00502340((sVizVertex*) g_unk0x54baac, &g_unk0x6fc168, (unsigned short*) g_unk0x54bab0, &g_unk0x6fc16c);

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

#ifndef VIZSHAPES_H
#define VIZSHAPES_H

#include "d3dbuffer.h"
#include "stubs.h"

// Debug visualisation shapes (boxes, spheres, cylinders ...) drawn through a vertex buffer and a
// triangle index buffer. All names in this file are guesses.

// Four colour bytes; the visualisation code swaps the first and third byte.
struct sVizColour {
	unsigned char m_b0; // 0x00
	unsigned char m_b1; // 0x01
	unsigned char m_b2; // 0x02
	unsigned char m_b3; // 0x03
};

struct sVizUV {
	float m_u; // 0x00
	float m_v; // 0x04
};

// A shape vertex (position only). The empty destructor makes static tables of these register an
// (empty) atexit function, as the original does.
struct sVizVertex {
	sVizVertex() {}
	sVizVertex(float p_x, float p_y, float p_z) : m_x(p_x), m_y(p_y), m_z(p_z) {}
	~sVizVertex() {}

	float m_x; // 0x00
	float m_y; // 0x04
	float m_z; // 0x08
};

int FUN_00501e70(sVizVertex* p_vertices, int* p_vertexCount, unsigned short* p_indices, int* p_indexCount);

// Vertex buffer the batches write to: cVertexBuffer (d3dbuffer.h, vtable 0x535488).
typedef cVertexBuffer cVizVertexBuffer;

// Triangle index buffer the batches write to (interface only).
class cVizIndexBuffer {
public:
	virtual void VTable0x00();
	virtual int VTable0x04(int p_a, int p_count, int p_c);
	virtual void VTable0x08(int p_a, int p_b);

	void FUN_00502a90(short* p_indices, int p_count, short p_base, int p_stride, int p_flip); // 0x502a90

	int m_unk0x04;       // 0x04
	char m_unk0x08[0x0c]; // 0x08
	short* m_cursor;     // 0x14
};

struct sMatrix33;

// Position, rotation and scale applied to visualisation vertices.
class cVizTransform {
public:
	cVizTransform(const sVec3& p_translation, const sMatrix33& p_rotation, const sVec3& p_scale); // 0x502b30
	void FUN_00502b80(sVec3* p_vector, sMatrix33* p_matrix);
	void FUN_00502bf0(sVec3* p_vector);
	void FUN_00502c40(sVec3* p_vector);

	sVec3 m_translation;  // 0x00
	sMatrix33 m_rotation; // 0x0c
	sVec3 m_scale;        // 0x30
};

// Vertices or triangle indices waiting to be copied into a buffer. The vertex and index batches
// share this code (the original link folded their copies of the constructor, 0x5028d0 and 0x502a10).
class cVizBatch {
public:
	cVizBatch();                                                // 0x5029f0
	void FUN_005028d0(int p_count, void* p_data, int p_stride); // init
	void FUN_00502a10(void* p_buffer);                          // set the buffer

	void* m_data;   // 0x00
	int m_stride;   // 0x04
	void* m_buffer; // 0x08 cVizVertexBuffer or cVizIndexBuffer
	int m_count;    // 0x0c
};

class cVizVertexBatch : public cVizBatch {
public:
	void FUN_005028f0(int p_a, sVizColour p_colour, cVizTransform* p_transform, cVizTransform* p_transform2);
	int FUN_00502c90(int p_count);

	cVizVertexBuffer* FUN_inline_Buffer() { return (cVizVertexBuffer*) m_buffer; }
};

class cVizIndexBatch : public cVizBatch {
public:
	void FUN_00502a20(int p_a, int p_count, int p_flip);
	int FUN_00502cc0(int p_count);

	cVizIndexBuffer* FUN_inline_Buffer() { return (cVizIndexBuffer*) m_buffer; }
};

#endif // VIZSHAPES_H

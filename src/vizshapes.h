#ifndef VIZSHAPES_H
#define VIZSHAPES_H

#include "d3dbuffer.h"
#include "maths.h"
#include "rgba.h"
#include "textureuv.h"

// Debug visualisation shapes (boxes, spheres, cylinders ...) drawn through a vertex buffer and a
// triangle index buffer. All names in this file are guesses.


// A shape vertex (position only). The empty destructor makes static tables of these register an
// (empty) atexit function, as the original does.
struct sVizVertex {
	sVizVertex() {}
	sVizVertex(float p_x, float p_y, float p_z) : m_x(p_x), m_y(p_y), m_z(p_z) {}
	~sVizVertex() {}
	// op65: was VizAdd / VizAdd2 (two spellings, one body: both sites byte-identical with this). UNSURE-NAME
	sVizVertex& operator+=(const sVizVertex& p_o)
	{
		m_x += p_o.m_x;
		m_y += p_o.m_y;
		m_z += p_o.m_z;
		return *this;
	}

	float m_x; // 0x00
	float m_y; // 0x04
	float m_z; // 0x08
};

int VizCubeGeneric(sVizVertex* p_vertices, int& p_vertexCount, unsigned short* p_indices, int& p_indexCount);


struct Matrix;

// Position, rotation and scale applied to visualisation vertices.
class vzPhysics {
public:
	vzPhysics(const Vector& p_translation, const Matrix& p_rotation, const Vector& p_scale); // 0x502b30
	void Transform(Vector& p_vector, Matrix& p_matrix);
	void InverseTransform(Vector& p_vector);
	void Transform(Vector* p_vector);

	Vector m_translation;  // 0x00
	Matrix m_rotation; // 0x0c
	Vector m_scale;        // 0x30
	void Transform(Vector&, Vector&); // PS2 (no PC body; return type assumed)
};

// Vertices or triangle indices waiting to be copied into a buffer. The vertex and index batches
// share this code (the original link folded their copies of the constructor, 0x5028d0 and 0x502a10).
class cVizBatch {
public:
	cVizBatch();                                                // 0x5029f0
	void FUN_005028d0(int p_count, void* p_data, int p_stride); // init
	void FUN_00502a10(void* p_buffer);                          // set the buffer // PS2? cLoadingScreensManager::SetLoadingProgress

	void* m_data;   // 0x00
	int m_stride;   // 0x04
	void* m_buffer; // 0x08 cVertexBuffer or cPrimitiveBuffer
	int m_count;    // 0x0c
};

class vzVertexPack : public cVizBatch {
public:
	void Build(int p_a, cRGBA p_colour, vzPhysics* p_transform, vzPhysics* p_transform2);
	int Overflow(int p_count);

	cVertexBuffer* FUN_inline_Buffer() { return (cVertexBuffer*) m_buffer; }
	int CheckIfReset(); // PS2 (no PC body; return type assumed)
	int GetVertex(int); // PS2 (no PC body; return type assumed)
	void Reset(int, Vector*, int); // PS2 (no PC body; return type assumed)
	void SetBuffer(cVertexBuffer*); // PS2 (no PC body; return type assumed)
};

class vzTrianglePack : public cVizBatch {
public:
	void Build(int p_a, int p_count, int p_flip);
	int Overflow(int p_count);

	cPrimitiveBuffer* FUN_inline_Buffer() { return (cPrimitiveBuffer*) m_buffer; }
	int CheckIfReset(); // PS2 (no PC body; return type assumed)
	int GetIndex(int, int); // PS2 (no PC body; return type assumed)
	void Reset(int, unsigned short*, int); // PS2 (no PC body; return type assumed)
	void SetBuffer(cPrimitiveBuffer*); // PS2 (no PC body; return type assumed)
};

extern void* g_unk0x54baa4;
extern void* g_unk0x54baa8;
extern void* g_unk0x54babc;
extern void* g_unk0x54bac0;
extern int g_unk0x6fc160;
extern int g_unk0x6fc164;
extern int g_unk0x6fc178;
extern int g_unk0x6fc17c;

#endif // VIZSHAPES_H

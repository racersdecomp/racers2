#ifndef VISUALISE_H
#define VISUALISE_H

#include "rgba.h"

class Vector;
struct Matrix;

// The visualisation colour is the PS2 cRGBA (rgba.h). The explosion, D3D vertex and particle colours are cBGRA
// (bgra.h, exc1); cRGBA is only the debug visualisation and the AI track material colours now.

// Index buffer bookkeeping, only the two words at 0x10 are known.
struct sVisIndexBuffer {
	char m_unk0x00[0x10];
	int m_unk0x10; // 0x10
	int m_unk0x14; // 0x14
};

// Buffers the visualisation code appends vertices and triangles to.
struct sVisBuffer {
	unsigned short m_triangleCount; // 0x00
	unsigned short m_vertexCount;   // 0x02
	unsigned short m_unk0x04;       // 0x04
	unsigned short m_flags;         // 0x06
	int m_unk0x08;                  // 0x08
	void* m_unk0x0c;                // 0x0c
	sVisIndexBuffer* m_unk0x10;     // 0x10
};

struct sVisInner {
	char m_unk0x00[0x10];
	sVisBuffer* m_unk0x10; // 0x10
};

// Object pointed to by pvizModel; null when the visualisation is switched off.
struct sVisTarget {
	char m_unk0x00[0xc];
	sVisInner* m_unk0x0c; // 0x0c
};

int vizEnabled();
void vizSetVertexPack(int p_data, int p_count, int p_stride); // PS2 vizSetVertexPack(Vector*,int,int)
void vizSetTrianglePack(int p_data, int p_count, int p_stride); // PS2 vizSetTrianglePack(unsigned short*,int,int)
void vizAddMesh(const Vector& p_pos, const Matrix& p_rot, const Vector& p_scale, int p_unused);
void vizReset();
void AddMesh(const Vector* p_pos, const Matrix* p_rot, const Vector* p_scale, void* p_vertices, int p_vertexCount, void* p_indices, int p_indexCount, int p_unused); // PS2 AddMesh: the same eight parameters
void vizAddMesh(Vector* p_a, unsigned short* p_b, int p_c, int p_d);
void vizAddCylinder(const Vector& p_pos, const Vector& p_dir, float p_a, float p_b);
void vizAddSphere(const Vector& p_pos, float p_radius);
void vizSetColour(const cRGBA& p_colour); // PS2 signature
void vizSetOutline(int p_flag);
void vizSetToDefault(int p_flag);
int vizCameraInCylinder(const Vector& p_pos, const Vector& p_dir, float p_a, float p_b);
int vizCameraInSphere(const Vector& p_pos, float p_radius);

#endif // VISUALISE_H

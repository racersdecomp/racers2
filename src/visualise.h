#ifndef VISUALISE_H
#define VISUALISE_H

#include "stubs.h"

// RGBA colour, stored as the four bytes r, g, b, a.
struct sColour {
	sColour() {}
	sColour(unsigned int p_rgb); // 0x474280: from 0xRRGGBB (not decompiled)
	sColour(unsigned char p_r, unsigned char p_g, unsigned char p_b, unsigned char p_a)
		: m_r(p_r), m_g(p_g), m_b(p_b), m_a(p_a)
	{
	}

	unsigned char m_r; // 0x00
	unsigned char m_g; // 0x01
	unsigned char m_b; // 0x02
	unsigned char m_a; // 0x03
};

// Pair of ints that is copied as a unit (g_unk0x6844d8 to g_unk0x6844c8).
struct sVisFlags {
	int m_unk0x00; // 0x00
	int m_unk0x04; // 0x04
};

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

// Object pointed to by g_unk0x6844d4; null when the visualisation is switched off.
struct sVisTarget {
	char m_unk0x00[0xc];
	sVisInner* m_unk0x0c; // 0x0c
};

int FUN_004e86b0();
void FUN_004e86c0(int p_a, int p_b, int p_c);
void FUN_004e86f0(int p_a, int p_b, int p_c);
void vizAddMesh(Vector* p_pos, sMatrix33* p_rot, Vector* p_scale, int p_unused);
void FUN_004e8830();
void FUN_004e8890(Vector* p_pos, sMatrix33* p_rot, Vector* p_scale, void* p_vertices, int p_vertexCount, void* p_indices, int p_indexCount, int p_unused);
void FUN_004e8900(int p_a, int p_b, int p_c, int p_d);
void vizAddCylinder(Vector* p_pos, Vector* p_dir, float p_a, float p_b);
void vizAddSphere(Vector* p_pos, float p_radius);
void vizSetColour(sColour* p_colour);
void vizSetOutline(int p_flag);
void FUN_004e8b80(int p_flag);
int vizCameraInCylinder(Vector* p_pos, Vector* p_dir, float p_a, float p_b);
int vizCameraInSphere(Vector* p_pos, float p_radius);

#endif // VISUALISE_H

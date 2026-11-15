#ifndef SEAVIEWS_H
#define SEAVIEWS_H

#include "model.h"

// Views of the renderer objects the sea uses, only reached through their vtables (unnamed slots
// are not used by the sea). Vertex buffer, index buffer and the renderer g_unk0x549dfc.

// The mesh renderer g_unk0x549dfc->m_unk0x7c as the sea queues itself for drawing.
class cSeaMeshRenderer {
public:
	virtual void VTable0x00(int p_mode, int p_b, cObject* p_object, int p_size) = 0;

	int m_unk0x04;    // 0x04
	int m_unk0x08;    // 0x08
	int m_unk0x0c;    // 0x0c
	int m_unk0x10;    // 0x10
	int m_unk0x14;    // 0x14 shift
	int m_unk0x18;    // 0x18
	int m_unk0x1c;    // 0x1c
};

class cSeaVertexBuffer {
public:
	virtual void VTable0x00() = 0;
	virtual int VTable0x04(int p_start, int p_count, int p_flags, int p_unk) = 0; // lock
	virtual void VTable0x08(int p_flag) = 0; // unlock
	virtual void VTable0x0c() = 0;
	virtual void VTable0x10() = 0;
	virtual void VTable0x14() = 0;
	virtual void VTable0x18() = 0;
	virtual void VTable0x1c(int p_flag) = 0; // select / deselect
	virtual void VTable0x20() = 0;
	virtual void VTable0x24() = 0;
	virtual void VTable0x28() = 0;
	virtual int VTable0x2c() = 0; // vertex size
	virtual void VTable0x30() = 0;
	virtual void VTable0x34() = 0;
	virtual char* VTable0x38(int p_a) = 0; // start of the locked data
	virtual int VTable0x3c() = 0; // start offset
	virtual void VTable0x40() = 0;
	virtual int VTable0x44() = 0; // offset of the colour
	virtual int VTable0x48() = 0; // offset of the texture coordinates
	virtual void VTable0x4c(int p_index) = 0; // seek
	virtual void VTable0x50() = 0;
	virtual void VTable0x54() = 0;
	virtual void VTable0x58() = 0;
	virtual void VTable0x5c() = 0;
	virtual void VTable0x60() = 0;
	virtual void VTable0x64() = 0;
	virtual int* VTable0x68() = 0; // current vertex colour
	virtual void VTable0x6c() = 0;
	virtual void VTable0x70() = 0;
	virtual void VTable0x74() = 0;
	virtual void VTable0x78() = 0;
	virtual void VTable0x7c() = 0;
	virtual void VTable0x80() = 0;
	virtual void VTable0x84() = 0;
	virtual void VTable0x88(void* p_out) = 0;
};

class cSeaIndexBuffer {
public:
	virtual void VTable0x00() = 0;
	virtual int VTable0x04(int p_start, int p_count, int p_flags) = 0; // lock
	virtual void VTable0x08(int p_a, int p_b) = 0; // unlock
	virtual void VTable0x0c() = 0;
	virtual void VTable0x10(int p_flag) = 0; // select / deselect
	int m_unk0x04;    // 0x04
	int m_unk0x08;    // 0x08
	int m_unk0x0c;    // 0x0c
	short* m_unk0x10; // 0x10 first index
};

class cSeaRenderer {
public:
	int FUN_004c0770(void* p_desc, int p_a); // create a material (stubs_u10.cpp)

	virtual void VTable0x00() = 0;
	virtual void VTable0x04() = 0;
	virtual void VTable0x08() = 0;
	virtual void VTable0x0c() = 0;
	virtual void VTable0x10() = 0;
	virtual void VTable0x14() = 0;
	virtual void VTable0x18() = 0;
	virtual void VTable0x1c() = 0;
	virtual void VTable0x20() = 0;
	virtual void VTable0x24() = 0;
	virtual void VTable0x28() = 0;
	virtual void VTable0x2c() = 0;
	virtual void VTable0x30(sMatrix33* p_matrix, sVec3* p_pos) = 0; // set the world transform
	virtual void VTable0x34() = 0;
	virtual void VTable0x38() = 0;
	virtual void VTable0x3c() = 0;
	virtual void VTable0x40() = 0;
	virtual cSeaVertexBuffer* VTable0x44(int p_a, int p_vertices, int p_c, int p_d) = 0;
	virtual void VTable0x48(sModelMesh* p_mesh) = 0;
	virtual void VTable0x4c(sModelMesh* p_mesh) = 0; // draw a mesh
	virtual void VTable0x50() = 0;
	virtual void VTable0x54() = 0;
	virtual void VTable0x58() = 0;
	virtual void VTable0x5c() = 0;
	virtual void VTable0x60() = 0;
	virtual void VTable0x64() = 0;
	virtual void VTable0x68() = 0;
	virtual void VTable0x6c() = 0;
	virtual void VTable0x70() = 0;
	virtual void VTable0x74() = 0;
	virtual void VTable0x78() = 0;
	virtual void VTable0x7c() = 0;
	virtual void VTable0x80() = 0;
	virtual void VTable0x84() = 0;
	virtual void VTable0x88() = 0;
	virtual void VTable0x8c() = 0;
	virtual void VTable0x90() = 0;
	virtual void VTable0x94() = 0;
	virtual void VTable0x98() = 0;
	virtual void VTable0x9c() = 0;
	virtual void VTable0xa0() = 0;
	virtual void VTable0xa4() = 0;
	virtual void VTable0xa8() = 0;
	virtual void VTable0xac() = 0;
	virtual void VTable0xb0() = 0;
	virtual void VTable0xb4() = 0;
	virtual void VTable0xb8() = 0;
	virtual void VTable0xbc() = 0;
	virtual void VTable0xc0() = 0;
	virtual void VTable0xc4() = 0;
	virtual void VTable0xc8() = 0;
	virtual void VTable0xcc() = 0;
	virtual void VTable0xd0() = 0;
	virtual void VTable0xd4() = 0;
	virtual void VTable0xd8() = 0;
	virtual void VTable0xdc() = 0;
	virtual void VTable0xe0() = 0;
	virtual void VTable0xe4() = 0;
	virtual void VTable0xe8() = 0;
	virtual void VTable0xec() = 0;
	virtual void VTable0xf0() = 0;
	virtual void VTable0xf4() = 0;
	virtual void VTable0xf8() = 0;
	virtual void VTable0xfc() = 0;
	virtual cSeaIndexBuffer* VTable0x100(int p_a, int p_indices) = 0;
};

#endif // SEAVIEWS_H

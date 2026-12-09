#ifndef SEAVIEWS_H
#define SEAVIEWS_H

#include "model.h"

// Views of the renderer objects the sea uses, only reached through their vtables (unnamed slots
// are not used by the sea). Vertex buffer, index buffer and the renderer gpRenderer.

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

#endif // SEAVIEWS_H

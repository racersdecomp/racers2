#ifndef SEAVIEWS_H
#define SEAVIEWS_H

#include "model.h"

// Views of the renderer objects the sea uses, only reached through their vtables (unnamed slots
// are not used by the sea). Vertex buffer, index buffer and the renderer gpRenderer.

class cSeaVertexBuffer {
public:
	virtual void Delete() = 0;
	virtual int Open(int p_start, int p_count, int p_flags, int p_unk) = 0; // lock
	virtual void Close(int p_flag) = 0; // unlock
	virtual void VTable0x0c() = 0;
	virtual void VTable0x10() = 0;
	virtual void Copy() = 0;
	virtual void SetModifiable() = 0;
	virtual void SetDirectAccess(int p_flag) = 0; // select / deselect
	virtual void Optimise() = 0;
	virtual void GetHardwareBuffer() = 0;
	virtual void GetFlags() = 0;
	virtual int GetVertexSize() = 0; // vertex size
	virtual void GetNumVertices() = 0;
	virtual void GetNumTextureCoords() = 0;
	virtual char* GetVertexOffset(int p_a) = 0; // start of the locked data
	virtual int GetVectorOffset() = 0; // start offset
	virtual void GetNormalOffset() = 0;
	virtual int GetColourOffset() = 0; // offset of the colour
	virtual int GetTextureCoordsOffset() = 0; // offset of the texture coordinates
	virtual void SetVertex(int p_index) = 0; // seek
	virtual void SetNextVertex() = 0;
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
	virtual void SetColour(void* p_out) = 0;
};

class cSeaIndexBuffer {
public:
	virtual void Delete() = 0;
	virtual int Open(int p_start, int p_count, int p_flags) = 0; // lock
	virtual void Close(int p_a, int p_b) = 0; // unlock
	virtual void SetModifiable() = 0;
	virtual void SetDirectAccess(int p_flag) = 0; // select / deselect
	int m_unk0x04;    // 0x04
	int m_unk0x08;    // 0x08
	int m_unk0x0c;    // 0x0c
	short* m_unk0x10; // 0x10 first index
};

#endif // SEAVIEWS_H

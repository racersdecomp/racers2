#ifndef V4RENDERER_H
#define V4RENDERER_H

#include "maths.h"
#include "overlay.h"
#include "model.h"

// The renderer gpRenderer as the sun flare, shooting stars and geyser units use it: the slots
// they call are typed, the rest are placeholders. (model.h's cRenderer and the other
// per-unit views declare different subsets.)

// A vertex buffer as the shooting stars and the geyser fill it.
class cV4VertexBuffer {
public:
	virtual void Delete() = 0;
	virtual int Open(int p_start, int p_count, int p_flags, int p_unk) = 0; // lock
	virtual void Close(int p_flag) = 0; // unlock
	virtual void VTable0x0c() = 0;
	virtual void VTable0x10() = 0;
	virtual void Copy() = 0;
	virtual void SetModifiable() = 0;
	virtual void SetDirectAccess(int p_flag) = 0;
	virtual void Optimise() = 0;
	virtual void GetHardwareBuffer() = 0;
	virtual void GetFlags() = 0;
	virtual void GetVertexSize() = 0;
	virtual void GetNumVertices() = 0;
	virtual void GetNumTextureCoords() = 0;
	virtual void GetVertexOffset() = 0;
	virtual void GetVectorOffset() = 0;
	virtual void GetNormalOffset() = 0;
	virtual void GetColourOffset() = 0;
	virtual void GetTextureCoordsOffset() = 0;
	virtual void SetVertex(int p_index) = 0; // seek
	virtual void SetNextVertex() = 0; // next vertex
	virtual void VTable0x54() = 0;
	virtual void VTable0x58() = 0;
	virtual void VTable0x5c() = 0;
	virtual void VTable0x60() = 0;
	virtual void VTable0x64() = 0;
	virtual void VTable0x68() = 0;
	virtual void VTable0x6c() = 0;
	virtual void VTable0x70() = 0;
	virtual void VTable0x74() = 0;
	virtual void SetVector(Vector* p_pos) = 0; // position of the current vertex
	virtual void VTable0x7c() = 0;
	virtual void VTable0x80() = 0;
	virtual void VTable0x84() = 0;
	virtual void SetColour(unsigned int* p_color) = 0; // colour of the current vertex
	virtual void VTable0x8c() = 0;
	virtual void SetTextureCoord(int p_stage, sVec2* p_uv) = 0; // texture coordinates of the current vertex
};

#endif // V4RENDERER_H

#ifndef WATERCOURSE_H
#define WATERCOURSE_H

#include "model.h"
#include "objectlist.h"

// Unit 0x500280 - 0x501b20: cWaterCourse, a ribbon of water that follows a Bezier curve. The
// curve's control points are in the description; the ribbon is built as one grid per curve
// segment, scrolled and rippled every frame. All names other than "cWaterCourse" (string at
// 0x54ba7c) are guesses from the behaviour.

class cWaterVertexBuffer;
class cWaterIndexBuffer;

// Vertex buffer as cWaterCourse uses it: a renderer object reached only through its vtable. The
// vertex buffer in model.h (cVertexBufferView) declares fewer slots and a void slot 0x48, so this
// class stands alone.
class cWaterVertexBuffer {
public:
	virtual void VTable0x00() = 0; // release
	virtual int VTable0x04(int p_start, int p_count, int p_flags, int p_unk) = 0; // lock
	virtual void VTable0x08(int p_flag) = 0; // unlock
	virtual void VTable0x0c() = 0;
	virtual void VTable0x10() = 0;
	virtual void VTable0x14() = 0;
	virtual void VTable0x18() = 0;
	virtual void VTable0x1c() = 0;
	virtual void VTable0x20() = 0;
	virtual void VTable0x24() = 0;
	virtual void VTable0x28() = 0;
	virtual int VTable0x2c() = 0; // vertex size
	virtual int VTable0x30() = 0; // vertex count
	virtual void VTable0x34() = 0;
	virtual char* VTable0x38(int p_unk) = 0; // start of the vertex data
	virtual void VTable0x3c() = 0;
	virtual void VTable0x40() = 0;
	virtual void VTable0x44() = 0;
	virtual int VTable0x48() = 0; // byte offset used for the second set of floats
	virtual void VTable0x4c(int p_index) = 0; // seek
	virtual void VTable0x50() = 0; // next vertex
	virtual sVec3* VTable0x54(int p_index) = 0; // vertex p_index
	virtual sVec3* VTable0x58() = 0; // current vertex position
	virtual void VTable0x5c() = 0;
	virtual void VTable0x60() = 0;
	virtual void VTable0x64() = 0;
	virtual void VTable0x68() = 0;
	virtual void VTable0x6c() = 0;
	virtual void VTable0x70() = 0;
	virtual void VTable0x74(int p_index, const sVec3* p_pos) = 0; // set the position of vertex p_index
	virtual void VTable0x78(const sVec3* p_pos) = 0; // set the position of the current vertex
	virtual void VTable0x7c(int p_index, const sVec3* p_normal) = 0;
	virtual void VTable0x80(const sVec3* p_normal) = 0; // current vertex
	virtual void VTable0x84() = 0;
	virtual void VTable0x88() = 0;
	virtual void VTable0x8c(int p_index, int p_set, const float* p_uv) = 0;
	virtual void VTable0x90(int p_set, const float* p_uv) = 0; // current vertex
};

// Index buffer; the fields are those of cIndexBufferView (model.h).
class cWaterIndexBuffer : public cIndexBufferView {
public:
	void FUN_004bdf80(int p_width, int p_height); // fill with the triangle strip of a grid (not decompiled)
};

// The renderer g_unk0x549dfc with the signatures this unit calls (model.h's cUnk0x549dfcView and
// camera.h's views declare other, partial ones; slot 0x44 takes four arguments here).
class cWaterRenderer {
public:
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
	virtual void VTable0x2c(sQuat* p_rot, sVec3* p_pos) = 0; // set the world transform
	virtual void VTable0x30() = 0;
	virtual void VTable0x34() = 0;
	virtual void VTable0x38() = 0;
	virtual void VTable0x3c() = 0;
	virtual void VTable0x40() = 0;
	virtual cWaterVertexBuffer* VTable0x44(int p_type, int p_count, int p_a, int p_b) = 0; // create a vertex buffer
	virtual void VTable0x48(sModelMesh* p_mesh) = 0; // register a mesh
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
	virtual cWaterIndexBuffer* VTable0x100(int p_a, int p_b) = 0; // create an index buffer

	int FUN_004c0770(const float* p_colour, int p_flag); // create a material from a colour (not decompiled)
};

#define g_waterRenderer ((cWaterRenderer*) g_unk0x549dfc)

// One point of the curve, 0x14 bytes.
// SIZE 0x14
struct sWaterPoint {
	float m_x;      // 0x00
	float m_y;      // 0x04
	float m_z;      // 0x08
	float m_length; // 0x0c extent of the segment that starts here (texture v)
	float m_width;  // 0x10 width of the ribbon here
};

// Description of a water course, 0x438 bytes; the object keeps a copy at +0x58. Starts with the
// common sObjectDesc head (flags and two names) but has two file names where sObjectDesc has its
// placement.
// SIZE 0x438
struct sWaterCourseDesc {
	sWaterCourseDesc(); // 0x500290

	unsigned int m_flags;      // 0x000
	sName24 m_name;            // 0x004 "NoName"
	sName24 m_parentName;      // 0x01c
	sFileName m_texture0;      // 0x034 texture of layer 0 (empty = none)
	sFileName m_texture1;      // 0x0b4 texture of layer 4 (empty = none)
	sVec3 m_origin;            // 0x134 position of the course
	float m_colour0[4];        // 0x140 passed to the renderer to make the material
	float m_unk0x150[4];       // 0x150
	float m_unk0x160[4];       // 0x160
	float m_unk0x170[4];       // 0x170
	float m_unk0x180;          // 0x180 10.0
	int m_unk0x184;            // 0x184
	int m_unk0x188;            // 0x188 nonzero = draw through the renderer's queue
	char m_unk0x18c;           // 0x18c
	char m_unk0x18d[3];        // 0x18d
	int m_unk0x190;            // 0x190
	int m_unk0x194;            // 0x194
	float m_scrollSpeed0;      // 0x198 texture scroll speed, layer 0 (x 0.001 per frame)
	float m_scrollSpeed1;      // 0x19c texture scroll speed, layer 1
	float m_rippleScale;       // 0x1a0 ripple amplitude of the drawn grid (x 0.1)
	float m_rippleBuild;       // 0x1a4 ripple amplitude when the segment is built (x 0.05)
	int m_unk0x1a8;            // 0x1a8
	int m_detail;              // 0x1ac grid detail: the grid is (1 << (detail + 2)) + 1 vertices wide
	int m_reverse;             // 0x1b0 nonzero = textures scroll the other way
	int m_numPoints;           // 0x1b4
	sWaterPoint m_points[32];  // 0x1b8
};

// One grid of the ribbon, 0x3c bytes (the object allocates one per curve segment).
// SIZE 0x3c
struct sWaterSegment {
	sWaterSegment& FUN_00500d20();                                          // initialise (0x500d20)
	void FUN_00500f30(int p_mode, int p_index, int p_frame, float p_amplitude); // mode 1: texture coordinates, else heights and scroll
	void FUN_00501880(const sVec3* p_offset);                         // centre the grid on its bounds

	cWaterVertexBuffer* m_vertices; // 0x00
	float* m_heights;               // 0x04 one per row ("Water course grid heights")
	signed char m_cell;             // 0x08 visibility map cell, -1 = not looked up yet
	unsigned char m_shift;          // 0x09
	short m_offset;                 // 0x0a
	float m_u0;                     // 0x0c texture u, layer 0
	float m_v0;                     // 0x10 texture v, layer 0 (scrolls)
	float m_u1;                     // 0x14 texture u, layer 1
	float m_v1;                     // 0x18 texture v, layer 1 (scrolls)
	float m_extentU;                // 0x1c
	float m_extentV;                // 0x20
	int m_grid;                     // 0x24 vertices per side
	sVec3 m_centre;                 // 0x28 bounding sphere
	float m_radius;                 // 0x34
	int m_built;                    // 0x38 heights written since the last scroll
};

// SIZE 0x4b0
// VTABLE: LEGORACERS2 0x537438
class cWaterCourse : public cObject {
public:
	cWaterCourse(sObjectDesc* p_desc); // 0x5004e0, out of line

	virtual void FUN_004a2f10();           // 0x500580: build the meshes
	virtual int VTable0x18(float p_time);  // 0x500e60: scroll the textures
	virtual void FUN_004a2fe0();           // 0x500d40: release everything
	virtual void FUN_004aa790();           // 0x501230: draw (slot 0x30)
	virtual void VTable0x34(int p_unused); // 0x501270: draw the segments

	void FUN_00501460(sWaterCourseDesc* p_desc, sVec3* p_pos, float* p_width, float p_t); // point on the curve
	void FUN_00501580(float p_t, sVec3* p_edges);                                         // left and right edge

	sWaterCourseDesc m_desc;    // 0x058
	sModelMesh* m_pathMesh;     // 0x490 the curve itself, drawn in the development build
	sModelMesh* m_gridMesh;     // 0x494 mesh the segments are drawn through (its vertex buffer is swapped per segment)
	sWaterSegment* m_segments;  // 0x498
	int m_grid;                 // 0x49c vertices per side of a segment's grid
	int m_frame;                // 0x4a0
	int m_material;             // 0x4a4
	int m_texture0;             // 0x4a8
	int m_texture1;             // 0x4ac
};

// VTABLE: LEGORACERS2 0x53748c
class cWaterCourseFactory : public cObjectFactory {
public:
	cWaterCourseFactory(const char* p_name) : cObjectFactory(p_name) {}

	virtual cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc); // 0x501af0
};

// Shared with other units (maths.cpp's unit): sine table of 256 entries and its ready flag.
extern float g_unk0x578cc0[256];
extern int g_unk0x5790c0;
float FUN_0050d860(int p_n); // factorial (not decompiled)

#endif // WATERCOURSE_H

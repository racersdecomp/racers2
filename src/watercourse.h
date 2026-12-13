#ifndef WATERCOURSE_H
#define WATERCOURSE_H

#include "model.h"
#include "objectlist.h"
#include "objectfactory.h"
#include "vec2.h" // the segment set-up accessors (op63)

// Unit 0x500280 - 0x501b20: cWaterCourse, a ribbon of water that follows a Bezier curve. The
// curve's control points are in the description; the ribbon is built as one grid per curve
// segment, scrolled and rippled every frame. All names other than "cWaterCourse" (string at
// 0x54ba7c) are guesses from the behaviour.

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

	sInitCObject m_head;  // 0x000 flags 0, "NoName", no parent
	sFileName m_texture0;      // 0x034 texture of layer 0 (empty = none)
	sFileName m_texture1;      // 0x0b4 texture of layer 4 (empty = none)
	Vector m_origin;           // 0x134 position of the course
	sMaterialInfo m_material;  // 0x140 handed to the renderer to make the material; its blend
	                           //       flag (0x188) nonzero = draw through the renderer's queue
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
struct cWaterCourseGrid {
	cWaterCourseGrid();                                                        // 0x500d20 (out of line: new[] calls it in a loop)
	void UpdateUVCoords(int p_mode, int p_index, int p_frame, float p_amplitude); // mode 1: texture coordinates, else heights and scroll
	void CentreGeometry(Vector& p_offset);                         // centre the grid on its bounds
	// Set-up accessors (op63: were file-local in watercourse.cpp; no PS2 symbols, inlined everywhere). UNSURE-NAME
	void SetHeights(float* p_heights) { m_heights = p_heights; }
	void SetVertices(cVertexBuffer* p_vertices) { m_vertices = p_vertices; }
	void SetOrigin(const sVec2& p_uv)
	{
		*(sVec2*) &m_u1 = p_uv;
		*(sVec2*) &m_u0 = p_uv;
	}
	void SetExtent(const sVec2& p_extent) { *(sVec2*) &m_extentU = p_extent; }
	const sVec2& GetExtent() const { return *(const sVec2*) &m_extentU; }
	void SetGrid(int p_grid)
	{
		m_grid = p_grid;
		m_built = 0;
	}

	cVertexBuffer* m_vertices; // 0x00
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
	Vector m_centre;                 // 0x28 bounding sphere
	float m_radius;                 // 0x34
	int m_built;                    // 0x38 heights written since the last scroll
};

// SIZE 0x4b0
// VTABLE: LEGORACERS2 0x537438
class cWaterCourse : public cObject {
public:
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int ReInitialisable() { return 0; } // VTable0x14
	cWaterCourse(sObjectDesc* p_desc); // 0x5004e0, out of line

	virtual void InitialiseObject();           // 0x500580: build the meshes
	virtual int UpdateObject(float p_time);  // VTable0x18: 0x500e60: scroll the textures
	virtual void ShutDownObject();           // 0x500d40: release everything
	virtual void Render();           // 0x501230: draw (slot 0x30)
	virtual void RenderDirectly(void* p_unused); // VTable0x34: 0x501270: draw the segments

	void GetBezierPoint(sWaterCourseDesc& p_desc, Vector& p_pos, float& p_width, float p_t); // point on the curve
	void GetCurveNormal(float p_t, Vector* p_edges);                                         // left and right edge

	sWaterCourseDesc m_desc;    // 0x058
	cRenderGroup* m_pathMesh;     // 0x490 the curve itself, drawn in the development build
	cRenderGroup* m_gridMesh;     // 0x494 mesh the segments are drawn through (its vertex buffer is swapped per segment)
	cWaterCourseGrid* m_segments;  // 0x498
	int m_grid;                 // 0x49c vertices per side of a segment's grid
	int m_frame;                // 0x4a0
	int m_material;             // 0x4a4
	int m_texture0;             // 0x4a8
	int m_texture1;             // 0x4ac
	int GetObjectSize(); // PS2 (no PC body; return type assumed)
};

// VTABLE: LEGORACERS2 0x53748c
class cRegisterWaterCourse : public cObjectFactory {
public:
	cRegisterWaterCourse(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x501af0
	virtual cObject* MakeGameObj(int p_unused, void* p_desc) { return new cWaterCourse((sObjectDesc*) p_desc); }
};

extern cObjectFactory* g_unk0x54ba5c;

#endif // WATERCOURSE_H

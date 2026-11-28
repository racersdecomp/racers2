#ifndef SKIDMARK_H
#define SKIDMARK_H

#include "objectlist.h"
#include "particlepool.h"
#include "rendererview.h"

// Unit 0x479ba0 - 0x47a9c0: the skidmark effect ("MaxQuads in Skidmark should be power of 2.").
// A skidmark is a ribbon of quads laid behind a wheel; each quad is uploaded to a vertex buffer
// and drawn through the renderer. Names are guesses.

// Colour dword (b, g, r, a in memory order) built from four byte arguments.
struct sSkidColor {
	sSkidColor() {}
	sSkidColor(unsigned char p_r, unsigned char p_g, unsigned char p_b, unsigned char p_a)
	{
		m_b = p_b;
		m_g = p_g;
		m_r = p_r;
		m_a = p_a;
	}

	unsigned char m_b; // 0x00
	unsigned char m_g; // 0x01
	unsigned char m_r; // 0x02
	unsigned char m_a; // 0x03
};

struct sSkidUV {
	float m_u; // 0x00
	float m_v; // 0x04
};

// One quad as uploaded to the vertex buffer.
// SIZE 0x64
struct sSkidQuad {
	int FUN_00479bc0(struct sSkidMesh* p_mesh);

	int m_id;               // 0x00 first vertex index
	Vector m_pos[4];         // 0x04
	unsigned int m_color[4]; // 0x34
	sSkidUV m_uv[4];        // 0x44
};

// The vertex buffer wrapper held by the skidmark mesh (created by the renderer, slot 0x44).
class cSkidVB {
public:
	virtual void VTable0x00();
	virtual int VTable0x04(int p_a, int p_b, int p_c, int p_d); // 0x04
	virtual void VTable0x08(int p_a); // 0x08
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual void VTable0x14();
	virtual void VTable0x18();
	virtual void VTable0x1c();
	virtual void VTable0x20();
	virtual void VTable0x24();
	virtual void VTable0x28();
	virtual void VTable0x2c();
	virtual void VTable0x30();
	virtual void VTable0x34();
	virtual void VTable0x38();
	virtual void VTable0x3c();
	virtual void VTable0x40();
	virtual void VTable0x44();
	virtual void VTable0x48();
	virtual void VTable0x4c(int p_a); // 0x4c
	virtual void VTable0x50(); // 0x50
	virtual void VTable0x54();
	virtual void VTable0x58();
	virtual void VTable0x5c();
	virtual void VTable0x60();
	virtual void VTable0x64();
	virtual void VTable0x68();
	virtual void VTable0x6c();
	virtual void VTable0x70();
	virtual void VTable0x74();
	virtual void VTable0x78(const Vector* p_pos); // 0x78
	virtual void VTable0x7c();
	virtual void VTable0x80();
	virtual void VTable0x84();
	virtual void VTable0x88(const unsigned int* p_color); // 0x88
	virtual void VTable0x8c();
	virtual void VTable0x90(int p_a, const sSkidUV* p_uv); // 0x90
};

class cEffectSkidmarks;

// One segment of a ribbon.
// SIZE 0x50
struct cWheelTrack {
	cWheelTrack(); // 0x479e80

	void FUN_0047a200();
	int CalculateDirections(const Vector* p_pos, const Vector* p_dir, Vector* p_side, Vector* p_delta);
	void FUN_00479f30(float p_width, const Vector* p_pos, int p_unused, const sSkidColor* p_color, cEffectSkidmarks* p_skid);
	int GenerateStrip(sSkidQuad* p_quad, const Vector* p_pos, const Vector* p_dir, const unsigned int* p_color, cEffectSkidmarks* p_skid);

	float m_width;      // 0x00
	Vector m_a;          // 0x04 left edge of the last quad
	Vector m_b;          // 0x10 right edge of the last quad
	sSkidColor m_color; // 0x1c
	Vector m_last;       // 0x20 last position
	Vector Side;       // 0x2c
	Vector Dir;      // 0x38
	int m_active;       // 0x44
	int m_index;        // 0x48
	float m_age;        // 0x4c
};

// One texture stage of the mesh: the model's layer entry (model.h; inline constructor, COMDAT 0x43b860).
typedef sUnk0x08 sSkidStage;

// Assigning through an int parameter loads the whole dword before the word store.
inline void FUN_inline_SetStageTex(sSkidStage* p_stage, int p_tex)
{
	p_stage->m_unk0x04.m_unk0x00 = (short) p_tex;
}

struct sSkidMesh;

// Mesh description (0x3c bytes) handed to the renderer.
struct sSkidMesh {
	// Initialiser list, like cRenderGroup (model.h): the original clears these BEFORE the layer array's
	// vector constructor call; body assignments land after it. The flag word clears itself (its own
	// constructor): that orders the call's argument pushes among these stores as the original has them.
	sSkidMesh() : m_count(0), m_unk0x02(0), m_unk0x04(0), m_unk0x08(0), m_vb(0), m_unk0x10(0) {}
	~sSkidMesh(); // inline in skidmark.cpp: the original calls 0x4a7cc0

	unsigned short m_count;    // 0x00
	unsigned short m_unk0x02;  // 0x02
	short m_unk0x04;           // 0x04
	sModelMeshFlags m_unk0x06; // 0x06 the flag word (its own constructor clears it)
	int m_unk0x08;             // 0x08
	cSkidVB* m_vb;             // 0x0c
	void* m_unk0x10;           // 0x10
	sModelMeshLayers m_layers; // 0x14 the model's layer list (model.h; mask, count and four stages)
};

// Kind of trail (PS2 eTrailType): picks the textures and the ribbon shape.
enum eTrailType {
	tTyreSkidmarks = 0,
	tCorkScrewTrail = 1,
	tIceCracks = 2
};

// VTABLE: LEGORACERS2 0x533100
class cEffectSkidmarks : public cUnk0x67a318Client {
public:
	cEffectSkidmarks(eTrailType p_type, int p_maxQuads, int p_capacity); // 0x47a2d0

	void Initialise();        // 0x47a3f0 initialise
	int VTable0x04();         // 0x47a8d0 update: counts frames
	void VTable0x08();        // 0x47a8e0 draw
	void VTable0x0c(int p_a); // 0x47a920 draw (cork)
	void VTable0x10();        // 0x47a6d0 shut down

	void Reset(); // after the effects manager's init (not decompiled)

	int FUN_0047a770();
	int FUN_0047a780(int p_a, int p_b, int p_c, int p_d);
	int FUN_0047a810();
	void AddSkidmark(int p_index, const Vector* p_pos, const Vector* p_dir, const unsigned int* p_color);
	void CloseSkidmark(int* p_index);
	float FUN_0047a990();
	int IsInitialised();

	cWheelTrack* WheelTracks; // 0x04
	int m_used;           // 0x08
	int m_counter;        // 0x0c
	int m_maxQuads;       // 0x10
	int m_capacity;       // 0x14
	int m_mask;           // 0x18
	sSkidMesh* m_mesh;    // 0x1c
	int m_tex;            // 0x20
	int m_tex1;           // 0x24
	int m_tex2;           // 0x28
	eTrailType m_type;    // 0x2c
	int m_flags;          // 0x30
};

int FUN_0047a2b0(int p_n);

#endif // SKIDMARK_H

#ifndef SKIDMARK_H
#define SKIDMARK_H

#include "particlepool.h"
#include "model.h"
#include "textureuv.h"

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

// One quad as uploaded to the vertex buffer.
// SIZE 0x64
struct sSkidQuad {
	int SetQuad(cRenderGroup* p_mesh); // PS2 SetQuad(cRenderGroup*)

	int m_id;               // 0x00 first vertex index
	Vector m_pos[4];         // 0x04
	sSkidColor m_color[4];   // 0x34
	cTextureUV m_uv[4];        // 0x44
};

// The vertex buffer wrapper held by the skidmark mesh (created by the renderer, slot 0x44).
class cSkidVB {
public:
	virtual void Delete();
	virtual int Open(int p_a, int p_b, int p_c, int p_d); // 0x04
	virtual void Close(int p_a); // 0x08
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual void Copy();
	virtual void SetModifiable();
	virtual void SetDirectAccess();
	virtual void Optimise();
	virtual void GetHardwareBuffer();
	virtual void GetFlags();
	virtual void GetVertexSize();
	virtual void GetNumVertices();
	virtual void GetNumTextureCoords();
	virtual void GetVertexOffset();
	virtual void GetVectorOffset();
	virtual void GetNormalOffset();
	virtual void GetColourOffset();
	virtual void GetTextureCoordsOffset();
	virtual void SetVertex(int p_a); // 0x4c
	virtual void SetNextVertex(); // 0x50
	virtual void VTable0x54();
	virtual void VTable0x58();
	virtual void VTable0x5c();
	virtual void VTable0x60();
	virtual void VTable0x64();
	virtual void VTable0x68();
	virtual void VTable0x6c();
	virtual void VTable0x70();
	virtual void VTable0x74();
	virtual void SetVector(const Vector* p_pos); // 0x78
	virtual void VTable0x7c();
	virtual void VTable0x80();
	virtual void VTable0x84();
	virtual void SetColour(const sSkidColor* p_color); // 0x88
	virtual void VTable0x8c();
	virtual void SetTextureCoord(int p_a, const cTextureUV& p_uv); // 0x90
};

class cEffectSkidmarks;

// One segment of a ribbon.
// SIZE 0x50
struct cWheelTrack {
	cWheelTrack(); // 0x479e80

	void Close();
	int CalculateDirections(const Vector& p_pos, const Vector& p_dir, Vector& p_side, Vector& p_delta);
	void Open(float p_width, const Vector* p_pos, int p_unused, const sSkidColor* p_color, cEffectSkidmarks* p_skid);
	int GenerateStrip(sSkidQuad& p_quad, const Vector& p_pos, const Vector& p_dir, const cBGRA& p_color, cEffectSkidmarks* p_skid);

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

// Assigning through an int parameter loads the whole dword before the word store.
inline void FUN_inline_SetStageTex(cTextureBlend* p_stage, int p_tex)
{
	p_stage->m_textureIndex = (short) p_tex;
}

// Kind of trail (PS2 eTrailType): picks the textures and the ribbon shape.
enum eTrailType {
	tTyreSkidmarks = 0,
	tCorkScrewTrail = 1,
	tIceCracks = 2
};

// VTABLE: LEGORACERS2 0x533100
class cEffectSkidmarks : public cEffectRenderer {
public:
	cEffectSkidmarks(eTrailType p_type, int p_maxQuads, int p_capacity); // 0x47a2d0

	void Initialise();        // 0x47a3f0 initialise
	int Update();         // VTable0x04: 0x47a8d0 update: counts frames
	void Render();        // VTable0x08: 0x47a8e0 draw
	void RenderDirectly(void* p_a); // 0x47a920 draw (cork)
	void Shutdown();        // 0x47a6d0 shut down

	void Reset(); // after the effects manager's init (not decompiled)

	int GetNewQuadIndex();
	int StartSkidmark(float p_life, const Vector& p_pos, const Vector& p_dir, const cBGRA& p_colour);
	int FUN_0047a810();
	void AddSkidmark(int p_index, const Vector& p_pos, const Vector& p_dir, const cBGRA& p_color);
	void CloseSkidmark(int& p_index);
	float GetTextureAspectRatio();
	int IsInitialised() const;

	cWheelTrack* WheelTracks; // 0x04
	int m_used;           // 0x08
	int m_counter;        // 0x0c
	int m_maxQuads;       // 0x10
	int m_capacity;       // 0x14
	int m_mask;           // 0x18
	cRenderGroup* m_mesh; // 0x1c (PS2 pRenderGroup)
	int m_tex;            // 0x20
	int m_tex1;           // 0x24
	int m_tex2;           // 0x28
	eTrailType m_type;    // 0x2c
	int m_flags;          // 0x30
	void ResetQuad(int p_index, const Vector& p_pos); // PS2, unreferenced (no PC code) (hdr28)
public: // PS2-DECL block: PS2 method names; return types unknown (void placeholder), all UNSURE-SIG
	void GetRealNumQuads() const; // PS2-DECL: cEffectSkidmarks::GetRealNumQuads() const
};

int FUN_0047a2b0(int p_n);

#endif // SKIDMARK_H

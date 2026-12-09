#ifndef MODEL_H
#define MODEL_H

// Models (.MD2 files, magic "MDL2") and the model cache. One compilation unit, 0x4a7230 - 0x4a9840:
// model.cpp holds the head (0x4a7230 - 0x4a8140, model unit worker) and the tail from 0x4a8e70
// (model resources worker); the gap 0x4a8140 - 0x4a8e70 is not decompiled yet.

#include "file.h"
#include "objectlist.h"
#include "stubs.h"
#include "rendergroupcache.h" // cRenderer's caches
#include "camera.h"
#include "unk679e34.h" // FUN_004b9890 frees the collision data

class cModel;
struct cRenderGroup;
struct sRenderGroupEntry;
struct sSimpleList;
struct sUnk0x08;
struct sUnk0x48Tail;

// Copy with rep movsd / rep movsb (inline assembly in the original).
inline void FUN_inline_Memcpy(void* p_dst, const void* p_src, int p_size)
{
	__asm {
		mov edx, p_size
		mov edi, p_dst
		mov ecx, edx
		mov esi, p_src
		shr ecx, 2
		jecxz copy_bytes
		rep movsd
	copy_bytes:
		mov ecx, edx
		and ecx, 3
		je copy_done
		rep movsb
	copy_done:
	}
}

// Vertex / index buffers of a mesh (renderer objects). Slot 0 is called on both when a mesh is
// destroyed (release?).
// Vertex buffer as used by cRenderGroup (renderer object, only reached through its vtable).
class cVertexBufferView {
public:
	virtual void VTable0x00() = 0;
	virtual int VTable0x04(int p_start, int p_count, int p_flags, int p_unk) = 0; // lock
	virtual void VTable0x08(int p_flag) = 0;                                     // unlock
	virtual void VTable0x0c(cVertexBufferView* p_other, int p_unk) = 0;         // copy from
	virtual void VTable0x10(void* p_header, int p_flag) = 0; // fill from the model file's vertex header (sModelVertexHeader, model.cpp)
	virtual void VTable0x14() = 0;
	virtual void VTable0x18(int p_unk) = 0;
	virtual void VTable0x1c(int p_flag) = 0;
	virtual void VTable0x20() = 0;
	virtual void VTable0x24() = 0;
	virtual int VTable0x28() = 0;
	virtual int VTable0x2c() = 0; // vertex size
	virtual int VTable0x30() = 0; // vertex count
	virtual int VTable0x34() = 0; // format flags
	virtual char* VTable0x38(int p_index) = 0; // data pointer; the vertex data is VTable0x38(0) + VTable0x3c()
	virtual int VTable0x3c() = 0;
	virtual int VTable0x40() = 0; // offset of the normals
	virtual int VTable0x44() = 0; // offset of the colours
	virtual int VTable0x48() = 0; // offset of the texture coordinates
	virtual void VTable0x4c(int p_index) = 0; // seek
	virtual void VTable0x50() = 0;           // next vertex
	virtual float* VTable0x54(int p_index) = 0; // position of a vertex
	virtual Vector* VTable0x58() = 0; // current vertex position
	virtual void VTable0x5c() = 0;
	virtual Vector* VTable0x60() = 0; // current vertex normal
	virtual void VTable0x64() = 0;
	virtual void VTable0x68() = 0;
	virtual void VTable0x6c() = 0;
	virtual float* VTable0x70(int p_set) = 0; // texture coordinates of the current vertex
	virtual void VTable0x74(int p_index, const Vector* p_pos) = 0;
	virtual void VTable0x78(const Vector* p_pos) = 0;    // set the position of the current vertex
	virtual void VTable0x7c(int p_index, const Vector* p_normal) = 0;
	virtual void VTable0x80(const Vector* p_normal) = 0; // set the normal of the current vertex
	virtual void VTable0x84() = 0;
	virtual void VTable0x88(const unsigned char* p_colour) = 0; // set the colour (4 bytes) of the current vertex
	virtual void VTable0x8c(int p_index, int p_set, const float* p_uv) = 0;
	virtual void VTable0x90(int p_set, const float* p_uv) = 0; // set the texture coordinates of the current vertex

	int m_unk0x04; // 0x04
};

// Index buffer as used by cRenderGroup.
class cIndexBufferView {
public:
	virtual void VTable0x00() = 0;
	virtual int VTable0x04(int p_start, int p_count, int p_flags) = 0; // lock
	virtual void VTable0x08(int p_a, int p_b) = 0;                    // unlock
	virtual void VTable0x0c() = 0;
	virtual void VTable0x10(int p_flag) = 0;

	void AddIndicesFromFile(cFile* p_file, int p_count); // read p_count indices from the file
	// Appends p_count indices at the write cursor (inline; the copying sibling of AddIndicesFromFile).
	void FUN_inline_AddIndices(const short* p_src, int p_count)
	{
		FUN_inline_Memcpy(m_unk0x14, p_src, p_count * 2);
		m_unk0x14 += p_count;
	}

	int m_unk0x04;          // 0x04
	int m_unk0x08;          // 0x08
	int m_unk0x0c;          // 0x0c
	short* m_unk0x10;       // 0x10 first index
	short* m_unk0x14;       // 0x14 end of the indices / write position
};


// Material returned by the renderer's GetMaterial. The name is a guess.
struct sUnk0x4c06d0;
typedef void (*tMaterialCallback)(sUnk0x4c06d0* p_material, int p_mode);
struct cTGABitmap; // image.h

// Four colour bytes (passed by value inside sMaterialParams).
struct sMaterialColour {
	unsigned char m_r;
	unsigned char m_g;
	unsigned char m_b;
	unsigned char m_a;
};

// Compact material description, passed by value (0x1c bytes) to sMaterialInfo::Convert
// (call sites 0x4be050, 0x4ec2c0, 0x4f82c0, 0x4a8140).
// SIZE 0x1c
struct sMaterialParams {
	// Clears the blend flag (the model loader's record before reading it, 0x4c81e0; cTerrain2's material among its
	// member initialisers).
	sMaterialParams() { m_blend = 0; }

	int m_blend;                // 0x00
	sMaterialColour m_diffuse;  // 0x04
	sMaterialColour m_ambient;  // 0x08
	sMaterialColour m_specular; // 0x0c
	float m_emissive;           // 0x10 scale of the ambient colour
	float m_power;              // 0x14
	float m_opacity;            // 0x18
};

// Colour value (D3DCOLORVALUE layout), copied as one block.
struct sMaterialColourValue {
	sMaterialColourValue() {}
	sMaterialColourValue(float p_r, float p_g, float p_b, float p_a) : m_r(p_r), m_g(p_g), m_b(p_b), m_a(p_a) {}
	// Scales all four components (inlined; a colour local reused across two scalings keeps the
	// original's operand order, 0x491040 / 0x48f850).
	void operator*=(float p_s)
	{
		m_r *= p_s;
		m_g *= p_s;
		m_b *= p_s;
		m_a *= p_s;
	}

	float m_r;
	float m_g;
	float m_b;
	float m_a;
};

// Material description handed to the renderer's LoadMaterial (create a material): a
// D3DMATERIAL8 (0x44 bytes) followed by the opacity, the blend flag, a name and a callback. The
// callers build it on the stack (0x58 bytes); the inline constructor clears the three fields
// 0x4be050 clears.
// SIZE 0x58
struct sMaterialInfo {
	sMaterialInfo()
	{
		m_unk0x48 = 0;
		m_unk0x54 = 0;
		m_unk0x4c = 0;
	}

	void FUN_004c04e0(char* p_name);
	void Convert(sMaterialParams p_params);
	sMaterialInfo* FUN_004be320(); // clear the blend flag, callback and name (the constructor's stores, out of line)
	// Address of the first dword of the D3DMATERIAL8 part that differs from p_other, or 0 (inline; 0x4c05e0).
	int* FindDifference(sMaterialInfo* p_other)
	{
		int* a = (int*) this;
		int* b = (int*) p_other;
		int* end = (int*) &m_unk0x4c;
		while (a != end) {
			if (*a != *b) {
				return a;
			}
			a++;
			b++;
		}
		return 0;
	}

	sMaterialColourValue m_diffuse;  // 0x00
	sMaterialColourValue m_ambient;  // 0x10
	sMaterialColourValue m_specular; // 0x20
	sMaterialColourValue m_emissive; // 0x30
	float m_power;                   // 0x40
	float m_unk0x44;                 // 0x44 opacity
	int m_unk0x48;                   // 0x48 nonzero = blended
	char m_unk0x4c;                  // 0x4c name (8 bytes); nonzero = in the list at 0xa0
	char m_unk0x4d[7];
	tMaterialCallback m_unk0x54;     // 0x54 callback
};

// A material slot of the renderer (0x7d of them at cRenderer::m_unk0x88).
// SIZE 0x5c
struct sUnk0x4c06d0 : public sMaterialInfo {
	void FUN_004fb7f0(void* p_out); // copies the material into a D3DMATERIAL8
	void FUN_004c0510(sMaterialInfo* p_desc, unsigned char p_shared);
	int FUN_004c05e0(sMaterialInfo* p_desc);
	int FUN_004c0670(tMaterialCallback p_callback);
	int FUN_004c06a0(tMaterialCallback p_callback);

	char m_unk0x58;  // 0x58 in use
	char m_unk0x59;  // 0x59 shared (may be returned for an identical description)
	short m_unk0x5a; // 0x5a reference count
};

// Entry of the renderer's list at 0xa8 (12 bytes): a callback and the material name it is bound to.
struct sMaterialHook {
	tMaterialCallback m_callback; // 0x00
	char m_name[8];               // 0x04
};

// Texture object listed by the renderer: the base of the renderer's 800 texture slots (cTexture in
// display.h, vtable 0x5358e4) and of the 0x20 animated sequences
// (cMultiFrameTexture, vtable 0x536394). Its own vtable (stored by 0x4be2f0) has defaults in slots 5 and 6
// (0x403930 `ret 4`, 0x403910 `return 0`); here they are still pure.
// VTABLE: LEGORACERS2 0x53570c
class cTextureObject {
public:
	cTextureObject() {}
	// Inline: expanded in the display's constructor, called where the renderer creates its sequences.
	// p_flags is an int: only its low byte is read (`mov cl,[esp+4]; and ecx,0xf`), computed in 32 bits.
	// FUNCTION: LEGORACERS2 0x4be2f0
	cTextureObject(int p_flags) { m_unk0x06 = (p_flags & 0xf) << 2 | (m_unk0x06 & 0xc000); }

	virtual int VTable0x00(char* p_name) = 0;        // init (0x49a640 / 0x4c0070)
	virtual int VTable0x04() = 0;                    // load (0x4bfd70 / 0x4c00c0)
	virtual void VTable0x08() = 0;                   // per-frame update (- / 0x4c03c0)
	virtual void VTable0x0c() = 0;                   // release (0x4c0050 / 0x4c0450)
	virtual int VTable0x10() = 0;                    // animated (0 / 1)
	virtual void VTable0x14(unsigned int p_pos) = 0; // set the position (- / 0x4c04a0)
	virtual int VTable0x18() = 0;                    // returns 0

	short m_id; // 0x04
	union {
		unsigned char m_flags;    // 0x06 bit 1: needs a call on VTable0x04 when the flag is cleared
		unsigned short m_unk0x06; // 0x06 bit 0 in use, bit 1 load pending, bits 6-13 name hash
	};
	char m_name[0x80]; // 0x08
};

// Entry of the renderer's texture list (0x8c), 8 bytes.
struct sModelTextureEntry {
	cTextureObject* m_object; // 0x00
	short m_refs;             // 0x04
	unsigned short m_flags;   // 0x06
};

// Texture map type (PS2 eMapType): the effect a texture plays in a material; cTexture keeps it at +0x8c.
enum eMapType {
	tMapTypeUnknown = -1,
	tMapTypeBase = 0,
	tMapTypeSpecular = 1,
	tMapTypeGloss = 2,
	tMapTypeBump = 3,
	tMapTypeAdd = 4,
	tMapTypeModulate = 5,
	tMapTypeAlphaMorph = 6,
	tMapTypeMorph = 7,
	tMapTypeSubtract = 8,
	tMapTypeReflect = 9
};

class cBGRA; // bgra.h

// Types of the renderer interface (declared in display.h, d3dbuffer.h, texture.h, terrain2.h).
struct sColour3;
struct sColour4;
struct sDrawCall;
struct sMaterialDesc;
struct sViewport; // camera.h
struct sTextureSource;
class cTexture;
struct sOverlaySpriteDesc;
struct sTexSet;
struct sTextureRef;
struct sDisplayStats;
struct sPrimitive;
struct sRenderItem;
class cVertexBuffer;
struct sVertexBufferInfo;
class cTerrain2;
class sD3DIndexBuffer;
class cTextureObject;

// The renderer (PS2 cRenderer, Renderer.cpp; gpRenderer). The PC implementation cDisplay (display.h)
// derives from it, as cPS2Renderer does on the PS2. Its vtable is _purecall except the inline defaults;
// its implicit constructor (expanded in cDisplay's) constructs the three render group caches.
// VTABLE: LEGORACERS2 0x535728
// SIZE 0x4fc
class cRenderer {
public:
	// The renderer singleton (gpRenderer). PS2 has no getter (it reads gpRenderer directly); the PC effect,
	// camera, overlay and model code reached it through an inline accessor (rep4/rep5: the inline sites the
	// original needs), named like the PS2 singletons cTriggerManager/cCinematicDirector/cActorFactory::Instance().
	static cRenderer* Instance() { return gpRenderer; }

	// Builds the mesh of a shadow-blob sphere (0x4be8d0, rendergroupcache.cpp). A plain (thiscall) member:
	// both callers load gpRenderer into ecx before the call, the body never reads this (PS2 cRenderer::MakeSphere).
	void MakeSphere(cRenderGroup** p_out, int p_material, int p_texture, unsigned int p_count, float p_radius, float p_vscale);

	virtual int Init() = 0; // 0x000
	virtual void Shutdown() = 0; // 0x004
	virtual int VTable0x08(int p_mode) = 0; // 0x008
	virtual int VTable0x0c() = 0; // 0x00c
	virtual void VTable0x10() = 0; // 0x010
	virtual void VTable0x14() {} // 0x014
	virtual void VTable0x18() {} // 0x018
	virtual void VTable0x1c(sColour4) = 0; // 0x01c
	virtual int VTable0x20(int p_flags) = 0; // 0x020
	virtual int VTable0x24() = 0; // 0x024
	virtual void VTable0x28(float, float, float, float, float, int) = 0; // 0x028
	virtual void VTable0x2c(const Quaternion* p_rot, const Vector* p_pos) = 0; // 0x02c
	virtual void VTable0x30(const Matrix*, const Vector*) = 0; // 0x030
	virtual void VTable0x34() = 0; // 0x034
	virtual void VTable0x38(const Matrix*, const Vector*) = 0; // 0x038
	virtual void VTable0x3c(const Vector* p_pos, float p_range, int p_computeDir, unsigned int* p_state) = 0; // 0x03c
	virtual void* VTable0x40() = 0; // 0x040
	virtual cVertexBuffer* VTable0x44(int p_flags, int p_count, int p_texCount, int p_dynamic) = 0; // 0x044
	virtual void VTable0x48(sVertexBufferInfo* p_info) = 0; // 0x048
	virtual void VTable0x4c(sDrawCall* p_call) = 0; // 0x04c
	virtual void VTable0x50(sDrawCall* p_call) = 0; // 0x050
	virtual int VTable0x54(const float* p_in, float* p_out) = 0; // 0x054
	virtual float VTable0x58(float p_a, float p_b) = 0; // 0x058
	virtual void VTable0x5c(const float* p_in, float* p_out) = 0; // 0x05c
	virtual float VTable0x60(const Vector* p_pos, float* p_out) = 0; // 0x060
	virtual float VTable0x64(const float* p_in, float* p_out) = 0; // 0x064
	virtual void VTable0x68() = 0; // 0x068
	virtual int VTable0x6c(int p_value) = 0; // 0x06c
	virtual int VTable0x70(int p_value) = 0; // 0x070
	virtual int VTable0x74(int p_value) = 0; // 0x074
	virtual int VTable0x78(int) = 0; // 0x078
	virtual int GetUnk0x24570() { return 0; } // 0x07c
	virtual void VTable0x80(sMaterialDesc* p_desc) = 0; // 0x080
	virtual void VTable0x84(sDrawCall* p_call) = 0; // 0x084
	virtual void VTable0x88(int) = 0; // 0x088
	virtual void VTable0x8c(int) = 0; // 0x08c
	virtual void VTable0x90(unsigned int) = 0; // 0x090
	virtual void VTable0x94(int, unsigned int, int) = 0; // 0x094
	virtual void VTable0x98(int) = 0; // 0x098
	virtual void VTable0x9c(unsigned int) = 0; // 0x09c
	virtual void VTable0xa0() = 0; // 0x0a0
	virtual void VTable0xa4(int) = 0; // 0x0a4
	virtual int VTable0xa8() = 0; // 0x0a8
	virtual int VTable0xac(float p_x, float p_y, int* p_visible); // 0x0ac: 0x4abdd0 screen point visibility (returns 0; cDisplay keeps it)
	virtual int VTable0xb0(sViewport p_viewport) = 0; // 0x0b0 create a viewport, returns its handle
	virtual void VTable0xb4(int p_handle, sViewport p_viewport) = 0; // 0x0b4 move a viewport
	virtual void VTable0xb8(int) = 0; // 0x0b8
	virtual void VTable0xbc(int) = 0; // 0x0bc
	virtual void VTable0xc0(sColour4 p_colour) = 0; // 0x0c0
	virtual void VTable0xc4() = 0; // 0x0c4
	virtual void VTable0xc8(int) = 0; // 0x0c8
	virtual void VTable0xcc(int) = 0; // 0x0cc
	virtual void VTable0xd0() = 0; // 0x0d0
	virtual int VTable0xd4(int p_mode, int p_id, unsigned int p_width, unsigned int p_height, unsigned int p_levels, int* p_out, unsigned int p_flag) = 0; // 0x0d4
	virtual int VTable0xd8(const char* p_name, const char* p_ext, cTGABitmap* p_image) = 0; // 0x0d8
	virtual int VTable0xdc(const char* p_name, cTGABitmap* p_image) = 0; // 0x0dc
	virtual int VTable0xe0(int p_id, sTextureSource* p_source, int p_type, char* p_name) = 0; // 0x0e0
	virtual void VTable0xe4(int p_index) = 0; // 0x0e4
	virtual int VTable0xe8() = 0; // 0x0e8
	virtual int VTable0xec(int p_id, sTextureSource* p_source, char* p_name, int p_mode) = 0; // 0x0ec
	virtual void VTable0xf0(cTexture*) = 0; // 0x0f0
	virtual void VTable0xf4(sOverlaySpriteDesc* p_sprite, sTexSet* p_tex) = 0; // 0x0f4
	virtual void VTable0xf8(cTerrain2* p_terrain) = 0; // 0x0f8
	virtual void VTable0xfc(cTerrain2* p_terrain, float* p_out, const float* p_points, int p_count, sDrawCall* p_call, int p_mode) = 0; // 0x0fc
	virtual sD3DIndexBuffer* VTable0x100(int p_primType, int p_count) = 0; // 0x100
	virtual void VTable0x104(int) = 0; // 0x104
	virtual void VTable0x108(sColour3 p_colour) = 0; // 0x108
	virtual void VTable0x10c(int, int) = 0; // 0x10c
	virtual unsigned int VTable0x110(unsigned char p_flags) = 0; // 0x110
	virtual cTexture* GetTexture(int p_index) = 0; // 0x114
	virtual cTextureObject* VTable0x118(char* p_name, int p_load) = 0; // 0x118
	virtual void VTable0x11c(int p_index, int p_value) = 0; // 0x11c
	virtual int VTable0x120(sTextureRef*, int) = 0; // 0x120
	virtual void VTable0x124(int p_mode) = 0; // 0x124
	virtual float GetUnk0xc7a2c() = 0; // 0x128
	virtual void SetUnk0xc7a2c(float p_value) = 0; // 0x12c
	virtual void VTable0x130(sDisplayStats* p_out) = 0; // 0x130
	virtual unsigned int GetMaxTextureSize() = 0; // 0x134
	virtual void VTable0x138(const void*, int) = 0; // 0x138
	virtual void VTable0x13c(const void*, int) = 0; // 0x13c
	virtual void VTable0x140(sPrimitive* p_prim) = 0; // 0x140
	virtual void VTable0x144(int, int, float, float) = 0; // 0x144
	virtual void VTable0x148(sRenderItem*) = 0; // 0x148
	virtual void VTable0x14c(sRenderItem*) = 0; // 0x14c
	virtual void VTable0x150(int) = 0; // 0x150
	virtual void VTable0x154() = 0; // 0x154
	virtual int GetUnk0xc7eec() = 0; // 0x158
	virtual int VTable0x15c(cFile* p_file, cModel* p_model, int p_tag, int p_size, int p_unique, int p_unk) = 0; // 0x15c load a model chunk (P2G0) in the renderer's format
	virtual void VTable0x160(cModel* p_model) = 0; // 0x160 forget a model that is being destroyed
	virtual int VTable0x164(int, int, int) = 0; // 0x164
	virtual void VTable0x168(int, const Matrix*, const Vector*) = 0; // 0x168
	virtual unsigned int GetModeCount() = 0; // 0x16c
	virtual void GetMode(unsigned int p_mode, int* p_width, int* p_height, int* p_bpp, int* p_refresh) = 0; // 0x170
	virtual int SetMode(int p_width, int p_height, int p_bpp, int p_refresh) = 0; // 0x174
	virtual int VTable0x178() { return 0; } // 0x178
	virtual void SetUnk0x80c(int) {} // 0x17c
	virtual void SetUnk0x810(int) {} // 0x180
	virtual int GetUnk0x7ec() { return 1; } // 0x184
	virtual void VTable0x188(int) {} // 0x188
	virtual int VTable0x18c() { return 0; } // 0x18c
	virtual int VTable0x190() { return 0; } // 0x190
	virtual int VTable0x194() { return 0; } // 0x194
	virtual int IsHardwareTnL() { return 0; } // 0x198

	float FUN_inline_Size(float p_dist, float p_radius) { return VTable0x58(p_radius, p_dist); }

	int FUN_004bdf00(const Vector* p_pos); // PS2 GetZOrder(const Vector*)
	void RenderLink(sRenderGroupEntry& p_entry); // draw one render group entry
	int InitialiseGeneric();
	void FUN_004be330();
	void AddTerrainToShadowList(cObject* p_object);
	void InitialiseProjectedShadows();
	void ShutdownProjectedShadows();
	void RenderShadowTexture(cRenderObject* p_inst); // draw the projected shadow of an instance (shadow unit)
	int FUN_004bdf30(float p_dist);
	sUnk0x4c06d0* GetMaterial(int p_id);
	cTextureObject* CreateTGATexture(const char* p_name, eMapType p_type, int p_index, int p_mode, int p_flags, int p_load);
	int FUN_004be050(sMaterialParams* p_params, int p_shared); // create a material from sMaterialParams
	int LoadMaterial(sMaterialInfo* p_desc, int p_shared);      // create a material; returns its id
	cTextureObject* CreateMultiFrameTexture(char* p_name, int p_load);     // find or create an .IFL sequence
	int LoadTexture(const char* p_name, int p_a, int p_b, int p_c, int p_d); // load a texture
	void SetDefaultEnvironmentMap(struct cModelResources* p_resources, int p_value); // find the six sky box faces
	sUnk0x4c06d0* FUN_004c06f0(char* p_name);
	cBGRA FUN_004be460(int p_hue, int p_saturation, int p_value); // ConvertHSVToBGR (PS2): hue (0..359) to a colour, by value
	void RegisterMaterialAnimator(char* p_name, tMaterialCallback p_callback);
	void FUN_004c1150(tMaterialCallback p_callback);
	void UnloadTexture(int p_id, int p_flag);
	sModelTextureEntry* GetTextureBind(int p_id, unsigned int p_flags);
	sModelTextureEntry* FUN_004c0b30(cTextureObject* p_object);
	int GetTextureIndex(cTextureObject* p_object, short p_flags);
	void FUN_004c0ec0(int p_id);
	void UnloadMaterial(int p_id);
	void RemoveTerrainFromShadowList(cObject* p_object);
	int LoadMaterial(void* p_desc, int p_a) { return LoadMaterial((sMaterialInfo*) p_desc, p_a); } // game callers
	void SetDelayedTextureLoading(int p_flag);
	void FUN_004c0910(); // texture.cpp
	void SetOptions(int p_level, int p_quality, int p_compression); // 0x4bec30 (rendergroupcache.cpp): detail / quality / compression levels

	cRenderGroupCacheA m_cacheA;     // 0x04 PS2 SortedCache
	cRenderGroupCacheB m_cacheB;     // 0x2c PS2 GroupedCache
	cRenderGroupCacheC m_cacheC;     // 0x54 PS2 ShadowCache
	cRenderGroupCache* m_caches[3];  // 0x7c PS2 pCaches: the caches above (flushed in the order 1, 2, 0)
	sUnk0x4c06d0* m_unk0x88;    // 0x88 materials, 0x5c each
	sModelTextureEntry* m_unk0x8c;   // 0x8c texture list
	int m_unk0x90;              // 0x90 count
	int m_unk0x94;              // 0x94 the 0x20 cMultiFrameTexture (texture.h), 0x194 bytes each
	sModelTextureEntry** m_unk0x98;  // 0x98 entries whose object has VTable0x10 nonzero
	int m_unk0x9c;              // 0x9c count
	sUnk0x4c06d0** m_unk0xa0;   // 0xa0
	int m_unk0xa4;              // 0xa4 count
	sMaterialHook* m_unk0xa8;   // 0xa8
	int m_unk0xac;              // 0xac count
	int m_unk0xb0;              // 0xb0 1: defer loading textures
	cTextureObject* m_unk0xb4[0x100]; // 0xb4 last texture created per name hash
	cRenderGroup* ShadowMaterialIndex;     // 0x4b4 shadow quad mesh
	int m_unk0x4b8;             // 0x4b8 its material
	int m_unk0x4bc;             // 0x4bc its texture
	int m_unk0x4c0;             // 0x4c0 reference count
	sSimpleList* m_unk0x4c4;    // 0x4c4 list of objects
	int m_unk0x4c8;             // 0x4c8 current draw mode
	cRenderObject* m_unk0x4cc;       // 0x4cc instance being drawn
	int m_unk0x4d0;             // 0x4d0 detail level
	int m_unk0x4d4;             // 0x4d4
	int m_unk0x4d8;             // 0x4d8
	int m_unk0x4dc;             // 0x4dc 1: sky box faces found
	int m_unk0x4e0[6];          // 0x4e0 sky box face texture ids
	int m_unk0x4f8;             // 0x4f8
};


inline float FUN_inline_Abs(float p_value)
{
	*(int*) &p_value &= 0x7fffffff;
	return p_value;
}

// sCameraFrustum and the camera at gpCurrentCamera: camera.h.

// Texture part of sUnk0x08 (copied as one dword). The name is a guess.
// SIZE 0x04
struct sUnk0x04 {
	short m_unk0x00;         // 0x00 texture
	unsigned char m_unk0x02; // 0x02
	unsigned char m_unk0x03; // 0x03
};

// 8 bytes; render state of a mesh layer. The name is a guess. Copies are member-wise (int, then
// the 4-byte sUnk0x04), so it has a user-defined operator=.
// SIZE 0x08
struct sUnk0x08 {
	// FUNCTION: LEGORACERS2 0x43b860
	sUnk0x08() : m_unk0x00(-1)
	{
		m_unk0x04.m_unk0x00 = -1;
		m_unk0x04.m_unk0x02 = 0xf;
		m_unk0x04.m_unk0x03 = 3;
	}

	// Sets all four fields. An inline member in the original: called where the nested inline share runs out
	// (0x4b5fd0 is its out-of-line copy, emitted in the cAITrack unit: cAIQuad::MakeModel calls it), expanded
	// elsewhere.
	// FUNCTION: LEGORACERS2 0x4b5fd0
	void FUN_004b5fd0(int p_id, short p_texture, unsigned char p_a, unsigned char p_b)
	{
		m_unk0x00 = p_id;
		m_unk0x04.m_unk0x00 = p_texture;
		m_unk0x04.m_unk0x02 = p_a;
		m_unk0x04.m_unk0x03 = p_b;
	}

	sUnk0x08& operator=(const sUnk0x08& p_other)
	{
		m_unk0x00 = p_other.m_unk0x00;
		m_unk0x04 = p_other.m_unk0x04;
		return *this;
	}

	int m_unk0x00;      // 0x00 layer id (bit index in sModelMeshLayers::m_mask)
	sUnk0x04 m_unk0x04; // 0x04
};

// The layer part of a mesh (0x14 - 0x3c of cRenderGroup). The name is a guess.
// SIZE 0x28
struct sModelMeshLayers {
	// An inline constructor; 0x479490 is its out-of-line copy (called where the nested inline share runs out).
	// FUNCTION: LEGORACERS2 0x479490
	sModelMeshLayers() : m_mask(0), m_count(0), m_unk0x06(0), m_unk0x07(1) {}

	void FUN_inline_Add(const sUnk0x08& p_layer)
	{
		if (m_count < 4) {
			m_layers[m_count++] = p_layer;
			m_mask |= 1 << p_layer.m_unk0x00;
		}
	}

	// Starts a new layer list (the original writes these three fields through a pointer to the layer block).
	void FUN_inline_Reset(unsigned char p_unk)
	{
		m_mask = 0;
		m_count = 0;
		m_unk0x07 = p_unk;
	}

	// Appends a layer (the texture is narrowed by the layer setter).
	void FUN_inline_AddLayer(int p_id, int p_texture, unsigned char p_a, unsigned char p_b)
	{
		if (m_count < 4) {
			m_layers[m_count++].FUN_004b5fd0(p_id, p_texture, p_a, p_b);
			m_mask |= 1 << p_id;
		}
	}

	unsigned int m_mask;     // 0x00
	short m_count;           // 0x04 number of used m_layers entries
	unsigned char m_unk0x06; // 0x06
	unsigned char m_unk0x07; // 0x07
	sUnk0x08 m_layers[4];    // 0x08
};

// The flag word of a mesh (low byte: flags, bit 8: hidden while the model's centre is outside the frustum). It
// clears itself: the original orders this store against the mesh constructor's other stores, which is what a
// member object's constructor gives (vc6_scheduling.md 7.5).
struct sModelMeshFlags {
	sModelMeshFlags() : m_word(0) {}

	short m_word;
};
// The flag word bit by bit: per-draw render-state overrides (PS2 DWARF sRenderEffects, the type of PS2
// cRenderGroup::Effects: 2-byte bitfield struct, same bit order). sModelMeshFlags above is the same word.
// SIZE 0x2
struct sRenderEffects {
	unsigned short m_zBiased : 1;       // bit 0
	unsigned short m_wireframe : 1;     // bit 1
	unsigned short m_noPolygons : 1;    // bit 2
	unsigned short m_noZTesting : 1;    // bit 3 (the hud sets / clears it for its arrow meshes)
	unsigned short m_noZWriting : 1;    // bit 4
	unsigned short m_noCulling : 1;     // bit 5
	unsigned short m_noLighting : 1;    // bit 6
	unsigned short m_minimalSetup : 1;  // bit 7
	unsigned short m_noClipping : 1;    // bit 8 (rendergroupcache: set when the object needs no clipping)
	unsigned short m_vertexColour : 1;  // bit 9
	unsigned short m_spare : 6;
};

// Primitive type of an index buffer (PS2 DWARF ePrimitiveType).
enum ePrimitiveType {
	tTriangleListPrimitive = 0,
	tTriangleStripPrimitive = 1,
	tTriangleFanPrimitive = 2,
	tLineListPrimitive = 3,
	tLineStripPrimitive = 4,
	tPointListPrimitive = 5,
	tPlatformSpecificPrimitive = 6
};

// SIZE 0x3c
struct cRenderGroup {
#ifdef LR2_MODEL_UNIT
	cRenderGroup();
#else
	// match-only: the original inlines this constructor in every unit except model.cpp (see model.cpp)
	cRenderGroup() : m_unk0x00(0), m_unk0x02(0), m_unk0x04(0), m_unk0x08(0), m_unk0x0c(0), m_unk0x10(0) {}
#endif
	~cRenderGroup();
	cRenderGroup& CopyWithOffset(const cRenderGroup& p_other, const Vector& p_offset);
	cRenderGroup& operator=(const cRenderGroup& p_other);

	sUnk0x08* FUN_inline_FindLayer(int p_id)
	{
		for (short i = 0; i < m_layers.m_count; i++) {
			if (m_layers.m_layers[i].m_unk0x00 == p_id) {
				return &m_layers.m_layers[i];
			}
		}

		return 0;
	}

	// Field accessors (the original reloads the mesh pointer for every field and narrows the int arguments at
	// the store).
	void FUN_inline_SetVertices(cVertexBufferView* p_vertices) { m_unk0x0c = p_vertices; }
	void FUN_inline_SetIndices(cIndexBufferView* p_indices) { m_unk0x10 = p_indices; }
	cVertexBufferView* FUN_inline_GetVertices() { return m_unk0x0c; }
	cIndexBufferView* FUN_inline_GetIndices() { return m_unk0x10; }
	void FUN_inline_SetNumPrims(int p_count) { m_unk0x00 = (short) p_count; }
	void FUN_inline_SetNumVertices(int p_count) { m_unk0x02 = (short) p_count; }
	void FUN_inline_SetMaterial(int p_material) { m_unk0x04 = (short) p_material; }
	int FUN_inline_GetMaterial() { return m_unk0x04; }
	int FUN_inline_GetNumPrims() { return m_unk0x00; }                     // aitrack.cpp, spline.cpp
	sModelMeshLayers* FUN_inline_GetLayers() { return &m_layers; }         // pickupmanager.cpp
	void FUN_inline_SetFlag(int p_flag) { m_flags.m_word |= p_flag; }
	unsigned short FUN_inline_GetNumVertices() const { return m_unk0x02; }
	// Number of indices that draw m_unk0x00 primitives of the given type (PS2 cRenderGroup::GetNumIndices,
	// Rendering.cpp; no default: platform-specific primitives are not counted).
	int GetNumIndices(ePrimitiveType p_type)
	{
		int count;
		switch (p_type) {
		case tTriangleListPrimitive:
			count = m_unk0x00 * 3;
			break;
		case tTriangleStripPrimitive:
		case tTriangleFanPrimitive:
			count = m_unk0x00 + 2;
			break;
		case tLineListPrimitive:
			count = m_unk0x00 << 1;
			break;
		case tLineStripPrimitive:
			count = m_unk0x00 + 1;
			break;
		case tPointListPrimitive:
			count = m_unk0x00;
			break;
		}
		return count;
	}

	unsigned short m_unk0x00;      // 0x00 PS2 NumFaces
	unsigned short m_unk0x02;      // 0x02 PS2 NumVertices
	short m_unk0x04;               // 0x04 material
	sModelMeshFlags m_flags;       // 0x06
	void* m_unk0x08;               // 0x08
	cVertexBufferView* m_unk0x0c;  // 0x0c
	cIndexBufferView* m_unk0x10;   // 0x10
	sModelMeshLayers m_layers;     // 0x14
};

// SIZE 0x14
struct sModelGroup {
	sModelGroup();
	void Delete();

	int m_unk0x00;        // 0x00
	int m_unk0x04;        // 0x04
	int m_numMeshes;      // 0x08
	Vector* m_unk0x0c;     // 0x0c per-mesh offsets
	cRenderGroup* m_meshes; // 0x10
};

// Bounding box: the 8 corners, their centre and radius. The name is a guess.
// SIZE 0x74
struct sModelBounds {
	sModelBounds() : m_unk0x60(1), m_radius(0) {}
	// No PS2 symbol (a one-line getter is inlined everywhere); the radius is copied box to box through the FPU.
	float GetRadius() const { return m_radius; }
	inline void FUN_inline_Set(const Vector& p_min, const Vector& p_max, const Matrix& p_matrix, const Vector& p_translation); // model.cpp
	// FUNCTION: LEGORACERS2 0x4a8ed0
	void CalculateCircular()
	{
		m_unk0x60 = 1;

		Vector min;
		Vector max;
		min.m_x = 2147483648.0f;
		min.m_y = 2147483648.0f;
		min.m_z = 2147483648.0f;
		max.m_x = -2147483648.0f;
		max.m_y = -2147483648.0f;
		max.m_z = -2147483648.0f;

		for (int i = 0; i < 8; i++) {
			if (min.m_x > m_corners[i].m_x) {
				min.m_x = m_corners[i].m_x;
			}
			if (min.m_y > m_corners[i].m_y) {
				min.m_y = m_corners[i].m_y;
			}
			if (min.m_z > m_corners[i].m_z) {
				min.m_z = m_corners[i].m_z;
			}
			if (max.m_x < m_corners[i].m_x) {
				max.m_x = m_corners[i].m_x;
			}
			if (max.m_y < m_corners[i].m_y) {
				max.m_y = m_corners[i].m_y;
			}
			if (max.m_z < m_corners[i].m_z) {
				max.m_z = m_corners[i].m_z;
			}
		}

		float dx = max.m_x - min.m_x;
		float dz = max.m_z - min.m_z;

		if (dx < dz) {
			if (dz > 0.0f && dx / dz > 0.5f) {
				m_unk0x60 = 0;
			}
		}
		else if (dx > 0.0f && dz / dx > 0.5f) {
			m_unk0x60 = 0;
		}
	}

	Vector m_corners[8]; // 0x00
	int m_unk0x60;      // 0x60 cleared when the box is flat (x/z extents differ by more than 2x)
	Vector m_centre;     // 0x64
	float m_radius;     // 0x70
};

// Shadow data of a model, see 0x4c5bb0 (which builds one with the same inline constructor).
// SIZE 0x38
class sShadowInfo {
public:
	sShadowInfo()
		: m_unk0x00(0), m_unk0x04(0), m_unk0x08(0), m_unk0x0c(0), m_unk0x10(1), m_unk0x14(1.0f), m_unk0x18(1.0f),
		  m_unk0x1c(0.0f), m_unk0x20(0.0f), m_unk0x24(0.0f), m_unk0x28(-1), m_unk0x2c(0), m_unk0x30(0), m_unk0x34(0)
	{
	}

	sShadowInfo* FUN_004c6d60(sShadowInfo* p_other); // copy, shadow unit
	void SetDimensions(sModelBounds* p_bounds, float p_a, float p_b); // fit the projected shadow to the bounds
	void SetNoOffset();                                            // clear the centre
	void GetCorners(Vector* p_out);                                // the four corners of the projected shadow

	char* m_unk0x00; // 0x00 edges (sShadowEdge, 0x24 bytes each), "Shadow edge info"
	char* m_unk0x04; // 0x04 face normals (Vector each), "Shadow face info"
	int m_unk0x08;   // 0x08 edge count
	int m_unk0x0c;   // 0x0c face count
	int m_unk0x10;   // 0x10 shadow enabled
	float m_unk0x14; // 0x14 half width of the projected shadow
	float m_unk0x18; // 0x18 half depth of the projected shadow
	float m_unk0x1c; // 0x1c centre x (float: x87 uses in 0x4c7740 / 0x4c75d0, typeaudit ta2)
	float m_unk0x20; // 0x20 centre y
	float m_unk0x24; // 0x24 centre z
	int m_unk0x28;   // 0x28 texture id, -1 = the renderer's default
	unsigned int m_unk0x2c; // 0x2c bit per user: the texture was loaded for that user
	unsigned int m_unk0x30; // 0x30 bit per user: that user owns the edge / face data
	int m_unk0x34;   // 0x34 number of users
};

// One entry of a skin's blend vertex table: the lookup array (one 16-bit index per blend) and
// the vector positions. Names after the allocation tags.
// SIZE 0x0c
struct sBlendVertex {
	int m_count;              // 0x00
	short* m_lookup;          // 0x04 "BlendVertex lookup array"
	Vector* m_positions;       // 0x08 "Vector positions"
};

// Bones of the skeleton that owns a skin (0x4e8090, 0x4f5dd0 read them).
// SIZE 0x48
struct sSkinBone {
	char m_unk0x00[0x2c]; // 0x00
	Quaternion m_rot;          // 0x2c
	Vector m_pos;          // 0x3c
};

struct sSkinOwner {
	char m_unk0x00[0x190]; // 0x00
	int m_numBones;        // 0x190
	sSkinBone* m_bones;    // 0x194
};

// One bone influence: a position in the bone's space and its weight (1/256 units).
// SIZE 0x10
struct sSkinInfluence {
	float m_x;      // 0x00
	float m_y;      // 0x04
	float m_z;      // 0x08
	short m_weight; // 0x0c
	short m_bone;   // 0x0e
};

// One vertex of the skin ("blend vertices" data).
// SIZE 0x30
struct sSkinVertex {
	sSkinInfluence m_inf[2]; // 0x00
	float m_out[3];          // 0x20 the skinned position
	short m_count;           // 0x2c number of influences
	short m_unk0x2e;         // 0x2e cleared
};

// Skin of a model (the "SKN0" chunk), 0x20 bytes. Unit 0x4e7ef0 (blendvertices.cpp). The name is
// a guess.
// SIZE 0x20
class cRenderSkin {
public:
	cRenderSkin(cModel* p_model, cFile* p_file);
	~cRenderSkin();
	void ProcessBlendVertices();
	void UpdateModel();

	sSkinOwner* m_unk0x00;    // 0x00 the skeleton
	cModel* m_model;          // 0x04
	int m_unk0x08;            // 0x08
	int m_unk0x0c;            // 0x0c number of sSkinVertex in m_blend
	int m_numVertices;        // 0x10 number of meshes (entries of m_vertices)
	int m_unk0x14;            // 0x14
	void* m_blend;            // 0x18 "blend vertices"
	sBlendVertex* m_vertices; // 0x1c
};

// Two lists of resource ids sharing one allocation ("Model resources").
// SIZE 0x08
struct cModelResources {
	cModelResources() : m_ids(0), NumTextureIndices(0), m_count1(0) {}

	void Initialise(short p_count0, short p_count1);
	void Shutdown();
	void UnloadResources();
	void Reset();
	int GetTexture(int p_index);
	int GetMaterial(int p_index);
	void SetTexture(int p_index, int p_id);
	void SetMaterial(int p_index, int p_id);

	short* m_ids;   // 0x00
	short NumTextureIndices; // 0x04
	short m_count1; // 0x06
};

// The instance of a model in the world (cObject::m_unk0x48), as far as this unit uses it. Its
// class (cRenderObject in stubs.h) is not decompiled yet.
class cUnk0x48Sub {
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
	virtual void VTable0x2c() = 0;
};

struct sUnk0x48Flags {
	unsigned int m_unk0 : 3;
	unsigned int m_visible : 1; // 0x08
	unsigned int m_unk4 : 1;    // 0x10
};

// The active-light set of a placed model (PS2 cActiveLights, 16 bytes). Its constructor is inline; the
// out-of-line copy 0x43b880 is called where the nested inline share runs out (0x43b550).
// SIZE 0x10
struct sUnk0x48Tail {
	// FUNCTION: LEGORACERS2 0x43b880
	sUnk0x48Tail() : m_unk0x00(-1), m_unk0x04(0), m_unk0x08(0), m_unk0x0c(0) {}

	int m_unk0x00; // 0xd4
	int m_unk0x04; // 0xd8
	int m_unk0x08; // 0xdc
	int m_unk0x0c; // 0xe0
};

class cUnk0x48View {
public:
	Vector FUN_inline_Offset(const Vector* p_offset)
	{
		Vector result;
		result.m_x = m_pos.m_x;
		result.m_x += p_offset->m_x;
		result.m_y = p_offset->m_y + m_pos.m_y;
		result.m_z = p_offset->m_z + m_pos.m_z;
		return result;
	}

	int m_unk0x00;             // 0x00
	cUnk0x48Sub* m_unk0x04;    // 0x04
	cModel* m_model;           // 0x08
	char m_unk0x0c[0x80];      // 0x0c
	Quaternion m_rot;               // 0x8c
	Vector m_pos;               // 0x9c
	int m_unk0xa8;             // 0xa8 material override, -1 = none
	sUnk0x08 m_unk0xac;        // 0xac layer override, m_unk0x00 == -1 = none
	sUnk0x48Flags m_unk0xb4;   // 0xb4
	float m_unk0xb8;           // 0xb8
	float m_unk0xbc;           // 0xbc distance to the camera?
	int m_unk0xc0;             // 0xc0 opacity (float), 0 = opaque
	char m_unk0xc4[0x0c];      // 0xc4
	int m_unk0xd0;             // 0xd0
	sUnk0x48Tail m_unk0xd4;    // 0xd4 active lights
};

// SIZE 0x48
class cModel {
public:
	cModel()
		: m_magic(0x324c444d), m_unk0x04(0), m_radius(0), m_groups(0), m_unk0x10(0), m_bounds(0), m_unk0x18(0),
		  m_unk0x1c(0), m_numGroups(0), m_unk0x24(1), m_shadow(0), m_unk0x40(0), m_unk0x44(0)
	{
	}
	~cModel();

	void Render(cRenderObject* p_inst);
	void RenderDirectly(cRenderObject* p_inst);
	void ResetCollData(cUnk0x4fa8f0* p_data, unsigned int p_size);
	static cModel* FUN_004a7d40(const char* p_name, int p_collision, int p_unique, int p_unk);

	// Mip selection (PS2 cModel statics, LR2.MAP Models.cpp; set by cRenderer::SetOptions). PS2 MAX_RADIUS is a
	// literal on PC (25.0 from the shared constant pool), not a static.
	static float MipScreenSize; // instances whose screen size is below it draw their second group
	static int NoMipping;       // 1: the lowest detail levels (radius > 25 still uses the far group)
	int ReadCollisionData(cFile* p_file, int p_tag, unsigned int p_size);
	void ReadModel(const char* p_name, cFile* p_file, int p_unique, int p_unk);
	inline void FUN_inline_SetBounds(const struct sModelBoundsRecord& p_box, float p_angle);
	void FinaliseRenderGroups();
	cModel& FUN_004a9070(const cModel& p_other);
	void ReplaceTexture(int p_old, int p_new);
	void SetShadowable(int p_a, int p_b, int p_c);
	void RenderShadowVolume(cRenderObject* p_instance);
	sModelGroup* FUN_inline_FindGroup(int p_type)
	{
		for (int i = 0; i < m_numGroups; i++) {
			if (m_groups[i].m_unk0x00 == p_type) {
				sModelGroup* group = &m_groups[i];
				if (group != 0) {
					return group;
				}

				break;
			}
		}

		return 0;
	}
	void ProduceShadowInfo(int p_a, int p_b);                              // shadow unit
	void DeleteShadowInfo();                                              // shadow unit
	void BuildShadowVolume(cRenderObject* p_inst);                              // draw the shadow volume, shadow unit
	void ReadShadowInfo(cFile* p_file, int p_tag, unsigned int p_size); // "SHA0" chunk, shadow unit
	// Bounding radius setter. Not in the PS2 symbols (always inlined); 0x4b5a60 copies its constant through the
	// FPU (rule X58), so the original stored it through a float parameter.
	void FUN_inline_SetRadius(float p_radius) { m_radius = p_radius; }

	unsigned int m_magic;                // 0x00 "MDL2"
	int m_unk0x04;               // 0x04
	float m_radius;              // 0x08
	sModelGroup* m_groups;       // 0x0c
	sModelGroup* m_unk0x10;      // 0x10 replaces m_groups when drawing translucent
	sModelBounds* m_bounds;      // 0x14
	cRenderSkin* m_unk0x18;     // 0x18
	int m_unk0x1c;               // 0x1c
	int m_numGroups;             // 0x20
	int m_unk0x24;               // 0x24
	sShadowInfo* m_shadow;          // 0x28
	cModelResources m_resources; // 0x2c
	int m_unk0x34;               // 0x34
	int m_unk0x38;               // 0x38
	int m_unk0x3c;               // 0x3c
	cUnk0x4fa8f0* m_unk0x40;     // 0x40 collision data
	unsigned int m_unk0x44;      // 0x44 collision data size
};

// One loaded model and the name it was loaded under.
// SIZE 0x88
struct sModelCacheEntry {
	int IsModelSame(const char* p_name);
	void StoreNewRecord(cModel* p_model, const char* p_name);

	void FUN_inline_Clear()
	{
		m_model = 0;
		m_refCount = 0;
	}

	cModel* m_model;         // 0x00
	char m_name[0x80];       // 0x04
	unsigned int m_refCount; // 0x84
};

// Cache of loaded models, shared by name and reference counted. The name is a guess.
class cModelCache {
public:
	cModelCache()
	{
		m_count = 0;
		for (int i = 0; i < 0x200; i++) {
			m_entries[i].m_model = 0;
			m_entries[i].m_refCount = 0;
		}
	}

	cModel* GetLoadedModelPointer(const char* p_name);
	void StoreNewModel(cModel* p_model, const char* p_name);
	int DeleteModel(cModel* p_model);
	void AddNewReference(cModel* p_model);

	unsigned int m_count;              // 0x00
	sModelCacheEntry m_entries[0x200]; // 0x04
};

extern cModelCache ModelTracker;


#endif // MODEL_H

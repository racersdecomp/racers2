#ifndef DISPLAY_H
#define DISPLAY_H

#include <d3d8.h>

#include "d3dbuffer.h"
#include "maths.h"
#include "renderer.h" // cRenderer (and its render group caches)
#include "bgra.h" // the D3D vertex colours (D3DCOLOR memory order)
#include "renderstate.h"
#include "vec2.h" // the cached viewport rectangle
struct Matrix;
struct sOverlayProps;
struct cBitmap;     // image.h
struct cTGABitmap;
struct cRenderGroup;
struct cTextureBlends;
class Vector;
class cTerrain2;
struct sMapGrid;
struct cMaterial;

// Direct3D 8 display / renderer, a single global instance. Method names not from the PS2 build are
// named after the Direct3D calls they make.

// Display options (allocated with new, 0x3c bytes, by cDisplay::Init). The names of 0x18 - 0x34
// follow the registry values read by 0x49a820 from "Software\Attention To Detail\Rendering
// Options" ("Dithering", "AntiAliasing", "WriteOnlyVBs", "LargeVBs", "HardwareTransformAndLighting",
// "NVidia", "VSync", "TripleBuffer"), which are stored in the reverse order of their strings, and
// the way Init uses each field (D3DRS_DITHERENABLE, multisample, D3DUSAGE_WRITEONLY, ...).
// SIZE 0x3c
struct sDisplayOptions {
	sDisplayOptions()
		: m_unk0x10(0), m_dithering(1), m_antiAliasing(0), m_writeOnlyVBs(1), m_largeVBs(1), m_hardwareTnL(1),
		  m_nvidia(0), m_vsync(1), m_tripleBuffer(0), m_device(0)
	{
	}

	// Stores a display mode (aspect = height / width). UNSURE-NAME
	void SetMode(int p_width, int p_height, int p_bpp, int p_fullscreen)
	{
		m_width = p_width;
		m_height = p_height;
		m_bpp = p_bpp;
		m_fullscreen = p_fullscreen;
		m_aspect = (float) p_height / m_width;
	}

	int m_width;        // 0x00
	int m_height;       // 0x04
	int m_bpp;          // 0x08
	int m_fullscreen;   // 0x0c
	int m_unk0x10;      // 0x10
	float m_aspect;     // 0x14 height / width
	int m_dithering;    // 0x18
	int m_antiAliasing; // 0x1c
	int m_writeOnlyVBs; // 0x20
	int m_largeVBs;     // 0x24
	int m_hardwareTnL;  // 0x28
	int m_nvidia;       // 0x2c
	int m_vsync;        // 0x30
	int m_tripleBuffer; // 0x34
	int m_device;       // 0x38 adapter index from "/device"
};

// One Direct3D adapter that passed the capability checks of cDisplay::EnumAdapters.
// SIZE 0x4d8
struct sAdapterInfo {
	UINT m_adapter;            // 0x000
	char m_driver[0x200];      // 0x004 D3DADAPTER_IDENTIFIER8::Driver
	char m_description[0x200]; // 0x204 D3DADAPTER_IDENTIFIER8::Description
	D3DCAPS8 m_caps;           // 0x404
};

// Three colour bytes passed by value (one stack slot).
struct sColour3 {
	unsigned char m_r;
	unsigned char m_g;
	unsigned char m_b;
};

// Four colour bytes passed by value (one stack slot).
struct sColour4 {
	unsigned char m_r;
	unsigned char m_g;
	unsigned char m_b;
	unsigned char m_a;
};

// Vertex of the particle batch at cDisplay::m_particleVertices (4 per particle).
// SIZE 0x20
struct sBatchVertex {
	float m_x;           // 0x00
	float m_y;           // 0x04
	float m_z;           // 0x08
	float m_rhw;         // 0x0c
	DWORD m_colour;      // 0x10
	DWORD m_specular;    // 0x14
	float m_u;           // 0x18
	float m_v;           // 0x1c
};

// Vertex of RenderShadow's full-screen shade quad.
// SIZE 0x20
struct sShadeVertex {
	sShadeVertex() : m_z(0), m_diffuse(0), m_specular(0) {}

	float m_x;           // 0x00
	float m_y;           // 0x04
	float m_z;           // 0x08
	float m_rhw;         // 0x0c
	cBGRA m_diffuse;     // 0x10
	cBGRA m_specular;    // 0x14
	float m_u;           // 0x18
	float m_v;           // 0x1c
};

// Vertex of RenderOverlay's screen quad (D3DFVF_XYZRHW | DIFFUSE | SPECULAR | TEX1).
// SIZE 0x20
struct sSpriteVertex {
	sSpriteVertex() : m_z(0), m_diffuse(0, 0, 0, 0), m_specular(0) {}

	float m_x;           // 0x00
	float m_y;           // 0x04
	float m_z;           // 0x08
	float m_rhw;         // 0x0c
	cBGRA m_diffuse;     // 0x10
	cBGRA m_specular;    // 0x14
	float m_u;           // 0x18
	float m_v;           // 0x1c
};

// Vertex of an untransformed single-texture primitive (sPrimitive types 0, 2, 4, 6).
// SIZE 0x18
struct sPrimVertex {
	// FUNCTION: LEGORACERS2 0x409190 FOLDED
	sPrimVertex() {} // the shared empty constructor 0x409190 when emitted

	float m_x;       // 0x00
	float m_y;       // 0x04
	float m_z;       // 0x08
	DWORD m_colour;  // 0x0c
	float m_u;       // 0x10
	float m_v;       // 0x14
};

// Vertex of a two-texture primitive (sPrimitive types 1, 3, 5, 7).
// SIZE 0x20
struct sPrimVertex2 {
	float m_x;       // 0x00
	float m_y;       // 0x04
	float m_z;       // 0x08
	DWORD m_colour;  // 0x0c
	float m_u0;      // 0x10
	float m_v0;      // 0x14
	float m_u1;      // 0x18
	float m_v1;      // 0x1c
};

// Screen-space vertices built by RenderPolygon for types 4 - 7 (D3DFVF_XYZRHW). The empty destructor
// is needed: function-local static arrays of these register atexit destructors.
// SIZE 0x1c
struct sScreenVertex {
	~sScreenVertex() {}

	float m_x;       // 0x00
	float m_y;       // 0x04
	float m_z;       // 0x08
	float m_rhw;     // 0x0c
	DWORD m_colour;  // 0x10
	float m_u;       // 0x14
	float m_v;       // 0x18
};

// SIZE 0x24
struct sScreenVertex2 {
	~sScreenVertex2() {}

	float m_x;       // 0x00
	float m_y;       // 0x04
	float m_z;       // 0x08
	float m_rhw;     // 0x0c
	DWORD m_colour;  // 0x10
	float m_u0;      // 0x14
	float m_v0;      // 0x18
	float m_u1;      // 0x1c
	float m_v1;      // 0x20
};

// sPrimitive::m_type (names ours, from what RenderPolygon draws). UNSURE-NAME
enum eRenderPrimitive {
	tPrimTriangle,
	tPrimTriangleTwoTextures,
	tPrimQuad,
	tPrimQuadTwoTextures,
	tPrimScreenTriangle,
	tPrimScreenTriangleTwoTextures,
	tPrimScreenQuad,
	tPrimScreenQuadTwoTextures
};

// A triangle or quad handed to cDisplay::RenderPolygon. m_type: 0 triangle, 2 quad (3 / 4
// sPrimVertex, D3DFVF 0x142); 1 / 3 the same with two textures (sPrimitive2); 4 / 6 and 5 / 7 the
// same in screen space (z is turned into a depth and 1/z with the projection).
// SIZE 0x70
struct sPrimitive {
	sPrimitive() : m_type(tPrimQuad), m_flags(0) {}

	int m_type;                  // 0x00
	eTransparencyType m_blend;                 // 0x04 SetTransparency mode
	unsigned short m_flags;      // 0x08 bit 7: m_texture is a raw texture slot
	short m_unk0x0a;             // 0x0a
	int m_texture;               // 0x0c
	sPrimVertex m_vertices[4];   // 0x10
};

// Layout of the two-texture types.
// SIZE 0x94
struct sPrimitive2 {
	int m_type;                  // 0x00
	eTransparencyType m_blend;                 // 0x04
	unsigned short m_flags;      // 0x08
	short m_unk0x0a;             // 0x0a
	short m_texture0;            // 0x0c
	short m_texture1;            // 0x0e
	int m_effect1;               // 0x10 map type of the second texture stage
	sPrimVertex2 m_vertices[4];  // 0x14
};

// SIZE 0x44
struct sMatrixSlot {
	sMatrixSlot() : m_valid(0) {}

	int m_valid;       // 0x00
	float m_m[16];     // 0x04
};

// SIZE 0x40
struct sMatrix44 {
	float m_m[16];
};

// The display's transforms: the matrices, the projection's near / far values and the flag that says
// whether the products (5 = world * view, 6 = 5 * projection, 7 = 6 * viewport matrix 4) are current.
// SIZE 0x250
struct sDisplayTransforms {
	void Multiply(float* p_dst, const float* p_a, const float* p_b); // dst = a * b (does not use this)
	void FUN_inline_UpdateProducts()
	{
		if (m_productsValid == 0) {
			Multiply(m_matrices[5].m_m, m_matrices[1].m_m, m_matrices[2].m_m);
			Multiply(m_matrices[6].m_m, m_matrices[5].m_m, m_matrices[3].m_m);
			Multiply(m_matrices[7].m_m, m_matrices[6].m_m, m_matrices[4].m_m);
			m_productsValid = 1;
		}
	}

	sMatrix44 m_matrices[8]; // 0x000 4x4 matrices: 1 world, 2 view, 3 projection, 5 to 7 products
	float m_identity[16];    // 0x200 identity matrix
	float m_near;            // 0x240 projection near plane
	float m_far;             // 0x244 projection far plane
	float m_screenScale;     // 0x248 projected size per unit (screen width / 640 * projection x)
	int m_productsValid;     // 0x24c matrix products need recomputing when 0
};

// What SetStreamSource / SetIndices / SetVertexShader take from a cD3DVertexBuffer.
struct sSurfaceInfo {
	int m_vertexBuffer;    // 0x00 IDirect3DVertexBuffer8*
	int m_baseVertexIndex; // 0x04
	int m_stride;          // 0x08
	int m_fvf;             // 0x0c
};

// Four floats copied as one block.
struct sFloat4 {
	float m_v[4];
};

// One of the display's 16 viewport slots, 0x1c bytes.
struct sViewportSlot {
	sViewportSlot() : m_used(0) {}

	int m_used;               // 0x00
	D3DVIEWPORT8 m_viewport;  // 0x04
};

// Channel layout of a D3DFORMAT (the tail of sTextureEntry). The name is a guess.
// SIZE 0x20
class cTextureEntrySub {
public:
	void SetFormat(int p_format); // fills the channel masks for a D3DFORMAT

	unsigned char m_rBits; // 0x00 bits lost against 8
	unsigned char m_rShift; // 0x01
	unsigned char m_gBits;  // 0x02
	unsigned char m_gShift; // 0x03
	unsigned char m_bBits;  // 0x04
	unsigned char m_bShift; // 0x05
	unsigned char m_aBits;  // 0x06
	unsigned char m_aShift; // 0x07
	unsigned int m_rMask;   // 0x08
	unsigned int m_gMask;   // 0x0c
	unsigned int m_bMask;   // 0x10
	unsigned int m_aMask;   // 0x14
	int m_bpp;              // 0x18
	int m_bytes;            // 0x1c
};

struct sTextureEntry {
	int m_format;               // 0x00 D3DFORMAT
	int m_compressed;           // 0x04 set when chosen as a DXTn format
	cTextureEntrySub m_sub;     // 0x08
};

// Direct3D flags of a texture. These must stay bit-fields (the original's access code is bit-field code).
struct sTextureD3DFlags {
	unsigned int m_bit0 : 1;    // bit 0
	unsigned int m_bit1 : 1;    // bit 1
	unsigned int m_bit2 : 1;    // bit 2
	unsigned int m_cube : 1;    // bit 3: cube texture
	unsigned int m_bit4 : 1;    // bit 4: system copy format differs (CreateSystemTexture)
	unsigned int m_bit5 : 1;    // bit 5
	unsigned int m_format : 16; // bits 6-21: index into cDisplay::m_textureFormats (bpp code); bits 22-31 unused
};

// cTexture+0x90.
struct sTextureMipBits {
	unsigned short m_bit0 : 1;   // bit 0
	unsigned short m_bit1 : 1;   // bit 1
	unsigned short m_unk2 : 7;   // bits 2-8
	unsigned short m_levels : 7; // bits 9-15: mip level count
};

// Texture (PS2 cTexture, Textures.cpp): the renderer's 800 texture slots; cDisplay holds them at 0x38d8
// (constructor 0x4abe50). The base cTextureObject (model.h) has the id at +4, the flags at +6 (bit 0 in use,
// bit 1 load pending, bits 6-13 name hash) and the name at +8. The load / release / lookup methods are in
// texture.cpp (0x4bf920 - 0x4c0050), the Direct3D side (slots 0x1c - 0x24, mip and upload code) in
// displaytexture.cpp.
// VTABLE: LEGORACERS2 0x5358e4
// SIZE 0xa0
class cTexture : public cTextureObject {
public:
	cTexture(); // 0x4abe50

	// Slots 0, 2, 4, 5 are the shared folded bodies 0x49a640 (`return 1`, ret 4), 0x4038d0, 0x403910, 0x403930.
	// FUNCTION: LEGORACERS2 0x49a640 FOLDED
	virtual int Initialise(const char*) { return 1; }
	virtual int Load();        // 0x4bfd70 load
	virtual void Update() {} // VTable0x08
	virtual void Remove();       // 0x4c0050 release
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	virtual int IsAnimated() { return 0; } // VTable0x10
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	virtual void SetAnimationFrame(unsigned int) {} // VTable0x14
	virtual int UsesDefaultSkyBox(); // VTable0x18: 0x4abe80
	virtual int Lock(void** p_bits, int p_unused, int* p_pitch); // 0x1c
	virtual void Unlock(int p_unused);                             // 0x20
	virtual void UploadBitmap(cBitmap& p_bitmap);                               // 0x24

	int LoadNormalMapMIPFile(char* p_name, cTGABitmap* p_image); // load "<name>_NM.MIP", making it if needed // PS2? cTexture::Load
	int LoadMIPFile(const char* p_name, cTGABitmap& p_image); // load "<name>.MIP", making it if needed (PS2 signature)
	void Initialise(const char* p_name, eMapType p_type, int p_flag);
	int IsTextureTheSame(const char* p_name, unsigned int p_hash, eMapType p_type); // PS2 IsTextureTheSame

	void ReleaseSystemCopy()
	{
		IDirect3DBaseTexture8* d3dTexture = m_d3dTextures[1];
		if (d3dTexture) {
			if (m_d3d.m_cube == 1) {
				((IDirect3DCubeTexture8*) d3dTexture)->Release();
			}
			else {
				((IDirect3DTexture8*) d3dTexture)->Release();
			}
			m_d3dTextures[1] = 0;
		}
	}
	void DropTopMipLevel(); // drop the largest mip level
	void UpdateVideoTexture();
	void SetFormatIndex(const cBitmap* p_source, int p_totalPhys);
	void ReleaseD3DTexture(int p_index);

	short m_width;                        // 0x88
	short m_height;                       // 0x8a
	short m_mapType;                      // 0x8c type (3: normal map, 9: sky box)
	short m_alphaMapType;                      // 0x8e
	union {
		unsigned short m_shared;         // 0x90
		sTextureMipBits m_mip;            // 0x90
	};
	char m_unk0x92[2];                    // 0x92
	IDirect3DBaseTexture8* m_d3dTextures[2]; // 0x94 (0x98 is the one tested by 0x4da020)
	union {
		unsigned int m_d3dFlags;          // 0x9c
		sTextureD3DFlags m_d3d;           // 0x9c
	};
	void LoadNormalMapFile(const char*, cTGABitmap&); // PS2 (no PC body; return type assumed)
};

// The vertex and index buffer objects are declared in d3dbuffer.h.

class Vector;

// One of the 32 Direct3D light slots of cDisplay. m_flags: bit 0 in use, bit 1
// requested on, bit 2 set when uploaded, bit 3 enabled on the device.
// SIZE 0x70
struct sLightSlot {
	sLightSlot() : m_flags(0) {}

	void SetEnabled(int p_enable);
	void SwitchOn(); // defined with the code that uses it (lightdata.cpp)
	// UNSURE-NAME
	void SetId(int p_id) { m_id = p_id; }
	void SetFlags(unsigned short p_flags) { m_flags = p_flags; }

	unsigned short m_flags; // 0x00
	unsigned short m_id;    // 0x02 index passed to SetLight / LightEnable
	float m_range;          // 0x04
	D3DLIGHT8 m_light;      // 0x08
};

// Six rates computed once a second by cDisplayCounters::UpdateStats (per elapsed unit of m_unk0x04).
// SIZE 0x18
struct sDisplayStats {
	float m_rates[6];
};

// SIZE 0x08
struct sCounterPair {
	// Must stay inline: the constructor is both expanded and emitted out of line.
	// FUNCTION: LEGORACERS2 0x4abe90
	sCounterPair() : m_count(0), m_unk0x04(0) {}

	unsigned int m_count; // 0x00
	int m_unk0x04;        // 0x04
};

// Renderer counters (cDisplay::m_counters; UpdateStats turns them into the sDisplayStats rates). UNSURE-NAME
// What they count is not identified; the arrays have one entry per D3DRENDERSTATETYPE and per texture stage, at
// 0x000, and the copy taken at the last rate update at 0x5b0. The members must stay flat (a nested counters struct
// changes the constructor); the copy's first two counters stay unset.
// SIZE 0xb60
class cDisplayCounters {
public:
	cDisplayCounters() : m_unk0x00(0), m_unk0x04(0) {}
	~cDisplayCounters(); // empty

	void UpdateStats(sDisplayStats* p_out);

	int m_unk0x00;                  // 0x000
	int m_unk0x04;                  // 0x004
	sCounterPair m_unk0x08[0xac];   // 0x008
	sCounterPair m_unk0x568[8];     // 0x568
	sCounterPair m_unk0x5a8;        // 0x5a8
	int m_unk0x5b0;                 // 0x5b0 copy of m_unk0x00
	int m_unk0x5b4;                 // 0x5b4 copy of m_unk0x04
	sCounterPair m_unk0x5b8[0xac];  // 0x5b8 copy of m_unk0x08
	sCounterPair m_unk0xb18[8];     // 0xb18 copy of m_unk0x568
	sCounterPair m_unk0xb58;        // 0xb58 copy of m_unk0x5a8
};

// The light direction kept by the display; starts pointing down.
struct sDisplayLightDir : public Vector {
	sDisplayLightDir()
	{
		m_x = 0.0f;
		m_y = -1.0f;
		m_z = 0.0f;
	}

	sDisplayLightDir& operator=(const Vector& p_v)
	{
		Vector::operator=(p_v);
		return *this;
	}
};

// The current viewport rectangle in screen pixels, cached by cDisplay::SetViewRect.
// SIZE 0x20
struct sViewRect {
	sPoint m_pos;      // 0x00 x, y
	sPoint m_max;      // 0x08 x + width, y + height
	sPoint m_size;     // 0x10 width, height
	sPoint m_halfSize; // 0x18 half width, half height
};

// One of the four named (.AVI) textures of the display (CreateAVIVideoFile). Slot 0 stays pure.
// VTABLE: LEGORACERS2 0x5356f0
// SIZE 0x124
class cDisplayMovieTexture : public cTextureObject {
public:
	cDisplayMovieTexture() : cTextureObject(2) {}

	// 0x486a70 in the original (folded with cWeaponIcespikes::VTable0x20, annotated there)
	virtual int Load() { return 1; }
	// 0x479030 in the original (folded with cSecondaryEffectsManager::Render, annotated there)
	virtual void Update() {} // VTable0x08
	virtual void Remove(); // 0x4ea440 (d3dbuffer.cpp)
	// FUNCTION: LEGORACERS2 0x403920 FOLDED
	virtual int IsAnimated() { return 1; } // VTable0x10
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	virtual void SetAnimationFrame(unsigned int) {} // VTable0x14
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	virtual int UsesDefaultSkyBox() { return 0; } // VTable0x18

	char m_unk0x88[0x124 - 0x88]; // 0x88
};

struct sRenderStateNode;
struct sMaterial;

// VTABLE: LEGORACERS2 0x535554
// SIZE 0xc7f2c
class cDisplay : public cRenderer {
public:
	cDisplay();           // 0x4ab9e0
	float GetAmbientAlpha() { return m_drawMaterial.Ambient.a; } // material ambient alpha
	float GetFade() { return m_customAlpha; }
	// No destructor of its own: the compiler-generated teardown of g_display runs the member arrays'.

	virtual int Init();                                                 // 0x000: 0x4ac130
	virtual void Shutdown();                                            // 0x004: 0x4ad060
	virtual int SetLoadingState(int p_mode);                                // 0x008: 0x4dbab0
	virtual int BeginRendering();                                         // 0x00c: 0x4dd130
	virtual void FinishRendering();                                         // 0x010: 0x4dd230
	// 0x014, 0x018: the base's empty defaults (0x4038d0)
	virtual void SetBackgroundColour(sColour4);                                 // 0x01c: 0x4ae5c0
	virtual int EraseBackSurface(int p_flags);                               // 0x020: 0x4dc9b0 clear (bit 3: by drawing a quad)
	virtual int DisplayBackSurface();                                          // 0x024: 0x4dfb20
	virtual void SetProjectionMatrix(float, float, float, float, float, int);                                         // 0x028: 0x4de2e0
	virtual void SetWorldMatrix(const Matrix*, const Vector*);                                         // 0x030: 0x4de080
	virtual void SetWorldMatrix(const Quaternion* p_rot, const Vector* p_pos);                                         // 0x02c: 0x4ddf30
	virtual void SetNoWorldMatrix();                                         // 0x034: 0x4de110
	virtual void SetViewMatrix(const Matrix*, const Vector*);                                         // 0x038: 0x4de160
	virtual void SetupLights(const Vector* p_pos, float p_range, int p_computeDir, cActiveLights& p_lights); // 0x03c: 0x4bf150 (lightdata.cpp) PS2 SetupLights
	virtual void* GetGlobalLightDirection();                                        // 0x040: 0x4abef0
	virtual cVertexBuffer* CreateVertexBuffer(int p_flags, int p_count, int p_texCount, int p_dynamic); // 0x044
	virtual void FinaliseRenderGroup(cRenderGroup& p_group);                   // 0x048
	virtual void ProcessAndRenderGeometry(cRenderGroup& p_group);                   // 0x04c: 0x4dd460 draw an indexed mesh
	virtual void ProcessAndRenderGeometryNoSetup(cRenderGroup& p_group);                   // 0x050: 0x4dd900
	virtual int ProcessPoint(const float* p_in, float* p_out);          // 0x054: 0x4dd9f0
	virtual float GetProjectedSize(float p_a, float p_b);                   // 0x058: 0x4ddb30
	virtual void TransformVector(const float* p_in, float* p_out);            // 0x05c: 0x4ddb70
	virtual float TransformAndProject(const Vector* p_pos, float* p_out);                                         // 0x060: 0x4ddc00
	virtual float TransformProjectAndScale(const float* p_in, float* p_out);                                         // 0x064: 0x4ddce0
	virtual void CalculateMatrices();                                         // 0x068: 0x4abf00
	virtual int DoesMapTypeUseAlphaChannel(int p_value);                              // 0x06c: 0x4e1f20
	virtual int DoesMapTypeHaveCoordSet(int p_value);                              // 0x070: 0x4e1f50
	virtual int DoesMapTypeModifyVertices(int p_value);                              // 0x074: 0x4e1f80
	virtual int IsEffectAvailable(int p_a);                                   // 0x078: 0x406cd0 (out of line, folds with cDemoManager's `return 1`, ret 4)
	virtual int IsStencilBufferPresent();                                        // 0x07c: 0x4ac030
	virtual void CreateRenderSetup(cRenderGroup& p_group);                   // 0x080: 0x4e24f0 (apply the mesh's layers)
	virtual void CreateBumpMapDirections(cRenderGroup& p_group);                   // 0x084: 0x4de460 build bump map vectors
	virtual void SetStencilBuffer(int);                                         // 0x088: 0x4dee20
	virtual void SetStencilWrites(int);                                         // 0x08c: 0x4dee90
	virtual void SetStencilTestOp(unsigned int);                                         // 0x090: 0x4deed0
	virtual void SetStencilWriteOp(int, unsigned int, int);                                         // 0x094: 0x4deff0
	virtual void SetZBuffer(int);                                      // 0x098: 0x4dc7f0
	virtual void SetZBufferBias(unsigned int);                                         // 0x09c: 0x4dc8c0
	virtual void SetZBufferWriteOnly();                                         // 0x0a0: 0x4dc900
	virtual void SetSkyBoxClearsZBuffer(int);                                         // 0x0a4: 0x4dc960
	virtual int SkyBoxClearsZBuffer();                                         // 0x0a8: 0x4dc990
	// 0x0ac: the base's default (0x4abdd0, also folded into slot 0x164)
	virtual int CreateViewport(cRect p_viewport);                                    // 0x0b0: 0x4ae360 (find a free viewport slot)
	virtual void SetViewport(int p_index, cRect p_viewport);                             // 0x0b4: 0x4ae3d0
	virtual void SetCurrentViewport(int);                                      // 0x0b8: 0x4ae430
	virtual void DeleteViewport(int);                                      // 0x0bc: 0x4ae5a0
	virtual void SetMaterialColourOverride(sColour4 p_colour);                                         // 0x0c0: 0x4df190
	virtual void RemoveMaterialColourOverride();                                         // 0x0c4: 0x4df220
	virtual void SetTransparency(eTransparencyType);                                      // 0x0c8: 0x4dccc0
	virtual void SetTransparencyOverride(eTransparencyType);                                         // 0x0cc: 0x4df230
	virtual void RemoveTransparencyOverride();                                         // 0x0d0: 0x4df250
	virtual int CreateTexture(int p_mode, int p_id, unsigned int p_width, unsigned int p_height, unsigned int p_levels, int* p_out, unsigned int p_flag); // 0x0d4: 0x4d9f20
	virtual int CreateMipMaps(const char* p_name, const char* p_ext, cTGABitmap* p_image); // 0x0d8: 0x4da5e0 build and save the mip chain
	virtual int CreateNormalMap(const char* p_name, cTGABitmap* p_image);    // 0x0dc: 0x4db650 save a normal map
	virtual int UploadTexture(int p_id, cTGABitmap& p_source, int p_type, char* p_name); // 0x0e0: 0x4d9cb0 PS2 UploadTexture(int, cTGABitmap&, eMapType, const char*)
	virtual void RemoveTexture(int p_index);                              // 0x0e4: 0x4da1e0
	virtual int AreCubeTexturesAvailable();                                          // 0x0e8: 0x4aeb30 (device caps bit: texture format flag)
	virtual int UploadCubeTexture(int p_id, cTGABitmap& p_source, char* p_name, int p_mode); // 0x0ec: 0x4d9dc0 PS2 UploadCubeTexture(int, cTGABitmap&, const char*, int) (the 3rd argument is unused)
	virtual void SetRenderTarget(cTexture*);                                         // 0x0f0: 0x4dfd80
	virtual void RenderOverlay(sOverlayProps* p_sprite, cTextureBlends& p_blends); // 0x0f4: 0x4df260 draw a screen quad (PS2 RenderOverlay)
	virtual void RenderTerrain(cTerrain2* p_terrain);                      // 0x0f8: draw the terrain tiles
	virtual void GetTerrainGeometry(cTerrain2* p_terrain, Vector* p_out, const Vector* p_points, int p_count, cRenderGroup& p_group, int p_mode); // 0x0fc: build a mesh of the terrain under a set of points
	virtual cPrimitiveBuffer* CreatePrimitiveBuffer(ePrimitiveType p_type, int p_count);  // 0x100
	virtual void SetFog(int);                                         // 0x104: 0x4dc6e0
	virtual void SetFogColour(sColour3 p_colour);                                         // 0x108: 0x4dc740
	virtual void SetFogRange(int, int);                                         // 0x10c: 0x4dc790
	virtual unsigned int GetAdditionalVertexFlags(unsigned char p_flags);            // 0x110: 0x4aeb50
	virtual cTexture* GetTexture(int p_index);                          // 0x114: 0x4ac040
	virtual cTextureObject* CreateAVIVideoFile(char* p_name, int p_load);        // 0x118: 0x4ea460 find or create one of the 4 named textures (.AVI)
	virtual void SetupTextureRedirection(int p_index, int p_value);                  // 0x11c: 0x4db900
	virtual int SetTextureCoordModifier(cTextureBlend* p_blend, int p_modifier);                                         // 0x120: 0x4dfd10
	virtual void SetRenderPipeline(eRenderPipeline p_mode);                               // 0x124: 0x4e0560 render-pass states
	virtual float GetCustomAlpha();                                      // 0x128: 0x4ac060
	virtual void SetCustomAlpha(float p_value);                          // 0x12c: 0x4ac070
	virtual void GetPerformanceStats(sDisplayStats* p_out);                     // 0x130: 0x4ac080
	virtual UINT GetMaxTextureSize();                                   // 0x134: 0x4ac0a0
	virtual void RenderLineList(const void*, int);                                         // 0x138: 0x4e02d0
	virtual void RenderTriangleList(const void*, int);                                         // 0x13c: 0x4e03d0
	virtual void RenderPolygon(sPrimitive* p_prim);                       // 0x140: 0x4e0db0
	virtual void SetupParticleRendering(int, eTransparencyType, float, float);                                         // 0x144: 0x4df6b0
	virtual void RenderParticle(cParticle& p_particle);                                // 0x148: 0x4df7d0 PS2 RenderParticle
	virtual void RenderParticleSetup(cParticle& p_particle);                                // 0x14c: 0x4df6e0 PS2 RenderParticleSetup
	virtual void RenderShadowVolume(int);                                         // 0x150: 0x4dffb0
	virtual void RenderShadow();                                         // 0x154: 0x4e00d0
	virtual cVertexBuffer* GetShadowBuffer();                              // 0x158: 0x4ac0d0
	virtual int InitialisePlatformSpecificGeometry(cFile*, cModel*, int, int, int, int);              // 0x15c: 0x4ac0e0
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	virtual void DeletePlatformSpecificGeometry(cModel*) {}                                  // 0x160: 0x403930 (folded `ret 4`)
	virtual int GetPlatformSpecificGeometry(int, int, int);                             // 0x164: 0x4abdd0
	virtual void SetMapTypeTransform(int, const Matrix*, const Vector*);                                         // 0x168: 0x4e18a0
	virtual UINT GetNumScreenResolutions();                                        // 0x16c: 0x4ad5a0
	virtual void GetScreenResolution(UINT p_mode, int* p_width, int* p_height, int* p_bpp, int* p_refresh); // 0x170: 0x4ad5c0
	virtual int SetScreenResolution(int p_width, int p_height, int p_bpp, int p_refresh); // 0x174: 0x4ad640
	virtual int UseHighResolutionTextures();                                          // 0x178: 0x4dc4c0
	virtual void SetMirrored(int p_value);                              // 0x17c: 0x4ac0f0
	virtual void SetLoadingTexture(int p_value);                              // 0x180: 0x4ac100
	virtual eVideoRAMScheme GetVideoRAMScheme();                                          // 0x184: 0x4ac110
	virtual void SetVideoRAMScheme(eVideoRAMScheme p_value);                              // 0x188: 0x4dc510
	virtual int DegradeVideoRAMScheme();                                          // 0x18c: 0x4dc250
	virtual int UsesShadowVolumes();                                          // 0x190: 0x4aeb70
	virtual int GetTextureMemory();                                          // 0x194: 0x4aec60 (texture memory in MB)
	virtual int UsingHardwareTransformation();                                        // 0x198: 0x4ac120

	cTextureBlends* FUN_inline_TexSet() { return &m_primitiveBlends; }

	void CheckNVidia();
	int CreateVertexBuffers();
	int MaskToBits(DWORD p_mask);
	int EnumAdapters();
	int FormatToBpp(D3DFORMAT p_format);
	int FindMode(int* p_width, int* p_height, int* p_bpp, int* p_refresh);
	void ResetStates();
	void SetRenderState(D3DRENDERSTATETYPE p_state, int p_value);
	void SetTextureStageState(DWORD p_stage, D3DTEXTURESTAGESTATETYPE p_type, DWORD p_value);
	void ResetTextureStages();                                          // 0x4ae010
	int ChooseDepthStencilFormat();                                                  // picks the depth/stencil format
	int SupportsMultiTexture(); // two adapter caps: no separate texture memories, 2+ stages. UNSURE-NAME
	int AllocateLight();
	void FreeLight(int p_id);
	void UploadLights();
	void SetAmbientColour(float* p_colour);
	void AddTextureFormat(int p_value);
	int CopyBitmapToTexture(cTexture* p_texture, cBitmap* p_source, int p_mode);
	void ExpandBitmapTo32Bit(cBitmap* p_source);
	int GetMipLevelCount(unsigned int p_a, unsigned int p_b);
	void ClampTextureSize(int* p_width, int* p_height, int p_unused);
	int SetupTexture(cTexture* p_texture, unsigned int p_width, unsigned int p_height, unsigned int p_levels, unsigned int p_flag1,
					 unsigned int p_byte, unsigned int p_flag2);
	int IsTextureFormatSupported(D3DFORMAT p_format);
	int ChooseTextureFormat(int p_flags, int p_compressed, int p_exact);
	int LockSurface(int p_rect, IDirect3DSurface8* p_surface, D3DLOCKED_RECT* p_out);
	int UnlockSurface(IDirect3DSurface8* p_surface);
	void ResizeBitmap(const cBitmap* p_src, cBitmap* p_dst);
	int BuildMipLevel(int p_level, cTGABitmap* p_image); // box-filter mip level p_level
	unsigned char FindNearestPaletteEntry(const unsigned char* p_palette, class cBGRA p_colour); // nearest palette entry
	int GetSurfaceDesc(D3DSURFACE_DESC* p_desc, IDirect3DSurface8* p_surface);
	void CopyMipToSurface(int p_level, cBitmap* p_source, sTextureEntry* p_entry, D3DLOCKED_RECT* p_rect);
	void GetLightData(int p_id, D3DLIGHT8** p_out);
	void SetLightTransform(int p_id, const Vector* p_position, const Vector* p_direction, float p_range);
	sLightSlot* GetLightSlot(int p_id);
	float GetDirectionalLightIntensity();
	int CreateVideoTexture(cTexture* p_texture);
	void ReleaseDeviceResources();
	void SetViewRect(const D3DVIEWPORT8* p_viewport);
	void SetGroupMaterial(cRenderGroup& p_group); // sets up the group's material
	void SetStageTextureTransform(cTextureBlend* p_ref, int p_stage);
	void UpdateBumpMapVertices(cRenderGroup* p_call);
	void ApplyMaterial(int p_index);
	unsigned char* AllocParticleVertices();
	void FlushParticles();
	void SetDrawFlags(sRenderEffects p_flags); // displayrender.cpp, expanded in VTable0x4c
	void SetGeometry(cD3DVertexBuffer* p_source, cPrimitiveBuffer* p_indices); // displayrender.cpp, both draw virtuals
	HRESULT DrawGroup(cRenderGroup* p_call, cPrimitiveBuffer* p_indices);      // displayrender.cpp, VTable0x4c (2 sites)
	int ClipOverlay(sOverlayProps& p_props); // clips an overlay (PS2 cPS2Renderer::ClipOverlay); this unused
	// Sets the vertex stream (0 = none) and the vertex shader, skipping what is already set. Must stay a
	// header inline: it is both expanded and emitted out of line.
	// FUNCTION: LEGORACERS2 0x4e0d40
	void SetVertexStream(int p_buffer, int p_stride, int p_shader)
	{
		if (p_buffer == 0) {
			m_streamSource = 0;
			if (m_vertexShader != p_shader) {
				m_vertexShader = p_shader;
				m_device->SetVertexShader(p_shader);
			}
		}
		else if (m_streamSource != p_buffer) {
			m_streamSource = p_buffer;
			m_device->SetStreamSource(0, (IDirect3DVertexBuffer8*) p_buffer, p_stride);
			if (m_vertexShader != p_shader) {
				m_vertexShader = p_shader;
				m_device->SetVertexShader(p_shader);
			}
		}
	}
	void BindTexture(int p_slot); // bind texture slot p_slot to stage 0. UNSURE-NAME
	void SetClampedTexture(int p_value);
	void SetVertexFormat(int p_format, DWORD p_fvf);
	void SetStageTexture(int p_stage, int p_index);
	void SetUntexturedStages();
	int ValidateMaterial(sMaterial* p_material, cRenderGroup* p_group, int p_flag);
	int SupportsDotProduct3();
	int FUN_004dff90();
	void FUN_00479030(); // empty on PC (FOLDED; the render pass calls it)
	unsigned int FUN_004dffa0();
	void RefreshSkyBoxTextures();
	int EnumTextureFormats();
	int CreateSystemTexture(cTexture* p_texture, int p_flag);
	int RestoreDeviceResources();
	void SetLinearFiltering(int p_value);
	void SetupTerrainResources(int p_value);
	void WriteTerrainTile(char** p_cursor, sMapGrid* p_mip, int p_level, int* p_indexPos, int* p_vertexBase, int p_mode);

	// Vertex / index buffer management.
	int ReuseVertexBuffer(int p_flags, int p_count, int p_texCount, int p_dynamic, cD3DVertexBuffer* p_vertexBuffer);
	sD3DVertexBuffer* AllocateVertexBuffer(int p_flags, int p_count, int p_texCount, int p_dynamic);
	unsigned int GetFVF(unsigned int p_flags, int p_texCount); // FVF for the vertex flags
	int GetFVFVertexSize(unsigned int p_fvf);                             // vertex size of an FVF

	// 0x0004 - 0x04fc: cRenderer
	int m_addressModes[16];                       // 0x04fc D3DTEXTUREADDRESS by texture tiling bits
	sDisplayTransforms m_transforms;              // 0x053c
	sViewRect m_view;                             // 0x078c the current viewport rectangle
	IDirect3D8* m_d3d;                            // 0x07ac
	IDirect3DDevice8* m_device;                   // 0x07b0
	int m_adapter;                                // 0x07b4 -1 = not chosen
	D3DPRESENT_PARAMETERS m_presentParams;        // 0x07b8
	eVideoRAMScheme m_videoRAMScheme;                   // 0x07ec
	DWORD m_behaviorFlags;                        // 0x07f0 D3DCREATE_*
	int m_fullscreen;                             // 0x07f4
	D3DDISPLAYMODE m_mode;                        // 0x07f8
	D3DFORMAT GetModeFormat() { return m_mode.Format; } // UNSURE-NAME
	int m_bpp;                                    // 0x0808
	int m_mirrored;                               // 0x080c
	int m_loadingTexture;                               // 0x0810 texture index or -1
	UINT m_textureMem;                            // 0x0814
	int m_unk0x818;                               // 0x0818
	DWORD m_totalPhys;                            // 0x081c
	sAdapterInfo* m_curAdapter;                   // 0x0820
	sTextureEntry* m_textureFormats[16];          // 0x0824 chosen entries of m_entries: [0-7] plain, [8-15] compressed
	sAdapterInfo m_adapters[10];                  // 0x0864
	int m_numAdapters;                            // 0x38d4
	cTexture m_textures[800];                     // 0x38d8
	int m_whiteTexture;                           // 0x22cd8 4x4 white texture slot
	int m_textureRedirection[800];                // 0x22cdc
	int m_numEntries;                             // 0x2395c
	sTextureEntry m_entries[0x40];                // 0x23960
	sViewportSlot m_viewports[16];               // 0x24360 saved viewports
	int m_fullScreenViewport;                     // 0x24520
	int m_currentViewport;                        // 0x24524 index into m_viewports
	D3DMATERIAL8 m_drawMaterial;                  // 0x24528 the material being drawn, as SetMaterial gets it (filled from
	                                              //   the cMaterial; Power is tested as bits). UNSURE-NAME
	DWORD m_vbUsage;                              // 0x2456c 0 or D3DUSAGE_WRITEONLY
	int m_stencilBufferPresent;                             // 0x24570
	int m_unk0x24574;                             // 0x24574
	sFloat4 m_ambientValues;                      // 0x24578; the ambient colour as floats
	char m_unk0x24588[0x24598 - 0x24588];         // 0x24588
	D3DCOLOR m_ambientColour;                     // 0x24598 D3DRS_AMBIENT (SetAmbientColour packs it from floats). UNSURE-NAME
	int m_unk0x2459c;                             // 0x2459c
	D3DMATERIAL8 m_material;                       // 0x245a0 (Diffuse 0x245a0, Ambient 0x245b0 = the clear colour, ... Power 0x245e0)
	int m_unk0x245e4;                             // 0x245e4
	cDisplayCounters m_counters;                       // 0x245e8
	cMaterialList m_materialList;                 // 0x25148
	cD3DVertexBuffer m_vertexBufferObjects[5000];    // 0x28768
	sD3DVertexBuffer m_vertexBuffers[0x80];       // 0x8a1e8
	cD3DPrimitiveBuffer m_indexBuffers[5000];         // 0x8b3e8
	sD3DAlloc m_allocs[0x40];                     // 0xc5d68
	unsigned int m_skyBoxClearsZBuffer;           // 0xc6268
	int m_fillMode;                               // 0xc626c D3DFILL_SOLID, D3DFILL_WIREFRAME with "/wireframe"
	int m_specularEnabled;                        // 0xc6270
	int m_materialColourOverride;                             // 0xc6274
	D3DCOLORVALUE m_overrideColour;               // 0xc6278 SetMaterialColourOverride's colour (0..1). UNSURE-NAME
	int m_transparencyOverride;                             // 0xc6288
	eTransparencyType m_overrideTransparency;     // 0xc628c
	sLightSlot m_lights[32];                      // 0xc6290
	int m_numLights;                              // 0xc7090 highest used slot + 1
	sDisplayLightDir m_lightDir;                  // 0xc7094 direction the lighting comes from (VTable0x3c)
	int m_mapTransformsSet;                       // 0xc70a0
	sMatrixSlot m_mapTransforms[10];              // 0xc70a4 (the constructor clears 10, SetGroupMaterial 9)
	DWORD m_renderStates[0xac];                   // 0xc734c cache, indexed by D3DRENDERSTATETYPE
	int m_stageTextures[8];                      // 0xc75fc cache: the texture slot bound to each stage
	int m_streamSource;                           // 0xc761c
	int m_vertexShader;                           // 0xc7620
	DWORD m_stageStates[8][32];                   // 0xc7624 cache, [stage][D3DTEXTURESTAGESTATETYPE]
	int m_primVertexFormat;                       // 0xc7a24 vertex format of the last RenderPolygon primitive
	unsigned short m_drawEffects;                 // 0xc7a28 flags of the draw call VTable0x4c is drawing
	char m_unk0xc7a2a[0xc7a2c - 0xc7a2a];         // 0xc7a2a
	float m_customAlpha;                          // 0xc7a2c
	cDisplayMovieTexture m_movieTextures[4];      // 0xc7a30
	int m_unk0xc7ec0;                             // 0xc7ec0
	int m_nvidia;                                 // 0xc7ec4 NVIDIA chip with a known device id
	int m_stencilUsedByContours;                  // 0xc7ec8; contour passes own the stencil buffer. UNSURE-NAME
	int m_unk0xc7ecc;                             // 0xc7ecc
	int m_resourcesLoaded;                        // 0xc7ed0; device resources exist. UNSURE-NAME
	int m_createImmediately;                      // 0xc7ed4; set in the editor: create device objects at once. UNSURE-NAME
	int m_terrainMaterial;                        // 0xc7ed8 material id of the terrain
	int m_numVertices;                            // 0xc7edc
	IDirect3DVertexBuffer8* m_terrainVertexBuffer; // 0xc7ee0
	IDirect3DVertexBuffer8* m_terrainProcessedBuffer; // 0xc7ee4
	cPrimitiveBuffer* m_terrainIndexBuffer;       // 0xc7ee8 index buffer of the terrain
	cVertexBuffer* m_pShadowBuffer;               // 0xc7eec shadow volume vertices (PS2 GetShadowBuffer)
	cPrimitiveBuffer* m_shadowIndexBuffer;        // 0xc7ef0 index buffer of quads (3000 quads)
	int m_numParticleVertices;                    // 0xc7ef4
	IDirect3DVertexBuffer8* m_particleVertexBuffer; // 0xc7ef8
	cPrimitiveBuffer* m_particleIndexBuffer;      // 0xc7efc index buffer of quads (512 quads)
	unsigned char* m_particleVertices;            // 0xc7f00 locked vertex data
	cTextureBlends m_primitiveBlends;             // 0xc7f04 (= cTextureBlends), constructor expanded
};

// Sets a render state if it changed. Must stay a header inline with an int value: the int -> DWORD conversion
// decides where calls to it are expanded.
// FUNCTION: LEGORACERS2 0x4adfe0
inline void cDisplay::SetRenderState(D3DRENDERSTATETYPE p_state, int p_value)
{
	if (m_renderStates[p_state] != p_value) {
		m_renderStates[p_state] = p_value;
		m_device->SetRenderState(p_state, p_value);
	}
}

// The display instance at 0x58b140 (defined in display.cpp; its constructor is 0x4ab9e0).
extern cDisplay g_display;

inline cDisplay* GetDisplay()
{
	return &g_display;
}

void BuildRotationMatrix(const Vector* p_angles, float* p_out); // 4x4 rotation matrix from Euler angles
void MultiplyMatrixInPlace(float* p_a, const float* p_b); // a = a * b (4x4 matrices)

// Out-of-line copy at 0x4ae310 (emitted after its first user, 0x4ae010).
// FUNCTION: LEGORACERS2 0x4ae310
inline void cDisplay::SetTextureStageState(DWORD p_stage, D3DTEXTURESTAGESTATETYPE p_type, DWORD p_value)
{
	DWORD* state = &m_stageStates[0][p_stage << 5 | p_type];
	if (*state != p_value) {
		*state = p_value;
		m_device->SetTextureStageState(p_stage, p_type, p_value);
	}
}

// Depth / stencil formats to try for 16 bit (0x549e00) and 32 bit (0x549e1c) colour depths.
struct sDepthFormats {
	int m_formats[6];
	int m_count;
};
extern sDepthFormats g_depthFormats16;
extern sDepthFormats g_depthFormats32;

unsigned int GetChannelLostBits(unsigned int p_max);

extern const int g_d3dPrimitiveTypes[6];
extern IDirect3DSurface8* g_savedRenderTarget;
extern D3DVIEWPORT8* g_savedViewport;
extern HRESULT g_createDeviceResult;
extern HRESULT g_createCubeTextureResult;
extern sDisplayOptions* gpDisplayChars;

#endif // DISPLAY_H

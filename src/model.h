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
#include "vertexbuffer.h"
#include "primitivebuffer.h"
#include "textureblend.h"
#include "bgra.h" // cBGRA (SetBGRA, ConvertHSVToBGR)

class cModel;
struct cRenderGroup;
struct sRenderGroupEntry;
struct sSimpleList;
struct cActiveLights;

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

inline void cPrimitiveBuffer::FUN_inline_AddIndices(const unsigned short* p_src, int p_count)
{
	FUN_inline_Memcpy(m_currentIndices, p_src, p_count * 2);
	m_currentIndices += p_count;
}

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

// sMaterialColourValue from a cBGRA (0..255 per channel). Inlined; the cBGRA temporary it is called with lives
// until the end of the call, so every int-to-float temporary of the body interferes with it (0x490e50, 0x4914b0).
inline void SetBGRA(sMaterialColourValue& p_dst, const cBGRA& p_c)
{
	p_dst.m_r = p_c.m_red * (1.0f / 255.0f);
	p_dst.m_g = p_c.m_green * (1.0f / 255.0f);
	p_dst.m_b = p_c.m_blue * (1.0f / 255.0f);
	p_dst.m_a = p_c.m_alpha * (1.0f / 255.0f);
}

// Material description handed to the renderer's LoadMaterial (create a material): a
// D3DMATERIAL8 (0x44 bytes) followed by the opacity, the blend flag, a name and a callback. The
// callers build it on the stack (0x58 bytes); the inline constructor clears the three fields
// 0x4be050 clears.
// SIZE 0x58
struct sMaterialInfo {
	sMaterialInfo()
	{
		m_transparencyType = 0;
		m_pCallback = 0;
		m_animName = 0;
	}

	void SetAnimName(char* p_name);
	void Convert(sMaterialParams p_params);
	sMaterialInfo* FUN_004be320(); // clear the blend flag, callback and name (the constructor's stores, out of line)
	// Address of the first dword of the D3DMATERIAL8 part that differs from p_other, or 0 (inline; 0x4c05e0).
	int* FindDifference(const sMaterialInfo* p_other)
	{
		int* a = (int*) this;
		int* b = (int*) p_other;
		int* end = (int*) &m_animName;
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
	float m_transparency;                 // 0x44 opacity
	int m_transparencyType;                   // 0x48 nonzero = blended
	char m_animName;                  // 0x4c name (8 bytes); nonzero = in the list at 0xa0
	char m_unk0x4d[7];
	tMaterialCallback m_pCallback;     // 0x54 callback
};

// A material slot of the renderer (0x7d of them at cRenderer::m_unk0x88).
// SIZE 0x5c
struct sUnk0x4c06d0 : public sMaterialInfo {
	void FUN_004fb7f0(void* p_out); // copies the material into a D3DMATERIAL8
	void FUN_004c0510(const sMaterialInfo* p_desc, unsigned char p_shared);
	int FUN_004c05e0(const sMaterialInfo* p_desc);
	int FUN_004c0670(tMaterialCallback p_callback); // PS2? cMultiFrameTexture::SetAnimationFrame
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

	virtual int Initialise(const char* p_name) = 0;  // init (0x49a640 / 0x4c0070)
	virtual int Load() = 0;                    // load (0x4bfd70 / 0x4c00c0)
	virtual void Update() = 0;                   // VTable0x08: per-frame update (- / 0x4c03c0)
	virtual void Remove() = 0;                   // release (0x4c0050 / 0x4c0450)
	virtual int IsAnimated() = 0;                    // VTable0x10: animated (0 / 1)
	virtual void SetAnimationFrame(unsigned int p_pos) = 0; // VTable0x14: set the position (- / 0x4c04a0)
	virtual int UsesDefaultSkyBox() = 0;                    // VTable0x18: returns 0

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


// Types of the renderer interface (declared in display.h, d3dbuffer.h, texture.h, terrain2.h).
struct sColour3;
struct sColour4;
struct sViewport; // camera.h
struct cBitmap; // image.h
class cTexture;
struct sOverlayProps;
struct sDisplayStats;
struct sPrimitive;
class cParticle;
class cTerrain2;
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
	void MakeSphere(cRenderGroup*& p_out, int p_material, int p_texture, int p_count, float p_radius, float p_vscale);

	virtual int Init() = 0; // 0x000
	virtual void Shutdown() = 0; // 0x004
	virtual int SetLoadingState(int p_mode) = 0; // 0x008
	virtual int BeginRendering() = 0; // 0x00c
	virtual void FinishRendering() = 0; // 0x010
	virtual void SyncDraw() {} // 0x014
	virtual void FilterScreen() {} // 0x018
	virtual void SetBackgroundColour(sColour4) = 0; // 0x01c
	virtual int EraseBackSurface(int p_flags) = 0; // 0x020
	virtual int DisplayBackSurface() = 0; // 0x024
	virtual void SetProjectionMatrix(float, float, float, float, float, int) = 0; // 0x028
	virtual void SetWorldMatrix(const Matrix*, const Vector*) = 0; // 0x030
	virtual void SetWorldMatrix(const Quaternion* p_rot, const Vector* p_pos) = 0; // 0x02c
	virtual void SetNoWorldMatrix() = 0; // 0x034
	virtual void SetViewMatrix(const Matrix*, const Vector*) = 0; // 0x038
	virtual void SetupLights(const Vector* p_pos, float p_range, int p_computeDir, cActiveLights& p_lights) = 0; // 0x03c PS2 SetupLights
	virtual void* GetGlobalLightDirection() = 0; // 0x040
	virtual cVertexBuffer* CreateVertexBuffer(int p_flags, int p_count, int p_texCount, int p_dynamic) = 0; // 0x044 PS2 CreateVertexBuffer
	virtual void FinaliseRenderGroup(cRenderGroup& p_group) = 0; // 0x048 PS2 FinaliseRenderGroup
	virtual void ProcessAndRenderGeometry(cRenderGroup& p_group) = 0; // 0x04c PS2 ProcessAndRenderGeometry
	virtual void ProcessAndRenderGeometryNoSetup(cRenderGroup& p_group) = 0; // 0x050 PS2 ProcessAndRenderGeometryNoSetup
	virtual int ProcessPoint(const float* p_in, float* p_out) = 0; // 0x054
	virtual float GetProjectedSize(float p_a, float p_b) = 0; // 0x058
	virtual void TransformVector(const float* p_in, float* p_out) = 0; // 0x05c
	virtual float TransformAndProject(const Vector* p_pos, float* p_out) = 0; // 0x060
	virtual float TransformProjectAndScale(const float* p_in, float* p_out) = 0; // 0x064
	virtual void CalculateMatrices() = 0; // 0x068
	virtual int DoesMapTypeUseAlphaChannel(int p_value) = 0; // 0x06c
	virtual int DoesMapTypeHaveCoordSet(int p_value) = 0; // 0x070
	virtual int DoesMapTypeModifyVertices(int p_value) = 0; // 0x074
	virtual int IsEffectAvailable(int) = 0; // 0x078
	virtual int IsStencilBufferPresent() { return 0; } // 0x07c
	virtual void CreateRenderSetup(cRenderGroup& p_group) = 0; // 0x080 PS2 CreateRenderSetup
	virtual void CreateBumpMapDirections(cRenderGroup& p_group) = 0; // 0x084 PS2 CreateBumpMapDirections
	virtual void SetStencilBuffer(int) = 0; // 0x088
	virtual void SetStencilWrites(int) = 0; // 0x08c
	virtual void SetStencilTestOp(unsigned int) = 0; // 0x090
	virtual void SetStencilWriteOp(int, unsigned int, int) = 0; // 0x094
	virtual void SetZBuffer(int) = 0; // 0x098
	virtual void SetZBufferBias(unsigned int) = 0; // 0x09c
	virtual void SetZBufferWriteOnly() = 0; // 0x0a0
	virtual void SetSkyBoxClearsZBuffer(int) = 0; // 0x0a4
	virtual int SkyBoxClearsZBuffer() = 0; // 0x0a8
	virtual int SunIsVisibleAt(float p_x, float p_y, int* p_visible); // 0x0ac: 0x4abdd0 screen point visibility (returns 0; cDisplay keeps it)
	virtual int CreateViewport(sViewport p_viewport) = 0; // 0x0b0 create a viewport, returns its handle
	virtual void SetViewport(int p_handle, sViewport p_viewport) = 0; // 0x0b4 move a viewport
	virtual void SetCurrentViewport(int) = 0; // 0x0b8
	virtual void DeleteViewport(int) = 0; // 0x0bc
	virtual void SetMaterialColourOverride(sColour4 p_colour) = 0; // 0x0c0
	virtual void RemoveMaterialColourOverride() = 0; // 0x0c4
	virtual void SetTransparency(int) = 0; // 0x0c8
	virtual void SetTransparencyOverride(int) = 0; // 0x0cc
	virtual void RemoveTransparencyOverride() = 0; // 0x0d0
	virtual int CreateTexture(int p_mode, int p_id, unsigned int p_width, unsigned int p_height, unsigned int p_levels, int* p_out, unsigned int p_flag) = 0; // 0x0d4
	virtual int CreateMipMaps(const char* p_name, const char* p_ext, cTGABitmap* p_image) = 0; // 0x0d8
	virtual int CreateNormalMap(const char* p_name, cTGABitmap* p_image) = 0; // 0x0dc
	virtual int UploadTexture(int p_id, cTGABitmap& p_source, int p_type, char* p_name) = 0; // 0x0e0
	virtual void RemoveTexture(int p_index) = 0; // 0x0e4
	virtual int AreCubeTexturesAvailable() = 0; // 0x0e8
	virtual int UploadCubeTexture(int p_id, cTGABitmap& p_source, char* p_name, int p_mode) = 0; // 0x0ec
	virtual void SetRenderTarget(cTexture*) = 0; // 0x0f0
	virtual void RenderOverlay(sOverlayProps* p_sprite, cTextureBlends& p_blends) = 0; // 0x0f4 PS2 RenderOverlay(sOverlayProps&, cTextureBlends&)
	virtual void RenderTerrain(cTerrain2* p_terrain) = 0; // 0x0f8
	virtual void GetTerrainGeometry(cTerrain2* p_terrain, float* p_out, const float* p_points, int p_count, cRenderGroup& p_group, int p_mode) = 0; // 0x0fc PS2 GetTerrainGeometry
	virtual cPrimitiveBuffer* CreatePrimitiveBuffer(ePrimitiveType p_type, int p_count) = 0; // 0x100 PS2 CreatePrimitiveBuffer
	virtual void SetFog(int) = 0; // 0x104
	virtual void SetFogColour(sColour3 p_colour) = 0; // 0x108
	virtual void SetFogRange(int, int) = 0; // 0x10c
	virtual unsigned int GetAdditionalVertexFlags(unsigned char p_flags) = 0; // 0x110
	virtual cTexture* GetTexture(int p_index) = 0; // 0x114
	virtual cTextureObject* CreateAVIVideoFile(char* p_name, int p_load) = 0; // 0x118
	virtual void SetupTextureRedirection(int p_index, int p_value) = 0; // 0x11c
	virtual int SetTextureCoordModifier(cTextureBlend* p_blend, int p_modifier) = 0; // 0x120 PS2 SetTextureCoordModifier(cTextureBlend*, eTextureModifier)
	virtual void SetRenderPipeline(int p_mode) = 0; // 0x124
	virtual float GetCustomAlpha() = 0; // 0x128
	virtual void SetCustomAlpha(float p_value) = 0; // 0x12c
	virtual void GetPerformanceStats(sDisplayStats* p_out) = 0; // 0x130
	virtual unsigned int GetMaxTextureSize() = 0; // 0x134
	virtual void RenderLineList(const void*, int) = 0; // 0x138
	virtual void RenderTriangleList(const void*, int) = 0; // 0x13c
	virtual void RenderPolygon(sPrimitive* p_prim) = 0; // 0x140
	virtual void SetupParticleRendering(int, int, float, float) = 0; // 0x144
	virtual void RenderParticle(cParticle& p_particle) = 0; // 0x148 PS2 RenderParticle
	virtual void RenderParticleSetup(cParticle& p_particle) = 0; // 0x14c PS2 RenderParticleSetup
	virtual void RenderShadowVolume(int) = 0; // 0x150
	virtual void RenderShadow() = 0; // 0x154
	virtual cVertexBuffer* GetShadowBuffer() = 0; // 0x158 PS2 GetShadowBuffer
	virtual int InitialisePlatformSpecificGeometry(cFile* p_file, cModel* p_model, int p_tag, int p_size, int p_unique, int p_unk) = 0; // 0x15c load a model chunk (P2G0) in the renderer's format
	virtual void DeletePlatformSpecificGeometry(cModel* p_model) = 0; // 0x160 forget a model that is being destroyed
	virtual int GetPlatformSpecificGeometry(int, int, int) = 0; // 0x164
	virtual void SetMapTypeTransform(int, const Matrix*, const Vector*) = 0; // 0x168
	virtual unsigned int GetNumScreenResolutions() = 0; // 0x16c
	virtual void GetScreenResolution(unsigned int p_mode, int* p_width, int* p_height, int* p_bpp, int* p_refresh) = 0; // 0x170
	virtual int SetScreenResolution(int p_width, int p_height, int p_bpp, int p_refresh) = 0; // 0x174
	virtual int UseHighResolutionTextures() { return 0; } // 0x178
	virtual void SetMirrored(int) {} // 0x17c
	virtual void SetLoadingTexture(int) {} // 0x180
	virtual int GetVideoRAMScheme() { return 1; } // 0x184
	virtual void SetVideoRAMScheme(int) {} // 0x188
	virtual int DegradeVideoRAMScheme() { return 0; } // 0x18c
	virtual int UsesShadowVolumes() { return 0; } // 0x190
	virtual int GetTextureMemory() { return 0; } // 0x194
	virtual int UsingHardwareTransformation() { return 0; } // 0x198

	float FUN_inline_Size(float p_dist, float p_radius) { return GetProjectedSize(p_radius, p_dist); }

	int GetZOrder(const Vector* p_pos); // PS2 GetZOrder(const Vector*)
	void RenderLink(sRenderGroupEntry& p_entry); // draw one render group entry
	int InitialiseGeneric();
	void FUN_004be330();
	void AddTerrainToShadowList(cObject* p_object);
	void InitialiseProjectedShadows();
	void ShutdownProjectedShadows();
	void RenderShadowTexture(cRenderObject& p_inst); // draw the projected shadow of an instance (shadow unit)
	int GetZOrder(float p_dist);
	sUnk0x4c06d0* GetMaterial(int p_id);
	cTextureObject* CreateTGATexture(const char* p_name, eMapType p_type, int p_index, int p_mode, int p_flags, int p_load);
	int LoadMaterial(const sMaterialParams& p_params, int p_shared); // create a material from sMaterialParams
	int LoadMaterial(const sMaterialInfo& p_desc, int p_shared);      // create a material; returns its id
	cTextureObject* CreateMultiFrameTexture(const char* p_name, int p_load);     // find or create an .IFL sequence
	int LoadTexture(const char* p_name, int p_a, int p_b, int p_c, int p_d); // load a texture
	void SetDefaultEnvironmentMap(const struct cModelResources& p_resources, int p_value); // find the six sky box faces
	sUnk0x4c06d0* GetMaterial(unsigned char* p_name);
	cBGRA ConvertHSVToBGR(int p_hue, int p_saturation, int p_value); // ConvertHSVToBGR (PS2): hue (0..359) to a colour, by value
	void RegisterMaterialAnimator(unsigned char* p_name, tMaterialCallback p_callback);
	void FUN_004c1150(tMaterialCallback p_callback);
	void UnloadTexture(int p_id, int p_flag);
	sModelTextureEntry* GetTextureBind(int p_id, int p_flags);
	sModelTextureEntry* GetTextureBind(cTextureObject* p_object);
	int GetTextureIndex(cTextureObject* p_object, short p_flags);
	void LoadTexture(int p_id);
	void UnloadMaterial(int p_id);
	void RemoveTerrainFromShadowList(cObject* p_object);
	void SetDelayedTextureLoading(int p_flag);
	void FUN_004c0910(); // texture.cpp // PS2? cRenderer::UpdateResources
	void SetOptions(int p_level, int p_quality, int p_compression); // 0x4bec30 (rendergroupcache.cpp): detail / quality / compression levels

	cRenderGroupCacheA m_cacheA;     // 0x04 PS2 SortedCache
	cRenderGroupCacheB m_cacheB;     // 0x2c PS2 GroupedCache
	cRenderGroupCacheC m_cacheC;     // 0x54 PS2 ShadowCache
	cRenderGroupCache* m_caches[3];  // 0x7c PS2 pCaches: the caches above (flushed in the order 1, 2, 0)
	sUnk0x4c06d0* m_pMaterials;    // 0x88 materials, 0x5c each
	sModelTextureEntry* m_pBaseTextures;   // 0x8c texture list
	int m_numBaseTextures;              // 0x90 count
	int m_pMultiFrameTextures;              // 0x94 the 0x20 cMultiFrameTexture (texture.h), 0x194 bytes each
	sModelTextureEntry** m_pAnimatedTextures;  // 0x98 entries whose object has VTable0x10 nonzero
	int m_numAnimatedTextures;              // 0x9c count
	sUnk0x4c06d0** m_pAnimatedMaterials;   // 0xa0
	int m_numAnimatedMaterials;              // 0xa4 count
	sMaterialHook* m_pMaterialAnimators;   // 0xa8
	int m_numMaterialAnimators;              // 0xac count
	int m_delayedTextureLoading;              // 0xb0 1: defer loading textures
	cTextureObject* m_pHashTable[0x100]; // 0xb4 last texture created per name hash
	cRenderGroup* m_pShadowRenderGroup;     // 0x4b4 shadow quad mesh
	int m_shadowMaterialIndex;             // 0x4b8 its material
	int m_shadowTextureIndex;             // 0x4bc its texture
	int m_numProjectedShadows;             // 0x4c0 reference count
	sSimpleList* m_pShadowTerrains;    // 0x4c4 list of objects
	int m_lastRenderPipeState;             // 0x4c8 current draw mode
	cRenderObject* m_pLastRenderObject;       // 0x4cc instance being drawn
	int m_detailLevel;             // 0x4d0 detail level
	int m_qualityLevel;             // 0x4d4
	int m_compressionLevel;             // 0x4d8
	int m_defaultSkyBox;             // 0x4dc 1: sky box faces found
	int m_defaultSkyBoxTextures[6];          // 0x4e0 sky box face texture ids
	int m_defaultEnvironmentMap;             // 0x4f8
	void AddTexture(cTextureObject* p_texture, int p_index); // PS2, unreferenced (no PC code) (hdr28)
	void UnloadAllTextures(); // PS2, unreferenced (no PC code) (hdr28)
	int LoadMaterial(int p_id); // PS2, unreferenced (no PC code) (hdr29)
};


inline float FUN_inline_Abs(float p_value)
{
	*(int*) &p_value &= 0x7fffffff;
	return p_value;
}

// cCullingPlanes and the camera at gpCurrentCamera: camera.h.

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

// SIZE 0x3c
struct cRenderGroup {
#ifdef LR2_MODEL_UNIT
	cRenderGroup();
#else
	// match-only: the original inlines this constructor in every unit except model.cpp (see model.cpp)
	cRenderGroup() : m_numFaces(0), m_numVertices(0), m_material(0), m_pBumpData(0), m_pVertexBuffer(0), m_pPrimitiveBuffer(0) {}
#endif
	~cRenderGroup();
	cRenderGroup& CopyWithOffset(const cRenderGroup& p_other, const Vector& p_offset);
	cRenderGroup& operator=(const cRenderGroup& p_other);

	cTextureBlend* FUN_inline_FindLayer(int p_id)
	{
		for (short i = 0; i < m_layers.m_numEffects; i++) {
			if (m_layers.m_blends[i].m_effect == p_id) {
				return &m_layers.m_blends[i];
			}
		}

		return 0;
	}

	// Field accessors (the original reloads the mesh pointer for every field and narrows the int arguments at
	// the store).
	void FUN_inline_SetVertices(cVertexBuffer* p_vertices) { m_pVertexBuffer = p_vertices; }
	void FUN_inline_SetIndices(cPrimitiveBuffer* p_indices) { m_pPrimitiveBuffer = p_indices; }
	cVertexBuffer* FUN_inline_GetVertices() { return m_pVertexBuffer; }
	cPrimitiveBuffer* FUN_inline_GetIndices() { return m_pPrimitiveBuffer; }
	void FUN_inline_SetNumPrims(int p_count) { m_numFaces = (short) p_count; }
	void FUN_inline_SetNumVertices(int p_count) { m_numVertices = (short) p_count; }
	void FUN_inline_SetMaterial(int p_material) { m_material = (short) p_material; }
	int FUN_inline_GetMaterial() { return m_material; }
	int FUN_inline_GetNumPrims() { return m_numFaces; }                     // aitrack.cpp, spline.cpp
	cTextureBlends* FUN_inline_GetLayers() { return &m_layers; }         // pickupmanager.cpp
	void FUN_inline_SetFlag(int p_flag) { m_flags.m_word |= p_flag; }
	// The flag word as the PS2 Effects bits, by value (the renderer's draw re-reads the whole word at each test).
	sRenderEffects GetEffects() const { return *(const sRenderEffects*) &m_flags; }
	unsigned short FUN_inline_GetNumVertices() const { return m_numVertices; }
	// Number of indices that draw m_numFaces primitives of the given type (PS2 cRenderGroup::GetNumIndices,
	// Rendering.cpp; no default: platform-specific primitives are not counted).
	int GetNumIndices(ePrimitiveType p_type)
	{
		int count;
		switch (p_type) {
		case tTriangleListPrimitive:
			count = m_numFaces * 3;
			break;
		case tTriangleStripPrimitive:
		case tTriangleFanPrimitive:
			count = m_numFaces + 2;
			break;
		case tLineListPrimitive:
			count = m_numFaces << 1;
			break;
		case tLineStripPrimitive:
			count = m_numFaces + 1;
			break;
		case tPointListPrimitive:
			count = m_numFaces;
			break;
		}
		return count;
	}

	unsigned short m_numFaces;      // 0x00 PS2 NumFaces
	unsigned short m_numVertices;      // 0x02 PS2 NumVertices
	short m_material;               // 0x04 material
	sModelMeshFlags m_flags;       // 0x06
	void* m_pBumpData;               // 0x08
	cVertexBuffer* m_pVertexBuffer;  // 0x0c
	cPrimitiveBuffer* m_pPrimitiveBuffer;   // 0x10
	cTextureBlends m_layers;     // 0x14
	void FindSupportVertex(const Vector& p_dir, Vector& p_out, float& p_dot) const; // PS2, unreferenced (no PC code) (hdr28)
	void Setup(int p_a, int p_b, unsigned short* p_indices, int p_count, cVertexBuffer* p_buffer); // PS2, unreferenced (no PC code) (hdr28)
};

// SIZE 0x14
struct sModelGroup {
	sModelGroup();
	void Delete();

	int m_type;        // 0x00
	int m_maxEdgeLength;        // 0x04
	int m_numMeshes;      // 0x08
	Vector* m_pPositions;     // 0x0c per-mesh offsets
	cRenderGroup* m_meshes; // 0x10
};

// Bounding box: the 8 corners, their centre and radius. The name is a guess.
// SIZE 0x74
struct sModelBounds {
	sModelBounds() : m_unk0x60(1), m_radius(0) {}
	// No PS2 symbol (a one-line getter is inlined everywhere); the radius is copied box to box through the FPU.
	float GetRadius() const { return m_radius; }
	int IsCircular() const { return m_unk0x60; } // PS2 cBoundingBox::Circular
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
	int m_unk0x60;      // 0x60 cleared when the box is flat (x/z extents differ by more than 2x) PS2? Circular
	Vector m_centre;     // 0x64
	float m_radius;     // 0x70
};

// Shadow data of a model, see 0x4c5bb0 (which builds one with the same inline constructor).
// SIZE 0x38
class sShadowInfo {
public:
	sShadowInfo()
		: m_pEdges(0), m_pNormals(0), m_numEdges(0), m_numNormals(0), m_visible(1), m_width(1.0f), m_length(1.0f),
		  m_offset(0.0f), m_unk0x20(0.0f), m_unk0x24(0.0f), m_textureIndex(-1), m_projected(0), m_volumes(0), m_instance(0)
	{
	}

	sShadowInfo* operator=(const sShadowInfo& p_other); // copy, shadow unit
	void SetDimensions(sModelBounds& p_bounds, float p_a, float p_b); // fit the projected shadow to the bounds
	void SetNoOffset();                                            // clear the centre
	void GetCorners(Vector* p_out);                                // the four corners of the projected shadow

	char* m_pEdges; // 0x00 edges (sShadowEdge, 0x24 bytes each), "Shadow edge info"
	char* m_pNormals; // 0x04 face normals (Vector each), "Shadow face info"
	int m_numEdges;   // 0x08 edge count
	int m_numNormals;   // 0x0c face count
	int m_visible;   // 0x10 shadow enabled
	float m_width; // 0x14 half width of the projected shadow
	float m_length; // 0x18 half depth of the projected shadow
	float m_offset; // 0x1c centre x (float: x87 uses in 0x4c7740 / 0x4c75d0, typeaudit ta2)
	float m_unk0x20; // 0x20 centre y
	float m_unk0x24; // 0x24 centre z PS2? Corners
	int m_textureIndex;   // 0x28 texture id, -1 = the renderer's default
	unsigned int m_projected; // 0x2c bit per user: the texture was loaded for that user
	unsigned int m_volumes; // 0x30 bit per user: that user owns the edge / face data
	int m_instance;   // 0x34 number of users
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
	cRenderSkin(cModel* p_model, cFile& p_file);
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

	void Initialise(int p_count0, int p_count1);
	void Shutdown();
	void UnloadResources();
	void Reset();
	int GetTexture(int p_index) const;
	int GetMaterial(int p_index) const;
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

// The lights chosen for a placed object by the renderer's SetupLights (slot 0x3c): a mask of the lights
// that are on (-1 = not chosen yet) and the direction the lighting comes from. PS2 cActiveLights (DWARF:
// LightMask, GlobalDirection). Its constructor is inline; the out-of-line copy 0x43b880 is called where
// the nested inline share runs out (0x43b550).
// SIZE 0x10
struct cActiveLights {
	// FUNCTION: LEGORACERS2 0x43b880
	cActiveLights() : m_lightMask(-1), m_globalDirection(0.0f, 0.0f, 0.0f) {}

	unsigned int m_lightMask;  // 0x00
	Vector m_globalDirection; // 0x04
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
	cTextureBlend m_unk0xac;        // 0xac layer override, m_unk0x00 == -1 = none
	sUnk0x48Flags m_unk0xb4;   // 0xb4
	float m_unk0xb8;           // 0xb8
	float m_unk0xbc;           // 0xbc distance to the camera?
	int m_unk0xc0;             // 0xc0 opacity (float), 0 = opaque
	char m_unk0xc4[0x0c];      // 0xc4
	int m_unk0xd0;             // 0xd0
	cActiveLights m_unk0xd4;   // 0xd4 active lights
};

// SIZE 0x48
class cModel {
public:
	cModel()
		: m_magic(0x324c444d), m_globalLight(0), m_radius(0), m_groups(0), m_pSortedDetail(0), m_bounds(0), m_pRenderSkin(0),
		  m_pPlatformSpecificGeometry(0), m_numGroups(0), m_allowFading(1), m_shadow(0), m_pCollData(0), m_collDataLen(0)
	{
	}
	~cModel();

	void Render(cRenderObject& p_inst);
	void RenderDirectly(cRenderObject& p_obj) const; // PS2 RenderDirectly(cRenderObject&) const
	void ResetCollData(cUnk0x4fa8f0* p_data, unsigned int p_size);
	static cModel* FUN_004a7d40(const char* p_name, int p_collision, int p_unique, int p_unk); // PS2? cModel::Read

	// Mip selection (PS2 cModel statics, LR2.MAP Models.cpp; set by cRenderer::SetOptions). PS2 MAX_RADIUS is
	// declared as there; PC code takes 25.0 from the shared constant pool, so no definition here.
	static const float MAX_RADIUS;
	static float MipScreenSize; // instances whose screen size is below it draw their second group
	static int NoMipping;       // 1: the lowest detail levels (radius > 25 still uses the far group)
	int ReadCollisionData(cFile& p_file, unsigned int p_tag, int p_size);
	void ReadModel(const char* p_name, cFile& p_file, int p_unique, int p_unk);
	inline void FUN_inline_SetBounds(const struct sModelBoundsRecord& p_box, float p_angle);
	void FinaliseRenderGroups();
	cModel& operator=(const cModel& p_other);
	void ReplaceTexture(int p_old, int p_new);
	void SetShadowable(int p_a, const char* p_b, int p_c);
	void RenderShadowVolume(cRenderObject& p_instance) const;
	sModelGroup* FUN_inline_FindGroup(int p_type)
	{
		for (int i = 0; i < m_numGroups; i++) {
			if (m_groups[i].m_type == p_type) {
				sModelGroup* group = &m_groups[i];
				if (group != 0) {
					return group;
				}

				break;
			}
		}

		return 0;
	}
	void ProduceShadowInfo(int p_a, const char* p_b);                              // shadow unit
	void DeleteShadowInfo();                                              // shadow unit
	void BuildShadowVolume(cRenderObject& p_inst) const;                              // draw the shadow volume, shadow unit
	void ReadShadowInfo(cFile& p_file, unsigned int p_tag, int p_size); // "SHA0" chunk, shadow unit
	// Bounding radius setter. Not in the PS2 symbols (always inlined); 0x4b5a60 copies its constant through the
	// FPU (rule X58), so the original stored it through a float parameter.
	void FUN_inline_SetRadius(float p_radius) { m_radius = p_radius; }

	unsigned int m_magic;                // 0x00 "MDL2"
	int m_globalLight;               // 0x04
	float m_radius;              // 0x08
	sModelGroup* m_groups;       // 0x0c
	sModelGroup* m_pSortedDetail;      // 0x10 replaces m_groups when drawing translucent
	sModelBounds* m_bounds;      // 0x14
	cRenderSkin* m_pRenderSkin;     // 0x18
	int m_pPlatformSpecificGeometry;               // 0x1c
	int m_numGroups;             // 0x20
	int m_allowFading;               // 0x24
	sShadowInfo* m_shadow;          // 0x28
	cModelResources m_resources; // 0x2c
	int m_unitInertiaTensor;               // 0x34
	int m_unk0x38;               // 0x38
	int m_unk0x3c;               // 0x3c
	cUnk0x4fa8f0* m_pCollData;     // 0x40 collision data
	unsigned int m_collDataLen;      // 0x44 collision data size
	void CalculateBoundingBox(Vector& p_min, Vector& p_max, Vector& p_centre, float& p_radius); // PS2, unreferenced (no PC code) (hdr28)
	void FindSupportVertex(const Vector& p_dir, Vector& p_out) const; // PS2, unreferenced (no PC code) (hdr28)
	void ReplaceTexture(const char* p_old, const char* p_new); // PS2, unreferenced (no PC code) (hdr28)
	void WriteShadowInfo(cFile& p_file); // PS2, unreferenced (no PC code) (hdr28)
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

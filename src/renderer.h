#ifndef RENDERER_H
#define RENDERER_H

// Abstract renderer interface (cRenderer, gpRenderer), materials, texture base class, and cRenderGroup.
// Split out of model.h so low-level rendering units (display, displayrender, renderstate) do not pull
// game-object / camera / physics headers.

#include "rendergroupcache.h" // cRenderer's caches
#include "vertexbuffer.h"
#include "primitivebuffer.h"
#include "textureblend.h"
#include "rgba.h"
#include "bgra.h" // cBGRA (SetBGRA, ConvertHSVToBGR)
#include "viewport.h" // cRect (CreateViewport / SetViewport)

// PS2 eTransparencyType (cRenderer::SetTransparency).
enum eTransparencyType {
	tNotTransparent = 0,
	tAdditiveAlpha = 1,
	tAdditiveColour = 2,
	tSaturativeAlpha = 3,
	tSaturativeColour = 4,
	tSubtractiveAlpha = 5,
	tSubtractiveColour = 6,
	tAdditiveAlphaOptimised = 7,
	tNumTransparencyModes = 8
};

// PS2 eRenderPipeline (cRenderer::LastRenderPipeState).
enum eRenderPipeline {
	tGenericRendering = 0,
	tShadowMapRendering = 1,
	tUndoShadowMapRendering = 2,
	tShadowVolumeRendering = 3,
	tUndoShadowVolumeRendering = 4,
	tParticleRendering = 5,
	tUndoParticleRendering = 6,
	tPolygonRendering = 7,
	tUndoPolygonRendering = 8,
	tOverlayRendering = 9,
	tUndoOverlayRendering = 10,
	tContourRendering = 11,
	tNextContourRendering = 12,
	tUndoContourRendering = 13,
	tUndoLastPipelineState = 14
};

// PS2 eVideoRAMScheme (cRenderer::SetVideoRAMScheme).
enum eVideoRAMScheme {
	tVRAMHighQuality = 0,
	tVRAMNormalQuality = 1,
	tVRAMNoAntiAliasing = 2,
	tVRAMLowerSurfaces = 3,
	tVRAMCompressAppropriate = 4,
	tVRAMCompressAll = 5,
	tVRAMLowerScreenResolution = 6,
	tVRAMLowerMIPLevel = 7,
	tVRAMInsufficient = 8
};

class cFile;
class cModel;
class cObject;
class cRenderObject;
class cVertexBuffer;
class Vector;
struct Matrix;
struct Quaternion;
struct cRenderGroup;
struct sRenderGroupEntry;
struct sSimpleList;
struct cActiveLights;
struct cModelResources;
struct sColour3;
struct sColour4;
struct cBitmap; // image.h
struct cTGABitmap; // image.h
class cTexture;
struct sOverlayProps;
struct sDisplayStats;
struct sPrimitive;
class cParticle;
class cTerrain2;
class cTextureObject;
class cRenderer;

extern cRenderer* gpRenderer; // PS2 cRenderer* gpRenderer (display.cpp: the display g_display)

// Copy p_size bytes: dwords with rep movsd, then the 0-3 tail bytes (PS2 fmemcpy, inline; hand-written assembly).
inline void fmemcpy(void* p_dst, const void* p_src, int p_size)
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
	fmemcpy(m_currentIndices, p_src, p_count * 2);
	m_currentIndices += p_count;
}

// Material returned by the renderer's GetMaterial. The name is a guess.
struct cMaterial;
// p_mode of a material callback: Draw from cDisplay as the material is selected, Update and PreUpdate once a frame
// (cRenderer::UpdateResources), Create when the material is made. UNSURE-NAME
enum eMaterialCallbackMode {
	tMaterialCallbackDraw = 0,
	tMaterialCallbackUpdate = 1,
	tMaterialCallbackCreate = 2,
	tMaterialCallbackPreUpdate = 3
};
typedef void (*tMaterialCallback)(cMaterial* p_material, int p_mode);

// Four colour bytes (passed by value inside sMaterialParams): cRGBA.
typedef cRGBA sMaterialColour;

// Compact material description, passed by value (0x1c bytes) to sMaterialInfo::Convert
// (call sites 0x4be050, 0x4ec2c0, 0x4f82c0, 0x4a8140).
// SIZE 0x1c
struct sMaterialParams {
	// Clears the blend flag (the model loader's record before reading it, 0x4c81e0; cTerrain2's material among its
	// member initialisers).
	sMaterialParams() { m_blend = tNotTransparent; }

	eTransparencyType m_blend;  // 0x00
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
		m_transparencyType = tNotTransparent;
		m_pCallback = 0;
		m_animName = 0;
	}

	void SetAnimName(char* p_name);
	void Convert(sMaterialParams p_params);
	sMaterialInfo* Init(); // the constructor's stores, out of line. UNSURE-NAME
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
	float m_transparency;            // 0x44 opacity
	eTransparencyType m_transparencyType; // 0x48 nonzero = blended
	char m_animName;                 // 0x4c name (8 bytes); nonzero = in the list at 0xa0
	char m_unk0x4d[7];
	tMaterialCallback m_pCallback;   // 0x54 callback
};

// PS2 cMaterial: a material slot of the renderer (0x7d of them at cRenderer::m_unk0x88).
// SIZE 0x5c
struct cMaterial : public sMaterialInfo {
	cMaterial* AddRef() // op63: was a file-local copy in texture.cpp. UNSURE-NAME
	{
		m_referenceCount++;
		return this;
	}
	void CopyToD3DMaterial(void* p_out); // copies the material into a D3DMATERIAL8. UNSURE-NAME
	void Allocate(const sMaterialInfo* p_desc, unsigned char p_shared); // PS2 name
	int IsMaterialTheSame(const sMaterialInfo* p_desc); // PS2 name
	int SetUpdateCallback(tMaterialCallback p_callback); // PS2 name
	int RemoveUpdateCallback(tMaterialCallback p_callback); // PS2 name

	char m_inUse;     // 0x58 PS2 InUse
	char m_shared;    // 0x59 PS2 Shared (may be returned for an identical description)
	short m_referenceCount; // 0x5a PS2 ReferenceCount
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

	virtual int Initialise(const char* p_name) = 0;         // init (0x49a640 / 0x4c0070)
	virtual int Load() = 0;                                 // load (0x4bfd70 / 0x4c00c0)
	virtual void Update() = 0;                              // VTable0x08: per-frame update (- / 0x4c03c0)
	virtual void Remove() = 0;                              // release (0x4c0050 / 0x4c0450)
	virtual int IsAnimated() = 0;                           // VTable0x10: animated (0 / 1)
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

// Stencil test / write settings (type names from the PS2 SetStencilTestOp / SetStencilWriteOp signatures; the
// enumerator names are ours, from the Direct3D values cDisplay maps them to). UNSURE-NAME
enum eStencilTestOp {
	tStencilTestNever,
	tStencilTestLess,
	tStencilTestEqual,
	tStencilTestLessEqual,
	tStencilTestGreater,
	tStencilTestNotEqual,
	tStencilTestGreaterEqual,
	tStencilTestAlways
};

// UNSURE-NAME
enum eStencilTestResult {
	tStencilFail,
	tStencilZFail,
	tStencilPass
};

// UNSURE-NAME
enum eStencilWriteOp {
	tStencilWriteKeep,
	tStencilWriteZero,
	tStencilWriteReplace,
	tStencilWriteIncrementClamp,
	tStencilWriteDecrementClamp,
	tStencilWriteInvert,
	tStencilWriteIncrement,
	tStencilWriteDecrement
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
	virtual int CreateViewport(cRect p_viewport) = 0; // 0x0b0 create a viewport, returns its handle
	virtual void SetViewport(int p_handle, cRect p_viewport) = 0; // 0x0b4 move a viewport
	virtual void SetCurrentViewport(int) = 0; // 0x0b8
	virtual void DeleteViewport(int) = 0; // 0x0bc
	virtual void SetMaterialColourOverride(sColour4 p_colour) = 0; // 0x0c0
	virtual void RemoveMaterialColourOverride() = 0; // 0x0c4
	virtual void SetTransparency(eTransparencyType) = 0; // 0x0c8
	virtual void SetTransparencyOverride(eTransparencyType) = 0; // 0x0cc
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
	virtual void GetTerrainGeometry(cTerrain2* p_terrain, Vector* p_out, const Vector* p_points, int p_count, cRenderGroup& p_group, int p_mode) = 0; // 0x0fc PS2 GetTerrainGeometry
	virtual cPrimitiveBuffer* CreatePrimitiveBuffer(ePrimitiveType p_type, int p_count) = 0; // 0x100 PS2 CreatePrimitiveBuffer
	virtual void SetFog(int) = 0; // 0x104
	virtual void SetFogColour(sColour3 p_colour) = 0; // 0x108
	virtual void SetFogRange(int, int) = 0; // 0x10c
	virtual unsigned int GetAdditionalVertexFlags(unsigned char p_flags) = 0; // 0x110
	virtual cTexture* GetTexture(int p_index) = 0; // 0x114
	virtual cTextureObject* CreateAVIVideoFile(char* p_name, int p_load) = 0; // 0x118
	virtual void SetupTextureRedirection(int p_index, int p_value) = 0; // 0x11c
	virtual int SetTextureCoordModifier(cTextureBlend* p_blend, int p_modifier) = 0; // 0x120 PS2 SetTextureCoordModifier(cTextureBlend*, eTextureModifier)
	virtual void SetRenderPipeline(eRenderPipeline p_mode) = 0; // 0x124
	virtual float GetCustomAlpha() = 0; // 0x128
	virtual void SetCustomAlpha(float p_value) = 0; // 0x12c
	virtual void GetPerformanceStats(sDisplayStats* p_out) = 0; // 0x130
	virtual unsigned int GetMaxTextureSize() = 0; // 0x134
	virtual void RenderLineList(const void*, int) = 0; // 0x138
	virtual void RenderTriangleList(const void*, int) = 0; // 0x13c
	virtual void RenderPolygon(sPrimitive* p_prim) = 0; // 0x140
	virtual void SetupParticleRendering(int, eTransparencyType, float, float) = 0; // 0x144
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
	virtual eVideoRAMScheme GetVideoRAMScheme() { return tVRAMNormalQuality; } // 0x184
	virtual void SetVideoRAMScheme(eVideoRAMScheme) {} // 0x188
	virtual int DegradeVideoRAMScheme() { return 0; } // 0x18c
	virtual int UsesShadowVolumes() { return 0; } // 0x190
	virtual int GetTextureMemory() { return 0; } // 0x194
	virtual int UsingHardwareTransformation() { return 0; } // 0x198

	float FUN_inline_Size(float p_dist, float p_radius) { return GetProjectedSize(p_radius, p_dist); }

	int GetZOrder(const Vector* p_pos); // PS2 GetZOrder(const Vector*)
	void RenderLink(sRenderGroupEntry& p_entry); // draw one render group entry
	int InitialiseGeneric();
	void ShutdownGeneric(); // PS2 name: frees what InitialiseGeneric made
	void AddTerrainToShadowList(cObject* p_object);
	void InitialiseProjectedShadows();
	void ShutdownProjectedShadows();
	void RenderShadowTexture(cRenderObject& p_inst); // draw the projected shadow of an instance (shadow unit)
	int GetZOrder(float p_dist);
	cMaterial* GetMaterial(int p_id);
	cTextureObject* CreateTGATexture(const char* p_name, eMapType p_type, int p_index, int p_mode, int p_flags, int p_load);
	int LoadMaterial(const sMaterialParams& p_params, int p_shared); // create a material from sMaterialParams
	int LoadMaterial(const sMaterialInfo& p_desc, int p_shared);      // create a material; returns its id
	cTextureObject* CreateMultiFrameTexture(const char* p_name, int p_load);     // find or create an .IFL sequence
	int LoadTexture(const char* p_name, int p_a, int p_b, int p_c, int p_d); // load a texture
	void SetDefaultEnvironmentMap(const struct cModelResources& p_resources, int p_value); // find the six sky box faces
	cMaterial* GetMaterial(unsigned char* p_name);
	cBGRA ConvertHSVToBGR(int p_hue, int p_saturation, int p_value); // ConvertHSVToBGR (PS2): hue (0..359) to a colour, by value
	void RegisterMaterialAnimator(unsigned char* p_name, tMaterialCallback p_callback);
	void UnregisterMaterialAnimator(tMaterialCallback p_callback); // PS2 name
	void UnloadTexture(int p_id, int p_flag);
	sModelTextureEntry* GetTextureBind(int p_id, int p_flags);
	sModelTextureEntry* GetTextureBind(cTextureObject* p_object);
	int GetTextureIndex(cTextureObject* p_object, short p_flags);
	void LoadTexture(int p_id);
	void UnloadMaterial(int p_id);
	void RemoveTerrainFromShadowList(cObject* p_object);
	void SetDelayedTextureLoading(int p_flag);
	void UpdateResources(); // PS2 name: per-frame texture and material animation
	void SetOptions(int p_level, int p_quality, int p_compression); // 0x4bec30 (rendergroupcache.cpp): detail / quality / compression levels

	cRenderGroupCacheA m_cacheA;     // 0x04 PS2 SortedCache
	cRenderGroupCacheB m_cacheB;     // 0x2c PS2 GroupedCache
	cRenderGroupCacheC m_cacheC;     // 0x54 PS2 ShadowCache
	cRenderGroupCache* m_caches[3];  // 0x7c PS2 pCaches: the caches above (flushed in the order 1, 2, 0)
	cMaterial* m_pMaterials;      // 0x88 materials, 0x5c each
	sModelTextureEntry* m_pBaseTextures;   // 0x8c texture list
	int m_numBaseTextures;                 // 0x90 count
	int m_pMultiFrameTextures;             // 0x94 the 0x20 cMultiFrameTexture (texture.h), 0x194 bytes each
	sModelTextureEntry** m_pAnimatedTextures;  // 0x98 entries whose object has VTable0x10 nonzero
	int m_numAnimatedTextures;                 // 0x9c count
	cMaterial** m_pAnimatedMaterials;       // 0xa0
	int m_numAnimatedMaterials;                // 0xa4 count
	sMaterialHook* m_pMaterialAnimators;       // 0xa8
	int m_numMaterialAnimators;                // 0xac count
	int m_delayedTextureLoading;               // 0xb0 1: defer loading textures
	cTextureObject* m_pHashTable[0x100];       // 0xb4 last texture created per name hash
	cRenderGroup* m_pShadowRenderGroup;        // 0x4b4 shadow quad mesh
	int m_shadowMaterialIndex;                 // 0x4b8 its material
	int m_shadowTextureIndex;                  // 0x4bc its texture
	int m_numProjectedShadows;                 // 0x4c0 reference count
	sSimpleList* m_pShadowTerrains;            // 0x4c4 list of objects
	eRenderPipeline m_lastRenderPipeState;     // 0x4c8 current draw mode
	cRenderObject* m_pLastRenderObject;        // 0x4cc instance being drawn
	int m_detailLevel;                         // 0x4d0 detail level
	int m_qualityLevel;                        // 0x4d4
	int m_compressionLevel;                    // 0x4d8
	int m_defaultSkyBox;                       // 0x4dc 1: sky box faces found
	int m_defaultSkyBoxTextures[6];            // 0x4e0 sky box face texture ids
	int m_defaultEnvironmentMap;               // 0x4f8
	void AddTexture(cTextureObject* p_texture, int p_index); // PS2, unreferenced (no PC code) (hdr28)
	void UnloadAllTextures(); // PS2, unreferenced (no PC code) (hdr28)
	int LoadMaterial(int p_id); // PS2, unreferenced (no PC code) (hdr29)
};

inline float FUN_inline_Abs(float p_value)
{
	*(int*) &p_value &= 0x7fffffff;
	return p_value;
}

// The flag word of a mesh (low byte: flags, bit 8: hidden while the model's centre is outside the frustum). It
// clears itself: the original orders this store against the mesh constructor's other stores, which is what a
// member object's constructor gives (vc6_scheduling.md 7.5).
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

struct sModelMeshFlags {
	sModelMeshFlags() : m_word(0) {}

	union {
		short m_word;
		sRenderEffects m_effects; // the same word bit by bit
	};
};

// The flag word bit by bit: per-draw render-state overrides (PS2 DWARF sRenderEffects, the type of PS2
// cRenderGroup::Effects: 2-byte bitfield struct, same bit order). sModelMeshFlags below holds the same word.
// SIZE 0x2

// SIZE 0x3c
struct cRenderGroup {
	// FUNCTION: LEGORACERS2 0x4a8e70
	cRenderGroup() : m_numFaces(0), m_numVertices(0), m_material(0), m_pBumpData(0), m_pVertexBuffer(0), m_pPrimitiveBuffer(0) {}
	~cRenderGroup();
	cRenderGroup& CopyWithOffset(const cRenderGroup& p_other, const Vector& p_offset);
	cRenderGroup& operator=(const cRenderGroup& p_other);

	cTextureBlend* FUN_inline_FindLayer(int p_id) { return m_layers.FUN_inline_FindBlend(p_id); } // op63: delegates (model.cpp's form)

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
	unsigned short FUN_inline_GetNumPrims() const { return m_numFaces; }    // aitrack.cpp, spline.cpp, displayrender.cpp (the draw widens it: unsigned short)
	// Opens the group's index buffer for p_count indices (op63: was a file-local copy in aitrack.cpp and spline.cpp;
	// no PS2 symbol, inlined everywhere). UNSURE-NAME.
	int OpenIndices(int p_count, int p_flag) { return FUN_inline_GetIndices()->Open(0, p_count, p_flag); }
	// The PS2 Effects NoClipping bit of the flag word (op63: was model.cpp's file-local SetMeshHidden). UNSURE-NAME.
	void SetNoClipping(int p_value) { m_flags.m_effects.m_noClipping = p_value; }
	cTextureBlends* FUN_inline_GetLayers() { return &m_layers; }         // pickupmanager.cpp
	void FUN_inline_SetFlag(int p_flag) { m_flags.m_word |= p_flag; }
	// The flag word as the PS2 Effects bits, by value (the renderer's draw re-reads the whole word at each test).
	sRenderEffects GetEffects() const { return m_flags.m_effects; }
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
	unsigned short m_numVertices;   // 0x02 PS2 NumVertices
	short m_material;               // 0x04 material
	sModelMeshFlags m_flags;        // 0x06
	void* m_pBumpData;              // 0x08
	cVertexBuffer* m_pVertexBuffer; // 0x0c
	cPrimitiveBuffer* m_pPrimitiveBuffer; // 0x10
	cTextureBlends m_layers;        // 0x14
	void FindSupportVertex(const Vector& p_dir, Vector& p_out, float& p_dot) const; // PS2, unreferenced (no PC code) (hdr28)
	void Setup(int p_a, int p_b, unsigned short* p_indices, int p_count, cVertexBuffer* p_buffer); // PS2, unreferenced (no PC code) (hdr28)
};

#endif // RENDERER_H

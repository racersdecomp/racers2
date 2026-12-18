#include "app.h"
#include "asmmem.h" // LR2_DEAD_DEBUG_ASM
#include "display.h"
#include "maths.h"
#include "memmanager.h"
#include "model.h"
#include "overlayprops.h"
#include "particle.h" // cParticle (RenderParticle / RenderParticleSetup)
#include "window.h"
#include "textureuv.h"

#include <math.h>
#include <string.h>
#include <windows.h>


// A float read through its bit pattern, as the original does: ordered compares of non-negative values and
// zero tests (the material Power, particle sizes). Inherent: the original compiles these to integer cmp / test.
#define FLOAT_BITS(p_f) (*(int*) &(p_f))

// Hand-written fill (same macro as in display.cpp): constant size, value replicated into bytes.
#define FILL_MEMORY(p_dst, p_value, p_size, p_label)                                              \
	{                                                                                              \
		void* fillDst = (p_dst);                                                                   \
		__asm mov edx, p_size __asm mov ecx, p_value __asm and ecx, 0xff __asm mov eax, ecx       \
		__asm shl ecx, 8 __asm or eax, ecx __asm shl ecx, 8 __asm or eax, ecx __asm shl ecx, 8     \
		__asm or eax, ecx __asm mov ecx, edx __asm mov edi, fillDst __asm shr ecx, 2              \
		__asm jecxz p_label##_bytes __asm rep stosd __asm p_label##_bytes: __asm mov ecx, edx      \
		__asm and ecx, 3 __asm je p_label##_done __asm rep stosb __asm p_label##_done:             \
	}

// Same fill with a global destination named directly in the asm (`mov edi, offset g`), no local.
#define FILL_MEMORY_GLOBAL(p_dst, p_value, p_size, p_label)                                       \
	{                                                                                              \
		__asm mov edx, p_size __asm mov ecx, p_value __asm and ecx, 0xff __asm mov eax, ecx       \
		__asm shl ecx, 8 __asm or eax, ecx __asm shl ecx, 8 __asm or eax, ecx __asm shl ecx, 8     \
		__asm or eax, ecx __asm mov ecx, edx __asm mov edi, offset p_dst __asm shr ecx, 2         \
		__asm jecxz p_label##_bytes __asm rep stosd __asm p_label##_bytes: __asm mov ecx, edx      \
		__asm and ecx, 3 __asm je p_label##_done __asm rep stosb __asm p_label##_done:             \
	}

// Hand-written copy: the source pointer lives in a local (which the compiler puts in a dead
// parameter slot), the size is an immediate, dwords first and then the remaining bytes.
#define COPY_MEMORY(p_dst, p_src, p_size, p_label)                                               \
	{                                                                                              \
		void* copySrc = (p_src);                                                                   \
		__asm mov edx, p_size __asm mov edi, p_dst __asm mov ecx, edx __asm mov esi, copySrc       \
		__asm shr ecx, 2 __asm jecxz p_label##_bytes __asm rep movsd __asm p_label##_bytes:        \
		__asm mov ecx, edx __asm and ecx, 3 __asm je p_label##_done __asm rep movsb                \
		__asm p_label##_done:                                                                      \
	}

// As COPY_MEMORY, but the destination is also kept in a local.
#define COPY_MEMORY2(p_dst, p_src, p_size, p_label)                                              \
	{                                                                                              \
		void* copySrc = (p_src);                                                                   \
		void* copyDst = (p_dst);                                                                   \
		__asm mov edx, p_size __asm mov edi, copyDst __asm mov ecx, edx __asm mov esi, copySrc     \
		__asm shr ecx, 2 __asm jecxz p_label##_bytes __asm rep movsd __asm p_label##_bytes:        \
		__asm mov ecx, edx __asm and ecx, 3 __asm je p_label##_done __asm rep movsb                \
		__asm p_label##_done:                                                                      \
	}

// As COPY_MEMORY2 with a global as the source.
#define COPY_GLOBAL(p_dst, p_src, p_size, p_label)                                                \
	{                                                                                              \
		void* copyDst = (p_dst);                                                                   \
		__asm mov edx, p_size __asm mov edi, copyDst __asm mov ecx, edx __asm mov esi, offset p_src \
		__asm shr ecx, 2 __asm jecxz p_label##_bytes __asm rep movsd __asm p_label##_bytes:        \
		__asm mov ecx, edx __asm and ecx, 3 __asm je p_label##_done __asm rep movsb                \
		__asm p_label##_done:                                                                      \
	}

// Stores one matrix element. The by-value parameter keeps the copy on the FPU. Name UNSURE.
inline void SetMatrixElement(float* p_dst, float p_value)
{
	*p_dst = p_value;
}


// The matrices are D3DMATRIX structs: a struct global of 8 bytes or more is 8-aligned, which starts this
// unit's .data at 0x54add0 (a float array would start 4 bytes earlier).
// GLOBAL: LEGORACERS2 0x54add0
D3DMATRIX g_unk0x54add0 = {1.0f, 0, 0, 0, 0, -1.0f, 0, 0, 0, 0, 1.0f, 0, 0, 0, 0, 1.0f};

// GLOBAL: LEGORACERS2 0x54ae10
D3DTRANSFORMSTATETYPE g_textureTransformStates[8] = {D3DTS_TEXTURE0, D3DTS_TEXTURE1, D3DTS_TEXTURE2, D3DTS_TEXTURE3,
	D3DTS_TEXTURE4, D3DTS_TEXTURE5, D3DTS_TEXTURE6, D3DTS_TEXTURE7}; // UNSURE-NAME

// GLOBAL: LEGORACERS2 0x54ae30
D3DMATRIX g_unk0x54ae30 = {0.25f, 0, 0, 0, 0, 0.25f, 0, 0, 0, 0, 1.0f, 0, 0.5f, 0.5f, 0, 1.0f};

// GLOBAL: LEGORACERS2 0x54ae70
D3DMATRIX g_unk0x54ae70 = {0.5f, 0, 0, 0, 0, 0.5f, 0, 0, 0, 0, 1.0f, 0, 0.5f, 0.5f, 0, 1.0f};

// GLOBAL: LEGORACERS2 0x536bc4
const float g_unk0x536bc4 = 400.0f;

// GLOBAL: LEGORACERS2 0x536bac
const int g_d3dPrimitiveTypes[6] = {4, 5, 6, 2, 3, 1}; // D3DPRIMITIVETYPE per our primitive type. UNSURE-NAME

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x67bc78
sDisplayStats g_displayStats;

// original: the eight globals below have explicit zero initialisers; VC6 puts such variables at the
// end of the unit's .bss in declaration order, matching the original's 0x67bd58-0x67bd74 run (the
// end compares of RenderPolygon's vertex loops name 0x67bd58).
// Four bytes at 0x67bd54 that no code references. RenderPolygon's flatVerts[3] runs 0x67bd00-0x67bd54
// (push 0x67bd00, 3 x 0x1c) and its loop ends on 0x67bd58, so the original unit declares one more
// variable here: a global that nothing uses, or one only compiled-out debug code used. Its name and
// type cannot be recovered. It is real storage, not a code pad.
// GLOBAL: LEGORACERS2 0x67bd54
int g_unk0x67bd54 = 0;

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x67bd58
HRESULT g_clearResult = 0;

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x67bd5c
DWORD g_lastStatsTime = 0;

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x67bd60
float g_normalColourAngle = 0; // UpdateBumpMapVertices normal-colour rotation angle

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x67bd64
float g_textureScrollAngle = 0; // UpdateBumpMapVertices texture-scroll rotation angle

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x67bd68
IDirect3DSurface8* g_savedRenderTarget = 0;

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x67bd6c
D3DVIEWPORT8* g_savedViewport = 0;

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x67bd70
eRenderPipeline g_renderPipeline = tGenericRendering; // last SetRenderPipeline mode

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x67bd74
int g_stencilRef = 0; // stencil reference of SetRenderPipeline modes 11 / 12

// Second part of the Direct3D renderer, 0x4dc570 - 0x4e1930: render-state helpers, the matrix
// stack, projection setup and the sprite vertex batch. Starts with the maths.h thunk (0x4dc570)
// and initialiser (0x4dc580), which are not annotated. Functions of more than 600 bytes are left
// as stubs elsewhere. Names are guesses.

// FUNCTION: LEGORACERS2 0x4dc590
void cDisplay::SetLinearFiltering(int p_linear)
{
	unsigned int i;
	if (p_linear == 1) {
		for (i = 0; i < 8; i++) {
			if ((m_curAdapter->m_caps.TextureFilterCaps & D3DPTFILTERCAPS_MAGFLINEAR) != 0) {
				SetTextureStageState(i, D3DTSS_MAGFILTER, 2);
			}
			if ((m_curAdapter->m_caps.TextureFilterCaps & D3DPTFILTERCAPS_MINFLINEAR) != 0) {
				SetTextureStageState(i, D3DTSS_MINFILTER, 2);
			}
		}
	}
	else {
		for (i = 0; i < 8; i++) {
			if ((m_curAdapter->m_caps.TextureFilterCaps & D3DPTFILTERCAPS_MAGFPOINT) != 0) {
				SetTextureStageState(i, D3DTSS_MAGFILTER, 1);
			}
			if ((m_curAdapter->m_caps.TextureFilterCaps & D3DPTFILTERCAPS_MINFPOINT) != 0) {
				SetTextureStageState(i, D3DTSS_MINFILTER, 1);
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4dc6e0
void cDisplay::SetFog(int p_value)
{
	if (p_value == 1) {
		SetRenderState(D3DRS_FOGENABLE, 1);
	}
	else {
		SetRenderState(D3DRS_FOGENABLE, 0);
	}
}

// FUNCTION: LEGORACERS2 0x4dc740
void cDisplay::SetFogColour(sColour3 p_colour)
{
	SetRenderState(D3DRS_FOGCOLOR, (p_colour.m_r << 8 | p_colour.m_g) << 8 | p_colour.m_b);
}

// FUNCTION: LEGORACERS2 0x4dc790
void cDisplay::SetFogRange(int p_start, int p_end)
{
	SetRenderState(D3DRS_FOGSTART, p_start);
	SetRenderState(D3DRS_FOGEND, p_end);
}

// FUNCTION: LEGORACERS2 0x4dc7f0
void cDisplay::SetZBuffer(int p_value)
{
	if (p_value == 1) {
		SetRenderState(D3DRS_ZENABLE, 1);
		SetRenderState(D3DRS_ZWRITEENABLE, 1);
		SetRenderState(D3DRS_ZFUNC, 4);
	}
	else {
		SetRenderState(D3DRS_ZENABLE, 0);
		SetRenderState(D3DRS_ZWRITEENABLE, 0);
	}
}

// FUNCTION: LEGORACERS2 0x4dc8c0
void cDisplay::SetZBufferBias(unsigned int p_value)
{
	if (p_value > 0x10) {
		p_value = 0x10;
	}
	SetRenderState((D3DRENDERSTATETYPE) 0x2f, p_value);
}

// FUNCTION: LEGORACERS2 0x4dc900
void cDisplay::SetZBufferWriteOnly()
{
	SetRenderState(D3DRS_ZWRITEENABLE, 1);
	SetRenderState(D3DRS_ZFUNC, 8);
}

// FUNCTION: LEGORACERS2 0x4dc960
void cDisplay::SetSkyBoxClearsZBuffer(int p_value)
{
	if (p_value) {
		m_skyBoxClearsZBuffer++;
	}
	else {
		m_skyBoxClearsZBuffer--;
	}
}

// FUNCTION: LEGORACERS2 0x4dc990
int cDisplay::SkyBoxClearsZBuffer()
{
	if (m_fillMode != D3DFILL_SOLID) {
		return 0;
	}
	return m_skyBoxClearsZBuffer > 0;
}

// Vertex of a primitive (the original reaches the vertices through an inline accessor: these sites exhaust the
// nested inline share of sPrimitive's constructor, so its vertex array is built by the vector constructor iterator).
static inline sPrimVertex& PrimVertex(sPrimitive& p_prim, int p_index)
{
	return p_prim.m_vertices[p_index];
}

// FUNCTION: LEGORACERS2 0x4dc9b0
int cDisplay::EraseBackSurface(int p_flags)
{
	if (p_flags & 8) {
		IDirect3DSurface8* target;
		// Clear by drawing a black screen-space quad over the whole render target.
		sPrimitive prim;
		D3DSURFACE_DESC desc;
		m_device->GetRenderTarget(&target);
		target->GetDesc(&desc);
		SetRenderPipeline(tPolygonRendering);
		SetZBuffer(0);
		SetRenderState(D3DRS_ZWRITEENABLE, ((unsigned int) p_flags >> 1) & 1);
		if ((p_flags & 4) && m_stencilBufferPresent == 1) {
			SetRenderState(D3DRS_STENCILENABLE, 1);
			SetRenderState(D3DRS_STENCILFUNC, D3DCMP_ALWAYS);
			SetRenderState(D3DRS_STENCILPASS, D3DSTENCILOP_ZERO);
		}
		else {
			SetRenderState(D3DRS_STENCILENABLE, 0);
		}
		float z = m_transforms.m_far;
		PrimVertex(prim, 0).m_z = z;
		PrimVertex(prim, 1).m_z = z;
		PrimVertex(prim, 2).m_z = z;
		PrimVertex(prim, 3).m_z = z;
		float size[2];
		size[0] = (float) (int) desc.Width;
		size[1] = (float) (int) desc.Height;
		PrimVertex(prim, 0).m_colour = 0xff000000;
		PrimVertex(prim, 1).m_colour = 0xff000000;
		PrimVertex(prim, 2).m_colour = 0xff000000;
		PrimVertex(prim, 3).m_colour = 0xff000000;
		prim.m_type = tPrimScreenQuad;
		PrimVertex(prim, 1).m_x = size[0];
		PrimVertex(prim, 3).m_x = size[0];
		PrimVertex(prim, 2).m_y = size[1];
		PrimVertex(prim, 3).m_y = size[1];
		prim.m_blend = tNotTransparent;
		PrimVertex(prim, 0).m_x = 0.0f;
		PrimVertex(prim, 2).m_x = 0.0f;
		PrimVertex(prim, 0).m_y = 0.0f;
		PrimVertex(prim, 1).m_y = 0.0f;
		prim.m_texture = -1;
		PrimVertex(prim, 0).m_u = 0.0f;
		PrimVertex(prim, 1).m_u = 0.0f;
		PrimVertex(prim, 2).m_u = 0.0f;
		PrimVertex(prim, 3).m_u = 0.0f;
		PrimVertex(prim, 0).m_v = 0.0f;
		PrimVertex(prim, 1).m_v = 0.0f;
		PrimVertex(prim, 2).m_v = 0.0f;
		PrimVertex(prim, 3).m_v = 0.0f;
		RenderPolygon(&prim);
		SetZBuffer(1);
		SetRenderPipeline(tUndoPolygonRendering);
	}
	else {
		DWORD flags = 0;
		if (p_flags & 1) {
			flags = D3DCLEAR_TARGET;
		}
		if (p_flags & 2) {
			flags |= D3DCLEAR_ZBUFFER;
		}
		if ((p_flags & 4) && m_stencilBufferPresent == 1) {
			flags |= D3DCLEAR_STENCIL;
		}
		if (flags) {
			SetCurrentViewport(m_fullScreenViewport);
			int b = FloatToInt(m_material.Ambient.b * 255.0f);
			int g = FloatToInt(m_material.Ambient.g * 255.0f);
			int r = FloatToInt(m_material.Ambient.r * 255.0f);
			int a = FloatToInt(m_material.Ambient.a * 255.0f);
			g_clearResult = m_device->Clear(0, NULL, flags, ((a << 8 | r) << 8 | g) << 8 | b, 1.0f, 0);
			if (g_clearResult != 0) {
				return 0;
			}
		}
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x4dccc0
void cDisplay::SetTransparency(eTransparencyType p_mode)
{
	if (m_transparencyOverride == 1) {
		p_mode = m_overrideTransparency;
	}
	if (p_mode == tNotTransparent) {
		SetRenderState(D3DRS_ALPHABLENDENABLE, 0);
		SetRenderState(D3DRS_ALPHATESTENABLE, 1);
		SetRenderState(D3DRS_ZWRITEENABLE, 1);
		return;
	}
	switch (p_mode) {
	case tAdditiveAlpha:
	case tAdditiveAlphaOptimised:
		SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
		SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
		break;
	case tSaturativeAlpha:
		SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
		SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
		break;
	case tAdditiveColour:
		SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ONE);
		SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCCOLOR);
		break;
	case tSaturativeColour:
		SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ONE);
		SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
		break;
	case tSubtractiveColour:
		SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ZERO);
		SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCCOLOR);
		break;
	case tSubtractiveAlpha:
		SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ZERO);
		SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
		break;
	}
	SetRenderState(D3DRS_ALPHABLENDENABLE, 1);
	SetRenderState(D3DRS_ALPHATESTENABLE, 0);
	SetRenderState(D3DRS_ZWRITEENABLE, 0);
}

// FUNCTION: LEGORACERS2 0x4dcf30
void cDisplay::SetGroupMaterial(cRenderGroup& p_group)
{
	cMaterial* material = GetMaterial(p_group.m_material);
	if (m_mapTransformsSet == 1) {
		sMatrixSlot* slot = m_mapTransforms;
		for (int i = 0; i < 9; i++, slot++) {
			slot->m_valid = 0;
		}
		m_mapTransformsSet = 0;
	}
	if (material->m_pCallback != 0) {
		material->m_pCallback(material, tMaterialCallbackDraw);
	}
	material->CopyToD3DMaterial(&m_drawMaterial);
	if (m_materialColourOverride == 1) {
		m_drawMaterial.Power = 0.0f;
		m_drawMaterial.Ambient = m_overrideColour;
		m_drawMaterial.Diffuse = m_overrideColour;
		m_drawMaterial.Emissive = m_overrideColour;
		SetRenderState((D3DRENDERSTATETYPE) 0x94, 0);
		SetRenderState((D3DRENDERSTATETYPE) 0x8d, 0);
	}
	m_device->SetMaterial(&m_drawMaterial);
	int value;
	if (FLOAT_BITS(m_drawMaterial.Power) == 0) {
		value = 0;
	}
	else {
		value = m_specularEnabled;
	}
	SetRenderState((D3DRENDERSTATETYPE) 0x1d, value);
	SetTransparency(material->m_transparencyType);
}

// FUNCTION: LEGORACERS2 0x4dd0b0
void cDisplay::ApplyMaterial(int p_index)
{
	cMaterial* material = GetMaterial(p_index);
	material->CopyToD3DMaterial(&m_drawMaterial);
	m_device->SetMaterial(&m_drawMaterial);
	int value;
	if (FLOAT_BITS(m_drawMaterial.Power) == 0) {
		value = 0;
	}
	else {
		value = m_specularEnabled;
	}
	SetRenderState((D3DRENDERSTATETYPE) 0x1d, value);
	SetTransparency(material->m_transparencyType);
}

// FUNCTION: LEGORACERS2 0x4dd130
int cDisplay::BeginRendering()
{
	if (m_resourcesLoaded != 0) {
		cApplication* app = cApplication::GetApp();
		if (app->RenderInBackground() != 0 || (GetActiveWindow() == g_appState.m_hwnd && IsIconic(g_appState.m_hwnd) == 0)) {
			HRESULT result = m_device->TestCooperativeLevel();
			if (result != D3DERR_DEVICELOST) {
				if (result == D3DERR_DEVICENOTRESET) {
					ReleaseDeviceResources();
					if (m_device->Reset(&m_presentParams) == 0) {
						UploadLights();
						CreateVertexBuffers();
						RestoreDeviceResources();
					}
					m_device->TestCooperativeLevel();
					ResetStates();
				}
				if (m_device->BeginScene() == 0) {
					int value;
					if (m_detailLevel <= 3 && UsingHardwareTransformation() != 1) {
						value = 0;
					}
					else {
						value = 1;
					}
					m_specularEnabled = value;
					SetUntexturedStages();
					return 1;
				}
			}
		}
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x4dd230
void cDisplay::FinishRendering()
{
	m_device->EndScene();
}

// FUNCTION: LEGORACERS2 0x4dd240
void cDisplayCounters::UpdateStats(sDisplayStats* p_out)
{
	DWORD now = timeGetTime();
	if (g_lastStatsTime == 0) {
		FILL_MEMORY_GLOBAL(g_displayStats, 0, 0x18, fill)
	}
	if (now - g_lastStatsTime > 1000) {
		if (g_lastStatsTime != 0) {
			g_displayStats.m_rates[0] = (float) (m_unk0x04 - m_unk0x5b4);
			float count = (float) (m_unk0x00 - m_unk0x5b0);
			g_displayStats.m_rates[1] = count;
			if (g_displayStats.m_rates[0] > 0.0f) {
				count /= g_displayStats.m_rates[0];
			}
			g_displayStats.m_rates[2] = count;
			unsigned int sum = 0;
			for (int i = 0; i < 8; i++) {
				sum += m_unk0x568[i].m_count - m_unk0xb18[i].m_count;
			}
			if (g_displayStats.m_rates[0] > 0.0f) {
				g_displayStats.m_rates[3] = sum / g_displayStats.m_rates[0];
			}
			else {
				g_displayStats.m_rates[3] = sum;
			}
			if (g_displayStats.m_rates[0] > 0.0f) {
				g_displayStats.m_rates[5] = (unsigned int) (m_unk0x5a8.m_count - m_unk0xb58.m_count) / g_displayStats.m_rates[0];
			}
			else {
				g_displayStats.m_rates[5] = (unsigned int) (m_unk0x5a8.m_count - m_unk0xb58.m_count);
			}
		}
		m_unk0x5b0 = m_unk0x00;
		m_unk0x5b4 = m_unk0x04;
		COPY_MEMORY2(m_unk0x5b8, m_unk0x08, 0x560, copy1)
		COPY_MEMORY2(m_unk0xb18, m_unk0x568, 0x40, copy2)
		COPY_MEMORY2(&m_unk0xb58, &m_unk0x5a8, 8, copy3)
		g_lastStatsTime = now;
	}
	*p_out = g_displayStats;
}

// Applies the draw call's render-state overrides. Must stay an inline helper.
inline void cDisplay::SetDrawFlags(sRenderEffects effects)
{
	if (effects.m_noClipping) {
		SetRenderState(D3DRS_CLIPPING, 0);
	}
	if (*(unsigned short*) &effects & 0xfeff) { // any override but no-clipping, as one word
		if (effects.m_noCulling) {
			SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
		}
		if (effects.m_noLighting) {
			SetRenderState(D3DRS_LIGHTING, 0);
		}
		if (effects.m_noZTesting) {
			SetRenderState(D3DRS_ZFUNC, D3DCMP_ALWAYS);
		}
		if (effects.m_noZWriting) {
			SetRenderState(D3DRS_ZWRITEENABLE, 0);
		}
		if (effects.m_zBiased) {
			SetRenderState(D3DRS_ZBIAS, 2);
		}
		if (effects.m_vertexColour) {
			SetRenderState((D3DRENDERSTATETYPE) 0x94, 1);
			SetRenderState((D3DRENDERSTATETYPE) 0x8d, 1);
		}
	}
}

// The vertex buffer's stream source: Direct3D buffer, base vertex index, stride and FVF.
// FUNCTION: LEGORACERS2 0x4dd8d0
inline void cD3DVertexBuffer::GetStreamInfo(sSurfaceInfo* p_out)
{
	p_out->m_vertexBuffer = (int) m_entry->m_buffer;
	p_out->m_baseVertexIndex = m_entryFirst;
	p_out->m_stride = GetVertexSize();
	p_out->m_fvf = m_entry->m_fvf;
}

// Binds a draw call's vertex stream (cached buffer and shader) and its index buffer; shared by
// both draw virtuals (0x4dd460, 0x4dd900).
inline void cDisplay::SetGeometry(cD3DVertexBuffer* p_source, cPrimitiveBuffer* p_indices)
{
	sSurfaceInfo info;
	p_source->GetStreamInfo(&info);
	if (m_streamSource != info.m_vertexBuffer) {
		m_streamSource = info.m_vertexBuffer;
		m_device->SetStreamSource(0, (IDirect3DVertexBuffer8*) info.m_vertexBuffer, info.m_stride);
		if (m_vertexShader != info.m_fvf) {
			m_vertexShader = info.m_fvf;
			m_device->SetVertexShader(info.m_fvf);
		}
	}
	IDirect3DDevice8* device = m_device;
	device->SetIndices((IDirect3DIndexBuffer8*) p_indices->GetHardwareBuffer(), info.m_baseVertexIndex);
}

// Draws a draw call's indexed primitives with the bound stream and indices (VTable0x4c's two
// identical draws; 0x4dd900 writes its own and keeps the result).
inline HRESULT cDisplay::DrawGroup(cRenderGroup* p_call, cPrimitiveBuffer* p_indices)
{
	return m_device->DrawIndexedPrimitive((D3DPRIMITIVETYPE) g_d3dPrimitiveTypes[p_indices->m_primitiveType], 0, p_call->m_numVertices, 0, p_call->m_numFaces);
}

// A material's emissive colour and opacity as a byte colour (the wireframe overlay's colour override,
// PS2 SetMaterialColourOverride(cRGBA)).
static inline sColour4 EmissiveColour(cMaterial* p_material)
{
	sMaterialColourValue emissive = p_material->m_emissive;
	sColour4 colour;
	colour.m_r = FloatToInt(emissive.m_r * 255.0f);
	colour.m_g = FloatToInt(emissive.m_g * 255.0f);
	colour.m_b = FloatToInt(emissive.m_b * 255.0f);
	float alpha = p_material->m_transparency;
	colour.m_a = FloatToInt((1.0f - alpha) * 255.0f);
	return colour;
}

// FUNCTION: LEGORACERS2 0x4dd460
void cDisplay::ProcessAndRenderGeometry(cRenderGroup& p_group)
{
	cD3DVertexBuffer* source = (cD3DVertexBuffer*) p_group.m_pVertexBuffer;
	cPrimitiveBuffer* indices = p_group.m_pPrimitiveBuffer;
	sRenderEffects flags = p_group.GetEffects();
	m_drawEffects = *(unsigned short*) &flags;
	SetDrawFlags(flags);
	SetGroupMaterial(p_group);
	SetGeometry(source, indices);
	if (!p_group.GetEffects().m_noPolygons) {
		if (p_group.m_layers.m_effects & 8) {
			UpdateBumpMapVertices(&p_group);
		}
		unsigned int mask = p_group.m_layers.m_effects;
		sMaterial* material = m_materialList.FindMaterial(mask);
		if (material->m_numPasses > 0) {
			sRenderPass* pass = material->m_passes;
			int count = material->m_numPasses;
			do {
				if (pass->Apply(&p_group.m_layers) == 1) {
					DrawGroup(&p_group, indices);
				}
				pass++;
			} while (--count);
		}
	}
	if (p_group.GetEffects().m_wireframe) {
		// Wireframe overlay in the material's emissive colour.
		cMaterial* material = GetMaterial(p_group.m_material);
		SetMaterialColourOverride(EmissiveColour(material));
		SetRenderState(D3DRS_FILLMODE, D3DFILL_WIREFRAME);
		SetGroupMaterial(p_group);
		SetClampedTexture(-1);
		DrawGroup(&p_group, indices);
		RemoveMaterialColourOverride();
		RemoveTransparencyOverride();
		SetRenderState(D3DRS_FILLMODE, m_fillMode);
	}
	if (m_drawEffects != 0) {
		if (m_drawEffects & 0x20) {
			SetRenderState(D3DRS_CULLMODE, m_mirrored != 0 ? D3DCULL_CW : D3DCULL_CCW);
		}
		if (m_drawEffects & 0x40) {
			SetRenderState(D3DRS_LIGHTING, 1);
		}
		if (m_drawEffects & 8) {
			SetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
		}
		if (m_drawEffects & 0x10) {
			SetRenderState(D3DRS_ZWRITEENABLE, 1);
		}
		if (m_drawEffects & 1) {
			SetRenderState(D3DRS_ZBIAS, 0);
		}
		if (m_drawEffects & 0x200) {
			SetRenderState((D3DRENDERSTATETYPE) 0x94, 0);
			SetRenderState((D3DRENDERSTATETYPE) 0x8d, 0);
		}
	}
	SetRenderState(D3DRS_CLIPPING, 1);
}

// FUNCTION: LEGORACERS2 0x4dd900
void cDisplay::ProcessAndRenderGeometryNoSetup(cRenderGroup& p_group)
{
	cD3DVertexBuffer* source = (cD3DVertexBuffer*) p_group.m_pVertexBuffer;
	cPrimitiveBuffer* indices = p_group.m_pPrimitiveBuffer;
	SetGeometry(source, indices);
	D3DPRIMITIVETYPE type = (D3DPRIMITIVETYPE) g_d3dPrimitiveTypes[indices->m_primitiveType];
	g_clearResult = m_device->DrawIndexedPrimitive(type, 0, p_group.FUN_inline_GetNumVertices(), 0, p_group.FUN_inline_GetNumPrims());
}

// FUNCTION: LEGORACERS2 0x4dd9f0
int cDisplay::ProcessPoint(const float* p_in, float* p_out)
{
	m_transforms.FUN_inline_UpdateProducts();
	if (TransformProjectAndScale(p_in, p_out) > 0.0f && p_out[0] >= 0.0f && p_out[1] >= 0.0f && gpDisplayChars->m_width > p_out[0] && gpDisplayChars->m_height > p_out[1]) {
		return 1;
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x4ddad0
void sDisplayTransforms::Multiply(float* p_dst, const float* p_lhs, const float* p_rhs)
{
	for (int i = 0; i < 4; i++) {
		for (int j = 0; j < 4; j++) {
			p_dst[i * 4 + j] = p_lhs[i * 4 + 0] * p_rhs[0 + j];
			p_dst[i * 4 + j] += p_lhs[i * 4 + 1] * p_rhs[4 + j];
			p_dst[i * 4 + j] += p_lhs[i * 4 + 2] * p_rhs[8 + j];
			p_dst[i * 4 + j] += p_lhs[i * 4 + 3] * p_rhs[12 + j];
		}
	}
}

// FUNCTION: LEGORACERS2 0x4ddb30
float cDisplay::GetProjectedSize(float p_size, float p_depth)
{
	if (p_depth < m_transforms.m_near) {
		p_depth = m_transforms.m_near;
	}
	float focal = m_transforms.m_matrices[3].m_m[0];
	if (m_mirrored == 1) {
		focal = -focal;
	}
	return focal / p_depth * p_size;
}

// Hand-written x87 code in the original (ebp frame, three interleaved dot products): transforms
// p_in by the world * view matrix (m_transforms.m_matrices[5]) of the display object, not of this.
// FUNCTION: LEGORACERS2 0x4ddb70
void cDisplay::TransformVector(const float* p_in, float* p_out)
{
	__asm {
		mov edx, p_in
		mov eax, p_out
		fld dword ptr [edx]
		fmul dword ptr [g_display.m_transforms.m_matrices + 5 * 0x40 + 0x00]
		fld dword ptr [edx]
		fmul dword ptr [g_display.m_transforms.m_matrices + 5 * 0x40 + 0x04]
		fld dword ptr [edx]
		fmul dword ptr [g_display.m_transforms.m_matrices + 5 * 0x40 + 0x08]
		fld dword ptr [edx + 4]
		fmul dword ptr [g_display.m_transforms.m_matrices + 5 * 0x40 + 0x10]
		fld dword ptr [edx + 4]
		fmul dword ptr [g_display.m_transforms.m_matrices + 5 * 0x40 + 0x14]
		fld dword ptr [edx + 4]
		fmul dword ptr [g_display.m_transforms.m_matrices + 5 * 0x40 + 0x18]
		fxch st(2)
		faddp st(5), st
		faddp st(3), st
		faddp st(1), st
		fld dword ptr [edx + 8]
		fmul dword ptr [g_display.m_transforms.m_matrices + 5 * 0x40 + 0x20]
		fld dword ptr [edx + 8]
		fmul dword ptr [g_display.m_transforms.m_matrices + 5 * 0x40 + 0x24]
		fld dword ptr [edx + 8]
		fmul dword ptr [g_display.m_transforms.m_matrices + 5 * 0x40 + 0x28]
		fxch st(2)
		faddp st(5), st
		faddp st(3), st
		faddp st(1), st
		fxch st(2)
		fadd dword ptr [g_display.m_transforms.m_matrices + 5 * 0x40 + 0x30]
		fxch st(1)
		fadd dword ptr [g_display.m_transforms.m_matrices + 5 * 0x40 + 0x34]
		fxch st(2)
		fadd dword ptr [g_display.m_transforms.m_matrices + 5 * 0x40 + 0x38]
		fxch st(1)
		fstp dword ptr [eax]
		fstp dword ptr [eax + 8]
		fstp dword ptr [eax + 4]
	}
}


// FUNCTION: LEGORACERS2 0x4ddc00
float cDisplay::TransformAndProject(const Vector* p_pos, float* p_out)
{
	p_out[0] = ((m_transforms.m_matrices[6].m_m[8] * p_pos->m_z) + (m_transforms.m_matrices[6].m_m[0] * p_pos->m_x)) + (m_transforms.m_matrices[6].m_m[4] * p_pos->m_y);
	p_out[1] = ((m_transforms.m_matrices[6].m_m[9] * p_pos->m_z) + (m_transforms.m_matrices[6].m_m[1] * p_pos->m_x)) + (m_transforms.m_matrices[6].m_m[5] * p_pos->m_y);
	p_out[2] = ((m_transforms.m_matrices[6].m_m[10] * p_pos->m_z) + (m_transforms.m_matrices[6].m_m[2] * p_pos->m_x)) + (m_transforms.m_matrices[6].m_m[6] * p_pos->m_y);
	float w = ((m_transforms.m_matrices[6].m_m[11] * p_pos->m_z) + (m_transforms.m_matrices[6].m_m[3] * p_pos->m_x)) + (m_transforms.m_matrices[6].m_m[7] * p_pos->m_y);
	p_out[0] += m_transforms.m_matrices[6].m_m[12];
	p_out[1] += m_transforms.m_matrices[6].m_m[13];
	p_out[2] += m_transforms.m_matrices[6].m_m[14];
	w += m_transforms.m_matrices[6].m_m[15];
	if (w > 0.0f) {
		w = 1.0f / w;
		p_out[0] *= w;
		p_out[1] *= w;
		p_out[2] *= w;
	}
	return w;
}

// FUNCTION: LEGORACERS2 0x4ddce0
float cDisplay::TransformProjectAndScale(const float* p_in, float* p_out)
{
	p_out[0] = ((m_transforms.m_matrices[7].m_m[8] * p_in[2]) + (m_transforms.m_matrices[7].m_m[0] * p_in[0])) + (m_transforms.m_matrices[7].m_m[4] * p_in[1]);
	p_out[1] = ((m_transforms.m_matrices[7].m_m[9] * p_in[2]) + (m_transforms.m_matrices[7].m_m[1] * p_in[0])) + (m_transforms.m_matrices[7].m_m[5] * p_in[1]);
	p_out[2] = ((m_transforms.m_matrices[7].m_m[10] * p_in[2]) + (m_transforms.m_matrices[7].m_m[2] * p_in[0])) + (m_transforms.m_matrices[7].m_m[6] * p_in[1]);
	float w = ((m_transforms.m_matrices[7].m_m[11] * p_in[2]) + (m_transforms.m_matrices[7].m_m[3] * p_in[0])) + (m_transforms.m_matrices[7].m_m[7] * p_in[1]);
	p_out[0] += m_transforms.m_matrices[7].m_m[12];
	p_out[1] += m_transforms.m_matrices[7].m_m[13];
	p_out[2] += m_transforms.m_matrices[7].m_m[14];
	w += m_transforms.m_matrices[7].m_m[15];
	if (w > 0.0f) {
		w = 1.0f / w;
		p_out[0] *= w;
		p_out[1] *= w;
		p_out[2] *= w;
	}
	return w;
}

// Float sine / cosine: the original multiplies the fresh fsin / fcos result in place (matching_rules X19).
static inline float TrigSin(float p_x)
{
	return (float) sin(p_x);
}

static inline float TrigCos(float p_x)
{
	return (float) cos(p_x);
}

// FUNCTION: LEGORACERS2 0x4dddc0
void BuildRotationMatrix(const Vector* p_angles, float* p_out)
{
	float sx = TrigSin(p_angles->m_x);
	float c = sx;
	float cx = TrigCos(p_angles->m_x);
	float sy = TrigSin(p_angles->m_y);
	float cy = TrigCos(p_angles->m_y);
	float sz = TrigSin(p_angles->m_z);
	float cz = TrigCos(p_angles->m_z);
	float sysx = sy;
	sysx *= c;
	float sycx = sy;
	sycx *= cx;

	p_out[0] = cz * cy;
	p_out[1] = -(sz * cy);
	p_out[2] = sy;
	p_out[4] = (sysx * cz) + (sz * cx);
	p_out[5] = (cz * cx) - (sysx * sz);
	p_out[6] = (((-(cy * c)))); // UNSURE-PAREN: macro-like paren layers (x87 pseudo count) keep the store order
	p_out[8] = (sz * c) - (sycx * cz);
	p_out[9] = (sycx * sz) + (cz * c);
	float m22 = cy * cx;
	p_out[10] = m22;
	p_out[15] = 1.0f;
	p_out[3] = 0.0f;
	p_out[7] = 0.0f;
	p_out[11] = 0.0f;
	p_out[12] = 0.0f;
	p_out[13] = 0.0f;
	p_out[14] = 0.0f;
}

// FUNCTION: LEGORACERS2 0x4ddeb0
void MultiplyMatrixInPlace(float* p_lhs, const float* p_rhs)
{
	float product[4][4];
	float (*lhs)[4] = (float (*)[4]) p_lhs;
	const float (*rhs)[4] = (const float (*)[4]) p_rhs;
	for (int i = 0; i < 4; i++) {
		for (int j = 0; j < 4; j++) {
			product[i][j] = lhs[i][0] * rhs[0][j] + lhs[i][1] * rhs[1][j] + lhs[i][2] * rhs[2][j] + lhs[i][3] * rhs[3][j];
		}
	}
	COPY_MEMORY(p_lhs, product, 0x40, copy)
}

// FUNCTION: LEGORACERS2 0x4ddf30
void cDisplay::SetWorldMatrix(const Quaternion* p_rot, const Vector* p_pos)
{
	float w = p_rot->R;
	float w2 = w + w;
	float xx = (p_rot->V.m_x * p_rot->V.m_x) + (p_rot->V.m_x * p_rot->V.m_x);
	float yy = (p_rot->V.m_y * p_rot->V.m_y) + (p_rot->V.m_y * p_rot->V.m_y);
	float zz = (p_rot->V.m_z * p_rot->V.m_z) + (p_rot->V.m_z * p_rot->V.m_z);
	float wx = w2 * p_rot->V.m_x;
	float wy = w2 * p_rot->V.m_y;
	float wz = w2 * p_rot->V.m_z;
	float xy = (p_rot->V.m_x * p_rot->V.m_y) + (p_rot->V.m_x * p_rot->V.m_y);
	float xz = (p_rot->V.m_z * p_rot->V.m_x) + (p_rot->V.m_z * p_rot->V.m_x);
	float yz = (p_rot->V.m_z * p_rot->V.m_y) + (p_rot->V.m_z * p_rot->V.m_y);
	m_transforms.m_matrices[1].m_m[0] = 1.0f - yy - zz;
	m_transforms.m_matrices[1].m_m[4] = xy - wz;
	m_transforms.m_matrices[1].m_m[8] = xz + wy;
	m_transforms.m_matrices[1].m_m[1] = xy + wz;
	m_transforms.m_matrices[1].m_m[5] = 1.0f - xx - zz;
	m_transforms.m_matrices[1].m_m[9] = yz - wx;
	m_transforms.m_matrices[1].m_m[2] = xz - wy;
	m_transforms.m_matrices[1].m_m[6] = yz + wx;
	m_transforms.m_matrices[1].m_m[10] = 1.0f - xx - yy;
	m_transforms.m_matrices[1].m_m[12] = p_pos->m_x;
	m_transforms.m_matrices[1].m_m[13] = p_pos->m_y;
	m_transforms.m_matrices[1].m_m[14] = p_pos->m_z;
	m_transforms.m_matrices[1].m_m[15] = 1.0f;
	m_transforms.m_matrices[1].m_m[11] = 0.0f;
	m_transforms.m_matrices[1].m_m[7] = 0.0f;
	m_transforms.m_matrices[1].m_m[3] = 0.0f;
	m_device->SetTransform(D3DTS_WORLD, (D3DMATRIX*) m_transforms.m_matrices[1].m_m);
	m_transforms.m_productsValid = 0;
}

// FUNCTION: LEGORACERS2 0x4de080
void cDisplay::SetWorldMatrix(const Matrix* p_rot, const Vector* p_pos)
{
	float* world = m_transforms.m_matrices[1].m_m;
	SetMatrixElement(&world[0], p_rot->m_m[0][0]);
	SetMatrixElement(&world[1], p_rot->m_m[1][0]);
	SetMatrixElement(&world[2], p_rot->m_m[2][0]);
	SetMatrixElement(&world[4], p_rot->m_m[0][1]);
	SetMatrixElement(&world[5], p_rot->m_m[1][1]);
	SetMatrixElement(&world[6], p_rot->m_m[2][1]);
	SetMatrixElement(&world[8], p_rot->m_m[0][2]);
	SetMatrixElement(&world[9], p_rot->m_m[1][2]);
	SetMatrixElement(&world[10], p_rot->m_m[2][2]);
	world[12] = p_pos->m_x;
	world[13] = p_pos->m_y;
	world[14] = p_pos->m_z;
	world[11] = 0.0f;
	world[7] = 0.0f;
	world[3] = 0.0f;
	world[15] = 1.0f;
	m_device->SetTransform(D3DTS_WORLD, (D3DMATRIX*) world);
	m_transforms.m_productsValid = 0;
}

// FUNCTION: LEGORACERS2 0x4de110
void cDisplay::SetNoWorldMatrix()
{
	float* src = m_transforms.m_identity;
	float* dst = m_transforms.m_matrices[1].m_m;
	__asm mov ecx, 0x10 __asm mov edi, dst __asm mov esi, src __asm rep movsd
	m_device->SetTransform(D3DTS_WORLD, (D3DMATRIX*) m_transforms.m_matrices[1].m_m);
	m_transforms.m_productsValid = 0;
}

inline float Cotangent(float p_angle)
{
	float c = cosf(p_angle);
	float s = sinf(p_angle);
	return c / s;
}

// FUNCTION: LEGORACERS2 0x4de160
void cDisplay::SetViewMatrix(const Matrix* p_rot, const Vector* p_pos)
{
	Matrix transposed;
	transposed.Transpose(*p_rot);
	Vector position;
	position.m_x = -p_pos->m_x;
	position.m_y = -p_pos->m_y;
	position.m_z = -p_pos->m_z;
	position *= transposed;
	float* view = m_transforms.m_matrices[2].m_m;
	SetMatrixElement(&view[0], transposed.m_m[0][0]);
	SetMatrixElement(&view[1], transposed.m_m[1][0]);
	SetMatrixElement(&view[2], transposed.m_m[2][0]);
	SetMatrixElement(&view[4], transposed.m_m[0][1]);
	SetMatrixElement(&view[5], transposed.m_m[1][1]);
	SetMatrixElement(&view[6], transposed.m_m[2][1]);
	SetMatrixElement(&view[8], transposed.m_m[0][2]);
	SetMatrixElement(&view[9], transposed.m_m[1][2]);
	SetMatrixElement(&view[10], transposed.m_m[2][2]);
	view[12] = position.m_x;
	view[13] = position.m_y;
	view[14] = position.m_z;
	view[11] = 0.0f;
	view[7] = 0.0f;
	view[3] = 0.0f;
	view[15] = 1.0f;
	m_device->SetTransform(D3DTS_VIEW, (D3DMATRIX*) view);
	float* world = m_transforms.m_matrices[0].m_m;
	Vector angles(0.0f, 0.0f, 0.0f);
	position = angles; // the world matrix is built at the origin
	SetMatrixElement(&world[0], p_rot->m_m[0][0]);
	SetMatrixElement(&world[1], p_rot->m_m[1][0]);
	SetMatrixElement(&world[2], p_rot->m_m[2][0]);
	SetMatrixElement(&world[4], p_rot->m_m[0][1]);
	SetMatrixElement(&world[5], p_rot->m_m[1][1]);
	SetMatrixElement(&world[6], p_rot->m_m[2][1]);
	SetMatrixElement(&world[8], p_rot->m_m[0][2]);
	SetMatrixElement(&world[9], p_rot->m_m[1][2]);
	SetMatrixElement(&world[10], p_rot->m_m[2][2]);
	world[12] = 0.0f;
	world[13] = 0.0f;
	world[14] = 0.0f;
	world[11] = 0.0f;
	world[7] = 0.0f;
	world[3] = 0.0f;
	world[15] = 1.0f;
	float halfPi = g_pi * 0.5f;
	angles.m_x = 0.0f;
	angles.m_y = halfPi;
	angles.m_z = 0.0f;
	float rotation[16];
	BuildRotationMatrix(&angles, rotation);
	MultiplyMatrixInPlace(world, rotation);
	MultiplyMatrixInPlace(world, (float*) &g_unk0x54add0);
}

// FUNCTION: LEGORACERS2 0x4de2e0
void cDisplay::SetProjectionMatrix(float p_scale, float p_fovX, float p_fovY, float p_near, float p_far, int p_perspective)
{
	float* projection = m_transforms.m_matrices[3].m_m;
	FILL_MEMORY(projection, 0, 0x40, fill)
	m_transforms.m_near = p_near;
	m_transforms.m_far = p_far;
	if (p_perspective != 0) {
		m_transforms.m_matrices[3].m_m[11] = 1.0f;
		float depthScale = p_far / (p_far - p_near);
		projection[0] = Cotangent(p_fovX * 0.5f);
		m_transforms.m_matrices[3].m_m[5] = Cotangent(p_fovY * 0.5f);
		m_transforms.m_matrices[3].m_m[10] = depthScale;
		m_transforms.m_matrices[3].m_m[14] = -(p_near * depthScale);
	}
	else {
		float aspect = gpDisplayChars->m_aspect;
		m_transforms.m_matrices[3].m_m[5] = p_scale;
		m_transforms.m_matrices[3].m_m[10] = 0.0001f;
		m_transforms.m_matrices[3].m_m[15] = 1.0f;
		projection[0] = aspect * p_scale;
	}
	SetRenderState(D3DRS_CULLMODE, m_mirrored ? 2 : 3);
	m_transforms.m_screenScale = (((float) (unsigned int) gpDisplayChars->m_width * 0.0015625f) * g_unk0x536bc4) * projection[0];
	if (m_mirrored == 1) {
		projection[0] = projection[0] * -1.0f;
	}
	m_device->SetTransform(D3DTS_PROJECTION, (D3DMATRIX*) projection);
}

// FUNCTION: LEGORACERS2 0x4de460
void cDisplay::CreateBumpMapDirections(cRenderGroup& p_group)
{
	LR2_DEAD_DEBUG_ASM();
	// Builds the per-vertex bump map tangent / binormal pairs (p_group.m_unk0x08) of a triangle
	// list once: per face from the positions and the coordinates of the base texture stage, then
	// summed per vertex and normalised.
	if (SupportsDotProduct3() == 1) {
		return;
	}
	p_group.m_pVertexBuffer->GetVertexSize();
	int set;
	cTextureBlend* stage = 0;
	for (short i = 0; i < p_group.m_layers.m_numEffects; i++) {
		if (p_group.m_layers.m_blends[i].m_effect == 0) {
			stage = &p_group.m_layers.m_blends[i];
			break;
		}
	}
	if (stage != 0) {
		set = stage->m_coordIndex & 0xf;
	}
	else {
		set = 0xf;
	}
	cPrimitiveBuffer* indices = p_group.m_pPrimitiveBuffer;
	cVertexBuffer* source = p_group.m_pVertexBuffer;
	if (indices->m_primitiveType != tTriangleListPrimitive || p_group.m_pBumpData != 0) {
		return;
	}
	p_group.m_pBumpData = cMemorySystem::GetMemorySys()->GetMemory(p_group.FUN_inline_GetNumVertices() * 0x18, "Bump map vectors");
	float* faces = (float*) cMemorySystem::GetMemorySys()->GetMemoryHigh(p_group.FUN_inline_GetNumPrims() * 0x18, "FaceDirections");
	unsigned short* index = indices->m_vertexIndices;
	Vector t;
	Vector b;
	Vector* tangent = (Vector*) faces;
	Vector* binormal = (Vector*) faces + p_group.m_numFaces;
	unsigned int n;
	if (source->Open(0, p_group.FUN_inline_GetNumVertices(), 0, 0) == 1) {
		for (n = 0; n < p_group.m_numFaces; n++) {
			Vector* p0 = source->GetVector(*index);
			cTextureUV* uv0 = source->GetTextureCoord(*index++, 0);
			Vector* p1 = source->GetVector(*index);
			cTextureUV* uv1 = source->GetTextureCoord(*index++, 0);
			Vector* p2 = source->GetVector(*index);
			cTextureUV* uv2 = source->GetTextureCoord(*index++, 0);
			float e1x = p0->m_x - p1->m_x;
			float e1y = p0->m_y - p1->m_y;
			float e1z = p0->m_z - p1->m_z;
			float du1 = uv0[set].m_u - uv1[set].m_u;
			float dv1 = uv0[set].m_v - uv1[set].m_v;
			float e2x = p1->m_x - p2->m_x;
			float e2y = p1->m_y - p2->m_y;
			float e2z = p1->m_z - p2->m_z;
			float du2 = uv1[set].m_u - uv2[set].m_u;
			float dv2 = uv1[set].m_v - uv2[set].m_v;
			t.m_x = dv2 * e1x - e2x * dv1;
			t.m_y = dv2 * e1y - e2y * dv1;
			t.m_z = dv2 * e1z - e2z * dv1;
			b.m_x = e2x * du1 - du2 * e1x;
			b.m_y = e2y * du1 - du2 * e1y;
			b.m_z = e2z * du1 - du2 * e1z;
			float len;
			if ((len = t.GetLength()) > 0.0001f) {
				len = 1.0f / len;
				t.m_x = len * t.m_x;
				t.m_y = len * t.m_y;
				t.m_z = len * t.m_z;
			}
			if ((len = b.GetLength()) > 0.0001f) {
				len = 1.0f / len;
				b.m_x = len * b.m_x;
				b.m_y = len * b.m_y;
				b.m_z = len * b.m_z;
			}
			*tangent++ = t;
			*binormal++ = b;
		}
		p_group.m_pVertexBuffer->Close(0);
	}
	tangent = (Vector*) faces;
	binormal = (Vector*) faces + p_group.m_numFaces;
	Vector* out = (Vector*) p_group.m_pBumpData;
	for (n = 0; n < p_group.m_numVertices; n++) {
		t = Vector(0.0f, 0.0f, 0.0f);
		b = Vector(0.0f, 0.0f, 0.0f);
		unsigned short* faceIndex = indices->m_vertexIndices;
		for (unsigned int f = 0; f < p_group.m_numFaces; f++) {
			for (int corner = 3; corner != 0; corner--) {
				if (*faceIndex++ == n) {
					t.m_x += tangent[f].m_x;
					t.m_y += tangent[f].m_y;
					t.m_z += tangent[f].m_z;
					b.m_x += binormal[f].m_x;
					b.m_y += binormal[f].m_y;
					b.m_z += binormal[f].m_z;
				}
			}
		}
		float len;
		if ((len = t.GetLength()) > 0.0001f) {
			len = 1.0f / len;
			t.m_x = len * t.m_x;
			t.m_y = len * t.m_y;
			t.m_z = len * t.m_z;
		}
		if ((len = b.GetLength()) > 0.0001f) {
			len = 1.0f / len;
			b.m_x = len * b.m_x;
			b.m_y = len * b.m_y;
			b.m_z = len * b.m_z;
		}
		*out++ = t;
		*out++ = b;
	}
	cMemorySystem::GetMemorySys()->FreeMemory(faces);
}

// Texture coordinates copied as one block.
// FUNCTION: LEGORACERS2 0x4de990
void cDisplay::UpdateBumpMapVertices(cRenderGroup* p_call)
{
	if (SupportsDotProduct3() == 1) {
		// Colour each vertex by its normal turned by a slowly rotating frame (normal map light).
		cVertexBuffer* source = p_call->m_pVertexBuffer;
		// Alpha is never set: the colour keeps whatever byte the local's stack slot holds.
		cBGRA colour;
		int count = source->GetNumVertices();
		Matrix world;
		world.SetColumn(0, m_transforms.m_matrices[1].m_m[0], m_transforms.m_matrices[1].m_m[1], m_transforms.m_matrices[1].m_m[2]);
		world.SetColumn(1, m_transforms.m_matrices[1].m_m[4], m_transforms.m_matrices[1].m_m[5], m_transforms.m_matrices[1].m_m[6]);
		world.SetColumn(2, m_transforms.m_matrices[1].m_m[8], m_transforms.m_matrices[1].m_m[9], m_transforms.m_matrices[1].m_m[10]);
		Vector dir;
		dir.m_x = (float) sin(g_normalColourAngle);
		dir.m_y = 1.0f;
		dir.m_z = (float) cos(g_normalColourAngle);
		dir.Normalise();
		g_normalColourAngle += 0.02f;
		Vector up(0.0f, 1.0f, 0.0f);
		Matrix rot;
		rot.CreateReorientationMatrix(up, dir);
		Matrix m;
		m.GetMatMul(rot, world);
		source->SetDirectAccess(1);
		if (source->Open(0, count, 0, 0) == 1) {
			source->SetVertex(0);
			for (; count > 0; count--) {
				Vector n = *source->GetNormal();
				n *= m;
				colour.m_red = FloatToInt(n.m_x * 127.0f + 128.0f);
				colour.m_green = FloatToInt(n.m_z * 127.0f + 128.0f);
				colour.m_blue = FloatToInt(n.m_y * 127.0f + 128.0f);
				source->SetColour(colour);
				source->SetNextVertex();
			}
			source->Close(1);
		}
		source->SetDirectAccess(0);
	}
	else {
		// Scroll the texture coordinates of the stage of kind 3 along a slowly rotating direction,
		// projected on the two per-vertex vectors in m_unk0x08.
		Vector* vectors = (Vector*) p_call->m_pBumpData; // per vertex: tangent, binormal (0x4de460 writes them)
		cTextureBlends* tex = &p_call->m_layers;
		cTextureBlend* stage = tex->FindEffect(0);
		int baseSet;
		if (stage != 0) {
			baseSet = stage->m_coordIndex & 0xf;
		}
		else {
			baseSet = 0xf;
		}
		int set;
		stage = tex->FUN_inline_FindBlend(3);
		Matrix world;
		if (stage != 0) {
			set = stage->m_coordIndex & 0xf;
			world.SetColumn(0, m_transforms.m_matrices[1].m_m[0], m_transforms.m_matrices[1].m_m[4], m_transforms.m_matrices[1].m_m[8]);
			world.SetColumn(1, m_transforms.m_matrices[1].m_m[1], m_transforms.m_matrices[1].m_m[5], m_transforms.m_matrices[1].m_m[9]);
			world.SetColumn(2, m_transforms.m_matrices[1].m_m[2], m_transforms.m_matrices[1].m_m[6], m_transforms.m_matrices[1].m_m[10]);
		}
		else {
			set = 0xf;
			world.SetColumn(0, m_transforms.m_matrices[1].m_m[0], m_transforms.m_matrices[1].m_m[4], m_transforms.m_matrices[1].m_m[8]);
			world.SetColumn(1, m_transforms.m_matrices[1].m_m[1], m_transforms.m_matrices[1].m_m[5], m_transforms.m_matrices[1].m_m[9]);
			world.SetColumn(2, m_transforms.m_matrices[1].m_m[2], m_transforms.m_matrices[1].m_m[6], m_transforms.m_matrices[1].m_m[10]);
		}
		cVertexBuffer* source = p_call->m_pVertexBuffer;
		if (baseSet == 0xf || set == 0xf || vectors == 0) {
			return;
		}
		stage = p_call->m_layers.FindEffect(3);
		int index;
		if (stage != 0) {
			index = stage->m_textureIndex;
		}
		else {
			index = -1;
		}
		cTexture* texture = &m_textures[m_textureRedirection[index]];
		float scaleU = 1.0f / (float) texture->m_width;
		float scaleV = 1.0f / (float) texture->m_height;
		Vector dir;
		dir.m_x = (float) sin(g_textureScrollAngle);
		dir.m_y = 1.0f;
		dir.m_z = (float) cos(g_textureScrollAngle);
		dir.Normalise();
		g_textureScrollAngle += 0.002f;
		dir *= world;
		if (source->Open(0, p_call->FUN_inline_GetNumVertices(), 0, 0) == 1) {
			source->SetVertex(0);
			for (unsigned int v = 0; v < p_call->m_numVertices; v++) {
				Vector* a = vectors;
				vectors++;
				float s = dir.Dot(*a);
				Vector* b = vectors;
				vectors++;
				float t = dir.Dot(*b);
				cTextureUV uv = *source->GetTextureCoord(baseSet);
				float du = s * scaleU;
				uv.m_u = du + uv.m_u;
				uv.m_v = t * scaleV + uv.m_v;
				source->SetTextureCoord(set, uv);
				source->SetNextVertex();
			}
			p_call->m_pVertexBuffer->Close(1);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4dede0
cTextureBlend* cTextureBlends::FindEffect(int p_id)
{
	for (short i = 0; i < m_numEffects; i++) {
		if (m_blends[i].m_effect == p_id) {
			return &m_blends[i];
		}
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x4dee20
void cDisplay::SetStencilBuffer(int p_value)
{
	if (p_value == 1 && m_stencilBufferPresent == 1) {
		SetRenderState((D3DRENDERSTATETYPE) 0x34, 1);
	}
	else {
		SetRenderState((D3DRENDERSTATETYPE) 0x34, 0);
	}
}

// FUNCTION: LEGORACERS2 0x4dee90
void cDisplay::SetStencilWrites(int)
{
	if (m_stencilBufferPresent == 1) {
		SetStencilWriteOp(0, 0, 0);
		SetStencilWriteOp(1, 0, 0);
		SetStencilWriteOp(2, 0, 0);
	}
}

// FUNCTION: LEGORACERS2 0x4deed0
void cDisplay::SetStencilTestOp(unsigned int p_func)
{
	if (m_stencilBufferPresent == 1) {
		switch (p_func) {
		case tStencilTestNever:
			SetRenderState(D3DRS_STENCILFUNC, D3DCMP_NEVER);
			break;
		case tStencilTestLess:
			SetRenderState(D3DRS_STENCILFUNC, D3DCMP_LESS);
			break;
		case tStencilTestEqual:
			SetRenderState(D3DRS_STENCILFUNC, D3DCMP_EQUAL);
			break;
		case tStencilTestLessEqual:
			SetRenderState(D3DRS_STENCILFUNC, D3DCMP_LESSEQUAL);
			break;
		case tStencilTestGreater:
			SetRenderState(D3DRS_STENCILFUNC, D3DCMP_GREATER);
			break;
		case tStencilTestNotEqual:
			SetRenderState(D3DRS_STENCILFUNC, D3DCMP_NOTEQUAL);
			break;
		case tStencilTestGreaterEqual:
			SetRenderState(D3DRS_STENCILFUNC, D3DCMP_GREATEREQUAL);
			break;
		case tStencilTestAlways:
			SetRenderState(D3DRS_STENCILFUNC, D3DCMP_ALWAYS);
			break;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4deff0
void cDisplay::SetStencilWriteOp(int p_which, unsigned int p_op, int p_ref)
{
	if (m_stencilBufferPresent == 1) {
		// original: listing 0x4df029 reloads p_which because the switch has no default case and VC6
		// coalesces unassigned `state` with the switch temporary (rule LS7, inventory verdict original).
		int state;
		switch (p_which) {
		case tStencilFail:
			state = D3DRS_STENCILFAIL;
			break;
		case tStencilZFail:
			state = D3DRS_STENCILZFAIL;
			break;
		case tStencilPass:
			state = D3DRS_STENCILPASS;
			break;
		}
		switch (p_op) {
		case tStencilWriteKeep:
			SetRenderState((D3DRENDERSTATETYPE) state, D3DSTENCILOP_KEEP);
			break;
		case tStencilWriteZero:
			SetRenderState((D3DRENDERSTATETYPE) state, D3DSTENCILOP_ZERO);
			break;
		case tStencilWriteReplace:
			SetRenderState((D3DRENDERSTATETYPE) state, D3DSTENCILOP_REPLACE);
			SetRenderState(D3DRS_STENCILREF, p_ref);
			break;
		case tStencilWriteIncrementClamp:
			SetRenderState((D3DRENDERSTATETYPE) state, D3DSTENCILOP_INCRSAT);
			break;
		case tStencilWriteDecrementClamp:
			SetRenderState((D3DRENDERSTATETYPE) state, D3DSTENCILOP_DECRSAT);
			break;
		case tStencilWriteInvert:
			SetRenderState((D3DRENDERSTATETYPE) state, D3DSTENCILOP_INVERT);
			break;
		case tStencilWriteIncrement:
			SetRenderState((D3DRENDERSTATETYPE) state, D3DSTENCILOP_INCR);
			break;
		case tStencilWriteDecrement:
			SetRenderState((D3DRENDERSTATETYPE) state, D3DSTENCILOP_DECR);
			break;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4df190
void cDisplay::SetMaterialColourOverride(sColour4 p_colour)
{
	m_materialColourOverride = 1;
	m_overrideColour.r = (int) p_colour.m_r * 0.003921569f; // 1 / 255 (0x5325a0)
	m_overrideColour.g = (int) p_colour.m_g * 0.003921569f; // 1 / 255 (0x5325a0)
	m_overrideColour.b = (int) p_colour.m_b * 0.003921569f; // 1 / 255 (0x5325a0)
	m_overrideColour.a = (int) p_colour.m_a * 0.003921569f; // 1 / 255 (0x5325a0)
}

// FUNCTION: LEGORACERS2 0x4df220
void cDisplay::RemoveMaterialColourOverride()
{
	m_materialColourOverride = 0;
}

// FUNCTION: LEGORACERS2 0x4df230
void cDisplay::SetTransparencyOverride(eTransparencyType p_value)
{
	m_transparencyOverride = 1;
	m_overrideTransparency = p_value;
}

// FUNCTION: LEGORACERS2 0x4df250
void cDisplay::RemoveTransparencyOverride()
{
	m_transparencyOverride = 0;
}

// FUNCTION: LEGORACERS2 0x4df260
void cDisplay::RenderOverlay(sOverlayProps* p_sprite, cTextureBlends& p_blends)
{
	// Draws a screen-space quad (rectangle in screen units, optionally rotated about its
	// centre), clipped to its clip rectangle first when it is not fully inside.
	sSpriteVertex vertices[4];
	sOverlayProps clipped;
	sOverlayProps* sprite = p_sprite;
	if (sprite->IsClipped()) {
		clipped = *p_sprite;
		if (ClipOverlay(clipped) == 0) {
			return;
		}
		sprite = &clipped;
	}
	eTransparencyType blend = sprite->m_transparency;
	if (blend == tAdditiveAlphaOptimised && sprite->m_color.m_alpha == 0xff) {
		blend = tNotTransparent;
	}
	SetTransparency(blend);
	SetRenderState(D3DRS_ZWRITEENABLE, 0);
	m_materialList.ApplyMaterialPass(&p_blends, 0);
	// original: listing 0x4df3db emits cmp dword ptr [esi+0x40], ebx (0) before fld [esi+0x40] (same bit-pattern float test as FLOAT_BITS in 0x4df7d0)
	if (*(int*) &sprite->m_angle != 0) {
		float angle = -sprite->m_angle;
		float sinA = sinf(angle);
		float cosA = cosf(angle);
		sPoint half = sprite->m_rect[1];
		sPoint centre = sprite->m_rect[0];
		half -= sprite->m_rect[0];
		half *= 0.5f;
		centre.m_x = centre.m_x + half.m_x; centre.m_y += half.m_y;
		centre *= m_view.m_size;
		centre += m_view.m_pos;
		half *= m_view.m_size;
		float widthCos = half.m_x * cosA;
		float negWidthCos = -widthCos;
		float heightSin = half.m_y * sinA;
		float negHeightSin = -heightSin;
		vertices[0].m_x = (negWidthCos - negHeightSin) + centre.m_x;
		float heightCos = half.m_y * cosA;
		float negHeightCos = -heightCos;
		float widthSin = half.m_x * sinA;
		float negWidthSin = -widthSin;
		vertices[0].m_y = (negWidthSin + negHeightCos) + centre.m_y;
		vertices[1].m_x = (widthCos - negHeightSin) + centre.m_x;
		vertices[1].m_y = (widthSin + negHeightCos) + centre.m_y;
		vertices[2].m_x = (negWidthCos - heightSin) + centre.m_x;
		vertices[2].m_y = (negWidthSin + heightCos) + centre.m_y;
		vertices[3].m_x = (widthCos - heightSin) + centre.m_x;
		vertices[3].m_y = (widthSin + heightCos) + centre.m_y;
	}
	else {
		float left = sprite->m_rect[0].m_x * m_view.m_size.m_x + m_view.m_pos.m_x;
		vertices[0].m_x = left;
		float top = sprite->m_rect[0].m_y * m_view.m_size.m_y + m_view.m_pos.m_y;
		vertices[0].m_y = top;
		float right = sprite->m_rect[1].m_x * m_view.m_size.m_x + m_view.m_pos.m_x;
		vertices[1].m_x = right;
		vertices[1].m_y = top;
		vertices[3].m_x = right;
		vertices[2].m_x = left;
		float bottom = sprite->m_rect[1].m_y * m_view.m_size.m_y + m_view.m_pos.m_y;
		vertices[2].m_y = bottom;
		vertices[3].m_y = bottom;
	}
	vertices[0].m_u = sprite->m_texture.m_uv[0].m_u;
	vertices[0].m_v = sprite->m_texture.m_uv[0].m_v;
	vertices[1].m_u = sprite->m_texture.m_uv[1].m_u;
	vertices[1].m_v = sprite->m_texture.m_uv[0].m_v;
	vertices[2].m_u = sprite->m_texture.m_uv[0].m_u;
	vertices[2].m_v = sprite->m_texture.m_uv[1].m_v;
	vertices[3].m_u = sprite->m_texture.m_uv[1].m_u;
	vertices[3].m_v = sprite->m_texture.m_uv[1].m_v;
	cBGRA diffuse(sprite->m_color);
	cBGRA specular(0, 0, 0, 0);
	for (int i = 0; i < 4; i++) {
		vertices[i].m_z = 1.0f;
		vertices[i].m_rhw = 1.0f;
		vertices[i].m_diffuse = diffuse;
		vertices[i].m_specular = specular;
	}
	SetVertexStream(0, sizeof(sSpriteVertex), 0x1c4);
	g_clearResult = m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, vertices, sizeof(sSpriteVertex));
}

// FUNCTION: LEGORACERS2 0x4df6b0
void cDisplay::SetupParticleRendering(int p_a, eTransparencyType p_b, float, float)
{
	FlushParticles();
	SetTransparency(p_b);
	SetClampedTexture(p_a);
}

// FUNCTION: LEGORACERS2 0x4df6e0
void cDisplay::RenderParticleSetup(cParticle& p_particle)
{
	SetupParticleRendering(p_particle.m_texture.m_page, p_particle.m_transparency, p_particle.FUN_inline_GetXSize(), p_particle.FUN_inline_GetMaxSize());
	RenderParticle(p_particle);
}

// FUNCTION: LEGORACERS2 0x4df720
unsigned char* cDisplay::AllocParticleVertices()
{
	if (m_numParticleVertices + 4 > 0x800) {
		FlushParticles();
	}
	unsigned char* entry = m_particleVertices + m_numParticleVertices * 0x20;
	m_numParticleVertices += 4;
	return entry;
}

// FUNCTION: LEGORACERS2 0x4df760
void cDisplay::FlushParticles()
{
	if (m_numParticleVertices != 0) {
		m_particleVertexBuffer->Unlock();
		g_clearResult = m_device->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, m_numParticleVertices, 0, m_numParticleVertices >> 1);
		m_numParticleVertices = 0;
		m_particleVertexBuffer->Lock(0, 0x10000, &m_particleVertices, 0x2800);
	}
}

// FLOAT_BITS through a by-value copy: the original stores each edge sum twice (the edge and a shared
// temporary that is compared), i.e. an inline function's parameter.
static inline int FloatBits(float p_f)
{
	return *(int*) &p_f;
}

// Axis-aligned sprite quad corners (0 top-left, 1 top-right, 2 bottom-left, 3 bottom-right). The by-value
// parameters stay x87 variables in the caller (left, top and right on the FPU, bottom homed): that only happens with
// computed arguments (a named local argument is folded, FR-13) and with this parameter order (bound last to first:
// left, right, top, bottom are loaded in that order in the original). UNSURE: parameter order taken from the code.
static inline void SetQuadCorners(sBatchVertex* p_v, float p_bottom, float p_top, float p_right, float p_left)
{
	p_v[0].m_x = p_left;
	p_v[0].m_y = p_top;
	p_v[1].m_x = p_right;
	p_v[1].m_y = p_top;
	p_v[2].m_x = p_left;
	p_v[2].m_y = p_bottom;
	p_v[3].m_x = p_right;
	p_v[3].m_y = p_bottom;
}

// Projects a sprite (camera-facing quad) with the world * view * projection matrix
// (m_transforms.m_matrices[7]) and appends it to the sprite vertex batch; rotation by a 256-step sine table
// angle. The two transforms are hand-written x87 code in the original.
// FUNCTION: LEGORACERS2 0x4df7d0
void cDisplay::RenderParticle(cParticle& p_particle)
{
	float minSize = 0.002f;
	const Vector* pos = &p_particle.GetPosition();
	Vector screen;
	__asm {
		mov edx, pos
		mov ecx, p_particle
		fld dword ptr [edx]
		fmul dword ptr [g_display.m_transforms.m_matrices + 7 * 0x40 + 0x08]
		fld dword ptr [edx + 4]
		fmul dword ptr [g_display.m_transforms.m_matrices + 7 * 0x40 + 0x18]
		fld dword ptr [edx + 8]
		fmul dword ptr [g_display.m_transforms.m_matrices + 7 * 0x40 + 0x28]
		fxch st(2)
		fadd dword ptr [g_display.m_transforms.m_matrices + 7 * 0x40 + 0x38]
		fxch st(2)
		fadd dword ptr [ecx + 0x44]
		fxch st(2)
		faddp st(1), st
		faddp st(1), st
		fstp dword ptr [screen + 8]
	}
	if (FLOAT_BITS(screen.m_z) < FLOAT_BITS(m_transforms.m_near)) {
		return;
	}
	float w;
	__asm {
		mov edx, pos
		fld dword ptr [edx]
		fmul dword ptr [g_display.m_transforms.m_matrices + 7 * 0x40 + 0x00]
		fld dword ptr [edx]
		fmul dword ptr [g_display.m_transforms.m_matrices + 7 * 0x40 + 0x04]
		fld dword ptr [edx]
		fmul dword ptr [g_display.m_transforms.m_matrices + 7 * 0x40 + 0x0c]
		fld dword ptr [edx + 4]
		fmul dword ptr [g_display.m_transforms.m_matrices + 7 * 0x40 + 0x10]
		fld dword ptr [edx + 4]
		fmul dword ptr [g_display.m_transforms.m_matrices + 7 * 0x40 + 0x14]
		fld dword ptr [edx + 4]
		fmul dword ptr [g_display.m_transforms.m_matrices + 7 * 0x40 + 0x1c]
		fxch st(2)
		faddp st(5), st
		faddp st(3), st
		faddp st(1), st
		fld dword ptr [edx + 8]
		fmul dword ptr [g_display.m_transforms.m_matrices + 7 * 0x40 + 0x20]
		fld dword ptr [edx + 8]
		fmul dword ptr [g_display.m_transforms.m_matrices + 7 * 0x40 + 0x24]
		fld dword ptr [edx + 8]
		fmul dword ptr [g_display.m_transforms.m_matrices + 7 * 0x40 + 0x2c]
		fxch st(2)
		faddp st(5), st
		faddp st(3), st
		faddp st(1), st
		fxch st(2)
		fadd dword ptr [g_display.m_transforms.m_matrices + 7 * 0x40 + 0x30]
		fxch st(1)
		fadd dword ptr [g_display.m_transforms.m_matrices + 7 * 0x40 + 0x34]
		fxch st(2)
		fadd dword ptr [g_display.m_transforms.m_matrices + 7 * 0x40 + 0x3c]
		fxch st(1)
		fstp dword ptr [screen + 0]
		fstp w
		fstp dword ptr [screen + 4]
	}
	float rw = 1.0f / w;
	float sy = screen.m_y;
	screen.m_x *= rw;
	screen.m_y = sy * rw;
	screen.m_z *= rw;
	float scale = rw * m_transforms.m_screenScale;
	float sw = p_particle.FUN_inline_GetXSize();
	float halfW = sw * scale;
	float sh = p_particle.m_ySize;
	float halfH = sh * scale;
	if (FLOAT_BITS(halfW) < FLOAT_BITS(minSize)) {
		return;
	}
	float size = p_particle.FUN_inline_GetMaxSize();
	float maxW = size * m_view.m_halfSize.m_x;
	float t;
	if (FLOAT_BITS(halfW) > FLOAT_BITS(maxW)) {
		float f = maxW / halfW;
		halfW = f * halfW;
		halfH = f * halfH;
	}
	t = halfW + screen.m_x;
	if (FLOAT_BITS(t) <= FLOAT_BITS(m_view.m_pos.m_x)) {
		return;
	}
	t = halfH + screen.m_y;
	if (FLOAT_BITS(t) <= FLOAT_BITS(m_view.m_pos.m_y)) {
		return;
	}
	t = screen.m_x - halfW;
	if (FLOAT_BITS(t) >= FLOAT_BITS(m_view.m_max.m_x)) {
		return;
	}
	t = screen.m_y - halfH;
	if (FLOAT_BITS(t) >= FLOAT_BITS(m_view.m_max.m_y)) {
		return;
	}
	sBatchVertex* v = (sBatchVertex*) AllocParticleVertices();
	int angle = p_particle.m_angle;
	if (angle == 0) {
		SetQuadCorners(v, halfH + screen.m_y, screen.m_y - halfH, halfW + screen.m_x, screen.m_x - halfW);
	}
	else {
		float sn = SineLookup(angle);
		angle += 0x40;
		if (angle > 0xff) {
			angle -= 0x100;
		}
		float cs = SineLookup(angle);
		float a = cs * halfW;
		float b = sn * halfW;
		float c = cs * halfH;
		float d = sn * halfH;
		v[0].m_x = (d - a) + screen.m_x;
		v[0].m_y = (-b - c) + screen.m_y;
		v[1].m_x = (d + a) + screen.m_x;
		v[1].m_y = (b - c) + screen.m_y;
		v[2].m_x = (-a - d) + screen.m_x;
		v[2].m_y = (c - b) + screen.m_y;
		v[3].m_x = (a - d) + screen.m_x;
		v[3].m_y = (c + b) + screen.m_y;
	}
	float rhw = 1.0f / screen.m_z;
	DWORD colour = *(const DWORD*) &p_particle.m_colour; // the cBGRA is the D3DCOLOR
	// The texture coordinates must be copied as integers.
	FLOAT_BITS(v[0].m_u) = FLOAT_BITS(v[2].m_u) = FLOAT_BITS(p_particle.m_texture.m_uv[0].m_u);
	FLOAT_BITS(v[0].m_v) = FLOAT_BITS(v[1].m_v) = FLOAT_BITS(p_particle.m_texture.m_uv[0].m_v);
	FLOAT_BITS(v[1].m_u) = FLOAT_BITS(v[3].m_u) = FLOAT_BITS(p_particle.m_texture.m_uv[1].m_u);
	FLOAT_BITS(v[2].m_v) = FLOAT_BITS(v[3].m_v) = FLOAT_BITS(p_particle.m_texture.m_uv[1].m_v);
	for (sBatchVertex* p = &v[3]; p >= v; p--) {
		p->m_colour = colour;
		p->m_z = screen.m_z;
		p->m_rhw = rhw;
	}
}

// FUNCTION: LEGORACERS2 0x4dfb20
int cDisplay::DisplayBackSurface()
{
	m_device->Present(0, 0, 0, 0);
	for (int i = 0; i < 8; i++) {
		m_stageTextures[i] = 0x12345678;
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x4dfb60
void cDisplay::SetStageTextureTransform(cTextureBlend* p_ref, int p_stage)
{
	float local[16];
	sMatrixSlot* slot = 0;
	if (m_mapTransformsSet == 1) {
		slot = &m_mapTransforms[p_ref->m_effect];
		slot->m_valid = 1;
	}
	if (p_ref->m_effect == tMapTypeSpecular || p_ref->m_effect == tMapTypeReflect) {
		if (m_textures[p_ref->m_textureIndex].m_d3d.m_cube == 1) {
			if (slot != 0) {
				COPY_MEMORY2(local, m_transforms.m_matrices, 0x40, copy1)
				MultiplyMatrixInPlace(local, slot->m_m);
				m_device->SetTransform(g_textureTransformStates[p_stage], (D3DMATRIX*) local);
				return;
			}
			m_device->SetTransform(g_textureTransformStates[p_stage], (D3DMATRIX*) m_transforms.m_matrices);
			return;
		}
		if (slot != 0) {
			COPY_GLOBAL(local, g_unk0x54ae70, 0x40, copy2)
			MultiplyMatrixInPlace(local, slot->m_m);
			m_device->SetTransform(g_textureTransformStates[p_stage], (D3DMATRIX*) local);
			return;
		}
		m_device->SetTransform(g_textureTransformStates[p_stage], &g_unk0x54ae30);
	}
	else if (slot != 0) {
		m_device->SetTransform(g_textureTransformStates[p_stage], (D3DMATRIX*) slot->m_m);
	}
}

// FUNCTION: LEGORACERS2 0x4dfd10
int cDisplay::SetTextureCoordModifier(cTextureBlend* p_ref, int p_flag)
{
	int bits = 0;
	if (p_ref->m_effect == tMapTypeSpecular || p_ref->m_effect == tMapTypeReflect) {
		if (p_ref->m_effect == tMapTypeReflect && m_textures[p_ref->m_textureIndex].m_d3d.m_cube == 1) {
			bits = (p_flag == 1) ? 0x10 : 0x30;
		}
		else {
			bits = 0x30;
		}
	}
	p_ref->m_coordIndex = (p_ref->m_coordIndex & 0xf) | bits;
	return bits;
}

// FUNCTION: LEGORACERS2 0x4dfd80
void cDisplay::SetRenderTarget(cTexture* p_texture)
{
	IDirect3DSurface8* depth;
	m_device->GetDepthStencilSurface(&depth);
	cTexture* texture = p_texture;
	if (texture == 0) {
		m_device->SetRenderTarget(g_savedRenderTarget, depth);
		m_device->SetViewport(g_savedViewport);
		SetViewRect(g_savedViewport);
		g_savedRenderTarget = 0;
		g_savedViewport = 0;
	}
	else {
		if (g_savedRenderTarget == 0) {
			m_device->GetRenderTarget(&g_savedRenderTarget);
		}
		if (g_savedViewport == 0) {
			g_savedViewport = &m_viewports[m_currentViewport].m_viewport;
		}
		IDirect3DSurface8* surface;
		((IDirect3DTexture8*) texture->m_d3dTextures[1])->GetSurfaceLevel(0, &surface);
		m_device->SetRenderTarget(surface, depth);
		D3DVIEWPORT8 viewport;
		viewport.Width = texture->m_width;
		viewport.Height = texture->m_height;
		viewport.X = 0;
		viewport.Y = 0;
		viewport.MinZ = 0.0f;
		viewport.MaxZ = 1.0f;
		m_device->SetViewport(&viewport);
		SetViewRect(&viewport);
	}
}

// FUNCTION: LEGORACERS2 0x4dfec0
void cDisplay::SetAmbientColour(float* p_colour)
{
	memcpy(&m_ambientValues, p_colour, 0x10);
	unsigned char* bgra = (unsigned char*) &m_ambientColour;
	bgra[2] = (unsigned char) FloatToInt(p_colour[0] * 255.0f);
	bgra[1] = (unsigned char) FloatToInt(p_colour[1] * 255.0f);
	bgra[0] = (unsigned char) FloatToInt(p_colour[2] * 255.0f);
	bgra[3] = (unsigned char) FloatToInt(p_colour[3] * 255.0f);
	SetRenderState((D3DRENDERSTATETYPE) 0x8b, m_ambientColour);
}

// FUNCTION: LEGORACERS2 0x4dff90
int cDisplay::FUN_004dff90()
{
	return m_unk0x2459c;
}

// FUNCTION: LEGORACERS2 0x4dffa0
unsigned int cDisplay::FUN_004dffa0()
{
	return ~m_unk0x2459c & 0xffffff;
}

// FUNCTION: LEGORACERS2 0x4dffb0
void cDisplay::RenderShadowVolume(int p_count)
{
	if (m_stencilBufferPresent == 1) {
		g_clearResult = m_device->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, p_count, 0, p_count >> 1);
		SetRenderState(D3DRS_CULLMODE, (m_mirrored != 0) + 2);
		if (m_stencilUsedByContours == 0) {
			SetRenderState((D3DRENDERSTATETYPE) 0x37, 8);
		}
		g_clearResult = m_device->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, p_count, 0, p_count >> 1);
		SetRenderState(D3DRS_CULLMODE, m_mirrored ? 2 : 3);
		if (m_stencilUsedByContours == 0) {
			SetRenderState((D3DRENDERSTATETYPE) 0x37, 7);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4e00d0
void cDisplay::RenderShadow()
{
	// With a stencil buffer: shade the whole viewport with translucent white where the stencil
	// value is at least 1 (the shadow volume pass).
	if (m_stencilBufferPresent != 1) {
		return;
	}
	sShadeVertex verts[4];
	float z = (1.0f - m_transforms.m_near * 10.0f) * m_transforms.m_matrices[3].m_m[10];
	cBGRA diffuse(0xff, 0xff, 0xff, 0x30);
	cBGRA specular(0, 0, 0, 0);
	for (int i = 0; i < 4; i++) {
		verts[i].m_z = z;
		verts[i].m_rhw = 10.0f;
		verts[i].m_diffuse = diffuse;
		verts[i].m_specular = specular;
		verts[i].m_u = 0.0f;
		verts[i].m_v = 0.0f;
	}
	verts[0].m_x = verts[2].m_x = m_view.m_pos.m_x;
	verts[1].m_x = verts[3].m_x = m_view.m_size.m_x + m_view.m_pos.m_x;
	verts[0].m_y = verts[1].m_y = m_view.m_pos.m_y;
	verts[2].m_y = verts[3].m_y = m_view.m_size.m_y + m_view.m_pos.m_y;
	SetZBuffer(0);
	if (m_stencilUsedByContours == 0) {
		SetRenderState(D3DRS_STENCILREF, 1);
		SetRenderState(D3DRS_STENCILFUNC, D3DCMP_LESSEQUAL);
		SetRenderState(D3DRS_STENCILPASS, D3DSTENCILOP_KEEP);
	}
	SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
	SetVertexStream(0, sizeof(sShadeVertex), 0x1c4);
	g_clearResult = m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, verts, sizeof(sShadeVertex));
	SetZBuffer(1);
}

// FUNCTION: LEGORACERS2 0x4e02d0
void cDisplay::RenderLineList(const void* p_vertices, int p_count)
{
	int shader = m_vertexShader;
	m_streamSource = 0;
	if (shader != D3DFVF_XYZ) {
		m_vertexShader = D3DFVF_XYZ;
		m_device->SetVertexShader(D3DFVF_XYZ);
	}
	SetClampedTexture(-1);
	SetRenderState(D3DRS_ALPHABLENDENABLE, 0);
	SetRenderState((D3DRENDERSTATETYPE) 0x89, 0);
	SetZBufferBias(2);
	g_clearResult = m_device->DrawPrimitiveUP(D3DPT_LINELIST, p_count / 2, p_vertices, 12);
	SetZBufferBias(0);
	SetRenderState((D3DRENDERSTATETYPE) 0x89, 1);
}

// FUNCTION: LEGORACERS2 0x4e03d0
void cDisplay::RenderTriangleList(const void* p_vertices, int p_count)
{
	int shader = m_vertexShader;
	m_streamSource = 0;
	if (shader != (D3DFVF_XYZ | D3DFVF_NORMAL)) {
		m_vertexShader = D3DFVF_XYZ | D3DFVF_NORMAL;
		m_device->SetVertexShader(D3DFVF_XYZ | D3DFVF_NORMAL);
	}
	SetClampedTexture(-1);
	cMaterial* material = GetMaterial(0);
	material->CopyToD3DMaterial(&m_drawMaterial);
	D3DCOLORVALUE zero;
	zero.r = 0.0f;
	zero.g = 0.0f;
	zero.b = 0.0f;
	zero.a = 0.0f;
	m_drawMaterial.Ambient = zero;
	D3DCOLORVALUE one;
	one.r = 1.0f;
	one.g = 1.0f;
	one.b = 1.0f;
	one.a = 1.0f;
	m_drawMaterial.Diffuse = one;
	m_drawMaterial.Emissive = zero;
	m_device->SetMaterial(&m_drawMaterial);
	SetRenderState((D3DRENDERSTATETYPE) 0x1d, 0);
	SetRenderState((D3DRENDERSTATETYPE) 0x8d, 0);
	SetTransparency(tNotTransparent);
	g_clearResult = m_device->DrawPrimitiveUP(D3DPT_TRIANGLELIST, p_count / 3, p_vertices, 0x18);
}

// FUNCTION: LEGORACERS2 0x4e0560
void cDisplay::SetRenderPipeline(eRenderPipeline p_mode)
{
	// Render-pass state switch. Odd modes begin a pass, the following even mode ends it (mode 14
	// ends whichever pass was begun last): 1/2 unlit flat, 3/4 stencil shadow volumes, 5/6 the
	// sprite batch, 7/8 unlit double-sided, 9/10 no depth, 11-13 stencil masking.
	if (p_mode == tUndoLastPipelineState) {
		switch (g_renderPipeline) {
		case tShadowMapRendering:
			p_mode = tUndoShadowMapRendering;
			break;
		case tShadowVolumeRendering:
			p_mode = tUndoShadowVolumeRendering;
			break;
		case tParticleRendering:
			p_mode = tUndoParticleRendering;
			break;
		case tPolygonRendering:
			p_mode = tUndoPolygonRendering;
			break;
		case tOverlayRendering:
			p_mode = tUndoOverlayRendering;
			break;
		default:
			return;
		}
	}
	switch (p_mode) {
	case tShadowMapRendering:
		SetZBuffer(0);
		if (m_stencilUsedByContours == 0) {
			SetStencilWrites(0);
		}
		SetRenderState(D3DRS_ALPHABLENDENABLE, 0);
		SetRenderState(D3DRS_SPECULARENABLE, 0);
		SetRenderState(D3DRS_LIGHTING, 0);
		SetClampedTexture(-1);
		break;
	case tUndoShadowMapRendering:
		SetRenderState(D3DRS_LIGHTING, 1);
		SetZBuffer(1);
		break;
	case tShadowVolumeRendering: {
		cD3DVertexBuffer* source = (cD3DVertexBuffer*) m_pShadowBuffer;
		int fvf = source->m_entry->m_fvf;
		int stride = source->GetVertexSize();
		int buffer = (int) source->GetHardwareBuffer();
		SetVertexStream(buffer, stride, fvf);
		IDirect3DDevice8* device = m_device;
		device->SetIndices((IDirect3DIndexBuffer8*) m_shadowIndexBuffer->GetHardwareBuffer(), 0);
		SetClampedTexture(-1);
		SetRenderState(D3DRS_SPECULARENABLE, 0);
		SetRenderState(D3DRS_LIGHTING, 0);
		SetRenderState(D3DRS_ZWRITEENABLE, 0);
		if (m_stencilUsedByContours == 0) {
			SetRenderState(D3DRS_STENCILENABLE, 1);
			SetRenderState(D3DRS_STENCILFUNC, D3DCMP_ALWAYS);
			SetRenderState(D3DRS_STENCILZFAIL, D3DSTENCILOP_KEEP);
			SetRenderState(D3DRS_STENCILFAIL, D3DSTENCILOP_KEEP);
			SetRenderState(D3DRS_STENCILPASS, D3DSTENCILOP_INCR);
		}
		SetRenderState(D3DRS_ALPHABLENDENABLE, 1);
		SetRenderState(D3DRS_ALPHATESTENABLE, 0);
		SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ZERO);
		SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
		break;
	}
	case tUndoShadowVolumeRendering:
		if (m_stencilUsedByContours == 0) {
			SetRenderState(D3DRS_STENCILENABLE, 0);
			SetRenderState(D3DRS_STENCILFUNC, D3DCMP_ALWAYS);
			SetRenderState(D3DRS_STENCILZFAIL, D3DSTENCILOP_KEEP);
			SetRenderState(D3DRS_STENCILFAIL, D3DSTENCILOP_KEEP);
			SetRenderState(D3DRS_STENCILPASS, D3DSTENCILOP_KEEP);
		}
		SetRenderState(D3DRS_LIGHTING, 1);
		break;
	case tParticleRendering: {
		SetNoWorldMatrix();
		SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
		SetRenderState(D3DRS_SPECULARENABLE, 0);
		SetRenderState(D3DRS_LIGHTING, 0);
		SetVertexStream((int) m_particleVertexBuffer, 0x20, 0x1c4);
		m_transforms.FUN_inline_UpdateProducts();
		IDirect3DDevice8* device = m_device;
		device->SetIndices((IDirect3DIndexBuffer8*) m_particleIndexBuffer->GetHardwareBuffer(), 0);
		m_particleVertexBuffer->Lock(0, 0x10000, &m_particleVertices, D3DLOCK_DISCARD | D3DLOCK_NOSYSLOCK);
		break;
	}
	case tUndoParticleRendering:
		FlushParticles();
		m_particleVertexBuffer->Unlock();
		SetRenderState(D3DRS_LIGHTING, 1);
		SetRenderState(D3DRS_CULLMODE, m_mirrored != 0 ? D3DCULL_CW : D3DCULL_CCW);
		break;
	case tPolygonRendering:
		SetRenderState(D3DRS_SPECULARENABLE, 0);
		SetRenderState(D3DRS_LIGHTING, 0);
		SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
		SetNoWorldMatrix();
		SetClampedTexture(-1);
		break;
	case tUndoPolygonRendering:
		SetRenderState(D3DRS_CULLMODE, m_mirrored != 0 ? D3DCULL_CW : D3DCULL_CCW);
		SetRenderState(D3DRS_LIGHTING, 1);
		m_primVertexFormat = -1;
		break;
	case tOverlayRendering:
		SetZBuffer(0);
		SetRenderState(D3DRS_CULLMODE, D3DCULL_CCW);
		break;
	case tUndoOverlayRendering:
		SetRenderState(D3DRS_CULLMODE, m_mirrored != 0 ? D3DCULL_CW : D3DCULL_CCW);
		SetZBuffer(1);
		break;
	case tContourRendering:
		m_stencilUsedByContours = 1;
		g_stencilRef = 0;
		SetRenderState(D3DRS_STENCILENABLE, 1);
		SetRenderState(D3DRS_STENCILFUNC, D3DCMP_EQUAL);
		SetRenderState(D3DRS_STENCILREF, g_stencilRef);
		SetRenderState(D3DRS_STENCILZFAIL, D3DSTENCILOP_KEEP);
		SetRenderState(D3DRS_STENCILFAIL, D3DSTENCILOP_KEEP);
		SetRenderState(D3DRS_STENCILPASS, D3DSTENCILOP_KEEP);
		SetRenderState(D3DRS_CULLMODE, D3DCULL_CCW);
		break;
	case tNextContourRendering:
		SetRenderState(D3DRS_STENCILREF, ++g_stencilRef);
		break;
	case tUndoContourRendering:
		SetRenderState(D3DRS_CULLMODE, m_mirrored != 0 ? D3DCULL_CW : D3DCULL_CCW);
		SetRenderState(D3DRS_STENCILFUNC, D3DCMP_ALWAYS);
		break;
	}
	g_renderPipeline = p_mode;
}

inline void cDisplay::SetVertexFormat(int p_format, DWORD p_fvf)
{
	if (m_primVertexFormat != p_format) {
		m_primVertexFormat = p_format;
		m_streamSource = 0;
		if (m_vertexShader != (int) p_fvf) {
			m_vertexShader = p_fvf;
			m_device->SetVertexShader(p_fvf);
		}
	}
}

inline void cDisplay::SetStageTexture(int p_stage, int p_index)
{
	int slot = m_textureRedirection[p_index];
	if (m_stageTextures[p_stage] != slot) {
		m_stageTextures[p_stage] = slot;
		m_device->SetTexture(p_stage, m_textures[slot].m_d3dTextures[1]);
	}
}

// FUNCTION: LEGORACERS2 0x4e0db0
void cDisplay::RenderPolygon(sPrimitive* p_prim)
{
	sPrimitive2* prim2 = (sPrimitive2*) p_prim;
	int pass;
	int i;
	switch (p_prim->m_type) {
	case tPrimTriangle:
		if (p_prim->m_flags & 0x80) {
			SetStageTexture(0, p_prim->m_texture);
		}
		else {
			SetTransparency(p_prim->m_blend);
			SetClampedTexture(p_prim->m_texture);
		}
		SetVertexFormat(4, D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1);
		m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 1, p_prim->m_vertices, sizeof(sPrimVertex));
		return;
	case tPrimTriangleTwoTextures:
		SetVertexFormat(5, D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX2);
		if (prim2->m_flags & 0x80) {
			SetStageTexture(0, prim2->m_texture0);
			SetStageTexture(1, prim2->m_texture1);
			m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 1, prim2->m_vertices, sizeof(sPrimVertex2));
			return;
		}
		SetTransparency(prim2->m_blend);
		FUN_inline_TexSet()->m_blends[0].m_textureIndex = prim2->m_texture0;
		FUN_inline_TexSet()->m_blends[1].m_textureIndex = prim2->m_texture1;
		FUN_inline_TexSet()->m_blends[1].m_effect = prim2->m_effect1;
		pass = 1;
		if (m_materialList.ApplyMaterialPass(FUN_inline_TexSet(), 0) == 1) {
			do {
				m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 1, prim2->m_vertices, sizeof(sPrimVertex2));
			} while (m_materialList.ApplyMaterialPass(FUN_inline_TexSet(), pass++) == 1);
		}
		break;
	case tPrimQuad:
		if (p_prim->m_flags & 0x80) {
			SetStageTexture(0, p_prim->m_texture);
		}
		else {
			SetTransparency(p_prim->m_blend);
			SetClampedTexture(p_prim->m_texture);
		}
		SetVertexFormat(4, D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1);
		m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, p_prim->m_vertices, sizeof(sPrimVertex));
		return;
	case tPrimQuadTwoTextures:
		SetVertexFormat(5, D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX2);
		if (prim2->m_flags & 0x80) {
			SetStageTexture(0, prim2->m_texture0);
			SetStageTexture(1, prim2->m_texture1);
			m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, prim2->m_vertices, sizeof(sPrimVertex2));
			return;
		}
		SetTransparency(prim2->m_blend);
		FUN_inline_TexSet()->m_blends[0].m_textureIndex = prim2->m_texture0;
		FUN_inline_TexSet()->m_blends[1].m_textureIndex = prim2->m_texture1;
		FUN_inline_TexSet()->m_blends[1].m_effect = prim2->m_effect1;
		pass = 1;
		if (m_materialList.ApplyMaterialPass(FUN_inline_TexSet(), 0) == 1) {
			do {
				m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, prim2->m_vertices, sizeof(sPrimVertex2));
			} while (m_materialList.ApplyMaterialPass(FUN_inline_TexSet(), pass++) == 1);
		}
		break;
	case tPrimScreenTriangle: {
		static sScreenVertex flatVerts[3];
		if (p_prim->m_flags & 0x80) {
			SetStageTexture(0, p_prim->m_texture);
		}
		else {
			SetTransparency(p_prim->m_blend);
			SetClampedTexture(p_prim->m_texture);
		}
		SetVertexFormat(0, D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
		for (i = 0; i < 3; i++) {
			sPrimVertex* in = &p_prim->m_vertices[i];
			flatVerts[i].m_x = in->m_x;
			flatVerts[i].m_y = in->m_y;
			flatVerts[i].m_z = (1.0f - m_transforms.m_near / in->m_z) * m_transforms.m_matrices[3].m_m[10];
			flatVerts[i].m_rhw = 1.0f / in->m_z;
			flatVerts[i].m_colour = in->m_colour;
			flatVerts[i].m_u = in->m_u;
			flatVerts[i].m_v = in->m_v;
		}
		m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 1, flatVerts, sizeof(sScreenVertex));
		return;
	}
	case tPrimScreenTriangleTwoTextures: {
		static sScreenVertex2 triVerts[3];
		SetVertexFormat(1, D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX2);
		for (i = 0; i < 3; i++) {
			sPrimVertex2* in = &prim2->m_vertices[i];
			triVerts[i].m_x = in->m_x;
			triVerts[i].m_y = in->m_y;
			triVerts[i].m_z = (1.0f - m_transforms.m_near / in->m_z) * m_transforms.m_matrices[3].m_m[10];
			triVerts[i].m_rhw = 1.0f / in->m_z;
			triVerts[i].m_colour = in->m_colour;
			triVerts[i].m_u0 = in->m_u0;
			triVerts[i].m_v0 = in->m_v0;
			triVerts[i].m_u1 = in->m_u1;
			triVerts[i].m_v1 = in->m_v1;
		}
		if (prim2->m_flags & 0x80) {
			SetStageTexture(0, prim2->m_texture0);
			SetStageTexture(1, prim2->m_texture1);
			m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 1, triVerts, sizeof(sScreenVertex2));
			return;
		}
		SetTransparency(prim2->m_blend);
		FUN_inline_TexSet()->m_blends[0].m_textureIndex = prim2->m_texture0;
		FUN_inline_TexSet()->m_blends[1].m_textureIndex = prim2->m_texture1;
		FUN_inline_TexSet()->m_blends[1].m_effect = prim2->m_effect1;
		pass = 1;
		if (m_materialList.ApplyMaterialPass(FUN_inline_TexSet(), 0) == 1) {
			do {
				m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 1, triVerts, sizeof(sScreenVertex2));
			} while (m_materialList.ApplyMaterialPass(FUN_inline_TexSet(), pass++) == 1);
		}
		break;
	}
	case tPrimScreenQuad: {
		static sScreenVertex vertices[4];
		if (p_prim->m_flags & 0x80) {
			SetStageTexture(0, p_prim->m_texture);
		}
		else {
			SetTransparency(p_prim->m_blend);
			SetClampedTexture(p_prim->m_texture);
		}
		SetVertexFormat(0, D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
		for (i = 0; i < 4; i++) {
			sPrimVertex* in = &p_prim->m_vertices[i];
			vertices[i].m_x = in->m_x;
			vertices[i].m_y = in->m_y;
			vertices[i].m_z = (1.0f - m_transforms.m_near / in->m_z) * m_transforms.m_matrices[3].m_m[10];
			vertices[i].m_rhw = 1.0f / in->m_z;
			vertices[i].m_colour = in->m_colour;
			vertices[i].m_u = in->m_u;
			vertices[i].m_v = in->m_v;
		}
		m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, vertices, sizeof(sScreenVertex));
		return;
	}
	case tPrimScreenQuadTwoTextures: {
		static sScreenVertex2 quadStrip[4];
		SetVertexFormat(1, D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX2);
		for (i = 0; i < 4; i++) {
			sPrimVertex2* in = &prim2->m_vertices[i];
			quadStrip[i].m_x = in->m_x;
			quadStrip[i].m_y = in->m_y;
			quadStrip[i].m_z = (1.0f - m_transforms.m_near / in->m_z) * m_transforms.m_matrices[3].m_m[10];
			quadStrip[i].m_rhw = 1.0f / in->m_z;
			quadStrip[i].m_colour = in->m_colour;
			quadStrip[i].m_u0 = in->m_u0;
			quadStrip[i].m_v0 = in->m_v0;
			quadStrip[i].m_u1 = in->m_u1;
			quadStrip[i].m_v1 = in->m_v1;
		}
		if (prim2->m_flags & 0x80) {
			SetStageTexture(0, prim2->m_texture0);
			SetStageTexture(1, prim2->m_texture1);
			m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, quadStrip, sizeof(sScreenVertex2));
			return;
		}
		SetTransparency(prim2->m_blend);
		FUN_inline_TexSet()->m_blends[0].m_textureIndex = prim2->m_texture0;
		FUN_inline_TexSet()->m_blends[1].m_textureIndex = prim2->m_texture1;
		FUN_inline_TexSet()->m_blends[1].m_effect = prim2->m_effect1;
		pass = 0;
		while (m_materialList.ApplyMaterialPass(FUN_inline_TexSet(), pass++) == 1) {
			m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, quadStrip, sizeof(sScreenVertex2));
		}
		break;
	}
	}
}

// FUNCTION: LEGORACERS2 0x4e18a0
void cDisplay::SetMapTypeTransform(int p_index, const Matrix* p_rot, const Vector* p_pos)
{
	sMatrixSlot* slot = &m_mapTransforms[p_index];
	SetMatrixElement(&slot->m_m[0], p_rot->m_m[0][0]);
	SetMatrixElement(&slot->m_m[1], p_rot->m_m[1][0]);
	SetMatrixElement(&slot->m_m[2], p_rot->m_m[2][0]);
	SetMatrixElement(&slot->m_m[4], p_rot->m_m[0][1]);
	SetMatrixElement(&slot->m_m[5], p_rot->m_m[1][1]);
	SetMatrixElement(&slot->m_m[6], p_rot->m_m[2][1]);
	SetMatrixElement(&slot->m_m[8], p_rot->m_m[0][2]);
	SetMatrixElement(&slot->m_m[9], p_rot->m_m[1][2]);
	SetMatrixElement(&slot->m_m[10], p_rot->m_m[2][2]);
	slot->m_m[12] = p_pos->m_x;
	slot->m_m[13] = p_pos->m_y;
	slot->m_m[14] = p_pos->m_z;
	slot->m_m[11] = 0.0f;
	slot->m_m[7] = 0.0f;
	slot->m_m[3] = 0.0f;
	slot->m_m[15] = 1.0f;
	slot->m_valid = 1;
	m_mapTransformsSet = 1;
}

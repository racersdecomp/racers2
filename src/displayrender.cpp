#include "app.h"
#include "asmmem.h" // LR2_DEAD_DEBUG_ASM
#include "display.h"
#include "maths.h"
#include "memmanager.h"
#include "model.h"
#include "overlayprops.h"
#include "particle.h" // cParticle (RenderParticle / RenderParticleSetup)
#include "spriteclip.h" // FUN_004fb880
#include "window.h"

#include <math.h>
#include <string.h>
#include <windows.h>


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

// By-value float parameters of an inlined call stay on the FPU stack, which gives the original's
// fld / fstp copies.
inline void FUN_inline_SetFloat(float* p_dst, float p_value)
{
	*p_dst = p_value;
}

// GLOBAL: LEGORACERS2 0x54add0
float g_unk0x54add0[16] = {1.0f, 0, 0, 0, 0, -1.0f, 0, 0, 0, 0, 1.0f, 0, 0, 0, 0, 1.0f};

// GLOBAL: LEGORACERS2 0x54ae10
int g_unk0x54ae10[8] = {0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17}; // D3DTS_TEXTURE0 + stage

// GLOBAL: LEGORACERS2 0x54ae30
float g_unk0x54ae30[16] = {0.25f, 0, 0, 0, 0, 0.25f, 0, 0, 0, 0, 1.0f, 0, 0.5f, 0.5f, 0, 1.0f};

// GLOBAL: LEGORACERS2 0x54ae70
float g_unk0x54ae70[16] = {0.5f, 0, 0, 0, 0, 0.5f, 0, 0, 0, 0, 1.0f, 0, 0.5f, 0.5f, 0, 1.0f};

// GLOBAL: LEGORACERS2 0x536bc4
const float g_unk0x536bc4 = 400.0f;

// GLOBAL: LEGORACERS2 0x536bac
const int g_unk0x536bac[6] = {4, 5, 6, 2, 3, 1};

// GLOBAL: LEGORACERS2 0x67bc78
sDisplayStats g_unk0x67bc78;

// original: the eight globals below have explicit zero initialisers; VC6 puts such variables at the
// end of the unit's .bss in declaration order, matching the original's 0x67bd58-0x67bd74 run (the
// end compares of VTable0x140's vertex loops name 0x67bd58).
// Four bytes at 0x67bd54 that nothing in the exe references: the last static array ends at 0x67bd54 and the
// next global is at 0x67bd58, so the original declared one more (dead) variable here. DEAD-DEBUG-PAD.
// sco9: real storage, not a code pad (the original unit's .bss has these bytes). An unused global, or one only
// compiled-out debug code used; no code refers to it, so its name and type cannot be recovered.
// GLOBAL: LEGORACERS2 0x67bd54
int g_unk0x67bd54 = 0;

// GLOBAL: LEGORACERS2 0x67bd58
HRESULT g_unk0x67bd58 = 0;

// GLOBAL: LEGORACERS2 0x67bd5c
DWORD g_unk0x67bd5c = 0;

// GLOBAL: LEGORACERS2 0x67bd60
float g_unk0x67bd60 = 0; // FUN_004de990 normal-colour rotation angle

// GLOBAL: LEGORACERS2 0x67bd64
float g_unk0x67bd64 = 0; // FUN_004de990 texture-scroll rotation angle

// GLOBAL: LEGORACERS2 0x67bd68
IDirect3DSurface8* g_unk0x67bd68 = 0;

// GLOBAL: LEGORACERS2 0x67bd6c
sViewportRecord* g_unk0x67bd6c = 0;

// GLOBAL: LEGORACERS2 0x67bd70
eRenderPipeline g_unk0x67bd70 = tGenericRendering; // last VTable0x124 mode

// GLOBAL: LEGORACERS2 0x67bd74
int g_unk0x67bd74 = 0; // stencil reference of VTable0x124 modes 11 / 12

// Second part of the Direct3D renderer, 0x4dc570 - 0x4e1930: render-state helpers, the matrix
// stack, projection setup and the sprite vertex batch. Starts with the maths.h thunk (0x4dc570)
// and initialiser (0x4dc580), which are not annotated. Functions of more than 600 bytes are left
// as stubs elsewhere. Names are guesses.

// FUNCTION: LEGORACERS2 0x4dc590
void cDisplay::FUN_004dc590(int p_linear)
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
		m_unk0xc6268++;
	}
	else {
		m_unk0xc6268--;
	}
}

// FUNCTION: LEGORACERS2 0x4dc990
int cDisplay::SkyBoxClearsZBuffer()
{
	if (m_fillMode != 3) {
		return 0;
	}
	return m_unk0xc6268 > 0;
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
		float z = m_transforms.m_unk0x244;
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
		prim.m_type = 6;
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
			SetCurrentViewport(m_unk0x24520);
			int b = FloatToInt(m_clearColour[2] * 255.0f);
			int g = FloatToInt(m_clearColour[1] * 255.0f);
			int r = FloatToInt(m_clearColour[0] * 255.0f);
			int a = FloatToInt(m_clearColour[3] * 255.0f);
			g_unk0x67bd58 = m_device->Clear(0, NULL, flags, ((a << 8 | r) << 8 | g) << 8 | b, 1.0f, 0);
			if (g_unk0x67bd58 != 0) {
				return 0;
			}
		}
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x4dccc0
void cDisplay::SetTransparency(eTransparencyType p_mode)
{
	if (m_unk0xc6288 == 1) {
		p_mode = m_unk0xc628c;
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
void cDisplay::FUN_004dcf30(cRenderGroup& p_group)
{
	sUnk0x4c06d0* material = GetMaterial(p_group.m_material);
	if (m_unk0xc70a0 == 1) {
		sMatrixSlot* slot = m_unk0xc70a4;
		for (int i = 0; i < 9; i++, slot++) {
			slot->m_valid = 0;
		}
		m_unk0xc70a0 = 0;
	}
	if (material->m_pCallback != 0) {
		material->m_pCallback(material, 0);
	}
	material->FUN_004fb7f0(m_unk0x24528);
	if (m_unk0xc6274 == 1) {
		m_unk0x24568 = 0;
		*(sFloat4*) m_unk0x24538 = *(sFloat4*) m_unk0xc6278;
		*(sFloat4*) m_unk0x24528 = *(sFloat4*) m_unk0xc6278;
		*(sFloat4*) m_unk0x24558 = *(sFloat4*) m_unk0xc6278;
		SetRenderState((D3DRENDERSTATETYPE) 0x94, 0);
		SetRenderState((D3DRENDERSTATETYPE) 0x8d, 0);
	}
	m_device->SetMaterial((D3DMATERIAL8*) m_unk0x24528);
	int value;
	if (m_unk0x24568 == 0) {
		value = 0;
	}
	else {
		value = m_unk0xc6270;
	}
	SetRenderState((D3DRENDERSTATETYPE) 0x1d, value);
	SetTransparency(material->m_transparencyType);
}

// FUNCTION: LEGORACERS2 0x4dd0b0
void cDisplay::FUN_004dd0b0(int p_index)
{
	sUnk0x4c06d0* material = GetMaterial(p_index);
	material->FUN_004fb7f0(m_unk0x24528);
	m_device->SetMaterial((D3DMATERIAL8*) m_unk0x24528);
	int value;
	if (m_unk0x24568 == 0) {
		value = 0;
	}
	else {
		value = m_unk0xc6270;
	}
	SetRenderState((D3DRENDERSTATETYPE) 0x1d, value);
	SetTransparency(material->m_transparencyType);
}

// FUNCTION: LEGORACERS2 0x4dd130
int cDisplay::BeginRendering()
{
	if (m_unk0xc7ed0 != 0) {
		cApplication* app = cApplication::GetApp();
		if (app->RenderInBackground() != 0 || (GetActiveWindow() == g_unk0x67a4a0.m_hwnd && IsIconic(g_unk0x67a4a0.m_hwnd) == 0)) {
			HRESULT result = m_device->TestCooperativeLevel();
			if (result != D3DERR_DEVICELOST) {
				if (result == D3DERR_DEVICENOTRESET) {
					FUN_004db9c0();
					if (m_device->Reset(&m_presentParams) == 0) {
						FUN_004bf6e0();
						CreateVertexBuffers();
						FUN_004dc000();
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
					m_unk0xc6270 = value;
					FUN_004e1fa0();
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
void cUnk0x245e8::FUN_004dd240(sDisplayStats* p_out)
{
	DWORD now = timeGetTime();
	if (g_unk0x67bd5c == 0) {
		FILL_MEMORY_GLOBAL(g_unk0x67bc78, 0, 0x18, fill)
	}
	if (now - g_unk0x67bd5c > 1000) {
		if (g_unk0x67bd5c != 0) {
			g_unk0x67bc78.m_unk0x00[0] = (float) (m_unk0x04 - m_unk0x5b4);
			float count = (float) (m_unk0x00 - m_unk0x5b0);
			g_unk0x67bc78.m_unk0x00[1] = count;
			if (g_unk0x67bc78.m_unk0x00[0] > 0.0f) {
				count /= g_unk0x67bc78.m_unk0x00[0];
			}
			g_unk0x67bc78.m_unk0x00[2] = count;
			unsigned int sum = 0;
			for (int i = 0; i < 8; i++) {
				sum += m_unk0x568[i].m_count - m_unk0xb18[i].m_count;
			}
			if (g_unk0x67bc78.m_unk0x00[0] > 0.0f) {
				g_unk0x67bc78.m_unk0x00[3] = sum / g_unk0x67bc78.m_unk0x00[0];
			}
			else {
				g_unk0x67bc78.m_unk0x00[3] = sum;
			}
			if (g_unk0x67bc78.m_unk0x00[0] > 0.0f) {
				g_unk0x67bc78.m_unk0x00[5] = (unsigned int) (m_unk0x5a8.m_count - m_unk0xb58.m_count) / g_unk0x67bc78.m_unk0x00[0];
			}
			else {
				g_unk0x67bc78.m_unk0x00[5] = (unsigned int) (m_unk0x5a8.m_count - m_unk0xb58.m_count);
			}
		}
		m_unk0x5b0 = m_unk0x00;
		m_unk0x5b4 = m_unk0x04;
		COPY_MEMORY2(m_unk0x5b8, m_unk0x08, 0x560, copy1)
		COPY_MEMORY2(m_unk0xb18, m_unk0x568, 0x40, copy2)
		COPY_MEMORY2(&m_unk0xb58, &m_unk0x5a8, 8, copy3)
		g_unk0x67bd5c = now;
	}
	*p_out = g_unk0x67bc78;
}

// The draw call's render-state overrides. An inline helper in the original: VC6 does not expand
// SetRenderState inside it once it is itself expanded into VTable0x4c (0x4dd460 calls 0x4adfe0 for
// these eight but inlines the restores below): its nested share (remaining budget - its size) / the
// candidate sites left (it, SetGeometry, DrawGroup x2, the colour helper, ...) is below SetRenderState's
// 76 IL (INLINER-BUDGET, notes/workers/srs1.md).
inline void cDisplay::FUN_inline_SetDrawFlags(sRenderEffects effects)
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

// The vertex buffer's stream record (an inline accessor: 0x4dd900 expands it, 0x4dd460 calls the
// out-of-line copy emitted right after it, from inside FUN_inline_SetGeometry).
// FUNCTION: LEGORACERS2 0x4dd8d0
inline void cD3DVertexBuffer::FUN_004dd8d0(sSurfaceInfo* p_out)
{
	p_out->m_unk0x00 = (int) m_entry->m_buffer;
	p_out->m_unk0x04 = m_entryFirst;
	p_out->m_unk0x08 = GetVertexSize();
	p_out->m_unk0x0c = m_entry->m_fvf;
}

// Binds a draw call's vertex stream (cached buffer and shader) and its index buffer; shared by
// both draw virtuals (0x4dd460, 0x4dd900).
inline void cDisplay::FUN_inline_SetGeometry(cD3DVertexBuffer* p_source, cPrimitiveBuffer* p_indices)
{
	sSurfaceInfo info;
	p_source->FUN_004dd8d0(&info);
	if (m_unk0xc761c != info.m_unk0x00) {
		m_unk0xc761c = info.m_unk0x00;
		m_device->SetStreamSource(0, (IDirect3DVertexBuffer8*) info.m_unk0x00, info.m_unk0x08);
		if (m_unk0xc7620 != info.m_unk0x0c) {
			m_unk0xc7620 = info.m_unk0x0c;
			m_device->SetVertexShader(info.m_unk0x0c);
		}
	}
	IDirect3DDevice8* device = m_device;
	device->SetIndices((IDirect3DIndexBuffer8*) p_indices->GetHardwareBuffer(), info.m_unk0x04);
}

// Draws a draw call's indexed primitives with the bound stream and indices (VTable0x4c's two
// identical draws; 0x4dd900 writes its own and keeps the result).
inline HRESULT cDisplay::FUN_inline_DrawGroup(cRenderGroup* p_call, cPrimitiveBuffer* p_indices)
{
	return m_device->DrawIndexedPrimitive((D3DPRIMITIVETYPE) g_unk0x536bac[p_indices->m_primitiveType], 0, p_call->m_numVertices, 0, p_call->m_numFaces);
}

// A material's emissive colour and opacity as a byte colour (the wireframe overlay's colour override,
// PS2 SetMaterialColourOverride(cRGBA)).
static inline sColour4 FUN_inline_EmissiveColour(sUnk0x4c06d0* p_material)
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
	m_unk0xc7a28 = *(unsigned short*) &flags;
	FUN_inline_SetDrawFlags(flags);
	FUN_004dcf30(p_group);
	FUN_inline_SetGeometry(source, indices);
	if (!p_group.GetEffects().m_noPolygons) {
		if (p_group.m_layers.m_effects & 8) {
			FUN_004de990(&p_group);
		}
		unsigned int mask = p_group.m_layers.m_effects;
		sMaterial* material = m_materialList.FUN_004e24c0(mask);
		if (material->m_numPasses > 0) {
			sRenderPass* pass = material->m_passes;
			int count = material->m_numPasses;
			do {
				if (pass->FUN_004e2160(&p_group.m_layers) == 1) {
					FUN_inline_DrawGroup(&p_group, indices);
				}
				pass++;
			} while (--count);
		}
	}
	if (p_group.GetEffects().m_wireframe) {
		// Wireframe overlay in the material's emissive colour.
		sUnk0x4c06d0* material = GetMaterial(p_group.m_material);
		SetMaterialColourOverride(FUN_inline_EmissiveColour(material));
		SetRenderState(D3DRS_FILLMODE, D3DFILL_WIREFRAME);
		FUN_004dcf30(p_group);
		FUN_004e1e60(-1);
		FUN_inline_DrawGroup(&p_group, indices);
		RemoveMaterialColourOverride();
		RemoveTransparencyOverride();
		SetRenderState(D3DRS_FILLMODE, m_fillMode);
	}
	if (m_unk0xc7a28 != 0) {
		if (m_unk0xc7a28 & 0x20) {
			SetRenderState(D3DRS_CULLMODE, m_mirrored != 0 ? D3DCULL_CW : D3DCULL_CCW);
		}
		if (m_unk0xc7a28 & 0x40) {
			SetRenderState(D3DRS_LIGHTING, 1);
		}
		if (m_unk0xc7a28 & 8) {
			SetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
		}
		if (m_unk0xc7a28 & 0x10) {
			SetRenderState(D3DRS_ZWRITEENABLE, 1);
		}
		if (m_unk0xc7a28 & 1) {
			SetRenderState(D3DRS_ZBIAS, 0);
		}
		if (m_unk0xc7a28 & 0x200) {
			SetRenderState((D3DRENDERSTATETYPE) 0x94, 0);
			SetRenderState((D3DRENDERSTATETYPE) 0x8d, 0);
		}
	}
	SetRenderState(D3DRS_CLIPPING, 1);
}

static inline unsigned short FUN_inline_PrimCount(const cRenderGroup* p_call)
{
	return p_call->m_numFaces;
}

static inline unsigned short FUN_inline_VertCount(const cRenderGroup* p_call)
{
	return p_call->m_numVertices;
}

// FUNCTION: LEGORACERS2 0x4dd900
void cDisplay::ProcessAndRenderGeometryNoSetup(cRenderGroup& p_group)
{
	cD3DVertexBuffer* source = (cD3DVertexBuffer*) p_group.m_pVertexBuffer;
	cPrimitiveBuffer* indices = p_group.m_pPrimitiveBuffer;
	FUN_inline_SetGeometry(source, indices);
	D3DPRIMITIVETYPE type = (D3DPRIMITIVETYPE) g_unk0x536bac[indices->m_primitiveType];
	g_unk0x67bd58 = m_device->DrawIndexedPrimitive(type, 0, FUN_inline_VertCount(&p_group), 0, FUN_inline_PrimCount(&p_group));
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
void sDisplayTransforms::FUN_004ddad0(float* p_dst, const float* p_lhs, const float* p_rhs)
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
	if (p_depth < m_transforms.m_unk0x240) {
		p_depth = m_transforms.m_unk0x240;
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
void FUN_004dddc0(const Vector* p_angles, float* p_out)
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
void FUN_004ddeb0(float* p_lhs, const float* p_rhs)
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
	float w = p_rot->m_w;
	float w2 = w + w;
	float xx = (p_rot->m_x * p_rot->m_x) + (p_rot->m_x * p_rot->m_x);
	float yy = (p_rot->m_y * p_rot->m_y) + (p_rot->m_y * p_rot->m_y);
	float zz = (p_rot->m_z * p_rot->m_z) + (p_rot->m_z * p_rot->m_z);
	float wx = w2 * p_rot->m_x;
	float wy = w2 * p_rot->m_y;
	float wz = w2 * p_rot->m_z;
	float xy = (p_rot->m_x * p_rot->m_y) + (p_rot->m_x * p_rot->m_y);
	float xz = (p_rot->m_z * p_rot->m_x) + (p_rot->m_z * p_rot->m_x);
	float yz = (p_rot->m_z * p_rot->m_y) + (p_rot->m_z * p_rot->m_y);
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
	FUN_inline_SetFloat(&world[0], p_rot->m_m[0][0]);
	FUN_inline_SetFloat(&world[1], p_rot->m_m[1][0]);
	FUN_inline_SetFloat(&world[2], p_rot->m_m[2][0]);
	FUN_inline_SetFloat(&world[4], p_rot->m_m[0][1]);
	FUN_inline_SetFloat(&world[5], p_rot->m_m[1][1]);
	FUN_inline_SetFloat(&world[6], p_rot->m_m[2][1]);
	FUN_inline_SetFloat(&world[8], p_rot->m_m[0][2]);
	FUN_inline_SetFloat(&world[9], p_rot->m_m[1][2]);
	FUN_inline_SetFloat(&world[10], p_rot->m_m[2][2]);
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

inline float FUN_inline_Cot(float p_angle)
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
	FUN_inline_SetFloat(&view[0], transposed.m_m[0][0]);
	FUN_inline_SetFloat(&view[1], transposed.m_m[1][0]);
	FUN_inline_SetFloat(&view[2], transposed.m_m[2][0]);
	FUN_inline_SetFloat(&view[4], transposed.m_m[0][1]);
	FUN_inline_SetFloat(&view[5], transposed.m_m[1][1]);
	FUN_inline_SetFloat(&view[6], transposed.m_m[2][1]);
	FUN_inline_SetFloat(&view[8], transposed.m_m[0][2]);
	FUN_inline_SetFloat(&view[9], transposed.m_m[1][2]);
	FUN_inline_SetFloat(&view[10], transposed.m_m[2][2]);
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
	FUN_inline_SetFloat(&world[0], p_rot->m_m[0][0]);
	FUN_inline_SetFloat(&world[1], p_rot->m_m[1][0]);
	FUN_inline_SetFloat(&world[2], p_rot->m_m[2][0]);
	FUN_inline_SetFloat(&world[4], p_rot->m_m[0][1]);
	FUN_inline_SetFloat(&world[5], p_rot->m_m[1][1]);
	FUN_inline_SetFloat(&world[6], p_rot->m_m[2][1]);
	FUN_inline_SetFloat(&world[8], p_rot->m_m[0][2]);
	FUN_inline_SetFloat(&world[9], p_rot->m_m[1][2]);
	FUN_inline_SetFloat(&world[10], p_rot->m_m[2][2]);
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
	FUN_004dddc0(&angles, rotation);
	FUN_004ddeb0(world, rotation);
	FUN_004ddeb0(world, g_unk0x54add0);
}

// FUNCTION: LEGORACERS2 0x4de2e0
void cDisplay::SetProjectionMatrix(float p_scale, float p_fovX, float p_fovY, float p_near, float p_far, int p_perspective)
{
	float* projection = m_transforms.m_matrices[3].m_m;
	FILL_MEMORY(projection, 0, 0x40, fill)
	m_transforms.m_unk0x240 = p_near;
	m_transforms.m_unk0x244 = p_far;
	if (p_perspective != 0) {
		m_transforms.m_matrices[3].m_m[11] = 1.0f;
		float depthScale = p_far / (p_far - p_near);
		projection[0] = FUN_inline_Cot(p_fovX * 0.5f);
		m_transforms.m_matrices[3].m_m[5] = FUN_inline_Cot(p_fovY * 0.5f);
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
	m_transforms.m_unk0x248 = (((float) (unsigned int) gpDisplayChars->m_width * 0.0015625f) * g_unk0x536bc4) * projection[0];
	if (m_mirrored == 1) {
		projection[0] = projection[0] * -1.0f;
	}
	m_device->SetTransform(D3DTS_PROJECTION, (D3DMATRIX*) projection);
}

// Counts read through 16-bit accessors where the original widens with `and eax, 0xffff` (the
// direct member reads use the xor form).
inline unsigned short FUN_inline_BumpVerts(cRenderGroup* p_call)
{
	return p_call->m_numVertices;
}
inline unsigned short FUN_inline_BumpFaces(cRenderGroup* p_call)
{
	return p_call->m_numFaces;
}

// FUNCTION: LEGORACERS2 0x4de460
void cDisplay::CreateBumpMapDirections(cRenderGroup& p_group)
{
	LR2_DEAD_DEBUG_ASM();
	// Builds the per-vertex bump map tangent / binormal pairs (p_group.m_unk0x08) of a triangle
	// list once: per face from the positions and the coordinates of the base texture stage, then
	// summed per vertex and normalised.
	if (FUN_004e6380() == 1) {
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
	p_group.m_pBumpData = cMemorySystem::GetMemorySys()->GetMemory(FUN_inline_BumpVerts(&p_group) * 0x18, "Bump map vectors");
	float* faces = (float*) cMemorySystem::GetMemorySys()->GetMemoryHigh(FUN_inline_BumpFaces(&p_group) * 0x18, "FaceDirections");
	unsigned short* index = indices->m_vertexIndices;
	Vector t;
	Vector b;
	Vector* tangent = (Vector*) faces;
	Vector* binormal = (Vector*) faces + p_group.m_numFaces;
	unsigned int n;
	if (source->Open(0, FUN_inline_BumpVerts(&p_group), 0, 0) == 1) {
		for (n = 0; n < p_group.m_numFaces; n++) {
			Vector* p0 = source->GetVector(*index);
			float* uv0 = source->GetTextureCoord(*index++, 0);
			Vector* p1 = source->GetVector(*index);
			float* uv1 = source->GetTextureCoord(*index++, 0);
			Vector* p2 = source->GetVector(*index);
			float* uv2 = source->GetTextureCoord(*index++, 0);
			float e1x = p0->m_x - p1->m_x;
			float e1y = p0->m_y - p1->m_y;
			float e1z = p0->m_z - p1->m_z;
			float du1 = uv0[set * 2] - uv1[set * 2];
			float dv1 = uv0[set * 2 + 1] - uv1[set * 2 + 1];
			float e2x = p1->m_x - p2->m_x;
			float e2y = p1->m_y - p2->m_y;
			float e2z = p1->m_z - p2->m_z;
			float du2 = uv1[set * 2] - uv2[set * 2];
			float dv2 = uv1[set * 2 + 1] - uv2[set * 2 + 1];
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
		t = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
		b = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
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
struct sUVPair {
	float m_u;
	float m_v;
};

// FUNCTION: LEGORACERS2 0x4de990
void cDisplay::FUN_004de990(cRenderGroup* p_call)
{
	if (FUN_004e6380() == 1) {
		// Colour each vertex by its normal turned by a slowly rotating frame (normal map light).
		cVertexBuffer* source = p_call->m_pVertexBuffer;
		// Alpha never set: c2 packs this local into p_call's dead parameter slot, so the original's colour keeps
		// p_call's high byte there (op45: replaces the old &p_call byte-pointer device, 89.63 -> 93.15).
		cBGRA colour;
		int count = source->GetNumVertices();
		Matrix world;
		world.FUN_inline_SetColumn(0, m_transforms.m_matrices[1].m_m[0], m_transforms.m_matrices[1].m_m[1], m_transforms.m_matrices[1].m_m[2]);
		world.FUN_inline_SetColumn(1, m_transforms.m_matrices[1].m_m[4], m_transforms.m_matrices[1].m_m[5], m_transforms.m_matrices[1].m_m[6]);
		world.FUN_inline_SetColumn(2, m_transforms.m_matrices[1].m_m[8], m_transforms.m_matrices[1].m_m[9], m_transforms.m_matrices[1].m_m[10]);
		Vector dir;
		dir.m_x = (float) sin(g_unk0x67bd60);
		dir.m_y = 1.0f;
		dir.m_z = (float) cos(g_unk0x67bd60);
		dir.Normalise();
		g_unk0x67bd60 += 0.02f;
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
		float* vectors = (float*) p_call->m_pBumpData;
		cTextureBlends* tex = &p_call->m_layers;
		cTextureBlend* stage = tex->FUN_004dede0(0);
		int baseSet;
		if (stage != 0) {
			baseSet = stage->m_coordIndex & 0xf;
		}
		else {
			baseSet = 0xf;
		}
		int set;
		stage = 0;
		for (short i = 0; i < tex->m_numEffects; i++) {
			if (tex->m_blends[i].m_effect == 3) {
				stage = &tex->m_blends[i];
				break;
			}
		}
		Matrix world;
		if (stage != 0) {
			set = stage->m_coordIndex & 0xf;
			world.FUN_inline_SetColumn(0, m_transforms.m_matrices[1].m_m[0], m_transforms.m_matrices[1].m_m[4], m_transforms.m_matrices[1].m_m[8]);
			world.FUN_inline_SetColumn(1, m_transforms.m_matrices[1].m_m[1], m_transforms.m_matrices[1].m_m[5], m_transforms.m_matrices[1].m_m[9]);
			world.FUN_inline_SetColumn(2, m_transforms.m_matrices[1].m_m[2], m_transforms.m_matrices[1].m_m[6], m_transforms.m_matrices[1].m_m[10]);
		}
		else {
			set = 0xf;
			world.FUN_inline_SetColumn(0, m_transforms.m_matrices[1].m_m[0], m_transforms.m_matrices[1].m_m[4], m_transforms.m_matrices[1].m_m[8]);
			world.FUN_inline_SetColumn(1, m_transforms.m_matrices[1].m_m[1], m_transforms.m_matrices[1].m_m[5], m_transforms.m_matrices[1].m_m[9]);
			world.FUN_inline_SetColumn(2, m_transforms.m_matrices[1].m_m[2], m_transforms.m_matrices[1].m_m[6], m_transforms.m_matrices[1].m_m[10]);
		}
		cVertexBuffer* source = p_call->m_pVertexBuffer;
		if (baseSet == 0xf || set == 0xf || vectors == 0) {
			return;
		}
		stage = p_call->m_layers.FUN_004dede0(3);
		int index;
		if (stage != 0) {
			index = stage->m_textureIndex;
		}
		else {
			index = -1;
		}
		cTexture* texture = &m_textures[m_unk0x22cdc[index]];
		float scaleU = 1.0f / (float) texture->m_width;
		float scaleV = 1.0f / (float) texture->m_height;
		Vector dir;
		dir.m_x = (float) sin(g_unk0x67bd64);
		dir.m_y = 1.0f;
		dir.m_z = (float) cos(g_unk0x67bd64);
		dir.Normalise();
		g_unk0x67bd64 += 0.002f;
		dir *= world;
		if (source->Open(0, FUN_inline_BumpVerts(p_call), 0, 0) == 1) {
			source->SetVertex(0);
			for (unsigned int v = 0; v < p_call->m_numVertices; v++) {
				float* a = vectors;
				vectors += 3;
				float s = dir.Dot(*(Vector*) a);
				float* b = vectors;
				vectors += 3;
				float t = dir.Dot(*(Vector*) b);
				sUVPair uv = *(sUVPair*) source->GetTextureCoord(baseSet);
				float du = s * scaleU;
				uv.m_u = du + uv.m_u;
				uv.m_v = t * scaleV + uv.m_v;
				source->SetTextureCoord(set, &uv.m_u);
				source->SetNextVertex();
			}
			p_call->m_pVertexBuffer->Close(1);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4dede0
cTextureBlend* cTextureBlends::FUN_004dede0(int p_id)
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
		case 0:
			SetRenderState((D3DRENDERSTATETYPE) 0x38, 1);
			break;
		case 1:
			SetRenderState((D3DRENDERSTATETYPE) 0x38, 2);
			break;
		case 2:
			SetRenderState((D3DRENDERSTATETYPE) 0x38, 3);
			break;
		case 3:
			SetRenderState((D3DRENDERSTATETYPE) 0x38, 4);
			break;
		case 4:
			SetRenderState((D3DRENDERSTATETYPE) 0x38, 5);
			break;
		case 5:
			SetRenderState((D3DRENDERSTATETYPE) 0x38, 6);
			break;
		case 6:
			SetRenderState((D3DRENDERSTATETYPE) 0x38, 7);
			break;
		case 7:
			SetRenderState((D3DRENDERSTATETYPE) 0x38, 8);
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
		case 0:
			state = 0x35;
			break;
		case 1:
			state = 0x36;
			break;
		case 2:
			state = 0x37;
			break;
		}
		switch (p_op) {
		case 0:
			SetRenderState((D3DRENDERSTATETYPE) state, 1);
			break;
		case 1:
			SetRenderState((D3DRENDERSTATETYPE) state, 2);
			break;
		case 2:
			SetRenderState((D3DRENDERSTATETYPE) state, 3);
			SetRenderState((D3DRENDERSTATETYPE) 0x39, p_ref);
			break;
		case 3:
			SetRenderState((D3DRENDERSTATETYPE) state, 4);
			break;
		case 4:
			SetRenderState((D3DRENDERSTATETYPE) state, 5);
			break;
		case 5:
			SetRenderState((D3DRENDERSTATETYPE) state, 6);
			break;
		case 6:
			SetRenderState((D3DRENDERSTATETYPE) state, 7);
			break;
		case 7:
			SetRenderState((D3DRENDERSTATETYPE) state, 8);
			break;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4df190
void cDisplay::SetMaterialColourOverride(sColour4 p_colour)
{
	m_unk0xc6274 = 1;
	m_unk0xc6278[0] = (int) p_colour.m_r * 0.003921569f; // 1 / 255 (0x5325a0)
	m_unk0xc6278[1] = (int) p_colour.m_g * 0.003921569f; // 1 / 255 (0x5325a0)
	m_unk0xc6278[2] = (int) p_colour.m_b * 0.003921569f; // 1 / 255 (0x5325a0)
	m_unk0xc6278[3] = (int) p_colour.m_a * 0.003921569f; // 1 / 255 (0x5325a0)
}

// FUNCTION: LEGORACERS2 0x4df220
void cDisplay::RemoveMaterialColourOverride()
{
	m_unk0xc6274 = 0;
}

// FUNCTION: LEGORACERS2 0x4df230
void cDisplay::SetTransparencyOverride(eTransparencyType p_value)
{
	m_unk0xc6288 = 1;
	m_unk0xc628c = p_value;
}

// FUNCTION: LEGORACERS2 0x4df250
void cDisplay::RemoveTransparencyOverride()
{
	m_unk0xc6288 = 0;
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
		if (FUN_004fb880((sSpriteQuad*) &clipped) == 0) {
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
	m_materialList.FUN_004e1e20(&p_blends, 0);
	// original: listing 0x4df3db emits cmp dword ptr [esi+0x40], ebx (0) before fld [esi+0x40] (same bit-pattern float test as FLOAT_BITS in 0x4df7d0)
	if (*(int*) &sprite->m_angle != 0) {
		float angle = -sprite->m_angle;
		float sinA = sinf(angle);
		float cosA = cosf(angle);
		sVec2 half = sprite->m_rect[1];
		sVec2 centre = sprite->m_rect[0];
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
	vertices[0].m_u = sprite->m_texture.m_uv[0].m_x;
	vertices[0].m_v = sprite->m_texture.m_uv[0].m_y;
	vertices[1].m_u = sprite->m_texture.m_uv[1].m_x;
	vertices[1].m_v = sprite->m_texture.m_uv[0].m_y;
	vertices[2].m_u = sprite->m_texture.m_uv[0].m_x;
	vertices[2].m_v = sprite->m_texture.m_uv[1].m_y;
	vertices[3].m_u = sprite->m_texture.m_uv[1].m_x;
	vertices[3].m_v = sprite->m_texture.m_uv[1].m_y;
	cBGRA diffuse(sprite->m_color);
	cBGRA specular(0, 0, 0, 0);
	for (int i = 0; i < 4; i++) {
		vertices[i].m_z = 1.0f;
		vertices[i].m_rhw = 1.0f;
		vertices[i].m_diffuse = diffuse;
		vertices[i].m_specular = specular;
	}
	FUN_004e0d40(0, sizeof(sSpriteVertex), 0x1c4);
	g_unk0x67bd58 = m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, vertices, sizeof(sSpriteVertex));
}

// FUNCTION: LEGORACERS2 0x4df6b0
void cDisplay::SetupParticleRendering(int p_a, eTransparencyType p_b, float, float)
{
	FUN_004df760();
	SetTransparency(p_b);
	FUN_004e1e60(p_a);
}

// FUNCTION: LEGORACERS2 0x4df6e0
void cDisplay::RenderParticleSetup(cParticle& p_particle)
{
	SetupParticleRendering(p_particle.m_texture.m_page, p_particle.m_transparency, p_particle.FUN_inline_GetXSize(), p_particle.FUN_inline_GetMaxSize());
	RenderParticle(p_particle);
}

// FUNCTION: LEGORACERS2 0x4df720
unsigned char* cDisplay::FUN_004df720()
{
	if (m_unk0xc7ef4 + 4 > 0x800) {
		FUN_004df760();
	}
	unsigned char* entry = m_unk0xc7f00 + m_unk0xc7ef4 * 0x20;
	m_unk0xc7ef4 += 4;
	return entry;
}

// FUNCTION: LEGORACERS2 0x4df760
void cDisplay::FUN_004df760()
{
	if (m_unk0xc7ef4 != 0) {
		m_unk0xc7ef8->Unlock();
		g_unk0x67bd58 = m_device->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, m_unk0xc7ef4, 0, m_unk0xc7ef4 >> 1);
		m_unk0xc7ef4 = 0;
		m_unk0xc7ef8->Lock(0, 0x10000, &m_unk0xc7f00, 0x2800);
	}
}

// Float compared through its bit pattern (valid for non-negative values), as the original does.
#define FLOAT_BITS(p_f) (*(int*) &(p_f))
// The same through a by-value copy: the original stores each edge sum twice (the edge and a shared
// temporary that is compared), i.e. an inline function's parameter.
static inline int FloatBits(float p_f)
{
	return *(int*) &p_f;
}

// Axis-aligned sprite quad corners (0 top-left, 1 top-right, 2 bottom-left, 3 bottom-right). The by-value
// parameters stay x87 variables in the caller (left, top and right on the FPU, bottom homed): that only happens with
// computed arguments (a named local argument is folded, FR-13) and with this parameter order (bound last to first:
// left, right, top, bottom are loaded in that order in the original). UNSURE: parameter order taken from the code.
static inline void FUN_inline_SetQuadCorners(sBatchVertex* p_v, float p_bottom, float p_top, float p_right, float p_left)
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
	if (FLOAT_BITS(screen.m_z) < FLOAT_BITS(m_transforms.m_unk0x240)) {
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
	float scale = rw * m_transforms.m_unk0x248;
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
	sBatchVertex* v = (sBatchVertex*) FUN_004df720();
	int angle = p_particle.m_angle;
	if (angle == 0) {
		FUN_inline_SetQuadCorners(v, halfH + screen.m_y, screen.m_y - halfH, halfW + screen.m_x, screen.m_x - halfW);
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
	FLOAT_BITS(v[0].m_u) = FLOAT_BITS(v[2].m_u) = FLOAT_BITS(p_particle.m_texture.m_uv[0].m_x);
	FLOAT_BITS(v[0].m_v) = FLOAT_BITS(v[1].m_v) = FLOAT_BITS(p_particle.m_texture.m_uv[0].m_y);
	FLOAT_BITS(v[1].m_u) = FLOAT_BITS(v[3].m_u) = FLOAT_BITS(p_particle.m_texture.m_uv[1].m_x);
	FLOAT_BITS(v[2].m_v) = FLOAT_BITS(v[3].m_v) = FLOAT_BITS(p_particle.m_texture.m_uv[1].m_y);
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
		m_stageTextures[i] = (IDirect3DBaseTexture8*) 0x12345678;
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x4dfb60
void cDisplay::FUN_004dfb60(cTextureBlend* p_ref, int p_stage)
{
	float local[16];
	sMatrixSlot* slot = 0;
	if (m_unk0xc70a0 == 1) {
		slot = &m_unk0xc70a4[p_ref->m_effect];
		slot->m_valid = 1;
	}
	if (p_ref->m_effect == 1 || p_ref->m_effect == 9) {
		if (m_textures[p_ref->m_textureIndex].m_d3d.m_cube == 1) {
			if (slot != 0) {
				COPY_MEMORY2(local, m_transforms.m_matrices, 0x40, copy1)
				FUN_004ddeb0(local, slot->m_m);
				m_device->SetTransform((D3DTRANSFORMSTATETYPE) g_unk0x54ae10[p_stage], (D3DMATRIX*) local);
				return;
			}
			m_device->SetTransform((D3DTRANSFORMSTATETYPE) g_unk0x54ae10[p_stage], (D3DMATRIX*) m_transforms.m_matrices);
			return;
		}
		if (slot != 0) {
			COPY_GLOBAL(local, g_unk0x54ae70, 0x40, copy2)
			FUN_004ddeb0(local, slot->m_m);
			m_device->SetTransform((D3DTRANSFORMSTATETYPE) g_unk0x54ae10[p_stage], (D3DMATRIX*) local);
			return;
		}
		m_device->SetTransform((D3DTRANSFORMSTATETYPE) g_unk0x54ae10[p_stage], (D3DMATRIX*) g_unk0x54ae30);
	}
	else if (slot != 0) {
		m_device->SetTransform((D3DTRANSFORMSTATETYPE) g_unk0x54ae10[p_stage], (D3DMATRIX*) slot->m_m);
	}
}

// FUNCTION: LEGORACERS2 0x4dfd10
int cDisplay::SetTextureCoordModifier(cTextureBlend* p_ref, int p_flag)
{
	int bits = 0;
	if (p_ref->m_effect == 1 || p_ref->m_effect == 9) {
		if (p_ref->m_effect == 9 && m_textures[p_ref->m_textureIndex].m_d3d.m_cube == 1) {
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
		m_device->SetRenderTarget(g_unk0x67bd68, depth);
		m_device->SetViewport((D3DVIEWPORT8*) g_unk0x67bd6c);
		FUN_004ae480((int*) g_unk0x67bd6c);
		g_unk0x67bd68 = 0;
		g_unk0x67bd6c = 0;
	}
	else {
		if (g_unk0x67bd68 == 0) {
			m_device->GetRenderTarget(&g_unk0x67bd68);
		}
		if (g_unk0x67bd6c == 0) {
			g_unk0x67bd6c = (sViewportRecord*) &m_unk0x24360[m_unk0x24524].m_viewport;
		}
		// The surface goes into the (now dead) parameter slot.
		((IDirect3DTexture8*) texture->m_d3dTextures[1])->GetSurfaceLevel(0, (IDirect3DSurface8**) &p_texture);
		m_device->SetRenderTarget((IDirect3DSurface8*) p_texture, depth);
		D3DVIEWPORT8 viewport;
		viewport.Width = texture->m_width;
		viewport.Height = texture->m_height;
		viewport.X = 0;
		viewport.Y = 0;
		viewport.MinZ = 0.0f;
		viewport.MaxZ = 1.0f;
		m_device->SetViewport(&viewport);
		FUN_004ae480((int*) &viewport);
	}
}

// FUNCTION: LEGORACERS2 0x4dfec0
void cDisplay::FUN_004dfec0(float* p_colour)
{
	memcpy(m_unk0x24578, p_colour, 0x10);
	unsigned char* bgra = (unsigned char*) &m_unk0x24598;
	bgra[2] = (unsigned char) FloatToInt(p_colour[0] * 255.0f);
	bgra[1] = (unsigned char) FloatToInt(p_colour[1] * 255.0f);
	bgra[0] = (unsigned char) FloatToInt(p_colour[2] * 255.0f);
	bgra[3] = (unsigned char) FloatToInt(p_colour[3] * 255.0f);
	SetRenderState((D3DRENDERSTATETYPE) 0x8b, m_unk0x24598);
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
		g_unk0x67bd58 = m_device->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, p_count, 0, p_count >> 1);
		SetRenderState(D3DRS_CULLMODE, (m_mirrored != 0) + 2);
		if (m_unk0xc7ec8 == 0) {
			SetRenderState((D3DRENDERSTATETYPE) 0x37, 8);
		}
		g_unk0x67bd58 = m_device->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, p_count, 0, p_count >> 1);
		SetRenderState(D3DRS_CULLMODE, m_mirrored ? 2 : 3);
		if (m_unk0xc7ec8 == 0) {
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
	float z = (1.0f - m_transforms.m_unk0x240 * 10.0f) * m_transforms.m_matrices[3].m_m[10];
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
	if (m_unk0xc7ec8 == 0) {
		SetRenderState(D3DRS_STENCILREF, 1);
		SetRenderState(D3DRS_STENCILFUNC, D3DCMP_LESSEQUAL);
		SetRenderState(D3DRS_STENCILPASS, D3DSTENCILOP_KEEP);
	}
	SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
	FUN_004e0d40(0, sizeof(sShadeVertex), 0x1c4);
	g_unk0x67bd58 = m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, verts, sizeof(sShadeVertex));
	SetZBuffer(1);
}

// FUNCTION: LEGORACERS2 0x4e02d0
void cDisplay::RenderLineList(const void* p_vertices, int p_count)
{
	int shader = m_unk0xc7620;
	m_unk0xc761c = 0;
	if (shader != 2) {
		m_unk0xc7620 = 2;
		m_device->SetVertexShader(2);
	}
	FUN_004e1e60(-1);
	SetRenderState(D3DRS_ALPHABLENDENABLE, 0);
	SetRenderState((D3DRENDERSTATETYPE) 0x89, 0);
	SetZBufferBias(2);
	g_unk0x67bd58 = m_device->DrawPrimitiveUP(D3DPT_LINELIST, p_count / 2, p_vertices, 12);
	SetZBufferBias(0);
	SetRenderState((D3DRENDERSTATETYPE) 0x89, 1);
}

// FUNCTION: LEGORACERS2 0x4e03d0
void cDisplay::RenderTriangleList(const void* p_vertices, int p_count)
{
	int shader = m_unk0xc7620;
	m_unk0xc761c = 0;
	if (shader != 0x12) {
		m_unk0xc7620 = 0x12;
		m_device->SetVertexShader(0x12);
	}
	FUN_004e1e60(-1);
	sUnk0x4c06d0* material = GetMaterial(0);
	material->FUN_004fb7f0(m_unk0x24528);
	sFloat4 zero;
	zero.m_v[0] = 0.0f;
	zero.m_v[1] = 0.0f;
	zero.m_v[2] = 0.0f;
	zero.m_v[3] = 0.0f;
	*(sFloat4*) m_unk0x24538 = zero;
	sFloat4 one;
	one.m_v[0] = 1.0f;
	one.m_v[1] = 1.0f;
	one.m_v[2] = 1.0f;
	one.m_v[3] = 1.0f;
	*(sFloat4*) m_unk0x24528 = one;
	*(sFloat4*) m_unk0x24558 = zero;
	m_device->SetMaterial((D3DMATERIAL8*) m_unk0x24528);
	SetRenderState((D3DRENDERSTATETYPE) 0x1d, 0);
	SetRenderState((D3DRENDERSTATETYPE) 0x8d, 0);
	SetTransparency(tNotTransparent);
	g_unk0x67bd58 = m_device->DrawPrimitiveUP(D3DPT_TRIANGLELIST, p_count / 3, p_vertices, 0x18);
}

// FUNCTION: LEGORACERS2 0x4e0560
void cDisplay::SetRenderPipeline(eRenderPipeline p_mode)
{
	// Render-pass state switch. Odd modes begin a pass, the following even mode ends it (mode 14
	// ends whichever pass was begun last): 1/2 unlit flat, 3/4 stencil shadow volumes, 5/6 the
	// sprite batch, 7/8 unlit double-sided, 9/10 no depth, 11-13 stencil masking.
	if (p_mode == tUndoLastPipelineState) {
		switch (g_unk0x67bd70) {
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
		if (m_unk0xc7ec8 == 0) {
			SetStencilWrites(0);
		}
		SetRenderState(D3DRS_ALPHABLENDENABLE, 0);
		SetRenderState(D3DRS_SPECULARENABLE, 0);
		SetRenderState(D3DRS_LIGHTING, 0);
		FUN_004e1e60(-1);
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
		FUN_004e0d40(buffer, stride, fvf);
		IDirect3DDevice8* device = m_device;
		device->SetIndices((IDirect3DIndexBuffer8*) m_unk0xc7ef0->GetHardwareBuffer(), 0);
		FUN_004e1e60(-1);
		SetRenderState(D3DRS_SPECULARENABLE, 0);
		SetRenderState(D3DRS_LIGHTING, 0);
		SetRenderState(D3DRS_ZWRITEENABLE, 0);
		if (m_unk0xc7ec8 == 0) {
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
		if (m_unk0xc7ec8 == 0) {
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
		FUN_004e0d40((int) m_unk0xc7ef8, 0x20, 0x1c4);
		m_transforms.FUN_inline_UpdateProducts();
		IDirect3DDevice8* device = m_device;
		device->SetIndices((IDirect3DIndexBuffer8*) m_unk0xc7efc->GetHardwareBuffer(), 0);
		m_unk0xc7ef8->Lock(0, 0x10000, &m_unk0xc7f00, D3DLOCK_DISCARD | D3DLOCK_NOSYSLOCK);
		break;
	}
	case tUndoParticleRendering:
		FUN_004df760();
		m_unk0xc7ef8->Unlock();
		SetRenderState(D3DRS_LIGHTING, 1);
		SetRenderState(D3DRS_CULLMODE, m_mirrored != 0 ? D3DCULL_CW : D3DCULL_CCW);
		break;
	case tPolygonRendering:
		SetRenderState(D3DRS_SPECULARENABLE, 0);
		SetRenderState(D3DRS_LIGHTING, 0);
		SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
		SetNoWorldMatrix();
		FUN_004e1e60(-1);
		break;
	case tUndoPolygonRendering:
		SetRenderState(D3DRS_CULLMODE, m_mirrored != 0 ? D3DCULL_CW : D3DCULL_CCW);
		SetRenderState(D3DRS_LIGHTING, 1);
		m_unk0xc7a24 = -1;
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
		m_unk0xc7ec8 = 1;
		g_unk0x67bd74 = 0;
		SetRenderState(D3DRS_STENCILENABLE, 1);
		SetRenderState(D3DRS_STENCILFUNC, D3DCMP_EQUAL);
		SetRenderState(D3DRS_STENCILREF, g_unk0x67bd74);
		SetRenderState(D3DRS_STENCILZFAIL, D3DSTENCILOP_KEEP);
		SetRenderState(D3DRS_STENCILFAIL, D3DSTENCILOP_KEEP);
		SetRenderState(D3DRS_STENCILPASS, D3DSTENCILOP_KEEP);
		SetRenderState(D3DRS_CULLMODE, D3DCULL_CCW);
		break;
	case tNextContourRendering:
		g_unk0x67bd74++;
		SetRenderState(D3DRS_STENCILREF, g_unk0x67bd74);
		break;
	case tUndoContourRendering:
		SetRenderState(D3DRS_CULLMODE, m_mirrored != 0 ? D3DCULL_CW : D3DCULL_CCW);
		SetRenderState(D3DRS_STENCILFUNC, D3DCMP_ALWAYS);
		break;
	}
	g_unk0x67bd70 = p_mode;
}

// FUNCTION: LEGORACERS2 0x4e0d40
inline void cDisplay::FUN_004e0d40(int p_buffer, int p_stride, int p_shader)
{
	if (p_buffer == 0) {
		m_unk0xc761c = 0;
		if (m_unk0xc7620 != p_shader) {
			m_unk0xc7620 = p_shader;
			m_device->SetVertexShader(p_shader);
		}
	}
	else if (m_unk0xc761c != p_buffer) {
		m_unk0xc761c = p_buffer;
		m_device->SetStreamSource(0, (IDirect3DVertexBuffer8*) p_buffer, p_stride);
		if (m_unk0xc7620 != p_shader) {
			m_unk0xc7620 = p_shader;
			m_device->SetVertexShader(p_shader);
		}
	}
}

inline void cDisplay::FUN_inline_SetFormat(int p_format, DWORD p_fvf)
{
	if (m_unk0xc7a24 != p_format) {
		m_unk0xc7a24 = p_format;
		m_unk0xc761c = 0;
		if (m_unk0xc7620 != (int) p_fvf) {
			m_unk0xc7620 = p_fvf;
			m_device->SetVertexShader(p_fvf);
		}
	}
}

inline void cDisplay::FUN_inline_SetStageTexture(int p_stage, int p_index)
{
	int slot = m_unk0x22cdc[p_index];
	if ((int) m_stageTextures[p_stage] != slot) {
		m_stageTextures[p_stage] = (IDirect3DBaseTexture8*) slot;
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
	case 0:
		if (p_prim->m_flags & 0x80) {
			FUN_inline_SetStageTexture(0, p_prim->m_texture);
		}
		else {
			SetTransparency(p_prim->m_blend);
			FUN_004e1e60(p_prim->m_texture);
		}
		FUN_inline_SetFormat(4, D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1);
		m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 1, p_prim->m_vertices, sizeof(sPrimVertex));
		return;
	case 1:
		FUN_inline_SetFormat(5, D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX2);
		if (prim2->m_flags & 0x80) {
			FUN_inline_SetStageTexture(0, prim2->m_texture0);
			FUN_inline_SetStageTexture(1, prim2->m_texture1);
			m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 1, prim2->m_vertices, sizeof(sPrimVertex2));
			return;
		}
		SetTransparency(prim2->m_blend);
		FUN_inline_TexSet()->m_blends[0].m_textureIndex = prim2->m_texture0;
		FUN_inline_TexSet()->m_blends[1].m_textureIndex = prim2->m_texture1;
		FUN_inline_TexSet()->m_blends[1].m_effect = prim2->m_unk0x10;
		pass = 1;
		if (m_materialList.FUN_004e1e20(FUN_inline_TexSet(), 0) == 1) {
			do {
				m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 1, prim2->m_vertices, sizeof(sPrimVertex2));
			} while (m_materialList.FUN_004e1e20(FUN_inline_TexSet(), pass++) == 1);
		}
		break;
	case 2:
		if (p_prim->m_flags & 0x80) {
			FUN_inline_SetStageTexture(0, p_prim->m_texture);
		}
		else {
			SetTransparency(p_prim->m_blend);
			FUN_004e1e60(p_prim->m_texture);
		}
		FUN_inline_SetFormat(4, D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1);
		m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, p_prim->m_vertices, sizeof(sPrimVertex));
		return;
	case 3:
		FUN_inline_SetFormat(5, D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX2);
		if (prim2->m_flags & 0x80) {
			FUN_inline_SetStageTexture(0, prim2->m_texture0);
			FUN_inline_SetStageTexture(1, prim2->m_texture1);
			m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, prim2->m_vertices, sizeof(sPrimVertex2));
			return;
		}
		SetTransparency(prim2->m_blend);
		FUN_inline_TexSet()->m_blends[0].m_textureIndex = prim2->m_texture0;
		FUN_inline_TexSet()->m_blends[1].m_textureIndex = prim2->m_texture1;
		FUN_inline_TexSet()->m_blends[1].m_effect = prim2->m_unk0x10;
		pass = 1;
		if (m_materialList.FUN_004e1e20(FUN_inline_TexSet(), 0) == 1) {
			do {
				m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, prim2->m_vertices, sizeof(sPrimVertex2));
			} while (m_materialList.FUN_004e1e20(FUN_inline_TexSet(), pass++) == 1);
		}
		break;
	case 4: {
		static sScreenVertex flatVerts[3];
		if (p_prim->m_flags & 0x80) {
			FUN_inline_SetStageTexture(0, p_prim->m_texture);
		}
		else {
			SetTransparency(p_prim->m_blend);
			FUN_004e1e60(p_prim->m_texture);
		}
		FUN_inline_SetFormat(0, D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
		for (i = 0; i < 3; i++) {
			sPrimVertex* in = &p_prim->m_vertices[i];
			flatVerts[i].m_x = in->m_x;
			flatVerts[i].m_y = in->m_y;
			flatVerts[i].m_z = (1.0f - m_transforms.m_unk0x240 / in->m_z) * m_transforms.m_matrices[3].m_m[10];
			flatVerts[i].m_rhw = 1.0f / in->m_z;
			flatVerts[i].m_colour = in->m_colour;
			flatVerts[i].m_u = in->m_u;
			flatVerts[i].m_v = in->m_v;
		}
		m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 1, flatVerts, sizeof(sScreenVertex));
		return;
	}
	case 5: {
		static sScreenVertex2 triVerts[3];
		FUN_inline_SetFormat(1, D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX2);
		for (i = 0; i < 3; i++) {
			sPrimVertex2* in = &prim2->m_vertices[i];
			triVerts[i].m_x = in->m_x;
			triVerts[i].m_y = in->m_y;
			triVerts[i].m_z = (1.0f - m_transforms.m_unk0x240 / in->m_z) * m_transforms.m_matrices[3].m_m[10];
			triVerts[i].m_rhw = 1.0f / in->m_z;
			triVerts[i].m_colour = in->m_colour;
			triVerts[i].m_u0 = in->m_u0;
			triVerts[i].m_v0 = in->m_v0;
			triVerts[i].m_u1 = in->m_u1;
			triVerts[i].m_v1 = in->m_v1;
		}
		if (prim2->m_flags & 0x80) {
			FUN_inline_SetStageTexture(0, prim2->m_texture0);
			FUN_inline_SetStageTexture(1, prim2->m_texture1);
			m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 1, triVerts, sizeof(sScreenVertex2));
			return;
		}
		SetTransparency(prim2->m_blend);
		FUN_inline_TexSet()->m_blends[0].m_textureIndex = prim2->m_texture0;
		FUN_inline_TexSet()->m_blends[1].m_textureIndex = prim2->m_texture1;
		FUN_inline_TexSet()->m_blends[1].m_effect = prim2->m_unk0x10;
		pass = 1;
		if (m_materialList.FUN_004e1e20(FUN_inline_TexSet(), 0) == 1) {
			do {
				m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 1, triVerts, sizeof(sScreenVertex2));
			} while (m_materialList.FUN_004e1e20(FUN_inline_TexSet(), pass++) == 1);
		}
		break;
	}
	case 6: {
		static sScreenVertex vertices[4];
		if (p_prim->m_flags & 0x80) {
			FUN_inline_SetStageTexture(0, p_prim->m_texture);
		}
		else {
			SetTransparency(p_prim->m_blend);
			FUN_004e1e60(p_prim->m_texture);
		}
		FUN_inline_SetFormat(0, D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
		for (i = 0; i < 4; i++) {
			sPrimVertex* in = &p_prim->m_vertices[i];
			vertices[i].m_x = in->m_x;
			vertices[i].m_y = in->m_y;
			vertices[i].m_z = (1.0f - m_transforms.m_unk0x240 / in->m_z) * m_transforms.m_matrices[3].m_m[10];
			vertices[i].m_rhw = 1.0f / in->m_z;
			vertices[i].m_colour = in->m_colour;
			vertices[i].m_u = in->m_u;
			vertices[i].m_v = in->m_v;
		}
		m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, vertices, sizeof(sScreenVertex));
		return;
	}
	case 7: {
		static sScreenVertex2 quadStrip[4];
		FUN_inline_SetFormat(1, D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX2);
		for (i = 0; i < 4; i++) {
			sPrimVertex2* in = &prim2->m_vertices[i];
			quadStrip[i].m_x = in->m_x;
			quadStrip[i].m_y = in->m_y;
			quadStrip[i].m_z = (1.0f - m_transforms.m_unk0x240 / in->m_z) * m_transforms.m_matrices[3].m_m[10];
			quadStrip[i].m_rhw = 1.0f / in->m_z;
			quadStrip[i].m_colour = in->m_colour;
			quadStrip[i].m_u0 = in->m_u0;
			quadStrip[i].m_v0 = in->m_v0;
			quadStrip[i].m_u1 = in->m_u1;
			quadStrip[i].m_v1 = in->m_v1;
		}
		if (prim2->m_flags & 0x80) {
			FUN_inline_SetStageTexture(0, prim2->m_texture0);
			FUN_inline_SetStageTexture(1, prim2->m_texture1);
			m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, quadStrip, sizeof(sScreenVertex2));
			return;
		}
		SetTransparency(prim2->m_blend);
		FUN_inline_TexSet()->m_blends[0].m_textureIndex = prim2->m_texture0;
		FUN_inline_TexSet()->m_blends[1].m_textureIndex = prim2->m_texture1;
		FUN_inline_TexSet()->m_blends[1].m_effect = prim2->m_unk0x10;
		pass = 0;
		while (m_materialList.FUN_004e1e20(FUN_inline_TexSet(), pass++) == 1) {
			m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, quadStrip, sizeof(sScreenVertex2));
		}
		break;
	}
	}
}

// FUNCTION: LEGORACERS2 0x4e18a0
void cDisplay::SetMapTypeTransform(int p_index, const Matrix* p_rot, const Vector* p_pos)
{
	sMatrixSlot* slot = &m_unk0xc70a4[p_index];
	FUN_inline_SetFloat(&slot->m_m[0], p_rot->m_m[0][0]);
	FUN_inline_SetFloat(&slot->m_m[1], p_rot->m_m[1][0]);
	FUN_inline_SetFloat(&slot->m_m[2], p_rot->m_m[2][0]);
	FUN_inline_SetFloat(&slot->m_m[4], p_rot->m_m[0][1]);
	FUN_inline_SetFloat(&slot->m_m[5], p_rot->m_m[1][1]);
	FUN_inline_SetFloat(&slot->m_m[6], p_rot->m_m[2][1]);
	FUN_inline_SetFloat(&slot->m_m[8], p_rot->m_m[0][2]);
	FUN_inline_SetFloat(&slot->m_m[9], p_rot->m_m[1][2]);
	FUN_inline_SetFloat(&slot->m_m[10], p_rot->m_m[2][2]);
	slot->m_m[12] = p_pos->m_x;
	slot->m_m[13] = p_pos->m_y;
	slot->m_m[14] = p_pos->m_z;
	slot->m_m[11] = 0.0f;
	slot->m_m[7] = 0.0f;
	slot->m_m[3] = 0.0f;
	slot->m_m[15] = 1.0f;
	slot->m_valid = 1;
	m_unk0xc70a0 = 1;
}

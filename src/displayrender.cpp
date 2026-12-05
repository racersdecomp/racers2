// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x536ba8
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "app.h"
#include "display.h"
#include "maths.h"
#include "memmanager.h"
#include "model.h"
#include "overlay.h"
#include "profile.h" // cUnk0x40b840
#include "spriteclip.h" // FUN_004fb880
#include "window.h"

#include <math.h>
#include <string.h>
#include <windows.h>


// Rounds with the FPU's current rounding mode (hand-written fistp, which is why the callers have
// an ebp frame).
inline int FUN_inline_DisplayFloatToInt(float p_f)
{
	int i;
	__asm fld p_f
	__asm fistp i
	return i;
}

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

// The eight globals below have explicit zero initialisers: VC6 puts such variables at the end of the
// unit's .bss in declaration order (rule D10), as the original's 0x67bd58-0x67bd74 run shows (the end
// compares of VTable0x140's vertex loops name 0x67bd58).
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
int g_unk0x67bd70 = 0; // last VTable0x124 mode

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
void cDisplay::VTable0x104(int p_value)
{
	if (p_value == 1) {
		SetRenderState(D3DRS_FOGENABLE, 1);
	}
	else {
		SetRenderState(D3DRS_FOGENABLE, 0);
	}
}

// FUNCTION: LEGORACERS2 0x4dc740
void cDisplay::VTable0x108(sColour3 p_colour)
{
	SetRenderState(D3DRS_FOGCOLOR, (p_colour.m_r << 8 | p_colour.m_g) << 8 | p_colour.m_b);
}

// FUNCTION: LEGORACERS2 0x4dc790
void cDisplay::VTable0x10c(int p_start, int p_end)
{
	SetRenderState(D3DRS_FOGSTART, p_start);
	SetRenderState(D3DRS_FOGEND, p_end);
}

// FUNCTION: LEGORACERS2 0x4dc7f0
void cDisplay::VTable0x098(int p_value)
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
void cDisplay::VTable0x09c(unsigned int p_value)
{
	if (p_value > 0x10) {
		p_value = 0x10;
	}
	SetRenderState((D3DRENDERSTATETYPE) 0x2f, p_value);
}

// FUNCTION: LEGORACERS2 0x4dc900
void cDisplay::VTable0x0a0()
{
	SetRenderState(D3DRS_ZWRITEENABLE, 1);
	SetRenderState(D3DRS_ZFUNC, 8);
}

// FUNCTION: LEGORACERS2 0x4dc960
void cDisplay::VTable0x0a4(int p_value)
{
	if (p_value) {
		m_unk0xc6268++;
	}
	else {
		m_unk0xc6268--;
	}
}

// FUNCTION: LEGORACERS2 0x4dc990
int cDisplay::VTable0x0a8()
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
int cDisplay::VTable0x020(int p_flags)
{
	if (p_flags & 8) {
		IDirect3DSurface8* target;
		// Clear by drawing a black screen-space quad over the whole render target.
		sPrimitive prim;
		D3DSURFACE_DESC desc;
		m_device->GetRenderTarget(&target);
		target->GetDesc(&desc);
		VTable0x124(7);
		VTable0x098(0);
		SetRenderState(D3DRS_ZWRITEENABLE, ((unsigned int) p_flags >> 1) & 1);
		if ((p_flags & 4) && m_unk0x24570 == 1) {
			SetRenderState(D3DRS_STENCILENABLE, 1);
			SetRenderState(D3DRS_STENCILFUNC, D3DCMP_ALWAYS);
			SetRenderState(D3DRS_STENCILPASS, D3DSTENCILOP_ZERO);
		}
		else {
			SetRenderState(D3DRS_STENCILENABLE, 0);
		}
		float z = m_unk0x780;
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
		prim.m_blend = 0;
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
		VTable0x140(&prim);
		VTable0x098(1);
		VTable0x124(8);
	}
	else {
		DWORD flags = 0;
		if (p_flags & 1) {
			flags = D3DCLEAR_TARGET;
		}
		if (p_flags & 2) {
			flags |= D3DCLEAR_ZBUFFER;
		}
		if ((p_flags & 4) && m_unk0x24570 == 1) {
			flags |= D3DCLEAR_STENCIL;
		}
		if (flags) {
			VTable0x0b8(m_unk0x24520);
			int b = FUN_inline_DisplayFloatToInt(m_clearColour[2] * 255.0f);
			int g = FUN_inline_DisplayFloatToInt(m_clearColour[1] * 255.0f);
			int r = FUN_inline_DisplayFloatToInt(m_clearColour[0] * 255.0f);
			int a = FUN_inline_DisplayFloatToInt(m_clearColour[3] * 255.0f);
			g_unk0x67bd58 = m_device->Clear(0, NULL, flags, ((a << 8 | r) << 8 | g) << 8 | b, 1.0f, 0);
			if (g_unk0x67bd58 != 0) {
				return 0;
			}
		}
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x4dccc0
void cDisplay::VTable0x0c8(int p_mode)
{
	if (m_unk0xc6288 == 1) {
		p_mode = m_unk0xc628c;
	}
	if (p_mode == 0) {
		SetRenderState(D3DRS_ALPHABLENDENABLE, 0);
		SetRenderState(D3DRS_ALPHATESTENABLE, 1);
		SetRenderState(D3DRS_ZWRITEENABLE, 1);
		return;
	}
	switch (p_mode) {
	case 1:
	case 7:
		SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
		SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
		break;
	case 3:
		SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
		SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
		break;
	case 2:
		SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ONE);
		goto dest; // match-only: the original has ONE inline copy of the INVSRCCOLOR store for cases 2 and 6 (11 inline sites, no budget cut)
	case 4:
		SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ONE);
		SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
		break;
	case 6:
		SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ZERO);
	dest:
		SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCCOLOR);
		break;
	case 5:
		SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ZERO);
		SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
		break;
	}
	SetRenderState(D3DRS_ALPHABLENDENABLE, 1);
	SetRenderState(D3DRS_ALPHATESTENABLE, 0);
	SetRenderState(D3DRS_ZWRITEENABLE, 0);
}

// FUNCTION: LEGORACERS2 0x4dcf30
void cDisplay::FUN_004dcf30(sTextureRef* p_ref)
{
	sUnk0x4c06d0* material = ((cRenderer*) this)->GetMaterial(p_ref->m_index);
	if (m_unk0xc70a0 == 1) {
		sMatrixSlot* slot = m_unk0xc70a4;
		for (int i = 0; i < 9; i++, slot++) {
			slot->m_valid = 0;
		}
		m_unk0xc70a0 = 0;
	}
	if (material->m_unk0x54 != 0) {
		material->m_unk0x54(material, 0);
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
	VTable0x0c8(material->m_unk0x48);
}

// FUNCTION: LEGORACERS2 0x4dd0b0
void cDisplay::FUN_004dd0b0(int p_index)
{
	sUnk0x4c06d0* material = ((cRenderer*) this)->GetMaterial(p_index);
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
	VTable0x0c8(material->m_unk0x48);
}

// FUNCTION: LEGORACERS2 0x4dd130
int cDisplay::VTable0x00c()
{
	if (m_unk0xc7ed0 != 0) {
		cApplication* app = GetApp();
		if (app->VTable0x94() != 0 || (GetActiveWindow() == g_unk0x67a4a0.m_hwnd && IsIconic(g_unk0x67a4a0.m_hwnd) == 0)) {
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
					if (m_unk0x4d0 <= 3 && IsHardwareTnL() != 1) {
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
void cDisplay::VTable0x010()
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
// SetRenderState inside it once it is itself expanded into VTable0x04c (0x4dd460 calls 0x4adfe0 for
// these eight but inlines the restores below).
inline void cDisplay::FUN_inline_SetDrawFlags(unsigned short flags)
{
	if (flags & 0x100) {
		SetRenderState(D3DRS_CLIPPING, 0);
	}
	if (flags & 0xfeff) {
		if (flags & 0x20) {
			SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
		}
		if (flags & 0x40) {
			SetRenderState(D3DRS_LIGHTING, 0);
		}
		if (flags & 8) {
			SetRenderState(D3DRS_ZFUNC, D3DCMP_ALWAYS);
		}
		if (flags & 0x10) {
			SetRenderState(D3DRS_ZWRITEENABLE, 0);
		}
		if (flags & 1) {
			SetRenderState(D3DRS_ZBIAS, 2);
		}
		if (flags & 0x200) {
			SetRenderState((D3DRENDERSTATETYPE) 0x94, 1);
			SetRenderState((D3DRENDERSTATETYPE) 0x8d, 1);
		}
	}
}

// Three more inline helpers of VTable0x04c (match-only shapes, cmp8; evidence = the original's inline budget):
// the original CALLS SetRenderState for all eight overrides above AND for the last two restores (0x8d, CLIPPING)
// while inlining the eight in between. With the code written in place our caller was ~850 IL (budget ~1700) and
// inlined all of them; the original's caller must have been smaller (its budget at the 0x8d restore is ~250 IL
// lower) and its charged inlines bigger. Moving the stream cache, the draw call and the emissive colour into
// charged inline helpers reproduces both cuts exactly (rule I11, notes/vc6_inlining.md "0x4dd460").
// match-only
inline void FUN_inline_SetStream(cDisplay* d, sSurfaceInfo& info)
{
	if (d->m_unk0xc761c != info.m_unk0x00) {
		d->m_unk0xc761c = info.m_unk0x00;
		d->m_device->SetStreamSource(0, (IDirect3DVertexBuffer8*) info.m_unk0x00, info.m_unk0x08);
		if (d->m_unk0xc7620 != info.m_unk0x0c) {
			d->m_unk0xc7620 = info.m_unk0x0c;
			d->m_device->SetVertexShader(info.m_unk0x0c);
		}
	}
}

// match-only
inline void FUN_inline_DrawCall(cDisplay* d, sDrawCall* p_call, cRenderIndices* indices)
{
	d->m_device->DrawIndexedPrimitive((D3DPRIMITIVETYPE) g_unk0x536bac[indices->m_unk0x0c], 0, p_call->m_unk0x02, 0, p_call->m_unk0x00);
}

// match-only
inline void FUN_inline_SetEmissive(cDisplay* d, sUnk0x4c06d0* material)
{
	sMaterialColourValue emissive = material->m_emissive;
	sColour4 colour;
	colour.m_r = FUN_inline_DisplayFloatToInt(emissive.m_r * 255.0f);
	colour.m_g = FUN_inline_DisplayFloatToInt(emissive.m_g * 255.0f);
	colour.m_b = FUN_inline_DisplayFloatToInt(emissive.m_b * 255.0f);
	float alpha = material->m_unk0x44; colour.m_a = FUN_inline_DisplayFloatToInt((1.0f - alpha) * 255.0f);
	d->VTable0x0c0(colour);
}

// match-only: the original copies the draw call's flag word into a memory-homed local (word store into the
// dead p_call slot, dword reload); a plain unsigned short local is enregistered. Probably sDrawCall::m_flags is
// itself a small struct / bitfield type in the original (b122).
struct sDrawFlags16 {
	unsigned short m_v;
};

// FUNCTION: LEGORACERS2 0x4dd460
void cDisplay::VTable0x04c(sDrawCall* p_call)
{
	cRenderSource* source = p_call->m_source;
	cRenderIndices* indices = p_call->m_indices;
	sDrawFlags16 flags = *(sDrawFlags16*) &p_call->m_flags;
	m_unk0xc7a28 = flags.m_v;
	FUN_inline_SetDrawFlags(flags.m_v);
	FUN_004dcf30((sTextureRef*) p_call);
	{
		sSurfaceInfo info;
		source->FUN_004dd8d0(&info);
		FUN_inline_SetStream(this, info);
		IDirect3DDevice8* device = m_device;
		device->SetIndices((IDirect3DIndexBuffer8*) indices->VTable0x18(), info.m_unk0x04);
	}
	if (!(p_call->m_flags & 4)) {
		unsigned int mask = p_call->m_tex.m_mask;
		if (mask & 8) {
			FUN_004de990(p_call);
		}
		sMaterial* material = m_materialList.FUN_004e24c0(mask);
		if (material->m_numPasses > 0) {
			sRenderPass* pass = material->m_passes;
			int count = material->m_numPasses;
			do {
				if (pass->FUN_004e2160(&p_call->m_tex) == 1) {
					FUN_inline_DrawCall(this, p_call, indices);
				}
				pass++;
			} while (--count);
		}
	}
	if (p_call->m_flags & 2) {
		// Wireframe overlay in the material's emissive colour.
		sUnk0x4c06d0* material = ((cRenderer*) this)->GetMaterial(p_call->m_material);
		FUN_inline_SetEmissive(this, material);
		SetRenderState(D3DRS_FILLMODE, D3DFILL_WIREFRAME);
		FUN_004dcf30((sTextureRef*) p_call);
		FUN_004e1e60(-1);
		FUN_inline_DrawCall(this, p_call, indices);
		VTable0x0c4();
		VTable0x0d0();
		SetRenderState(D3DRS_FILLMODE, m_fillMode);
	}
	if (m_unk0xc7a28 != 0) {
		if (m_unk0xc7a28 & 0x20) {
			SetRenderState(D3DRS_CULLMODE, m_unk0x80c != 0 ? D3DCULL_CW : D3DCULL_CCW);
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

// FUNCTION: LEGORACERS2 0x4dd8d0
void cRenderSource::FUN_004dd8d0(sSurfaceInfo* p_out)
{
	p_out->m_unk0x00 = m_unk0x30[0];
	p_out->m_unk0x04 = m_unk0x48;
	p_out->m_unk0x08 = VTable0x2c();
	p_out->m_unk0x0c = m_unk0x30[2];
}

static inline unsigned short FUN_inline_PrimCount(const sDrawCall* p_call)
{
	return p_call->m_unk0x00;
}

static inline unsigned short FUN_inline_VertCount(const sDrawCall* p_call)
{
	return p_call->m_unk0x02;
}

// FUNCTION: LEGORACERS2 0x4dd900
void cDisplay::FUN_004dd900(sDrawCall* p_call)
{
	cRenderSource* source = p_call->m_source;
	cRenderIndices* indices = p_call->m_indices;
	// One 16-byte stream record (the original's frame has four slots for it; separate locals
	// share the dead p_call slot instead, F8).
	struct {
		int buffer;
		int base;
		int stride;
		int shader;
	} s;
	s.buffer = source->m_unk0x30[0];
	s.base = source->m_unk0x48;
	s.stride = source->VTable0x2c();
	s.shader = source->m_unk0x30[2];
	if (m_unk0xc761c != s.buffer) {
		m_unk0xc761c = s.buffer;
		m_device->SetStreamSource(0, (IDirect3DVertexBuffer8*) s.buffer, s.stride);
		if (m_unk0xc7620 != s.shader) {
			m_unk0xc7620 = s.shader;
			m_device->SetVertexShader(s.shader);
		}
	}
	IDirect3DDevice8* device = m_device;
	device->SetIndices((IDirect3DIndexBuffer8*) indices->VTable0x18(), s.base);
	D3DPRIMITIVETYPE type = (D3DPRIMITIVETYPE) g_unk0x536bac[indices->m_unk0x0c];
	g_unk0x67bd58 = m_device->DrawIndexedPrimitive(type, 0, FUN_inline_VertCount(p_call), 0, FUN_inline_PrimCount(p_call));
}

// FUNCTION: LEGORACERS2 0x4dd9f0
int cDisplay::FUN_004dd9f0(const float* p_in, float* p_out)
{
	sMatrix44* mats = m_matrices;
	if (m_unk0x788 == 0) {
		mats->FUN_004ddad0(mats[5].m_m, mats[1].m_m, mats[2].m_m);
		mats->FUN_004ddad0(mats[6].m_m, mats[5].m_m, mats[3].m_m);
		mats->FUN_004ddad0(mats[7].m_m, mats[6].m_m, mats[4].m_m);
		// match-only: stand-in for the matrix block's own "products valid" member (+0x24c = cDisplay +0x788);
		// HEADER LANE: give the block at 0x53c a struct with that member.
		*(int*) ((char*) mats + 0x24c) = 1;
	}
	if (VTable0x064(p_in, p_out) > 0.0f && p_out[0] >= 0.0f && p_out[1] >= 0.0f && gpDisplayChars->m_width > p_out[0] && gpDisplayChars->m_height > p_out[1]) {
		return 1;
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x4ddad0
void sMatrix44::FUN_004ddad0(float* p_dst, const float* p_lhs, const float* p_rhs)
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
float cDisplay::FUN_004ddb30(float p_size, float p_depth)
{
	if (p_depth < m_unk0x77c) {
		p_depth = m_unk0x77c;
	}
	float focal = m_matrices[3].m_m[0];
	if (m_unk0x80c == 1) {
		focal = -focal;
	}
	return focal / p_depth * p_size;
}

// Hand-written x87 code in the original (ebp frame, three interleaved dot products): transforms
// p_in by the world * view matrix (m_matrices[5]) of the display object, not of this.
// FUNCTION: LEGORACERS2 0x4ddb70
void cDisplay::VTable0x05c(const float* p_in, float* p_out)
{
	__asm {
		mov edx, p_in
		mov eax, p_out
		fld dword ptr [edx]
		fmul dword ptr [g_display.m_matrices + 5 * 0x40 + 0x00]
		fld dword ptr [edx]
		fmul dword ptr [g_display.m_matrices + 5 * 0x40 + 0x04]
		fld dword ptr [edx]
		fmul dword ptr [g_display.m_matrices + 5 * 0x40 + 0x08]
		fld dword ptr [edx + 4]
		fmul dword ptr [g_display.m_matrices + 5 * 0x40 + 0x10]
		fld dword ptr [edx + 4]
		fmul dword ptr [g_display.m_matrices + 5 * 0x40 + 0x14]
		fld dword ptr [edx + 4]
		fmul dword ptr [g_display.m_matrices + 5 * 0x40 + 0x18]
		fxch st(2)
		faddp st(5), st
		faddp st(3), st
		faddp st(1), st
		fld dword ptr [edx + 8]
		fmul dword ptr [g_display.m_matrices + 5 * 0x40 + 0x20]
		fld dword ptr [edx + 8]
		fmul dword ptr [g_display.m_matrices + 5 * 0x40 + 0x24]
		fld dword ptr [edx + 8]
		fmul dword ptr [g_display.m_matrices + 5 * 0x40 + 0x28]
		fxch st(2)
		faddp st(5), st
		faddp st(3), st
		faddp st(1), st
		fxch st(2)
		fadd dword ptr [g_display.m_matrices + 5 * 0x40 + 0x30]
		fxch st(1)
		fadd dword ptr [g_display.m_matrices + 5 * 0x40 + 0x34]
		fxch st(2)
		fadd dword ptr [g_display.m_matrices + 5 * 0x40 + 0x38]
		fxch st(1)
		fstp dword ptr [eax]
		fstp dword ptr [eax + 8]
		fstp dword ptr [eax + 4]
	}
}



// FUNCTION: LEGORACERS2 0x4ddc00
float cDisplay::VTable0x060(const float* p_in, float* p_out)
{
	p_out[0] = ((m_matrices[6].m_m[8] * p_in[2]) + (m_matrices[6].m_m[0] * p_in[0])) + (m_matrices[6].m_m[4] * p_in[1]);
	p_out[1] = ((m_matrices[6].m_m[9] * p_in[2]) + (m_matrices[6].m_m[1] * p_in[0])) + (m_matrices[6].m_m[5] * p_in[1]);
	p_out[2] = ((m_matrices[6].m_m[10] * p_in[2]) + (m_matrices[6].m_m[2] * p_in[0])) + (m_matrices[6].m_m[6] * p_in[1]);
	float w = ((m_matrices[6].m_m[11] * p_in[2]) + (m_matrices[6].m_m[3] * p_in[0])) + (m_matrices[6].m_m[7] * p_in[1]);
	p_out[0] += m_matrices[6].m_m[12];
	p_out[1] += m_matrices[6].m_m[13];
	p_out[2] += m_matrices[6].m_m[14];
	w += m_matrices[6].m_m[15];
	if (w > 0.0f) {
		w = 1.0f / w;
		p_out[0] *= w;
		p_out[1] *= w;
		p_out[2] *= w;
	}
	return w;
}

// FUNCTION: LEGORACERS2 0x4ddce0
float cDisplay::VTable0x064(const float* p_in, float* p_out)
{
	p_out[0] = ((m_matrices[7].m_m[8] * p_in[2]) + (m_matrices[7].m_m[0] * p_in[0])) + (m_matrices[7].m_m[4] * p_in[1]);
	p_out[1] = ((m_matrices[7].m_m[9] * p_in[2]) + (m_matrices[7].m_m[1] * p_in[0])) + (m_matrices[7].m_m[5] * p_in[1]);
	p_out[2] = ((m_matrices[7].m_m[10] * p_in[2]) + (m_matrices[7].m_m[2] * p_in[0])) + (m_matrices[7].m_m[6] * p_in[1]);
	float w = ((m_matrices[7].m_m[11] * p_in[2]) + (m_matrices[7].m_m[3] * p_in[0])) + (m_matrices[7].m_m[7] * p_in[1]);
	p_out[0] += m_matrices[7].m_m[12];
	p_out[1] += m_matrices[7].m_m[13];
	p_out[2] += m_matrices[7].m_m[14];
	w += m_matrices[7].m_m[15];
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
	p_out[6] = -(cy * c);
	p_out[8] = (sz * c) - (sycx * cz);
	p_out[9] = (sycx * sz) + (cz * c);
	p_out[10] = cy * cx;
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
void cDisplay::VTable0x02c(const float* p_quat, const float* p_pos)
{
	float w = p_quat[3];
	float w2 = w + w;
	float xx = (p_quat[0] * p_quat[0]) + (p_quat[0] * p_quat[0]);
	float yy = (p_quat[1] * p_quat[1]) + (p_quat[1] * p_quat[1]);
	float zz = (p_quat[2] * p_quat[2]) + (p_quat[2] * p_quat[2]);
	float wx = w2 * p_quat[0];
	float wy = w2 * p_quat[1];
	float wz = w2 * p_quat[2];
	float xy = (p_quat[0] * p_quat[1]) + (p_quat[0] * p_quat[1]);
	float xz = (p_quat[2] * p_quat[0]) + (p_quat[2] * p_quat[0]);
	float yz = (p_quat[2] * p_quat[1]) + (p_quat[2] * p_quat[1]);
	m_matrices[1].m_m[0] = 1.0f - yy - zz;
	m_matrices[1].m_m[4] = xy - wz;
	m_matrices[1].m_m[8] = xz + wy;
	m_matrices[1].m_m[1] = xy + wz;
	m_matrices[1].m_m[5] = 1.0f - xx - zz;
	m_matrices[1].m_m[9] = yz - wx;
	m_matrices[1].m_m[2] = xz - wy;
	m_matrices[1].m_m[6] = yz + wx;
	m_matrices[1].m_m[10] = 1.0f - xx - yy;
	m_matrices[1].m_m[12] = p_pos[0];
	m_matrices[1].m_m[13] = p_pos[1];
	m_matrices[1].m_m[14] = p_pos[2];
	m_matrices[1].m_m[15] = 1.0f;
	m_matrices[1].m_m[11] = 0.0f;
	m_matrices[1].m_m[7] = 0.0f;
	m_matrices[1].m_m[3] = 0.0f;
	m_device->SetTransform(D3DTS_WORLD, (D3DMATRIX*) m_matrices[1].m_m);
	m_unk0x788 = 0;
}

// FUNCTION: LEGORACERS2 0x4de080
void cDisplay::VTable0x030(const Matrix* p_rot, const Vector* p_pos)
{
	float* world = m_matrices[1].m_m;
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
	m_unk0x788 = 0;
}

// FUNCTION: LEGORACERS2 0x4de110
void cDisplay::VTable0x034()
{
	float* src = m_unk0x73c;
	float* dst = m_matrices[1].m_m;
	__asm mov ecx, 0x10 __asm mov edi, dst __asm mov esi, src __asm rep movsd
	m_device->SetTransform(D3DTS_WORLD, (D3DMATRIX*) m_matrices[1].m_m);
	m_unk0x788 = 0;
}

inline float FUN_inline_Cot(float p_angle)
{
	float c = cos(p_angle);
	float s = sin(p_angle);
	return c / s;
}

// FUNCTION: LEGORACERS2 0x4de160
void cDisplay::VTable0x038(const Matrix* p_rot, const Vector* p_pos)
{
	Matrix transposed;
	transposed.Transpose(*p_rot);
	Vector negPos;
	negPos.m_x = -p_pos->m_x;
	negPos.m_y = -p_pos->m_y;
	negPos.m_z = -p_pos->m_z;
	negPos.FUN_004a4e00(transposed);
	float* view = m_matrices[2].m_m;
	FUN_inline_SetFloat(&view[0], transposed.m_m[0][0]);
	FUN_inline_SetFloat(&view[1], transposed.m_m[1][0]);
	FUN_inline_SetFloat(&view[2], transposed.m_m[2][0]);
	FUN_inline_SetFloat(&view[4], transposed.m_m[0][1]);
	FUN_inline_SetFloat(&view[5], transposed.m_m[1][1]);
	FUN_inline_SetFloat(&view[6], transposed.m_m[2][1]);
	FUN_inline_SetFloat(&view[8], transposed.m_m[0][2]);
	FUN_inline_SetFloat(&view[9], transposed.m_m[1][2]);
	FUN_inline_SetFloat(&view[10], transposed.m_m[2][2]);
	view[12] = negPos.m_x;
	view[13] = negPos.m_y;
	view[14] = negPos.m_z;
	view[11] = 0.0f;
	view[7] = 0.0f;
	view[3] = 0.0f;
	view[15] = 1.0f;
	m_device->SetTransform(D3DTS_VIEW, (D3DMATRIX*) view);
	float* world = m_matrices[0].m_m;
	Vector zero = {0.0f, 0.0f, 0.0f};
	Vector angles = {0.0f, 0.0f, 0.0f};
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
	angles.m_x = zero.m_x;
	angles.m_y = c_pi * 0.5f;
	angles.m_z = zero.m_z;
	float rotation[16];
	FUN_004dddc0(&angles, rotation);
	FUN_004ddeb0(world, rotation);
	FUN_004ddeb0(world, g_unk0x54add0);
}

// FUNCTION: LEGORACERS2 0x4de2e0
void cDisplay::VTable0x028(float p_scale, float p_fovX, float p_fovY, float p_near, float p_far, int p_perspective)
{
	float* projection = m_matrices[3].m_m;
	FILL_MEMORY(projection, 0, 0x40, fill)
	m_unk0x77c = p_near;
	m_unk0x780 = p_far;
	if (p_perspective != 0) {
		m_matrices[3].m_m[11] = 1.0f;
		float depthScale = p_far / (p_far - p_near);
		projection[0] = FUN_inline_Cot(p_fovX * 0.5f);
		m_matrices[3].m_m[5] = FUN_inline_Cot(p_fovY * 0.5f);
		m_matrices[3].m_m[10] = depthScale;
		m_matrices[3].m_m[14] = -(p_near * depthScale);
	}
	else {
		float aspect = gpDisplayChars->m_aspect;
		m_matrices[3].m_m[5] = p_scale;
		m_matrices[3].m_m[10] = 0.0001f;
		m_matrices[3].m_m[15] = 1.0f;
		projection[0] = aspect * p_scale;
	}
	SetRenderState(D3DRS_CULLMODE, m_unk0x80c ? 2 : 3);
	m_unk0x784 = (((float) (unsigned int) gpDisplayChars->m_width * 0.0015625f) * g_unk0x536bc4) * projection[0];
	if (m_unk0x80c == 1) {
		projection[0] = projection[0] * -1.0f;
	}
	m_device->SetTransform(D3DTS_PROJECTION, (D3DMATRIX*) projection);
}

// Length from three by-value components. The original loads z and y onto the FPU as copies, uses
// x straight from memory and pops the two copies after the root.
// match-only: the double y / z parameters reproduce those copies (float parameters are forwarded
// from memory); the original helper's real signature is unknown.
inline float FUN_inline_BumpLen3(float p_x, double p_y, double p_z)
{
	return (float) sqrt((p_x * p_x + p_y * p_y) + p_z * p_z);
}

// Counts read through 16-bit accessors where the original widens with `and eax, 0xffff` (the
// direct member reads use the xor form).
inline unsigned short FUN_inline_BumpVerts(sDrawCall* p_call)
{
	return p_call->m_unk0x02;
}
inline unsigned short FUN_inline_BumpFaces(sDrawCall* p_call)
{
	return p_call->m_unk0x00;
}

// FUNCTION: LEGORACERS2 0x4de460
void cDisplay::VTable0x084(sDrawCall* p_call)
{
	// match-only (F12): the original has an ebp frame but no asm instruction; every x87 sequence is compiled
	// (the same length idiom is in the esp-framed 0x449750; 0.0001 / 1.0 are pooled literals). An empty asm
	// block, `#pragma optimize("y", off)` and `_alloca(0)` give identical bytes, so the cause is unknown.
	__asm { }
	// Builds the per-vertex bump map tangent / binormal pairs (p_call->m_unk0x08) of a triangle
	// list once: per face from the positions and the coordinates of the base texture stage, then
	// summed per vertex and normalised.
	if (FUN_004e6380() == 1) {
		return;
	}
	p_call->m_source->VTable0x2c();
	int set;
	sTexEntry* stage = 0;
	for (short i = 0; i < p_call->m_tex.m_count; i++) {
		if (p_call->m_tex.m_entries[i].m_id == 0) {
			stage = &p_call->m_tex.m_entries[i];
			break;
		}
	}
	if (stage != 0) {
		set = stage->m_flags6 & 0xf;
	}
	else {
		set = 0xf;
	}
	cRenderIndices* indices = p_call->m_indices;
	cRenderSource* source = p_call->m_source;
	if (indices->m_unk0x0c != 0 || p_call->m_unk0x08 != 0) {
		return;
	}
	p_call->m_unk0x08 = (float*) cMemorySystem::GetMemorySys()->GetMemory(FUN_inline_BumpVerts(p_call) * 0x18, "Bump map vectors");
	float* faces = (float*) cMemorySystem::GetMemorySys()->GetMemoryHigh(FUN_inline_BumpFaces(p_call) * 0x18, "FaceDirections");
	unsigned short* index = indices->m_unk0x10;
	Vector t;
	Vector b;
	Vector* tangent = (Vector*) faces;
	Vector* binormal = (Vector*) faces + p_call->m_unk0x00;
	unsigned int n;
	if (source->VTable0x04(0, FUN_inline_BumpVerts(p_call), 0, 0) == 1) {
		for (n = 0; n < p_call->m_unk0x00; n++) {
			float* p0 = source->VTable0x54(*index);
			float* uv0 = source->VTable0x6c(*index++, 0);
			float* p1 = source->VTable0x54(*index);
			float* uv1 = source->VTable0x6c(*index++, 0);
			float* p2 = source->VTable0x54(*index);
			float* uv2 = source->VTable0x6c(*index++, 0);
			float e1x = p0[0] - p1[0];
			float e1y = p0[1] - p1[1];
			float e1z = p0[2] - p1[2];
			float du1 = uv0[set * 2] - uv1[set * 2];
			float dv1 = uv0[set * 2 + 1] - uv1[set * 2 + 1];
			float e2x = p1[0] - p2[0];
			float e2y = p1[1] - p2[1];
			float e2z = p1[2] - p2[2];
			float du2 = uv1[set * 2] - uv2[set * 2];
			float dv2 = uv1[set * 2 + 1] - uv2[set * 2 + 1];
			t.m_x = dv2 * e1x - e2x * dv1;
			t.m_y = dv2 * e1y - e2y * dv1;
			t.m_z = dv2 * e1z - e2z * dv1;
			b.m_x = e2x * du1 - du2 * e1x;
			b.m_y = e2y * du1 - du2 * e1y;
			b.m_z = e2z * du1 - du2 * e1z;
			float len;
			if ((len = FUN_inline_BumpLen3(t.m_x, t.m_y, t.m_z)) > 0.0001f) {
				len = 1.0f / len;
				t.m_x = len * t.m_x;
				t.m_y = len * t.m_y;
				t.m_z = len * t.m_z;
			}
			if ((len = FUN_inline_BumpLen3(b.m_x, b.m_y, b.m_z)) > 0.0001f) {
				len = 1.0f / len;
				b.m_x = len * b.m_x;
				b.m_y = len * b.m_y;
				b.m_z = len * b.m_z;
			}
			*tangent++ = t;
			*binormal++ = b;
		}
		p_call->m_source->VTable0x08(0);
	}
	tangent = (Vector*) faces;
	binormal = (Vector*) faces + p_call->m_unk0x00;
	Vector* out = (Vector*) p_call->m_unk0x08;
	for (n = 0; n < p_call->m_unk0x02; n++) {
		t = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
		b = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
		unsigned short* faceIndex = indices->m_unk0x10;
		Vector* fb = binormal;
		Vector* ft = tangent;
		for (unsigned int f = p_call->m_unk0x00; f > 0; f--) {
			for (int corner = 3; corner != 0; corner--) {
				if (*faceIndex++ == n) {
					t.m_x += ft->m_x;
					t.m_y += ft->m_y;
					t.m_z += ft->m_z;
					b.m_x += fb->m_x;
					b.m_y += fb->m_y;
					b.m_z += fb->m_z;
				}
			}
			ft++;
			fb++;
		}
		float len;
		if ((len = FUN_inline_BumpLen3(t.m_x, t.m_y, t.m_z)) > 0.0001f) {
			len = 1.0f / len;
			t.m_x = len * t.m_x;
			t.m_y = len * t.m_y;
			t.m_z = len * t.m_z;
		}
		if ((len = FUN_inline_BumpLen3(b.m_x, b.m_y, b.m_z)) > 0.0001f) {
			len = 1.0f / len;
			b.m_x = len * b.m_x;
			b.m_y = len * b.m_y;
			b.m_z = len * b.m_z;
		}
		*out++ = t;
		*out++ = b;
	}
	cMemorySystem::GetMemorySys()->Free(faces);
}

// Texture coordinates copied as one block.
struct sUVPair {
	float m_u;
	float m_v;
};

// FUNCTION: LEGORACERS2 0x4de990
void cDisplay::FUN_004de990(sDrawCall* p_call)
{
	if (FUN_004e6380() == 1) {
		// Colour each vertex by its normal turned by a slowly rotating frame (normal map light).
		cRenderSource* source = p_call->m_source;
		int count = source->VTable0x30();
		Matrix world;
		world.FUN_inline_SetColumn(0, m_matrices[1].m_m[0], m_matrices[1].m_m[1], m_matrices[1].m_m[2]);
		world.FUN_inline_SetColumn(1, m_matrices[1].m_m[4], m_matrices[1].m_m[5], m_matrices[1].m_m[6]);
		world.FUN_inline_SetColumn(2, m_matrices[1].m_m[8], m_matrices[1].m_m[9], m_matrices[1].m_m[10]);
		Vector dir;
		dir.m_x = (float) sin(g_unk0x67bd60);
		dir.m_y = 1.0f;
		dir.m_z = (float) cos(g_unk0x67bd60);
		dir.Normalise();
		g_unk0x67bd60 += 0.02f;
		Vector up;
		up.m_y = 1.0f;
		up.m_x = 0.0f;
		up.m_z = 0.0f;
		Matrix rot;
		rot.CreateReorientationMatrix(up, dir);
		Matrix m;
		m.GetMatMul(rot, world);
		source->VTable0x1c(1);
		if (source->VTable0x04(0, count, 0, 0) == 1) {
			source->VTable0x4c(0);
			for (; count > 0; count--) {
				Vector n = *(Vector*) source->VTable0x60();
				n.FUN_004a4e00(m);
				// The colour is built in the parameter's stack slot; its top byte keeps whatever
				// was there (the high byte of p_call).
				unsigned char* colour = (unsigned char*) &p_call;
				colour[2] = FUN_inline_DisplayFloatToInt(n.m_x * 127.0f + 128.0f);
				colour[1] = FUN_inline_DisplayFloatToInt(n.m_z * 127.0f + 128.0f);
				colour[0] = FUN_inline_DisplayFloatToInt(n.m_y * 127.0f + 128.0f);
				source->VTable0x88((DWORD*) &p_call);
				source->VTable0x50();
			}
			source->VTable0x08(1);
		}
		source->VTable0x1c(0);
	}
	else {
		// Scroll the texture coordinates of the stage of kind 3 along a slowly rotating direction,
		// projected on the two per-vertex vectors in m_unk0x08.
		float* vectors = p_call->m_unk0x08;
		sTexSet* tex = &p_call->m_tex;
		sTexEntry* stage = tex->FUN_004dede0(0);
		int baseSet;
		if (stage != 0) {
			baseSet = stage->m_flags6 & 0xf;
		}
		else {
			baseSet = 0xf;
		}
		int set;
		stage = 0;
		for (short i = 0; i < tex->m_count; i++) {
			if (tex->m_entries[i].m_id == 3) {
				stage = &tex->m_entries[i];
				break;
			}
		}
		Matrix world;
		if (stage != 0) {
			set = stage->m_flags6 & 0xf;
			world.FUN_inline_SetColumn(0, m_matrices[1].m_m[0], m_matrices[1].m_m[4], m_matrices[1].m_m[8]);
			world.FUN_inline_SetColumn(1, m_matrices[1].m_m[1], m_matrices[1].m_m[5], m_matrices[1].m_m[9]);
			world.FUN_inline_SetColumn(2, m_matrices[1].m_m[2], m_matrices[1].m_m[6], m_matrices[1].m_m[10]);
		}
		else {
			set = 0xf;
			world.FUN_inline_SetColumn(0, m_matrices[1].m_m[0], m_matrices[1].m_m[4], m_matrices[1].m_m[8]);
			world.FUN_inline_SetColumn(1, m_matrices[1].m_m[1], m_matrices[1].m_m[5], m_matrices[1].m_m[9]);
			world.FUN_inline_SetColumn(2, m_matrices[1].m_m[2], m_matrices[1].m_m[6], m_matrices[1].m_m[10]);
		}
		if (baseSet == 0xf || set == 0xf || vectors == 0) {
			return;
		}
		cRenderSource* source = p_call->m_source;
		stage = p_call->m_tex.FUN_004dede0(3);
		int index;
		if (stage != 0) {
			index = stage->m_index;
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
		dir.FUN_004a4e00(world);
		if (source->VTable0x04(0, FUN_inline_BumpVerts(p_call), 0, 0) == 1) {
			source->VTable0x4c(0);
			for (unsigned int v = 0; v < p_call->m_unk0x02; v++) {
				float* a = vectors;
				vectors += 3;
				float s = dir.FUN_inline_Dot(*(Vector*) a);
				float* b = vectors;
				vectors += 3;
				float t = dir.FUN_inline_Dot(*(Vector*) b);
				sUVPair uv = *(sUVPair*) source->VTable0x70(baseSet);
				float du = s * scaleU;
				uv.m_u = du + uv.m_u;
				uv.m_v = t * scaleV + uv.m_v;
				source->VTable0x90(set, &uv.m_u);
				source->VTable0x50();
			}
			source->VTable0x08(1);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4dede0
sTexEntry* sTexSet::FUN_004dede0(int p_id)
{
	for (short i = 0; i < m_count; i++) {
		if (m_entries[i].m_id == p_id) {
			return &m_entries[i];
		}
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x4dee20
void cDisplay::VTable0x088(int p_value)
{
	if (p_value == 1 && m_unk0x24570 == 1) {
		SetRenderState((D3DRENDERSTATETYPE) 0x34, 1);
	}
	else {
		SetRenderState((D3DRENDERSTATETYPE) 0x34, 0);
	}
}

// FUNCTION: LEGORACERS2 0x4dee90
void cDisplay::VTable0x08c(int)
{
	if (m_unk0x24570 == 1) {
		VTable0x094(0, 0, 0);
		VTable0x094(1, 0, 0);
		VTable0x094(2, 0, 0);
	}
}

// FUNCTION: LEGORACERS2 0x4deed0
void cDisplay::VTable0x090(unsigned int p_func)
{
	if (m_unk0x24570 == 1) {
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
void cDisplay::VTable0x094(int p_which, unsigned int p_op, int p_ref)
{
	if (m_unk0x24570 == 1) {
		// match-only: the original has no default case. For p_which > 2 VC6 coalesces the
		// unassigned `state` with the switch temporary and reloads p_which (0x4df029), so the
		// shipped code behaves as `default: state = p_which`; writing that default out keeps
		// p_which live in eax and dispatches on an ecx copy instead (86%).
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
void cDisplay::VTable0x0c0(sColour4 p_colour)
{
	m_unk0xc6274 = 1;
	m_unk0xc6278[0] = (int) p_colour.m_r * 0.003921569f; // 1 / 255 (0x5325a0)
	m_unk0xc6278[1] = (int) p_colour.m_g * 0.003921569f; // 1 / 255 (0x5325a0)
	m_unk0xc6278[2] = (int) p_colour.m_b * 0.003921569f; // 1 / 255 (0x5325a0)
	m_unk0xc6278[3] = (int) p_colour.m_a * 0.003921569f; // 1 / 255 (0x5325a0)
}

// FUNCTION: LEGORACERS2 0x4df220
void cDisplay::VTable0x0c4()
{
	m_unk0xc6274 = 0;
}

// FUNCTION: LEGORACERS2 0x4df230
void cDisplay::VTable0x0cc(int p_value)
{
	m_unk0xc6288 = 1;
	m_unk0xc628c = p_value;
}

// FUNCTION: LEGORACERS2 0x4df250
void cDisplay::VTable0x0d0()
{
	m_unk0xc6288 = 0;
}

// The clip copy in VTable0x0f4: sOverlaySpriteDesc's layout, but the texture handle is built
// by the out-of-line constructor 0x40b840 (the original calls it for this local).
// SIZE 0x54
struct sClipSpriteDesc {
	sClipSpriteDesc() : m_color(0xffffffff)
	{
		m_unk0x40 = 0;
		m_unk0x44 = 0;
		m_mode = 0;
		m_viewport = 0;
		m_layer = 0;
		m_rect[0] = m_rect[1] = sVec2(0.0f, 0.0f);
		m_clip[0] = sVec2(0.0f, 0.0f);
		m_clip[1] = sVec2(1.0f, 1.0f);
	}

	sVec2 m_rect[2];        // 0x00
	sVec2 m_clip[2];        // 0x10
	float m_tileW;          // 0x20
	float m_tileH;          // 0x24
	unsigned int m_color;   // 0x28
	cUnk0x40b840 m_texture; // 0x2c
	sVec2 m_uv[2];          // 0x30
	float m_unk0x40;        // 0x40
	int m_unk0x44;          // 0x44
	int m_mode;             // 0x48
	int m_viewport;         // 0x4c
	int m_layer;            // 0x50
};

// FUNCTION: LEGORACERS2 0x4df260
void cDisplay::VTable0x0f4(sOverlaySpriteDesc* p_sprite, sTexSet* p_tex)
{
	// Draws a screen-space quad (rectangle in screen units, optionally rotated about its
	// centre), clipped to its clip rectangle first when it is not fully inside.
	sSpriteVertex vertices[4];
	sClipSpriteDesc clipped;
	sOverlaySpriteDesc* sprite = p_sprite;
	if (sprite->m_rect[0].m_x < sprite->m_clip[0].m_x || sprite->m_rect[0].m_y < sprite->m_clip[0].m_y
		|| sprite->m_rect[1].m_x > sprite->m_clip[1].m_x || sprite->m_rect[1].m_y > sprite->m_clip[1].m_y) {
		*(sOverlaySpriteDesc*) &clipped = *p_sprite;
		if (FUN_004fb880((sSpriteQuad*) &clipped) == 0) {
			return;
		}
		sprite = (sOverlaySpriteDesc*) &clipped;
	}
	int blend = sprite->m_unk0x44;
	if (blend == 7 && ((unsigned char*) &sprite->m_mat.m_color)[3] == 0xff) {
		blend = 0;
	}
	VTable0x0c8(blend);
	SetRenderState(D3DRS_ZWRITEENABLE, 0);
	m_materialList.FUN_004e1e20(p_tex, 0);
	if (*(int*) &sprite->m_unk0x40 != 0) { // match-only: the original tests the angle's bits (cmp dword, 0)
		float angle = -sprite->m_unk0x40;
		float sinA = (float) sin(angle);
		float cosA = (float) cos(angle);
		sVec2 half = sprite->m_rect[1];
		sVec2 centre = sprite->m_rect[0];
		half -= sprite->m_rect[0];
		half *= 0.5f;
		centre.m_x = centre.m_x + half.m_x; centre.m_y += half.m_y;
		centre.m_x *= m_unk0x78c[4];
		centre.m_y *= m_unk0x78c[5];
		centre.m_x += m_unk0x78c[0];
		centre.m_y += m_unk0x78c[1];
		half.m_x *= m_unk0x78c[4];
		half.m_y *= m_unk0x78c[5];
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
		float left = sprite->m_rect[0].m_x * m_unk0x78c[4] + m_unk0x78c[0];
		vertices[0].m_x = left;
		float top = sprite->m_rect[0].m_y * m_unk0x78c[5] + m_unk0x78c[1];
		vertices[0].m_y = top;
		float right = sprite->m_rect[1].m_x * m_unk0x78c[4] + m_unk0x78c[0];
		vertices[1].m_x = right;
		vertices[1].m_y = top;
		vertices[3].m_x = right;
		vertices[2].m_x = left;
		float bottom = sprite->m_rect[1].m_y * m_unk0x78c[5] + m_unk0x78c[1];
		vertices[2].m_y = bottom;
		vertices[3].m_y = bottom;
	}
	vertices[0].m_u = sprite->m_uv[0].m_x;
	vertices[0].m_v = sprite->m_uv[0].m_y;
	vertices[1].m_u = sprite->m_uv[1].m_x;
	vertices[1].m_v = sprite->m_uv[0].m_y;
	vertices[2].m_u = sprite->m_uv[0].m_x;
	vertices[2].m_v = sprite->m_uv[1].m_y;
	vertices[3].m_u = sprite->m_uv[1].m_x;
	vertices[3].m_v = sprite->m_uv[1].m_y;
	DWORD colour = sprite->m_mat.m_color;
	sColour specular(0, 0, 0, 0);
	for (int i = 0; i < 4; i++) {
		vertices[i].m_z = 1.0f;
		vertices[i].m_rhw = 1.0f;
		*(DWORD*) &vertices[i].m_diffuse = colour;
		vertices[i].m_specular = specular;
	}
	m_unk0xc761c = 0;
	if (m_unk0xc7620 != 0x1c4) {
		m_unk0xc7620 = 0x1c4;
		m_device->SetVertexShader(0x1c4);
	}
	g_unk0x67bd58 = m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, vertices, sizeof(sSpriteVertex));
}

// FUNCTION: LEGORACERS2 0x4df6b0
void cDisplay::VTable0x144(int p_a, int p_b, float, float)
{
	FUN_004df760();
	VTable0x0c8(p_b);
	FUN_004e1e60(p_a);
}

inline float FUN_inline_Pass(float p_value)
{
	return p_value;
}

// FUNCTION: LEGORACERS2 0x4df6e0
void cDisplay::VTable0x14c(sRenderItem* p_item)
{
	VTable0x144(p_item->m_unk0x20, p_item->m_unk0x48, FUN_inline_Pass(p_item->m_unk0x38), FUN_inline_Pass(p_item->m_unk0x34));
	VTable0x148(p_item);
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

// Projects a sprite (camera-facing quad) with the world * view * projection matrix
// (m_matrices[7]) and appends it to the sprite vertex batch; rotation by a 256-step sine table
// angle. The two transforms are hand-written x87 code in the original.
// FUNCTION: LEGORACERS2 0x4df7d0
void cDisplay::VTable0x148(sRenderItem* p_item)
{
	float minSize = 0.002f;
	float* pos = p_item->m_pos;
	Vector screen;
	__asm {
		mov edx, pos
		mov ecx, p_item
		fld dword ptr [edx]
		fmul dword ptr [g_display.m_matrices + 7 * 0x40 + 0x08]
		fld dword ptr [edx + 4]
		fmul dword ptr [g_display.m_matrices + 7 * 0x40 + 0x18]
		fld dword ptr [edx + 8]
		fmul dword ptr [g_display.m_matrices + 7 * 0x40 + 0x28]
		fxch st(2)
		fadd dword ptr [g_display.m_matrices + 7 * 0x40 + 0x38]
		fxch st(2)
		fadd dword ptr [ecx + 0x44]
		fxch st(2)
		faddp st(1), st
		faddp st(1), st
		fstp dword ptr [screen + 8]
	}
	if (FLOAT_BITS(screen.m_z) < FLOAT_BITS(m_unk0x77c)) {
		return;
	}
	float w;
	__asm {
		mov edx, pos
		fld dword ptr [edx]
		fmul dword ptr [g_display.m_matrices + 7 * 0x40 + 0x00]
		fld dword ptr [edx]
		fmul dword ptr [g_display.m_matrices + 7 * 0x40 + 0x04]
		fld dword ptr [edx]
		fmul dword ptr [g_display.m_matrices + 7 * 0x40 + 0x0c]
		fld dword ptr [edx + 4]
		fmul dword ptr [g_display.m_matrices + 7 * 0x40 + 0x10]
		fld dword ptr [edx + 4]
		fmul dword ptr [g_display.m_matrices + 7 * 0x40 + 0x14]
		fld dword ptr [edx + 4]
		fmul dword ptr [g_display.m_matrices + 7 * 0x40 + 0x1c]
		fxch st(2)
		faddp st(5), st
		faddp st(3), st
		faddp st(1), st
		fld dword ptr [edx + 8]
		fmul dword ptr [g_display.m_matrices + 7 * 0x40 + 0x20]
		fld dword ptr [edx + 8]
		fmul dword ptr [g_display.m_matrices + 7 * 0x40 + 0x24]
		fld dword ptr [edx + 8]
		fmul dword ptr [g_display.m_matrices + 7 * 0x40 + 0x2c]
		fxch st(2)
		faddp st(5), st
		faddp st(3), st
		faddp st(1), st
		fxch st(2)
		fadd dword ptr [g_display.m_matrices + 7 * 0x40 + 0x30]
		fxch st(1)
		fadd dword ptr [g_display.m_matrices + 7 * 0x40 + 0x34]
		fxch st(2)
		fadd dword ptr [g_display.m_matrices + 7 * 0x40 + 0x3c]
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
	float scale = rw * m_unk0x784;
	float sw = p_item->m_unk0x38;
	float halfW = sw * scale;
	float sh = p_item->m_unk0x3c;
	float halfH = sh * scale;
	if (FLOAT_BITS(halfW) < FLOAT_BITS(minSize)) {
		return;
	}
	float size = p_item->m_unk0x34;
	float maxW = size * m_unk0x78c[6];
	float t;
	if (FLOAT_BITS(halfW) > FLOAT_BITS(maxW)) {
		float f = maxW / halfW;
		halfW = f * halfW;
		halfH = f * halfH;
	}
	float right = halfW + screen.m_x;
	t = right;
	if (FLOAT_BITS(t) <= FLOAT_BITS(m_unk0x78c[0])) {
		return;
	}
	float bottom = halfH + screen.m_y;
	t = bottom;
	if (FLOAT_BITS(t) <= FLOAT_BITS(m_unk0x78c[1])) {
		return;
	}
	float left = screen.m_x - halfW;
	t = left;
	if (FLOAT_BITS(t) >= FLOAT_BITS(m_unk0x78c[2])) {
		return;
	}
	float top = screen.m_y - halfH;
	t = top;
	if (FLOAT_BITS(t) >= FLOAT_BITS(m_unk0x78c[3])) {
		return;
	}
	sBatchVertex* v = (sBatchVertex*) FUN_004df720();
	int angle = p_item->m_unk0x40;
	if (angle == 0) {
		v[0].m_x = left;
		v[0].m_y = top;
		v[1].m_x = right;
		v[3].m_y = bottom;
		v[2].m_y = bottom;
		v[3].m_x = right;
		v[1].m_y = top;
		v[2].m_x = left;
	}
	else {
		if (!g_sineTableReady) {
			InitSineTable(g_sineTable, 256);
			g_sineTableReady = 1;
		}
		float sn = g_sineTable[angle];
		angle += 0x40;
		if (angle > 0xff) {
			angle -= 0x100;
		}
		if (!g_sineTableReady) {
			InitSineTable(g_sineTable, 256);
			g_sineTableReady = 1;
		}
		float cs = g_sineTable[angle];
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
		// match-only (ng11, ilsolve E-reread): sn * halfW spelled again instead of `b` gives sn the extra IL
		// reference the original's slot packing needs (ng3/x87f `sn+1`); 89.36 -> 90.38
		v[3].m_y = (c + sn * halfW) + screen.m_y;
	}
	float rhw = 1.0f / screen.m_z;
	DWORD colour = p_item->m_colour;
	// match-only: the original copies each uv word as an integer (one load, two stores, v[2] / v[1] / v[3]
	// first); float spellings go through the x87. Probably integer-typed uv fields in the original structs.
	*(DWORD*) &v[0].m_u = *(DWORD*) &v[2].m_u = *(DWORD*) &p_item->m_uv[0];
	*(DWORD*) &v[0].m_v = *(DWORD*) &v[1].m_v = *(DWORD*) &p_item->m_uv[1];
	*(DWORD*) &v[1].m_u = *(DWORD*) &v[3].m_u = *(DWORD*) &p_item->m_uv[2];
	*(DWORD*) &v[2].m_v = *(DWORD*) &v[3].m_v = *(DWORD*) &p_item->m_uv[3];
	for (sBatchVertex* p = &v[3]; p >= v; p--) {
		p->m_colour = colour;
		p->m_z = screen.m_z;
		p->m_rhw = rhw;
	}
}

// FUNCTION: LEGORACERS2 0x4dfb20
int cDisplay::VTable0x024()
{
	m_device->Present(0, 0, 0, 0);
	for (int i = 0; i < 8; i++) {
		m_stageTextures[i] = (IDirect3DBaseTexture8*) 0x12345678;
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x4dfb60
void cDisplay::FUN_004dfb60(sTextureRef* p_ref, int p_stage)
{
	float local[16];
	sMatrixSlot* slot = 0;
	if (m_unk0xc70a0 == 1) {
		slot = &m_unk0xc70a4[p_ref->m_type];
		slot->m_valid = 1;
	}
	if (p_ref->m_type == 1 || p_ref->m_type == 9) {
		if (m_textures[p_ref->m_index].m_d3d.m_cube == 1) {
			if (slot != 0) {
				COPY_MEMORY2(local, m_matrices, 0x40, copy1)
				FUN_004ddeb0(local, slot->m_m);
				m_device->SetTransform((D3DTRANSFORMSTATETYPE) g_unk0x54ae10[p_stage], (D3DMATRIX*) local);
				return;
			}
			m_device->SetTransform((D3DTRANSFORMSTATETYPE) g_unk0x54ae10[p_stage], (D3DMATRIX*) m_matrices);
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
int cDisplay::VTable0x120(sTextureRef* p_ref, int p_flag)
{
	int bits = 0;
	if (p_ref->m_type == 1 || p_ref->m_type == 9) {
		if (p_ref->m_type == 9 && m_textures[p_ref->m_index].m_d3d.m_cube == 1) {
			bits = (p_flag == 1) ? 0x10 : 0x30;
		}
		else {
			bits = 0x30;
		}
	}
	p_ref->m_flags = (p_ref->m_flags & 0xf) | bits;
	return bits;
}

// FUNCTION: LEGORACERS2 0x4dfd80
void cDisplay::VTable0x0f0(cTexture* p_texture)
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
		viewport.Width = *(short*) ((char*) texture + 0x88);
		viewport.Height = *(short*) ((char*) texture + 0x8a);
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
	bgra[2] = (unsigned char) FUN_inline_DisplayFloatToInt(p_colour[0] * 255.0f);
	bgra[1] = (unsigned char) FUN_inline_DisplayFloatToInt(p_colour[1] * 255.0f);
	bgra[0] = (unsigned char) FUN_inline_DisplayFloatToInt(p_colour[2] * 255.0f);
	bgra[3] = (unsigned char) FUN_inline_DisplayFloatToInt(p_colour[3] * 255.0f);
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
void cDisplay::VTable0x150(int p_count)
{
	if (m_unk0x24570 == 1) {
		g_unk0x67bd58 = m_device->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, p_count, 0, p_count >> 1);
		SetRenderState(D3DRS_CULLMODE, (m_unk0x80c != 0) + 2);
		if (m_unk0xc7ec8 == 0) {
			SetRenderState((D3DRENDERSTATETYPE) 0x37, 8);
		}
		g_unk0x67bd58 = m_device->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, p_count, 0, p_count >> 1);
		SetRenderState(D3DRS_CULLMODE, m_unk0x80c ? 2 : 3);
		if (m_unk0xc7ec8 == 0) {
			SetRenderState((D3DRENDERSTATETYPE) 0x37, 7);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4e00d0
void cDisplay::VTable0x154()
{
	// With a stencil buffer: shade the whole viewport with translucent white where the stencil
	// value is at least 1 (the shadow volume pass).
	if (m_unk0x24570 != 1) {
		return;
	}
	sShadeVertex verts[4];
	float z = (1.0f - m_unk0x77c * 10.0f) * m_matrices[3].m_m[10];
	sColour diffuse(0xff, 0xff, 0xff, 0x30);
	sColour specular(0, 0, 0, 0);
	for (int i = 0; i < 4; i++) {
		verts[i].m_z = z;
		verts[i].m_rhw = 10.0f;
		verts[i].m_diffuse = diffuse;
		verts[i].m_specular = specular;
		verts[i].m_u = 0.0f;
		verts[i].m_v = 0.0f;
	}
	verts[0].m_x = verts[2].m_x = m_unk0x78c[0];
	verts[1].m_x = verts[3].m_x = m_unk0x78c[4] + m_unk0x78c[0];
	verts[0].m_y = verts[1].m_y = m_unk0x78c[1];
	verts[2].m_y = verts[3].m_y = m_unk0x78c[5] + m_unk0x78c[1];
	VTable0x098(0);
	if (m_unk0xc7ec8 == 0) {
		SetRenderState(D3DRS_STENCILREF, 1);
		SetRenderState(D3DRS_STENCILFUNC, D3DCMP_LESSEQUAL);
		SetRenderState(D3DRS_STENCILPASS, D3DSTENCILOP_KEEP);
	}
	SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
	m_unk0xc761c = 0;
	if (m_unk0xc7620 != 0x1c4) {
		m_unk0xc7620 = 0x1c4;
		m_device->SetVertexShader(0x1c4);
	}
	g_unk0x67bd58 = m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, verts, sizeof(sShadeVertex));
	VTable0x098(1);
}

// FUNCTION: LEGORACERS2 0x4e02d0
void cDisplay::VTable0x138(const void* p_vertices, int p_count)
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
	VTable0x09c(2);
	g_unk0x67bd58 = m_device->DrawPrimitiveUP(D3DPT_LINELIST, p_count / 2, p_vertices, 12);
	VTable0x09c(0);
	SetRenderState((D3DRENDERSTATETYPE) 0x89, 1);
}

// FUNCTION: LEGORACERS2 0x4e03d0
void cDisplay::VTable0x13c(const void* p_vertices, int p_count)
{
	int shader = m_unk0xc7620;
	m_unk0xc761c = 0;
	if (shader != 0x12) {
		m_unk0xc7620 = 0x12;
		m_device->SetVertexShader(0x12);
	}
	FUN_004e1e60(-1);
	sUnk0x4c06d0* material = ((cRenderer*) this)->GetMaterial(0);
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
	VTable0x0c8(0);
	g_unk0x67bd58 = m_device->DrawPrimitiveUP(D3DPT_TRIANGLELIST, p_count / 3, p_vertices, 0x18);
}

// Matrix products [5] = [1]*[2], [6] = [5]*[3], [7] = [6]*[4] when stale (same block as 0x4dd9f0). The original
// routed this through an inline helper (flag stored through the matrix block's base, +0x24c): that cut the
// caller's size so 0x4e0d40 and every SetRenderState after case 5 are calls, as in the original.
// match-only: __forceinline - natural `inline` forms (helper with or without the flag test, member of an overlay
// of the block at 0x53c) all come out 10-30 IL over the remaining budget and are called (notes/workers/b112.md).
static __forceinline void FUN_inline_UpdateProducts(cDisplay* p_display)
{
	sMatrix44* m = p_display->m_matrices;
	if (p_display->m_unk0x788 == 0) {
		m->FUN_004ddad0(m[5].m_m, m[1].m_m, m[2].m_m);
		m->FUN_004ddad0(m[6].m_m, m[5].m_m, m[3].m_m);
		m->FUN_004ddad0(m[7].m_m, m[6].m_m, m[4].m_m);
		// match-only: stand-in for the matrix block's own "products valid" member (+0x24c = cDisplay +0x788);
		// HEADER LANE: give the block at 0x53c a struct with that member.
		*(int*) ((char*) m + 0x24c) = 1;
	}
}

static inline void FUN_inline_SetIndexBuffer(IDirect3DDevice8* p_device, sD3DIndexBuffer* p_indices)
{
	p_device->SetIndices((IDirect3DIndexBuffer8*) p_indices->VTable0x18(), 0);
}

// FUNCTION: LEGORACERS2 0x4e0560
void cDisplay::VTable0x124(int p_mode)
{
	// Render-pass state switch. Odd modes begin a pass, the following even mode ends it (mode 14
	// ends whichever pass was begun last): 1/2 unlit flat, 3/4 stencil shadow volumes, 5/6 the
	// sprite batch, 7/8 unlit double-sided, 9/10 no depth, 11-13 stencil masking.
	if (p_mode == 14) {
		switch (g_unk0x67bd70) {
		case 1:
			p_mode = 2;
			break;
		case 3:
			p_mode = 4;
			break;
		case 5:
			p_mode = 6;
			break;
		case 7:
			p_mode = 8;
			break;
		case 9:
			p_mode = 10;
			break;
		default:
			return;
		}
	}
	switch (p_mode) {
	case 1:
		VTable0x098(0);
		if (m_unk0xc7ec8 == 0) {
			VTable0x08c(0);
		}
		SetRenderState(D3DRS_ALPHABLENDENABLE, 0);
		SetRenderState(D3DRS_SPECULARENABLE, 0);
		SetRenderState(D3DRS_LIGHTING, 0);
		FUN_004e1e60(-1);
		break;
	case 2:
		SetRenderState(D3DRS_LIGHTING, 1);
		VTable0x098(1);
		break;
	case 3: {
		cRenderSource* source = (cRenderSource*) m_unk0xc7eec;
		int fvf = source->m_unk0x30[2];
		int stride = source->VTable0x2c();
		int buffer = source->VTable0x24();
		FUN_004e0d40(buffer, stride, fvf);
		FUN_inline_SetIndexBuffer(m_device, m_unk0xc7ef0);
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
	case 4:
		if (m_unk0xc7ec8 == 0) {
			SetRenderState(D3DRS_STENCILENABLE, 0);
			SetRenderState(D3DRS_STENCILFUNC, D3DCMP_ALWAYS);
			SetRenderState(D3DRS_STENCILZFAIL, D3DSTENCILOP_KEEP);
			SetRenderState(D3DRS_STENCILFAIL, D3DSTENCILOP_KEEP);
			SetRenderState(D3DRS_STENCILPASS, D3DSTENCILOP_KEEP);
		}
		SetRenderState(D3DRS_LIGHTING, 1);
		break;
	case 5:
		VTable0x034();
		SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
		SetRenderState(D3DRS_SPECULARENABLE, 0);
		SetRenderState(D3DRS_LIGHTING, 0);
		FUN_004e0d40((int) m_unk0xc7ef8, 0x20, 0x1c4);
		FUN_inline_UpdateProducts(this);
		FUN_inline_SetIndexBuffer(m_device, m_unk0xc7efc);
		m_unk0xc7ef8->Lock(0, 0x10000, &m_unk0xc7f00, D3DLOCK_DISCARD | D3DLOCK_NOSYSLOCK);
		break;
	case 6:
		FUN_004df760();
		m_unk0xc7ef8->Unlock();
		SetRenderState(D3DRS_LIGHTING, 1);
		SetRenderState(D3DRS_CULLMODE, m_unk0x80c != 0 ? D3DCULL_CW : D3DCULL_CCW);
		break;
	case 7:
		SetRenderState(D3DRS_SPECULARENABLE, 0);
		SetRenderState(D3DRS_LIGHTING, 0);
		SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
		VTable0x034();
		FUN_004e1e60(-1);
		break;
	case 8:
		SetRenderState(D3DRS_CULLMODE, m_unk0x80c != 0 ? D3DCULL_CW : D3DCULL_CCW);
		SetRenderState(D3DRS_LIGHTING, 1);
		m_unk0xc7a24 = -1;
		break;
	case 9:
		VTable0x098(0);
		SetRenderState(D3DRS_CULLMODE, D3DCULL_CCW);
		break;
	case 10:
		SetRenderState(D3DRS_CULLMODE, m_unk0x80c != 0 ? D3DCULL_CW : D3DCULL_CCW);
		VTable0x098(1);
		break;
	case 11:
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
	case 12:
		SetRenderState(D3DRS_STENCILREF, ++g_unk0x67bd74);
		break;
	case 13:
		SetRenderState(D3DRS_CULLMODE, m_unk0x80c != 0 ? D3DCULL_CW : D3DCULL_CCW);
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
void cDisplay::VTable0x140(sPrimitive* p_prim)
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
			VTable0x0c8(p_prim->m_blend);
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
		VTable0x0c8(prim2->m_blend);
		FUN_inline_TexSet()->m_entries[0].m_index = prim2->m_texture0;
		FUN_inline_TexSet()->m_entries[1].m_index = prim2->m_texture1;
		FUN_inline_TexSet()->m_entries[1].m_id = prim2->m_unk0x10;
		pass = 1;
		if (m_materialList.FUN_004e1e20(FUN_inline_TexSet()->FUN_inline_Set(), 0) == 1) {
			do {
				m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 1, prim2->m_vertices, sizeof(sPrimVertex2));
			} while (m_materialList.FUN_004e1e20(FUN_inline_TexSet()->FUN_inline_Set(), pass++) == 1);
		}
		break;
	case 2:
		if (p_prim->m_flags & 0x80) {
			FUN_inline_SetStageTexture(0, p_prim->m_texture);
		}
		else {
			VTable0x0c8(p_prim->m_blend);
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
		VTable0x0c8(prim2->m_blend);
		FUN_inline_TexSet()->m_entries[0].m_index = prim2->m_texture0;
		FUN_inline_TexSet()->m_entries[1].m_index = prim2->m_texture1;
		FUN_inline_TexSet()->m_entries[1].m_id = prim2->m_unk0x10;
		pass = 1;
		if (m_materialList.FUN_004e1e20(FUN_inline_TexSet()->FUN_inline_Set(), 0) == 1) {
			do {
				m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, prim2->m_vertices, sizeof(sPrimVertex2));
			} while (m_materialList.FUN_004e1e20(FUN_inline_TexSet()->FUN_inline_Set(), pass++) == 1);
		}
		break;
	case 4: {
		static sScreenVertex tlVerts[3];
		if (p_prim->m_flags & 0x80) {
			FUN_inline_SetStageTexture(0, p_prim->m_texture);
		}
		else {
			VTable0x0c8(p_prim->m_blend);
			FUN_004e1e60(p_prim->m_texture);
		}
		FUN_inline_SetFormat(0, D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
		for (i = 0; i < 3; i++) {
			sPrimVertex* in = &p_prim->m_vertices[i];
			tlVerts[i].m_x = in->m_x;
			tlVerts[i].m_y = in->m_y;
			tlVerts[i].m_z = (1.0f - m_unk0x77c / in->m_z) * m_matrices[3].m_m[10];
			tlVerts[i].m_rhw = 1.0f / in->m_z;
			tlVerts[i].m_colour = in->m_colour;
			tlVerts[i].m_u = in->m_u;
			tlVerts[i].m_v = in->m_v;
		}
		m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 1, tlVerts, sizeof(sScreenVertex));
		return;
	}
	case 5: {
		static sScreenVertex2 vertices[3];
		FUN_inline_SetFormat(1, D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX2);
		for (i = 0; i < 3; i++) {
			sPrimVertex2* in = &prim2->m_vertices[i];
			vertices[i].m_x = in->m_x;
			vertices[i].m_y = in->m_y;
			vertices[i].m_z = (1.0f - m_unk0x77c / in->m_z) * m_matrices[3].m_m[10];
			vertices[i].m_rhw = 1.0f / in->m_z;
			vertices[i].m_colour = in->m_colour;
			vertices[i].m_u0 = in->m_u0;
			vertices[i].m_v0 = in->m_v0;
			vertices[i].m_u1 = in->m_u1;
			vertices[i].m_v1 = in->m_v1;
		}
		if (prim2->m_flags & 0x80) {
			FUN_inline_SetStageTexture(0, prim2->m_texture0);
			FUN_inline_SetStageTexture(1, prim2->m_texture1);
			m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 1, vertices, sizeof(sScreenVertex2));
			return;
		}
		VTable0x0c8(prim2->m_blend);
		FUN_inline_TexSet()->m_entries[0].m_index = prim2->m_texture0;
		FUN_inline_TexSet()->m_entries[1].m_index = prim2->m_texture1;
		FUN_inline_TexSet()->m_entries[1].m_id = prim2->m_unk0x10;
		pass = 1;
		if (m_materialList.FUN_004e1e20(FUN_inline_TexSet()->FUN_inline_Set(), 0) == 1) {
			do {
				m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 1, vertices, sizeof(sScreenVertex2));
			} while (m_materialList.FUN_004e1e20(FUN_inline_TexSet()->FUN_inline_Set(), pass++) == 1);
		}
		break;
	}
	case 6: {
		static sScreenVertex vertices[4];
		if (p_prim->m_flags & 0x80) {
			FUN_inline_SetStageTexture(0, p_prim->m_texture);
		}
		else {
			VTable0x0c8(p_prim->m_blend);
			FUN_004e1e60(p_prim->m_texture);
		}
		FUN_inline_SetFormat(0, D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
		for (i = 0; i < 4; i++) {
			sPrimVertex* in = &p_prim->m_vertices[i];
			vertices[i].m_x = in->m_x;
			vertices[i].m_y = in->m_y;
			vertices[i].m_z = (1.0f - m_unk0x77c / in->m_z) * m_matrices[3].m_m[10];
			vertices[i].m_rhw = 1.0f / in->m_z;
			vertices[i].m_colour = in->m_colour;
			vertices[i].m_u = in->m_u;
			vertices[i].m_v = in->m_v;
		}
		m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, vertices, sizeof(sScreenVertex));
		return;
	}
	case 7: {
		static sScreenVertex2 drawVerts[4];
		FUN_inline_SetFormat(1, D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX2);
		for (i = 0; i < 4; i++) {
			sPrimVertex2* in = &prim2->m_vertices[i];
			drawVerts[i].m_x = in->m_x;
			drawVerts[i].m_y = in->m_y;
			drawVerts[i].m_z = (1.0f - m_unk0x77c / in->m_z) * m_matrices[3].m_m[10];
			drawVerts[i].m_rhw = 1.0f / in->m_z;
			drawVerts[i].m_colour = in->m_colour;
			drawVerts[i].m_u0 = in->m_u0;
			drawVerts[i].m_v0 = in->m_v0;
			drawVerts[i].m_u1 = in->m_u1;
			drawVerts[i].m_v1 = in->m_v1;
		}
		if (prim2->m_flags & 0x80) {
			FUN_inline_SetStageTexture(0, prim2->m_texture0);
			FUN_inline_SetStageTexture(1, prim2->m_texture1);
			m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, drawVerts, sizeof(sScreenVertex2));
			return;
		}
		VTable0x0c8(prim2->m_blend);
		FUN_inline_TexSet()->m_entries[0].m_index = prim2->m_texture0;
		FUN_inline_TexSet()->m_entries[1].m_index = prim2->m_texture1;
		FUN_inline_TexSet()->m_entries[1].m_id = prim2->m_unk0x10;
		pass = 0;
		while (m_materialList.FUN_004e1e20(FUN_inline_TexSet()->FUN_inline_Set(), pass++) == 1) {
			m_device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, drawVerts, sizeof(sScreenVertex2));
		}
		break;
	}
	}
}

// FUNCTION: LEGORACERS2 0x4e18a0
void cDisplay::VTable0x168(int p_index, const Matrix* p_rot, const Vector* p_pos)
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

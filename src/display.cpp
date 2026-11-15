#include "display.h"

#include "memmanager.h"
#include "platform.h"
#include "stubs.h"

#include <string.h>
#include <windows.h>

// This unit starts below 0x4ac000: 0x4ab440 (static initialiser of the instance at 0x58b140),
// 0x4ab470 (its destructor), the methods of the member classes (0x4ab590 - 0x4ab9c0), the
// constructor 0x4ab9e0 and the member constructors 0x4abdb0 - 0x4abeb0, then 0x4abef0 / 0x4abf00.
// Those are not decompiled yet.

// Hand-written fill macros. The original has the same sequences with immediate sizes and the
// destination in a spilled local (which also forces an ebp frame); a macro is the only shape that
// gives both. p_label makes the asm labels unique when a function uses a macro twice.
#define ZERO_MEMORY(p_dst, p_size, p_label)                                                       \
	{                                                                                              \
		void* zeroDst = (p_dst);                                                                   \
		__asm mov edx, p_size __asm mov eax, 0 __asm mov ecx, edx __asm mov edi, zeroDst          \
		__asm shr ecx, 2 __asm jecxz p_label##_bytes __asm rep stosd __asm p_label##_bytes:        \
		__asm mov ecx, edx __asm and ecx, 3 __asm je p_label##_done __asm rep stosb                \
		__asm p_label##_done:                                                                      \
	}

#define FILL_MEMORY(p_dst, p_value, p_size, p_label)                                              \
	{                                                                                              \
		void* fillDst = (p_dst);                                                                   \
		__asm mov edx, p_size __asm mov ecx, p_value __asm and ecx, 0xff __asm mov eax, ecx       \
		__asm shl ecx, 8 __asm or eax, ecx __asm shl ecx, 8 __asm or eax, ecx __asm shl ecx, 8     \
		__asm or eax, ecx __asm mov ecx, edx __asm mov edi, fillDst __asm shr ecx, 2              \
		__asm jecxz p_label##_bytes __asm rep stosd __asm p_label##_bytes: __asm mov ecx, edx      \
		__asm and ecx, 3 __asm je p_label##_done __asm rep stosb __asm p_label##_done:             \
	}

// The display (renderer) object. Its dynamic initialiser is 0x4ab450 (mov ecx, 0x58b140; jmp 0x4ab9e0).
// GLOBAL: LEGORACERS2 0x58b140
cDisplay g_display;

// Layout checks.
typedef char cDisplaySizeCheck[sizeof(cDisplay) == 0xc7f2c ? 1 : -1];
typedef char cDisplayMaterialListCheck[offsetof(cDisplay, m_materialList) == 0x25148 ? 1 : -1];
typedef char cDisplayBindingCheck[offsetof(cDisplay, m_unk0xc7f04) == 0xc7f04 ? 1 : -1];

// GLOBAL: LEGORACERS2 0x653078
HRESULT g_unk0x653078;

// GLOBAL: LEGORACERS2 0x65307c
sDisplayOptions* g_unk0x65307c;

// FUNCTION: LEGORACERS2 0x4ac030
int cDisplay::GetUnk0x24570()
{
	return m_unk0x24570;
}

// FUNCTION: LEGORACERS2 0x4ac040
cTexture* cDisplay::GetTexture(int p_index)
{
	return &m_textures[p_index];
}

// FUNCTION: LEGORACERS2 0x4ac060
float cDisplay::GetUnk0xc7a2c()
{
	return m_unk0xc7a2c;
}

// FUNCTION: LEGORACERS2 0x4ac070
void cDisplay::SetUnk0xc7a2c(float p_value)
{
	m_unk0xc7a2c = p_value;
}

// FUNCTION: LEGORACERS2 0x4ac080
void cDisplay::VTable0x130(sDisplayStats* p_out)
{
	m_unk0x245e8.FUN_004dd240(p_out);
}

// FUNCTION: LEGORACERS2 0x4ac0a0
UINT cDisplay::GetMaxTextureSize()
{
	return min(min(m_curAdapter->m_caps.MaxTextureWidth, m_curAdapter->m_caps.MaxTextureHeight), 0x400);
}

// FUNCTION: LEGORACERS2 0x4ac0d0
int cDisplay::GetUnk0xc7eec()
{
	return (int) m_unk0xc7eec;
}

// FUNCTION: LEGORACERS2 0x4ac0e0
int cDisplay::VTable0x15c(int, int, int, int, int, int)
{
	return 0;
}

// FUNCTION: LEGORACERS2 0x4ac0f0
void cDisplay::SetUnk0x80c(int p_value)
{
	m_unk0x80c = p_value;
}

// FUNCTION: LEGORACERS2 0x4ac100
void cDisplay::SetUnk0x810(int p_value)
{
	m_unk0x810 = p_value;
}

// FUNCTION: LEGORACERS2 0x4ac110
int cDisplay::GetUnk0x7ec()
{
	return m_unk0x7ec;
}

// FUNCTION: LEGORACERS2 0x4ac120
int cDisplay::IsHardwareTnL()
{
	return !(m_behaviorFlags & D3DCREATE_SOFTWARE_VERTEXPROCESSING);
}

// Creates Direct3D and the device. Parses the command-line switches through 0x4b4a60 (switch
// present) / 0x4b4b30 (integer value): "/width", "/height", "/bpp", "/hz", "/device",
// "/wireframe" (m_fillMode = D3DFILL_WIREFRAME), "/windowed", "/options" (cApp slot 0x90).
// Allocates g_unk0x65307c, Direct3DCreate8(D3D_SDK_VERSION), EnumAdapters, picks the first
// adapter with hardware T&L (or "/device"), FindMode, CheckDevice/CreateDevice, CheckNVidia,
// ResetStates, index / vertex buffers. Not decompiled yet (3013 bytes).
// STUB: LEGORACERS2 0x4ac130
int cDisplay::Init()
{
	return 0;
}

// Flags NVIDIA chips up to the GeForce3 by PCI device id; write-only vertex buffers are then
// turned off. The "NVidia" option can veto the flag.
// FUNCTION: LEGORACERS2 0x4acd00
void cDisplay::CheckNVidia()
{
	D3DADAPTER_IDENTIFIER8 id;

	m_nvidia = 0;
	if (m_d3d->GetAdapterIdentifier(m_adapter, D3DENUM_NO_WHQL_LEVEL, &id) == D3D_OK && id.VendorId == 0x10de) {
		switch (id.DeviceId) {
		case 0x20:
		case 0x28:
		case 0x29:
		case 0x2c:
		case 0x2d:
		case 0xa0:
		case 0x100:
		case 0x101:
		case 0x103:
		case 0x110:
		case 0x111:
		case 0x113:
		case 0x150:
		case 0x151:
		case 0x152:
		case 0x153:
		case 0x200:
			m_nvidia = 1;
			break;
		}
	}

	if (m_nvidia == 1) {
		m_vbUsage = 0;
	}

	if (!g_unk0x65307c->m_nvidia) {
		m_nvidia = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4acfb0
int cDisplay::CreateVertexBuffers()
{
	m_device->CreateVertexBuffer(
		0x10000,
		m_vbUsage | D3DUSAGE_DYNAMIC,
		D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_SPECULAR | D3DFVF_TEX1,
		D3DPOOL_DEFAULT,
		&m_unk0xc7ef8
	);
	m_device->CreateVertexBuffer(
		m_numVertices * 0x24,
		m_vbUsage | D3DUSAGE_DYNAMIC,
		D3DFVF_XYZ | D3DFVF_NORMAL | D3DFVF_DIFFUSE | D3DFVF_TEX1,
		D3DPOOL_DEFAULT,
		&m_unk0xc7ee0
	);

	if (!IsHardwareTnL()) {
		m_device->CreateVertexBuffer(
			m_numVertices * 0x1c,
			m_vbUsage | D3DUSAGE_DYNAMIC,
			D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1,
			D3DPOOL_DEFAULT,
			&m_unk0xc7ee4
		);
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4ad060
void cDisplay::Shutdown()
{
	int i;

	FUN_004ec2c0(0);

	for (i = 0; i < 5000; i++) {
		if (m_vertexBufferObjects[i].m_entry) {
			m_vertexBufferObjects[i].FUN_004e9540();
		}
	}

	for (i = 0; i < 5000; i++) {
		if (m_indexBuffers[i].m_flags.m_bit0) {
			m_indexBuffers[i].VTable0x00();
		}
	}

	for (i = 0; i < 16; i++) {
		VTable0x0bc(i);
	}

	if (m_device) {
		m_device->Release();
		m_device = NULL;
	}

	if (m_d3d) {
		m_d3d->Release();
		m_d3d = NULL;
	}

	FUN_004e7b40();

	if (m_fullscreen == 1) {
		ShowCursor(TRUE);
	}

	if (g_unk0x65307c) {
		delete g_unk0x65307c;
		g_unk0x65307c = NULL;
	}
}

// FUNCTION: LEGORACERS2 0x4ad130
int cDisplay::MaskToBits(DWORD p_mask)
{
	switch (p_mask) {
	case 0x01:
		return 1;
	case 0x03:
		return 2;
	case 0x07:
		return 3;
	case 0x0f:
		return 4;
	case 0x1f:
		return 5;
	case 0x3f:
		return 6;
	case 0x7f:
		return 7;
	case 0xff:
		return 8;
	default:
		return 0;
	}
}

// Collects the HAL adapters that have the capabilities the renderer needs (at most 10).
// FUNCTION: LEGORACERS2 0x4ad2c0
int cDisplay::EnumAdapters()
{
	int count = m_d3d->GetAdapterCount();
	m_numAdapters = 0;

	for (int i = 0; i < count; i++) {
		D3DCAPS8 caps;
		D3DADAPTER_IDENTIFIER8 id;
		FILL_MEMORY(&caps, 0, 0xd4, fillCaps);
		FILL_MEMORY(&id, 0, 0x42c, fillId);

		g_unk0x653078 = m_d3d->GetDeviceCaps(i, D3DDEVTYPE_HAL, &caps);
		if (g_unk0x653078 == D3D_OK) {
			g_unk0x653078 = m_d3d->GetAdapterIdentifier(i, D3DENUM_NO_WHQL_LEVEL, &id);
			if (g_unk0x653078 == D3D_OK) {
				sAdapterInfo* info = &m_adapters[m_numAdapters];
				if (m_numAdapters < 10 && caps.DeviceType == D3DDEVTYPE_HAL &&
					(caps.DevCaps & D3DDEVCAPS_HWRASTERIZATION) && (caps.DevCaps & D3DDEVCAPS_DRAWPRIMTLVERTEX) &&
					(caps.ShadeCaps & (D3DPSHADECAPS_COLORGOURAUDRGB | D3DPSHADECAPS_ALPHAGOURAUDBLEND)) ==
						(D3DPSHADECAPS_COLORGOURAUDRGB | D3DPSHADECAPS_ALPHAGOURAUDBLEND) &&
					(caps.TextureOpCaps & (D3DTEXOPCAPS_SELECTARG2 | D3DTEXOPCAPS_ADD)) ==
						(D3DTEXOPCAPS_SELECTARG2 | D3DTEXOPCAPS_ADD) &&
					(caps.PrimitiveMiscCaps & (D3DPMISCCAPS_CULLNONE | D3DPMISCCAPS_CULLCW | D3DPMISCCAPS_CULLCCW)) ==
						(D3DPMISCCAPS_CULLNONE | D3DPMISCCAPS_CULLCW | D3DPMISCCAPS_CULLCCW) &&
					(caps.ZCmpCaps & (D3DPCMPCAPS_LESSEQUAL | D3DPCMPCAPS_ALWAYS)) ==
						(D3DPCMPCAPS_LESSEQUAL | D3DPCMPCAPS_ALWAYS) &&
					(caps.AlphaCmpCaps & (D3DPCMPCAPS_LESSEQUAL | D3DPCMPCAPS_ALWAYS)) ==
						(D3DPCMPCAPS_LESSEQUAL | D3DPCMPCAPS_ALWAYS) &&
					(caps.SrcBlendCaps & (D3DPBLENDCAPS_ZERO | D3DPBLENDCAPS_ONE | D3DPBLENDCAPS_SRCALPHA)) ==
						(D3DPBLENDCAPS_ZERO | D3DPBLENDCAPS_ONE | D3DPBLENDCAPS_SRCALPHA) &&
					(caps.DestBlendCaps &
					 (D3DPBLENDCAPS_ZERO | D3DPBLENDCAPS_ONE | D3DPBLENDCAPS_SRCCOLOR | D3DPBLENDCAPS_INVSRCCOLOR |
					  D3DPBLENDCAPS_INVSRCALPHA)) ==
						(D3DPBLENDCAPS_ZERO | D3DPBLENDCAPS_ONE | D3DPBLENDCAPS_SRCCOLOR | D3DPBLENDCAPS_INVSRCCOLOR |
						 D3DPBLENDCAPS_INVSRCALPHA) &&
					(caps.TextureCaps & (D3DPTEXTURECAPS_PERSPECTIVE | D3DPTEXTURECAPS_ALPHA | D3DPTEXTURECAPS_MIPMAP)) ==
						(D3DPTEXTURECAPS_PERSPECTIVE | D3DPTEXTURECAPS_ALPHA | D3DPTEXTURECAPS_MIPMAP) &&
					(caps.TextureAddressCaps & (D3DPTADDRESSCAPS_WRAP | D3DPTADDRESSCAPS_CLAMP)) ==
						(D3DPTADDRESSCAPS_WRAP | D3DPTADDRESSCAPS_CLAMP)) {
					info->m_adapter = i;
					info->m_caps = caps;
					strcpy(info->m_driver, id.Driver);
					strcpy(info->m_description, id.Description);
					m_numAdapters++;
				}
			}
		}
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4ad540
int cDisplay::FormatToBpp(D3DFORMAT p_format)
{
	int bpp = 0;

	switch (p_format) {
	case D3DFMT_R8G8B8:
		return 24;
	case D3DFMT_A8R8G8B8:
	case D3DFMT_X8R8G8B8:
		return 32;
	case D3DFMT_R5G6B5:
	case D3DFMT_X1R5G5B5:
	case D3DFMT_A1R5G5B5:
	case D3DFMT_A4R4G4B4:
	case D3DFMT_R3G3B2:
	case D3DFMT_X4R4G4B4:
		bpp = 16;
	}

	return bpp;
}

// FUNCTION: LEGORACERS2 0x4ad5a0
UINT cDisplay::GetModeCount()
{
	return m_d3d->GetAdapterModeCount(m_curAdapter->m_adapter);
}

// FUNCTION: LEGORACERS2 0x4ad5c0
void cDisplay::GetMode(UINT p_mode, int* p_width, int* p_height, int* p_bpp, int* p_refresh)
{
	D3DDISPLAYMODE mode;
	ZERO_MEMORY(&mode, 0x10, zero);
	m_d3d->EnumAdapterModes(m_curAdapter->m_adapter, p_mode, &mode);
	*p_width = mode.Width;
	*p_height = mode.Height;
	*p_refresh = mode.RefreshRate;
	*p_bpp = FormatToBpp(mode.Format);
}

// Picks the mode of the current adapter with the given depth (and refresh rate, unless it is 0)
// that is closest to, but not larger than, the requested size.
// Changes the full-screen mode (FindMode, then Reset of the device) and redraws. Not decompiled
// yet (1049 bytes; builds a local of the class constructed by 0x40b840).
// STUB: LEGORACERS2 0x4ad640
int cDisplay::SetMode(int p_width, int p_height, int p_bpp, int p_refresh)
{
	return 1;
}

// FUNCTION: LEGORACERS2 0x4ada60
int cDisplay::FindMode(int* p_width, int* p_height, int* p_bpp, int* p_refresh)
{
	int count = m_d3d->GetAdapterModeCount(m_curAdapter->m_adapter);
	int best = 0x7fffffff;
	D3DDISPLAYMODE bestMode;

	for (int i = 0; i < count; i++) {
		D3DDISPLAYMODE mode;
		ZERO_MEMORY(&mode, 0x10, zero);
		m_d3d->EnumAdapterModes(m_curAdapter->m_adapter, i, &mode);

		if (*p_bpp == FormatToBpp(mode.Format) && (int) mode.Width <= *p_width &&
			(int) mode.Height <= *p_height && (*p_refresh == 0 || mode.RefreshRate == *p_refresh)) {
			int diff = (*p_width - mode.Width) + (*p_height - mode.Height);
			if (best > diff) {
				best = diff;
				bestMode = mode;
			}
		}
	}

	if (best == 0x7fffffff) {
		return 0;
	}

	*p_width = bestMode.Width;
	*p_height = bestMode.Height;
	m_bpp = *p_bpp;
	m_mode = bestMode;
	return 1;
}

// Invalidates the state caches and sets the default render states.
// FUNCTION: LEGORACERS2 0x4adba0
void cDisplay::ResetStates()
{
	int i;

	for (i = 0; i < 0xac; i++) {
		m_renderStates[i] = 0x12345678;
	}
	for (i = 0; i < 0x100; i++) {
		((DWORD*) m_stageStates)[i] = 0x12345678;
	}
	for (i = 0; i < 8; i++) {
		m_stageTextures[i] = (IDirect3DBaseTexture8*) 0x12345678;
	}

	m_unk0xc7620 = 0;
	m_unk0xc761c = 0;

	if (m_device) {
		SetRenderState(D3DRS_FILLMODE, m_fillMode);
		SetRenderState(D3DRS_SHADEMODE, D3DSHADE_GOURAUD);
		SetRenderState(D3DRS_ZBIAS, 0);
		SetRenderState(D3DRS_COLORVERTEX, FALSE);
		SetRenderState(D3DRS_AMBIENTMATERIALSOURCE, D3DMCS_MATERIAL);
		SetRenderState(D3DRS_DIFFUSEMATERIALSOURCE, D3DMCS_MATERIAL);
		SetRenderState(D3DRS_SPECULARMATERIALSOURCE, D3DMCS_MATERIAL);
		SetRenderState(D3DRS_EMISSIVEMATERIALSOURCE, D3DMCS_MATERIAL);

		if (m_bpp > 16) {
			SetRenderState(D3DRS_DITHERENABLE, FALSE);
		}
		else {
			SetRenderState(D3DRS_DITHERENABLE, g_unk0x65307c->m_dithering);
		}

		SetRenderState(D3DRS_CULLMODE, m_unk0x80c ? D3DCULL_CW : D3DCULL_CCW);
		SetRenderState(D3DRS_EDGEANTIALIAS, FALSE);
		SetRenderState(D3DRS_SPECULARENABLE, FALSE);
		SetRenderState(D3DRS_LASTPIXEL, FALSE);
		SetRenderState(D3DRS_FOGENABLE, FALSE);
		SetRenderState(D3DRS_FOGCOLOR, 0);
		SetRenderState(D3DRS_FOGTABLEMODE, D3DFOG_LINEAR);
		SetRenderState(D3DRS_FOGSTART, 0);
		SetRenderState(D3DRS_FOGEND, 0);
		SetRenderState(D3DRS_RANGEFOGENABLE, FALSE);
		SetRenderState(D3DRS_FOGVERTEXMODE, D3DFOG_NONE);
		SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
		SetRenderState(D3DRS_ALPHAREF, 0x7f);
		SetRenderState(D3DRS_ALPHAFUNC, D3DCMP_GREATER);
		SetRenderState(D3DRS_STENCILMASK, 0xffffffff);
		SetRenderState(D3DRS_STENCILWRITEMASK, 0xffffffff);
		SetRenderState(D3DRS_CLIPPING, TRUE);
		SetRenderState(D3DRS_LIGHTING, TRUE);
		SetRenderState(D3DRS_TEXTUREFACTOR, 0xffffffff);
		SetRenderState(D3DRS_STENCILENABLE, FALSE);
		SetRenderState(D3DRS_STENCILFAIL, D3DSTENCILOP_KEEP);
		SetRenderState(D3DRS_STENCILZFAIL, D3DSTENCILOP_KEEP);
		SetRenderState(D3DRS_STENCILPASS, D3DSTENCILOP_KEEP);
		SetRenderState(D3DRS_STENCILFUNC, D3DCMP_ALWAYS);
		SetRenderState(D3DRS_STENCILREF, 0);
		SetRenderState(D3DRS_LOCALVIEWER, TRUE);
		SetRenderState(D3DRS_NORMALIZENORMALS, FALSE);
		SetRenderState(D3DRS_VERTEXBLEND, D3DVBF_DISABLE);
		SetRenderState(D3DRS_CLIPPLANEENABLE, 0);
		SetRenderState(D3DRS_AMBIENT, m_unk0x24598);

		if (m_presentParams.MultiSampleType != D3DMULTISAMPLE_NONE) {
			SetRenderState(D3DRS_MULTISAMPLEANTIALIAS, TRUE);
		}

		FUN_004dc590(1);
		VTable0x098(1);
		VTable0x0c8(0);
	}

	ResetTextureStages();
	VTable0x124(0);
}

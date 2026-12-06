#include "display.h"

#include "app.h"
#include "maths.h"
#include "memmanager.h"
#include "memops.h"
#include "platform.h"
#include "renderstate.h"
#include "model.h"
#include "modelinstance.h"
#include "overlay.h"
#include "profile.h" // cUnk0x40b840
#include "stubs.h"
#include "window.h"
#include "secondaryfxmanager.h"

#include <new>
#include <string.h>
#include <windows.h>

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

// LIBRARY: LEGORACERS2 0x51a08f
// __purecall

// The display (renderer) object. Its dynamic initialiser is 0x4ab450 (mov ecx, 0x58b140; jmp 0x4ab9e0).
// GLOBAL: LEGORACERS2 0x58b140
cDisplay g_display;

// GLOBAL: LEGORACERS2 0x549dfc
cUnk0x549dfc* gpRenderer = (cUnk0x549dfc*) &g_display;

// Layout checks.
typedef char cDisplaySizeCheck[sizeof(cDisplay) == 0xc7f2c ? 1 : -1];
typedef char cDisplayMaterialListCheck[offsetof(cDisplay, m_materialList) == 0x25148 ? 1 : -1];
typedef char cDisplayBindingCheck[offsetof(cDisplay, m_unk0xc7f04) == 0xc7f04 ? 1 : -1];
// dst = a * b for 4x4 matrices, in the operation order of 0x4abf00.
static __forceinline void MultiplyMatrices(float* p_dst, const float* p_a, const float* p_b)
{
	for (int r = 0; r < 4; r++) {
		for (int c = 0; c < 4; c++) {
			p_dst[r * 4 + c] = p_b[c] * p_a[r * 4];
			p_dst[r * 4 + c] += p_b[c + 4] * p_a[r * 4 + 1];
			p_dst[r * 4 + c] += (p_a[r * 4 + 2] * p_b[c + 8]);
			p_dst[r * 4 + c] += p_b[c + 12] * p_a[r * 4 + 3];
		}
	}
}

// The one-over-255 factor of 0x4ae5c0, shared with lightdata.cpp.
extern const float g_unk0x53590c;

// The thunk and the 2 pi initialiser at 0x4ab430 are compiler-generated (maths.h). 0x4ab440 /
// 0x4ab450 / 0x4ab460 are the static initialiser and atexit registration of the display instance at
// 0x58b140 (g_display above: constructed by cDisplay::cDisplay; its teardown 0x4ab470 is registered
// with atexit); they and the teardown are compiler-generated and not annotated.

// FUNCTION: LEGORACERS2 0x4ab560
void cIndexBufferBase::VTable0x00()
{
	if (m_type == 1 && m_data) {
		cMemorySystem* manager = cMemorySystem::GetMemorySys();
		manager->Free(m_data);
		m_data = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4ab590
IDirect3DVertexBuffer8* cVertexBuffer::VTable0x24()
{
	return m_entry->m_buffer;
}

// FUNCTION: LEGORACERS2 0x4ab5a0
int cVertexBuffer::VTable0x28()
{
	return m_format;
}

// FUNCTION: LEGORACERS2 0x4ab5b0
int cVertexBuffer::VTable0x30()
{
	return m_numVertices;
}

// FUNCTION: LEGORACERS2 0x4ab5c0
int cVertexBuffer::VTable0x34()
{
	return m_texCount;
}

// FUNCTION: LEGORACERS2 0x4ab5d0
void* cVertexBuffer::VTable0x38(int p_index)
{
	return m_data + m_stride * p_index;
}

// FUNCTION: LEGORACERS2 0x4ab5e0
int cVertexBuffer::VTable0x3c()
{
	return m_positionOffset;
}

// FUNCTION: LEGORACERS2 0x4ab5f0
int cVertexBuffer::VTable0x40()
{
	return m_normalOffset;
}

// FUNCTION: LEGORACERS2 0x4ab600
int cVertexBuffer::VTable0x48()
{
	return m_texCoordOffset;
}

// FUNCTION: LEGORACERS2 0x4ab610
void cVertexBuffer::VTable0x4c(int p_index)
{
	m_cursor = m_data + m_stride * p_index;
}

// FUNCTION: LEGORACERS2 0x4ab630
void cVertexBuffer::VTable0x50()
{
	m_cursor += m_stride;
}

// FUNCTION: LEGORACERS2 0x4ab640
void* cVertexBuffer::VTable0x58()
{
	return m_cursor + m_positionOffset;
}

// FUNCTION: LEGORACERS2 0x4ab650
void* cVertexBuffer::VTable0x54(int p_index)
{
	return m_data + m_stride * p_index + m_positionOffset;
}

// FUNCTION: LEGORACERS2 0x4ab670
void* cVertexBuffer::VTable0x60()
{
	return m_cursor + m_normalOffset;
}

// FUNCTION: LEGORACERS2 0x4ab680
void* cVertexBuffer::VTable0x5c(int p_index)
{
	return m_data + m_stride * p_index + m_normalOffset;
}

// FUNCTION: LEGORACERS2 0x4ab6a0
void* cVertexBuffer::VTable0x68()
{
	return m_cursor + m_diffuseOffset;
}

// FUNCTION: LEGORACERS2 0x4ab6b0
void* cVertexBuffer::VTable0x64(int p_index)
{
	return m_data + m_stride * p_index + m_diffuseOffset;
}

// One texture coordinate pair of a vertex (8 bytes per set).
struct sVertexTexCoord {
	float m_u;
	float m_v;
};

// FUNCTION: LEGORACERS2 0x4ab6d0
void* cVertexBuffer::VTable0x70(int p_set)
{
	// match-only: the vertex data base (this + 8) read through its own pointer gives the original's
	// operand order (cursor + offset first, set * 8 last). An inline sVertexSource accessor does the
	// same without the cast (HEADER LANE item, notes/workers/b301.md).
	sVertexSource* data = (sVertexSource*) ((char*) this + 8);
	return (sVertexTexCoord*) (data->m_cursor + data->m_texCoordOffset) + p_set;
}

// FUNCTION: LEGORACERS2 0x4ab6f0
void* cVertexBuffer::VTable0x6c(int p_index, int p_set)
{
	// match-only: see VTable0x70
	sVertexSource* data = (sVertexSource*) ((char*) this + 8);
	return (sVertexTexCoord*) (data->m_data + data->m_stride * p_index + data->m_texCoordOffset) + p_set;
}

// FUNCTION: LEGORACERS2 0x4ab710
void cVertexBuffer::VTable0x78(const void* p_src)
{
	const int* src = (const int*) p_src;
	int* dst = (int*) (m_cursor + m_positionOffset);
	dst[0] = src[0];
	dst[1] = src[1];
	dst[2] = src[2];
}

// FUNCTION: LEGORACERS2 0x4ab730
void cVertexBuffer::VTable0x74(int p_index, const void* p_src)
{
	const int* src = (const int*) p_src;
	int* dst = (int*) (m_data + m_stride * p_index + m_positionOffset);
	dst[0] = src[0];
	dst[1] = src[1];
	dst[2] = src[2];
}

// FUNCTION: LEGORACERS2 0x4ab760
void cVertexBuffer::VTable0x80(const void* p_src)
{
	const int* src = (const int*) p_src;
	int* dst = (int*) (m_cursor + m_normalOffset);
	dst[0] = src[0];
	dst[1] = src[1];
	dst[2] = src[2];
}

// FUNCTION: LEGORACERS2 0x4ab780
void cVertexBuffer::VTable0x7c(int p_index, const void* p_src)
{
	const int* src = (const int*) p_src;
	int* dst = (int*) (m_data + m_stride * p_index + m_normalOffset);
	dst[0] = src[0];
	dst[1] = src[1];
	dst[2] = src[2];
}

// FUNCTION: LEGORACERS2 0x4ab7b0
void cVertexBuffer::VTable0x88(const void* p_src)
{
	const int* src = (const int*) p_src;
	*(int*) (m_cursor + m_diffuseOffset) = *src;
}

// FUNCTION: LEGORACERS2 0x4ab7d0
void cVertexBuffer::VTable0x84(int p_index, const void* p_src)
{
	const int* src = (const int*) p_src;
	*(int*) (m_data + m_stride * p_index + m_diffuseOffset) = *src;
}

// FUNCTION: LEGORACERS2 0x4ab7f0
void cVertexBuffer::VTable0x90(int p_set, const void* p_src)
{
	// match-only: see VTable0x70
	sVertexSource* data = (sVertexSource*) ((char*) this + 8);
	((sVertexTexCoord*) (data->m_cursor + data->m_texCoordOffset))[p_set] = *(const sVertexTexCoord*) p_src;
}

// FUNCTION: LEGORACERS2 0x4ab820
void cVertexBuffer::VTable0x8c(int p_index, int p_set, const void* p_src)
{
	// match-only: see VTable0x70
	sVertexSource* data = (sVertexSource*) ((char*) this + 8);
	((sVertexTexCoord*) (data->m_data + data->m_stride * p_index + data->m_texCoordOffset))[p_set] =
		*(const sVertexTexCoord*) p_src;
}

// 0x4ab850 returns the dword at +0x18 (shared by cVertexBuffer::VTable0x2c and
// sD3DIndexBuffer::VTable0x18).
// FUNCTION: LEGORACERS2 0x4ab850
int cVertexBuffer::VTable0x2c()
{
	return m_stride;
}

// FUNCTION: LEGORACERS2 0x4ab860
void sD3DIndexBuffer::VTable0x00()
{
	if (m_alloc) {
		m_alloc->FUN_004ea3e0();
		m_alloc = 0;
	}
	FUN_004e9f20();
	m_flags.m_bit0 = 0;
}

// Locks the range [p_start, p_start + p_count) of the Direct3D buffer for writing (a count of 0
// means up to the end), and redirects m_data to the locked memory.
// FUNCTION: LEGORACERS2 0x4ab890
int sD3DIndexBuffer::VTable0x04(int p_start, int p_count, int p_unused)
{
	int count = p_count;

	if (count == 0) {
		count = m_count - p_start;
	}
	m_lockStart = p_start;
	m_lockCount = count;

	// p_count receives the pointer to the locked memory
	if ((m_flagsRaw & 4) == 4) {
		m_saved = m_data;
		if (m_buffer->Lock(p_start, count * 2, (BYTE**) &p_count, 0)) {
			return 0;
		}
		m_data = (char*) p_count - m_lockStart * 2;
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4ab900
void sD3DIndexBuffer::VTable0x08(int p_mode, int p_unused)
{
	if (p_mode == 1) {
		if ((((int) m_unk0x14 - (int) m_data) >> 1) < (m_lockCount + m_lockStart)) {
			m_unk0x14 = (char*) m_data + (m_lockCount + m_lockStart) * 2;
		}
	}

	if ((m_flagsRaw & 4) == 4) {
		m_buffer->Unlock();
		m_data = m_saved;
		return;
	}

	if (p_mode == 1 && m_buffer) {
		if (!m_buffer->Lock(m_lockStart, m_lockCount * 2, (BYTE**) &p_mode, 0)) {
			MemCopy((void*) p_mode, (char*) m_data + m_lockStart * 2, m_lockCount * 2);
			m_buffer->Unlock();
		}
	}
}

// FUNCTION: LEGORACERS2 0x4ab9c0
void sD3DIndexBuffer::VTable0x0c(unsigned int p_flag)
{
	m_flags.m_bit4 = p_flag & 1;
}

// The display's constructor. The abstract base (its three render group caches) and the members are built by
// their own constructors (init list and member types, in declaration order); the body numbers the lights and the
// texture slots and sets the default render modes.
// Sets a light slot's device index. Its call site in the constructor body is one more inline candidate
// site after the member constructors, which is what keeps cUnk0x245e8's second array on the vector constructor
// iterator (nested inline share, notes/vc6_inlining.md; inl2). Probably an inline member of the light slot in the
// original (header lane: sLightSlot::FUN_inline_SetId gives the same bytes).
static inline void FUN_inline_SetLightId(sLightSlot* p_slot, int p_id)
{
	p_slot->m_id = p_id;
}

// FUNCTION: LEGORACERS2 0x4ab9e0
cDisplay::cDisplay()
	: m_d3d(0), m_device(0), m_unk0x7ec(0), m_unk0x80c(0), m_unk0x810(-1), m_textureMem(0), m_vbUsage(0),
	  m_unk0x24570(0), m_unk0x245e4(0), m_unk0xc6268(0), m_fillMode(D3DFILL_SOLID), m_unk0xc6270(1), m_unk0xc6274(0),
	  m_unk0xc6288(0), m_numLights(0), m_unk0xc70a0(0), m_unk0xc761c(0), m_unk0xc7620(0), m_unk0xc7a24(-1),
	  m_unk0xc7a28(0), m_unk0xc7a2c(1.0f), m_unk0xc7ec0(0), m_unk0xc7ec8(0), m_unk0xc7ecc(1), m_unk0xc7ed0(0),
	  m_unk0xc7ed4(0), m_unk0xc7ed8(-1), m_unk0xc7ee0(0), m_unk0xc7ee4(0), m_unk0xc7ee8(0), m_unk0xc7eec(0),
	  m_unk0xc7ef0(0), m_unk0xc7ef4(0), m_unk0xc7ef8(0), m_unk0xc7efc(0)
{
	int i;

	for (i = 0; i < 0x20; i++) {
		FUN_inline_SetLightId(&m_lights[i], i);
	}
	for (i = 0; i < 800; i++) {
		m_unk0x22cdc[i] = i;
	}
	for (i = 0; i < 0x10; i++) {
		m_unk0x4fc[i] = 3;
	}
	m_unk0x4fc[1] = 1;
	m_unk0x4fc[2] = 1;
	m_unk0x4fc[4] = 2;
	m_unk0x4fc[8] = 2;

	if (GetApp()->VTable0x14()) {
		m_unk0xc7ed4 = 1;
		m_unk0xc7ecc = 1;
		m_unk0xc7ed0 = 1;
	}
}

// 0x4abdb0 is cRenderGroupCache's inline constructor (rendergroupcache.h), emitted here.

// The base's slot 0x0ac, inherited by cDisplay; also cDisplay's slot 0x164 (identical, folded by the linker).
// FUNCTION: LEGORACERS2 0x4abdd0 FOLDED
int cDisplayBase::VTable0x0ac(int, int, int)
{
	return 0;
}

// FUNCTION: LEGORACERS2 0x4abde0
cVertexBuffer::cVertexBuffer()
{
	m_entry = 0;
	m_unk0x3c = 0;
	m_flagsRaw &= 0xffffffcc;
}

// FUNCTION: LEGORACERS2 0x4abe30
sD3DIndexBuffer::sD3DIndexBuffer()
{
	m_buffer = 0;
	m_alloc = 0;
	m_flagsRaw &= 0xffffff98;
}

// FUNCTION: LEGORACERS2 0x4abe50
cTexture::cTexture() : cTextureObject(0)
{
	m_d3d.m_bit1 = 0;
	m_d3d.m_bit2 = 0;
	m_d3d.m_cube = 0;
	m_d3dTextures[0] = 0;
	m_d3dTextures[1] = 0;
}

// FUNCTION: LEGORACERS2 0x4abe80
int cTexture::VTable0x18()
{
	return m_mip.m_bit1;
}

// 0x4abe90 (sCounterPair) and 0x4abea0 (sRenderStateNode) are inline constructors emitted here.

// FUNCTION: LEGORACERS2 0x4abeb0
sMaterial::sMaterial()
{
	for (int i = 0; i < 4; i++) {
		sRenderPass* pass = &m_passes[i];

		pass->m_head = 0;
		pass->m_unk0x2c = 1;
		pass->m_maxIndex = 0;
		for (int j = 0; j < 8; j++) {
			pass->m_unk0x00[j] = -1;
		}
	}
	m_numPasses = 0;
}

// FUNCTION: LEGORACERS2 0x4abef0
void* cDisplay::VTable0x040()
{
	return &m_lightDir;
}

// Recomputes the cached matrix products when they are stale: [5] = world * view,
// [6] = [5] * projection, [7] = [6] * [4].
// FUNCTION: LEGORACERS2 0x4abf00
void cDisplay::VTable0x068()
{
	if (m_unk0x788 == 0) {
		MultiplyMatrices(m_matrices[5].m_m, m_matrices[1].m_m, m_matrices[2].m_m);
		MultiplyMatrices(m_matrices[6].m_m, m_matrices[5].m_m, m_matrices[3].m_m);
		MultiplyMatrices(m_matrices[7].m_m, m_matrices[6].m_m, m_matrices[4].m_m);
		m_unk0x788 = 1;
	}
}

// GLOBAL: LEGORACERS2 0x653078
HRESULT g_unk0x653078;

// GLOBAL: LEGORACERS2 0x65307c
sDisplayOptions* gpDisplayChars;

// Out of line: the original's slot 0x78 is 0x406cd0, the extern cDemoManager::StateMenu group (PS2 global),
// not the inline `return 1` (ret 4) group 0x49a640 of app's unit.
// FUNCTION: LEGORACERS2 0x406cd0 FOLDED
int cDisplay::VTable0x078(int p_a)
{
	return 1;
}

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

// Stores a display mode into the options (aspect = height / width).
static inline void FUN_inline_SetOptionsMode(sDisplayOptions* p_options, int p_width, int p_height, int p_bpp, int p_fullscreen)
{
	p_options->m_width = p_width;
	p_options->m_height = p_height;
	p_options->m_bpp = p_bpp;
	p_options->m_fullscreen = p_fullscreen;
	p_options->m_aspect = (float) p_height / p_options->m_width;
}

// match-only: the bits of sTextureSource::m_unk0x0e as cDisplay::Init sets them (one update per field through a
// pointer; the original keeps the and / or chain on the uninitialised word, direct stores fold to one constant).
struct sTextureSourceFlags {
	unsigned short m_unk0 : 8;
	unsigned short m_unk8 : 1;
	unsigned short m_unk9 : 1;
	unsigned short m_unk10 : 1;
};

// The layer header reset (mask, count, flag 7) of a mesh's layers.
static inline void FUN_inline_ResetLayers(sModelMeshLayers* p_layers, unsigned char p_flag)
{
	p_layers->m_mask = 0;
	p_layers->m_count = 0;
	p_layers->m_unk0x07 = p_flag;
}

// Appends one layer (the fields as arguments; the mask bit is the layer id).
static inline void FUN_inline_AddLayer(sModelMeshLayers* p_layers, int p_id, int p_texture, unsigned char p_a, unsigned char p_b)
{
	if (p_layers->m_count < 4) {
		sUnk0x08& layer = p_layers->m_layers[p_layers->m_count++];
		layer.m_unk0x00 = p_id;
		layer.m_unk0x04.m_unk0x00 = (short) p_texture;
		layer.m_unk0x04.m_unk0x02 = p_a;
		layer.m_unk0x04.m_unk0x03 = p_b;
		p_layers->m_mask |= 1 << p_id;
	}
}

// Creates Direct3D and the device. Parses the command-line switches through 0x4b4a60 (switch
// present) / 0x4b4b30 (integer value): "/width", "/height", "/bpp", "/hz", "/device",
// "/wireframe" (m_fillMode = D3DFILL_WIREFRAME), "/windowed", "/options" (cApplication slot 0x90).
// Allocates gpDisplayChars, Direct3DCreate8(D3D_SDK_VERSION), EnumAdapters, picks the first
// adapter with hardware T&L (or "/device"), FindMode, CreateDevice, CheckNVidia, ResetStates, a
// 4x4 white texture, the vertex buffer of 12000 vertices and the two quad index buffers.
// FUNCTION: LEGORACERS2 0x4ac130
int cDisplay::Init()
{
	int width;
	int height;
	int bpp;
	int hz;
	int windowed;
	int i;
	int n;
	int created;
	MEMORYSTATUS status;

	sDisplayMode mode = *GetApp()->GetDisplayMode();
	width = mode.m_width;
	height = mode.m_height;
	bpp = mode.m_bpp;
	hz = 0x3c;
	m_adapter = -1;
	ZERO_MEMORY(&status, 0x20, zeroStatus);
	GlobalMemoryStatus(&status);
	m_totalPhys = status.dwTotalPhys;

	gpDisplayChars = new sDisplayOptions;

	strcpy(g_unk0x67a4a0.m_title, GetApp()->GetName());

	if (FUN_004b4a60("/width")) {
		width = FUN_004b4b30("/width");
	}
	if (FUN_004b4a60("/height")) {
		height = FUN_004b4b30("/height");
	}
	if (FUN_004b4a60("/bpp")) {
		bpp = FUN_004b4b30("/bpp");
	}
	if (FUN_004b4a60("/hz")) {
		hz = FUN_004b4b30("/hz");
	}
	if (FUN_004b4a60("/device")) {
		m_adapter = FUN_004b4b30("/device");
	}
	if (FUN_004b4a60("/wireframe")) {
		m_fillMode = D3DFILL_WIREFRAME;
	}

	if (GetApp()->VTable0x14()) {
		windowed = 1;
	}
	else {
		windowed = FUN_004b4a60("/windowed");
	}

	FUN_inline_SetOptionsMode(gpDisplayChars, width, height, bpp, windowed == 0);
	gpDisplayChars->m_device = m_adapter;

	if (FUN_004b4a60("/options")) {
		GetApp()->RenderingOptions();
	}

	m_vbUsage = gpDisplayChars->m_writeOnlyVBs == 1 ? D3DUSAGE_WRITEONLY : 0;

	FUN_004b46c0(g_unk0x67a4a0.m_wndProc);
	if (windowed == 0) {
		ShowCursor(FALSE);
	}
	FUN_004e7b30();
	FUN_004e7b10();

	m_d3d = Direct3DCreate8(D3D_SDK_VERSION);
	if (m_d3d) {
		if (!EnumAdapters()) {
			return 0;
		}

		n = m_numAdapters;
		if (n < 1) {
			return 0;
		}

		// The first adapter with hardware transform and lighting, unless "/device" names one.
		for (i = 0; i < n; i++) {
			if (m_adapters[i].m_caps.DevCaps & D3DDEVCAPS_HWTRANSFORMANDLIGHT) {
				break;
			}
		}
		if (i == n) {
			i = 0;
		}
		if (m_adapter != -1 && m_adapter < n) {
			i = m_adapter;
		}
		m_adapter = i;
		m_curAdapter = &m_adapters[i];

		if (windowed == 1) {
			D3DDISPLAYMODE displayMode;
			RECT clientRect;

			m_d3d->GetAdapterDisplayMode(0, &displayMode);
			width = displayMode.Width;
			height = displayMode.Height;
			bpp = FormatToBpp(displayMode.Format);
			hz = displayMode.RefreshRate;
			FindMode(&width, &height, &bpp, &hz);

			GetClientRect(g_unk0x67a4a0.m_view, &clientRect);
			m_mode.Width = clientRect.right;
			m_mode.Height = clientRect.bottom;
			if (!GetApp()->VTable0x14()) {
				FUN_inline_SetOptionsMode(gpDisplayChars, clientRect.right, clientRect.bottom, bpp, 0);
			}
			m_curAdapter->m_adapter = 0;
		}
		else {
			if (FindMode(&width, &height, &bpp, &hz) != 1) {
				hz = 0;
				if (FindMode(&width, &height, &bpp, &hz) != 1) {
					bpp = 0x10;
					if (FindMode(&width, &height, &bpp, &hz) != 1) {
						return 0;
					}
				}
			}
		}

		if ((m_curAdapter->m_caps.DevCaps & D3DDEVCAPS_HWTRANSFORMANDLIGHT) && gpDisplayChars->m_hardwareTnL == 1) {
			m_behaviorFlags = D3DCREATE_HARDWARE_VERTEXPROCESSING;
			if (m_curAdapter->m_caps.DevCaps & D3DDEVCAPS_PUREDEVICE) {
				m_behaviorFlags = D3DCREATE_HARDWARE_VERTEXPROCESSING | D3DCREATE_PUREDEVICE;
			}
		}
		else {
			m_behaviorFlags = D3DCREATE_SOFTWARE_VERTEXPROCESSING;
		}
		if (GetApp()->VTable0x14()) {
			m_behaviorFlags |= D3DCREATE_MULTITHREADED;
		}

		ZERO_MEMORY(&m_presentParams, 0x34, zeroPresent);
		m_presentParams.Windowed = windowed;
		m_presentParams.EnableAutoDepthStencil = TRUE;
		m_presentParams.hDeviceWindow = g_unk0x67a4a0.m_view;
		m_presentParams.SwapEffect = D3DSWAPEFFECT_DISCARD;
		m_presentParams.MultiSampleType = D3DMULTISAMPLE_NONE;
		m_presentParams.BackBufferWidth = m_mode.Width;
		m_presentParams.BackBufferHeight = m_mode.Height;
		m_presentParams.BackBufferFormat = m_mode.Format;
		FUN_004aebb0();

		if (windowed == 1) {
			m_fullscreen = 0;
			m_presentParams.BackBufferCount = 1;
			g_unk0x653078 = m_d3d->CreateDevice(m_curAdapter->m_adapter, D3DDEVTYPE_HAL, g_unk0x67a4a0.m_view, m_behaviorFlags,
												&m_presentParams, &m_device);
			if (g_unk0x653078 != 0) {
				return 0;
			}
		}
		else {
			m_fullscreen = 1;

			// Multisampling: the first of 2, 3 and 4 samples the adapter supports.
			if (gpDisplayChars->m_antiAliasing == 1) {
				if (m_d3d->CheckDeviceMultiSampleType(m_curAdapter->m_adapter, D3DDEVTYPE_HAL, m_mode.Format, windowed,
													  D3DMULTISAMPLE_2_SAMPLES) == 0) {
					m_presentParams.MultiSampleType = D3DMULTISAMPLE_2_SAMPLES;
				}
				else if (m_d3d->CheckDeviceMultiSampleType(m_curAdapter->m_adapter, D3DDEVTYPE_HAL, m_mode.Format, windowed,
														   D3DMULTISAMPLE_3_SAMPLES) == 0) {
					m_presentParams.MultiSampleType = D3DMULTISAMPLE_3_SAMPLES;
				}
				else if (m_d3d->CheckDeviceMultiSampleType(m_curAdapter->m_adapter, D3DDEVTYPE_HAL, m_mode.Format, windowed,
														   D3DMULTISAMPLE_4_SAMPLES) == 0) {
					m_presentParams.MultiSampleType = D3DMULTISAMPLE_4_SAMPLES;
				}
			}

			m_presentParams.FullScreen_RefreshRateInHz = m_mode.RefreshRate;
			m_presentParams.FullScreen_PresentationInterval = gpDisplayChars->m_vsync != 0 ? 1 : D3DPRESENT_INTERVAL_IMMEDIATE;
			if (gpDisplayChars->m_tripleBuffer == 1 && gpDisplayChars->m_vsync == 1) {
				m_presentParams.BackBufferCount = 2;
			}
			else {
				m_presentParams.BackBufferCount = 1;
			}

			g_unk0x653078 = m_d3d->CreateDevice(m_curAdapter->m_adapter, D3DDEVTYPE_HAL, g_unk0x67a4a0.m_view, m_behaviorFlags,
												&m_presentParams, &m_device);
			if (g_unk0x653078 != 0) {
				// Fall back to 640x480x16.
				width = 0x280;
				height = 0x1e0;
				bpp = 0x10;
				hz = 0;
				if (FindMode(&width, &height, &bpp, &hz) != 1) {
					return 0;
				}
				m_presentParams.BackBufferWidth = m_mode.Width;
				m_presentParams.BackBufferHeight = m_mode.Height;
				m_presentParams.BackBufferFormat = m_mode.Format;
				g_unk0x653078 = m_d3d->CreateDevice(m_curAdapter->m_adapter, D3DDEVTYPE_HAL, g_unk0x67a4a0.m_view,
													m_behaviorFlags, &m_presentParams, &m_device);
				if (g_unk0x653078 != 0) {
					return 0;
				}
			}

			FUN_inline_SetOptionsMode(gpDisplayChars, m_mode.Width, m_mode.Height, bpp, windowed == 0);
		}

		m_textureMem = m_device->GetAvailableTextureMem();

		ZERO_MEMORY(m_unk0x73c, 0x40, zeroMatrix);
		m_unk0x73c[0] = 1.0f;
		m_unk0x73c[5] = 1.0f;
		m_unk0x73c[10] = 1.0f;
		m_unk0x73c[15] = 1.0f;

		CheckNVidia();

		if (!FUN_004d8840()) {
			return 0;
		}

		{
			sRect rect = { 0, 0, (int) m_mode.Width, (int) m_mode.Height };
			m_unk0x24520 = VTable0x0b0(rect);
		}
		if (m_unk0x24520 == -1) {
			return 0;
		}
		VTable0x0b8(m_unk0x24520);
		ResetStates();

		sColour4 black;
		black.m_r = black.m_g = black.m_b = black.m_a = (unsigned char) FUN_inline_FloatToInt(0.0f);
		VTable0x01c(black);
		m_materialList.FUN_004e1960();
		ResetStates();

		m_device->LightEnable(0x1f, TRUE);
		m_device->LightEnable(0x1f, FALSE);

		for (i = 4; i != 0; i--) {
			VTable0x020(7);
			VTable0x024();
		}

		// A 4x4 white texture (the texture of the empty name).
		int pixels[16];
		sTextureSource source;

		source.m_palette = 0;
		source.m_data = 0;
		source.m_width = 0;
		source.m_height = 0;
		source.m_bpp = 0;
		source.m_levels = 1;
		// original: the high byte of the flags word is read from uninitialised stack (kept)
		// match-only: 32-bit load + and 0xff00 followed by 16-bit bitfield updates matches the original's mixed width
		unsigned short f = (unsigned short) (*(unsigned int*) &source.m_unk0x0e & 0xff00);
		f |= 0x0100;
		source.m_unk0x0e = f;
		sTextureSourceFlags* flags = (sTextureSourceFlags*) &source.m_unk0x0e;
		flags->m_unk9 = 0;
		flags->m_unk10 = 1;
		source.m_kind = -1;
		m_unk0x22cd8 = ((cRenderer*) this)->LoadTexture(g_unk0x553888, 0, -1, 0, 1);
		VTable0x0d4(1, m_unk0x22cd8, 4, 4, 1, &created, 0);
		source.m_unk0x0e &= 0xfe00;
		source.m_kind = 1;
		source.m_width = 4;
		source.m_height = 4;
		source.m_bpp = 0x20;
		source.m_data = pixels;
		FILL_MEMORY(pixels, -1, 0x40, fillPixels);
		GetTexture(m_unk0x22cd8)->FUN_004da540((int) &source);

		m_unk0xc7eec = (int) FUN_004e94b0(1, 12000, 0, 1);
		((cVertexBuffer*) m_unk0xc7eec)->FUN_004e9d80(1);

		m_unk0xc7ef0 = FUN_004e9e10(0, 18000);
		if (m_unk0xc7ef0->VTable0x04(0, 18000, 1) == 1) {
			short* index = (short*) m_unk0xc7ef0->m_data;
			for (i = 0; i < 3000; i++) {
				*index++ = (short) ((i << 2) + 0);
				*index++ = (short) ((i << 2) + 1);
				*index++ = (short) ((i << 2) + 2);
				*index++ = (short) ((i << 2) + 1);
				*index++ = (short) ((i << 2) + 3);
				*index++ = (short) ((i << 2) + 2);
			}
			m_unk0xc7ef0->VTable0x08(1, 1);
		}

		m_unk0xc7efc = FUN_004e9e10(0, 0xc00);
		if (m_unk0xc7efc->VTable0x04(0, 0xc00, 1) == 1) {
			short* index = (short*) m_unk0xc7efc->m_data;
			for (i = 0; i < 0x200; i++) {
				*index++ = (short) ((i << 2) + 0);
				*index++ = (short) ((i << 2) + 1);
				*index++ = (short) ((i << 2) + 2);
				*index++ = (short) ((i << 2) + 1);
				*index++ = (short) ((i << 2) + 3);
				*index++ = (short) ((i << 2) + 2);
			}
			m_unk0xc7efc->VTable0x08(1, 1);
		}

		FUN_004ec2c0(1);

		FUN_inline_ResetLayers((sModelMeshLayers*) &m_unk0xc7f04, 2);
		FUN_inline_AddLayer((sModelMeshLayers*) &m_unk0xc7f04, 0, -1, 0, 0);
		FUN_inline_AddLayer((sModelMeshLayers*) &m_unk0xc7f04, 4, -1, 1, 0);

		cRenderGroup mesh;
		FUN_inline_ResetLayers(&mesh.m_layers, 1);
		FUN_inline_AddLayer(&mesh.m_layers, 0, 0, 0, 0);
		FUN_004e24f0((sMaterialDesc*) &mesh);

		if (m_unk0xc7ed4 == 1) {
			CreateVertexBuffers();
		}
		return 1;
	}
	return 0;
}

// Flags NVIDIA chips up to the GeForce3 by PCI device id; write-only vertex buffers are then
// turned off. The "NVidia" option can veto the flag.
// FUNCTION: LEGORACERS2 0x4acd00
void cDisplay::CheckNVidia()
{
	// match-only: the original frame holds three identifiers (0xc84 bytes) and fills the middle one (AGG-FRAME)
	D3DADAPTER_IDENTIFIER8 ids[3];

	m_nvidia = 0;
	// match-only VOLATILE-LOAD-CMP: the original reads VendorId into a register before the compare (LOAD-THEN-CMP)
	if (m_d3d->GetAdapterIdentifier(m_adapter, D3DENUM_NO_WHQL_LEVEL, &ids[1]) == D3D_OK && *(volatile DWORD*) &ids[1].VendorId == 0x10de) {
		switch (ids[1].DeviceId) {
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

	if (!gpDisplayChars->m_nvidia) {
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

	if (gpDisplayChars) {
		delete gpDisplayChars;
		gpDisplayChars = NULL;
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

// The sprite description of the loading texture in SetMode: sOverlaySpriteDesc's layout, but the
// texture handle is built by the out-of-line constructor 0x40b840 (the original calls it for this
// local, as for the clip copy in displayrender.cpp's VTable0x0f4).
// SIZE 0x54
struct sSetModeSpriteDesc {
	sSetModeSpriteDesc() : m_color(0xffffffff)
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

// The texture block copied into it (texture handle + two uv corners, 5 dwords).
struct sSetModeTexEntry {
	int m_texture; // 0x00
	sVec2 m_uv[2]; // 0x04
};

// Changes the full-screen mode: finds the closest mode (retrying with any refresh rate), resets the
// device to it and redraws the loading texture on four buffers. Only does anything when the
// options say full screen. Returns 0 when the display asks to quit afterwards (0x7ec == 8).
// FUNCTION: LEGORACERS2 0x4ad640
int cDisplay::SetMode(int p_width, int p_height, int p_bpp, int p_refresh)
{
	if (gpDisplayChars->m_fullscreen == 1) {
		while (p_refresh != -1) {
			if (FindMode(&p_width, &p_height, &p_bpp, &p_refresh) != 1) {
				if (p_refresh == 0) {
					p_refresh = -1;
				}
				else if (p_refresh > 0) {
					p_refresh = 0;
				}
				continue;
			}

			m_presentParams.BackBufferWidth = m_mode.Width;
			m_presentParams.BackBufferHeight = m_mode.Height;
			m_presentParams.BackBufferFormat = m_mode.Format;
			FUN_004aebb0();

			FUN_inline_SetOptionsMode(gpDisplayChars, m_mode.Width, m_mode.Height, m_bpp, gpDisplayChars->m_fullscreen);

			sRect rect = { 0, 0, (int) m_mode.Width, (int) m_mode.Height };
			VTable0x0b4(m_unk0x24520, rect);
			break;
		}

		FUN_004db9c0();
		while (1) {
			if (m_device->TestCooperativeLevel() == D3DERR_DEVICELOST) {
				return 1;
			}
			m_device->Reset(&m_presentParams);
			m_device->TestCooperativeLevel();
			ResetStates();

			sSetModeSpriteDesc desc;
			sModelMeshLayers state;
			sSetModeTexEntry texture;
			int tex = m_unk0x810;
			texture.m_texture = tex;
			sVec2 uv0(0.0f, 1.0f);
			sVec2 uv1(1.0f, 0.0f);
			texture.m_uv[0] = uv0;
			texture.m_uv[1] = uv1;
			*(sSetModeTexEntry*) &desc.m_texture = texture;
			desc.m_rect[0] = sVec2(0.375f, 0.47f);
			desc.m_rect[1] = sVec2(0.625f, 0.53f);
			FUN_inline_ResetLayers(&state, 1);
			FUN_inline_AddLayer(&state, 0, tex, 0, 0);

			if (m_unk0x810 != -1 && (m_textures[m_unk0x810].m_unk0x06 & 1)) {
				FUN_004d9160(&m_textures[m_unk0x810]);
				m_textures[m_unk0x810].FUN_004da020();
			}

			for (int k = 0; k < 4; k++) {
				VTable0x020(7);
				if (m_unk0x810 != -1) {
					VTable0x124(9);
					VTable0x0f4((sOverlaySpriteDesc*) &desc, (sTexSet*) &state);
					VTable0x124(10);
				}
				VTable0x024();
			}

			if (m_unk0x810 != -1 && (m_textures[m_unk0x810].m_unk0x06 & 1)) {
				cTexture* texture = &m_textures[m_unk0x810];
				IDirect3DBaseTexture8* d3dTexture = texture->m_d3dTextures[1];
				if (d3dTexture) {
					if (texture->m_d3d.m_cube == 1) {
						((IDirect3DCubeTexture8*) d3dTexture)->Release();
					}
					else {
						((IDirect3DTexture8*) d3dTexture)->Release();
					}
					texture->m_d3dTextures[1] = 0;
				}
			}

			FUN_004bf6e0();
			CreateVertexBuffers();
			if (FUN_004dc000() == 1) {
				break;
			}
			FUN_004db9c0();
			if (VTable0x18c() == 0) {
				break;
			}
		}

		ResetStates();
		if (GetUnk0x7ec() == 8) {
			return 0;
		}
	}
	return 1;
}

// Picks the mode of the current adapter with the given depth (and refresh rate, unless it is 0)
// that is closest to, but not larger than, the requested size.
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
			SetRenderState(D3DRS_DITHERENABLE, gpDisplayChars->m_dithering);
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

// FUNCTION: LEGORACERS2 0x4ae010
void cDisplay::ResetTextureStages()
{
	if (m_device) {
		for (int i = 0; i < 8; i++) {
			m_device->SetTexture(i, NULL);
			m_stageTextures[i] = (IDirect3DBaseTexture8*) 0x12345678;

			SetTextureStageState(i, D3DTSS_COLOROP, D3DTOP_DISABLE);
			SetTextureStageState(i, D3DTSS_COLORARG1, D3DTA_TEXTURE);
			SetTextureStageState(i, D3DTSS_COLORARG2, D3DTA_CURRENT);
			SetTextureStageState(i, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
			SetTextureStageState(i, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
			SetTextureStageState(i, D3DTSS_ALPHAARG2, D3DTA_CURRENT);
			SetTextureStageState(i, D3DTSS_TEXCOORDINDEX, 0);
			SetTextureStageState(i, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
			SetTextureStageState(i, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
			SetTextureStageState(i, D3DTSS_ADDRESSW, D3DTADDRESS_CLAMP);
			SetTextureStageState(i, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
			SetTextureStageState(i, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
			SetTextureStageState(i, D3DTSS_MIPFILTER, D3DTEXF_LINEAR);
			SetTextureStageState(i, D3DTSS_MIPMAPLODBIAS, 0);
			SetTextureStageState(i, D3DTSS_MAXMIPLEVEL, 0);
			SetTextureStageState(i, D3DTSS_BORDERCOLOR, 0);
			SetTextureStageState(i, D3DTSS_TEXTURETRANSFORMFLAGS, 0);
		}
		SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
		SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
	}
}

// FUNCTION: LEGORACERS2 0x4ae360
int cDisplay::VTable0x0b0(sRect p_rect)
{
	int i;

	for (i = 0; i < 16; i++) {
		if (!m_unk0x24360[i].m_used) {
			break;
		}
	}
	if (i == 16) {
		return -1;
	}

	m_unk0x24360[i].m_used = 1;
	VTable0x0b4(i, p_rect);
	return i;
}

// FUNCTION: LEGORACERS2 0x4ae3d0
void cDisplay::VTable0x0b4(int p_index, sRect p_rect)
{
	sViewportSlot* slot = &m_unk0x24360[p_index];

	memset(&slot->m_viewport, 0, sizeof(slot->m_viewport));
	slot->m_viewport.X = p_rect.m_left;
	slot->m_viewport.Y = p_rect.m_top;
	slot->m_viewport.Width = p_rect.m_right;
	slot->m_viewport.Height = p_rect.m_bottom;
	slot->m_viewport.MinZ = 0.0f;
	slot->m_viewport.MaxZ = 1.0f;
}

// Makes a viewport slot the current viewport.
// FUNCTION: LEGORACERS2 0x4ae430
void cDisplay::VTable0x0b8(int p_index)
{
	sViewportSlot* slot = &m_unk0x24360[p_index];

	g_unk0x653078 = m_device->SetViewport(&slot->m_viewport);
	m_unk0x24524 = p_index;
	FUN_004ae480((int*) &slot->m_viewport);
}

// Caches the viewport rectangle (x, y, x + width, y + height, width, height, half sizes) and
// rebuilds the matrix at m_matrices[4], which maps clip space to the viewport.
// FUNCTION: LEGORACERS2 0x4ae480
void cDisplay::FUN_004ae480(int* p_viewport)
{
	m_unk0x78c[0] = (float) p_viewport[0];
	m_unk0x78c[1] = (float) p_viewport[1];
	m_unk0x78c[4] = (float) p_viewport[2];
	m_unk0x78c[5] = (float) p_viewport[3];
	struct sPair {
		int a, b;
	};
	*(sPair*) &m_unk0x78c[6] = *(sPair*) &m_unk0x78c[4];
	m_unk0x78c[6] *= 0.5f;
	m_unk0x78c[7] *= 0.5f;
	m_unk0x78c[2] = m_unk0x78c[4] + m_unk0x78c[0];
	m_unk0x78c[3] = m_unk0x78c[5] + m_unk0x78c[1];

	FILL_MEMORY(m_matrices[4].m_m, 0, 0x40, fillMatrix);
	m_matrices[4].m_m[5] = -m_unk0x78c[7];
	*(int*) &m_matrices[4].m_m[10] = 0x3f800000;
	*(int*) &m_matrices[4].m_m[15] = 0x3f800000;
	*(int*) &m_matrices[4].m_m[0] = *(int*) &m_unk0x78c[6];
	float vx = m_unk0x78c[0];
	m_matrices[4].m_m[12] = vx + m_unk0x78c[6];
	float vy = m_unk0x78c[1];
	m_matrices[4].m_m[13] = vy + m_unk0x78c[7];
}

// FUNCTION: LEGORACERS2 0x4ae5a0
void cDisplay::VTable0x0bc(int p_index)
{
	m_unk0x24360[p_index].m_used = 0;
}

// Sets the material (and ambient colour) from a packed colour: diffuse / ambient / specular /
// emissive colours of m_unk0x245a0 (a D3DMATERIAL8 with alpha 1).
// FUNCTION: LEGORACERS2 0x4ae5c0
void cDisplay::VTable0x01c(sColour4 p_colour)
{
	D3DMATERIAL8* material = (D3DMATERIAL8*) ((char*) this + 0x245a0);
	float* f = (float*) material;
	int i;

	for (i = 0; i < 0x11; i++) {
		f[i] = 0.0f;
	}

	material->Ambient.r = material->Diffuse.r = material->Specular.r = (float) p_colour.m_r * g_unk0x53590c;
	material->Specular.a = 1.0f;
	material->Diffuse.a = 1.0f;
	material->Ambient.a = 1.0f;
	material->Emissive.r = 1.0f;
	material->Emissive.g = 1.0f;
	material->Emissive.b = 1.0f;
	material->Emissive.a = 1.0f;
	material->Power = 5.0f;
	material->Ambient.g = material->Diffuse.g = material->Specular.g = (float) p_colour.m_g * g_unk0x53590c;
	material->Ambient.b = material->Diffuse.b = material->Specular.b = (float) p_colour.m_b * g_unk0x53590c;
}

// Fills the channel description of a texture format: the shifts and widths of the red, green, blue
// and alpha channels (as the number of bits lost against 8), their masks and the pixel size.
// Formats that are not listed keep the previous values.
// FUNCTION: LEGORACERS2 0x4ae660
void cTextureEntrySub::FUN_004ae660(int p_format)
{
	unsigned int rMask;
	unsigned int gMask;
	unsigned int bMask;
	unsigned int mask;

	switch (p_format) {
	case 0x14:
		m_rMask = 0xff0000;
		m_gMask = 0xff00;
		m_bMask = 0xff;
		m_aMask = 0;
		m_bpp = 0x18;
		break;
	case 0x15:
		m_rMask = 0xff0000;
		m_gMask = 0xff00;
		m_bMask = 0xff;
		m_aMask = 0xff000000;
		m_bpp = 0x20;
		break;
	case 0x16:
		m_rMask = 0xff0000;
		m_gMask = 0xff00;
		m_bMask = 0xff;
		m_aMask = 0;
		m_bpp = 0x20;
		break;
	case 0x17:
		m_rMask = 0xf800;
		m_gMask = 0x7e0;
		m_bMask = 0x1f;
		m_aMask = 0;
		m_bpp = 0x10;
		break;
	case 0x18:
		m_rMask = 0x7c00;
		m_gMask = 0x3e0;
		m_bMask = 0x1f;
		m_aMask = 0;
		m_bpp = 0x10;
		break;
	case 0x19:
		m_rMask = 0x7c00;
		m_gMask = 0x3e0;
		m_bMask = 0x1f;
		m_aMask = 0x8000;
		m_bpp = 0x10;
		break;
	case 0x1a:
		m_rMask = 0xf00;
		m_gMask = 0xf0;
		m_bMask = 0xf;
		m_aMask = 0xf000;
		m_bpp = 0x10;
		break;
	case 0x1b:
		m_rMask = 0xe0;
		m_gMask = 0x1c;
		m_bMask = 3;
		m_aMask = 0;
		m_bpp = 8;
		break;
	case 0x1c:
		m_rMask = 0;
		m_gMask = 0;
		m_bMask = 0;
		m_aMask = 0xff;
		m_bpp = 8;
		break;
	case 0x1d:
		m_rMask = 0xe0;
		m_gMask = 0x1c;
		m_bMask = 3;
		m_aMask = 0xff00;
		m_bpp = 0x10;
		break;
	case 0x1e:
		m_rMask = 0xf00;
		m_gMask = 0xf0;
		m_bMask = 0xf;
		m_aMask = 0;
		m_bpp = 0x10;
		break;
	// Formats without channel masks: palettised, depth, bump-map and FOURCC formats.
	case 0:
	case 0x28:
		m_aMask = 0;
		m_bMask = 0;
		m_gMask = 0;
		m_rMask = 0;
		m_bpp = 0;
		break;
	case 0x29:
	case 0x32:
	case 0x33:
	case 0x34:
	case 0x3c:
	case 0x3d:
	case 0x3e:
	case 0x3f:
	case 0x40:
	case 0x41:
	case 0x46:
	case 0x47:
	case 0x49:
	case 0x4b:
	case 0x4d:
	case 0x4f:
	case 0x50:
	case 100:
	case 0x65:
	case 0x66:
	case 0x31545844: // DXT1
	case 0x32545844: // DXT2
	case 0x33545844: // DXT3
	case 0x34545844: // DXT4
	case 0x35545844: // DXT5
	case 0x32595559: // YUY2
	case 0x59565955: // UYVY
		m_aMask = 0;
		m_bMask = 0;
		m_gMask = 0;
		m_rMask = 0;
		m_bpp = 0;
		break;
	}

	rMask = m_rMask;
	gMask = m_gMask;
	bMask = m_bMask;
	mask = m_rMask;
	m_aShift = 0;
	m_bShift = 0;
	m_gShift = 0;
	m_rShift = 0;

	if (mask != 0 && gMask != 0 && bMask != 0) {
		for (; (mask & 1) == 0; mask = (int) mask >> 1) {
			m_rShift++;
		}
		for (; (gMask & 1) == 0; gMask = (int) gMask >> 1) {
			m_gShift++;
		}
		for (; (bMask & 1) == 0; bMask = (int) bMask >> 1) {
			m_bShift++;
		}
	}

	mask = m_aMask;
	if (mask != 0) {
		for (; (mask & 1) == 0; mask = (int) mask >> 1) {
			m_aShift++;
		}
	}

	m_rBits = FUN_004ae9d0(rMask >> m_rShift);
	m_gBits = FUN_004ae9d0(m_gMask >> m_gShift);
	m_bBits = FUN_004ae9d0(m_bMask >> m_bShift);
	m_aBits = FUN_004ae9d0(m_aMask >> m_aShift);
	m_bytes = m_bpp >> 3;
}

// The number of bits a channel of the given maximum value lacks to fill 8 bits.
// FUNCTION: LEGORACERS2 0x4ae9d0
unsigned int FUN_004ae9d0(unsigned int p_max)
{
	switch (p_max) {
	case 0x7f:
		return 1;
	case 0x3f:
		return 2;
	case 0x1f:
		return 3;
	case 0xf:
		return 4;
	case 7:
		return 5;
	case 3:
		return 6;
	case 1:
		return 7;
	default:
		return 0;
	}
}

// FUNCTION: LEGORACERS2 0x4aeac0
int cDisplay::FUN_004aeac0(int p_rect, IDirect3DSurface8* p_surface, D3DLOCKED_RECT* p_out)
{
	if (p_surface) {
		return p_surface->LockRect(p_out, (const RECT*) p_rect, 0) == 0;
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x4aeaf0
int cDisplay::FUN_004aeaf0(IDirect3DSurface8* p_surface)
{
	return p_surface->UnlockRect() == 0;
}

// FUNCTION: LEGORACERS2 0x4aeb10
int cDisplay::FUN_004aeb10(D3DSURFACE_DESC* p_desc, IDirect3DSurface8* p_surface)
{
	g_unk0x653078 = p_surface->GetDesc(p_desc);
	return 1;
}

// Whether the current adapter supports cube textures.
// FUNCTION: LEGORACERS2 0x4aeb30
int cDisplay::VTable0x0e8()
{
	return (m_curAdapter->m_caps.TextureCaps >> 11) & 1;
}

// FUNCTION: LEGORACERS2 0x4aeb50
unsigned int cDisplay::VTable0x110(unsigned char p_flags)
{
	unsigned int result = 0;
	if (p_flags & 8) {
		if (FUN_004e6380() == 1) {
			result = 0x10;
		}
	}
	return result;
}

// FUNCTION: LEGORACERS2 0x4aeb70
int cDisplay::VTable0x190()
{
	if (IsHardwareTnL() && GetUnk0x24570() == 1 && m_unk0x4d0 > 9 && m_unk0x4d4 > 8) {
		return 1;
	}
	return 0;
}

// Picks the first depth / stencil format of the table for the current colour depth that the
// adapter supports.
// FUNCTION: LEGORACERS2 0x4aebb0
int cDisplay::FUN_004aebb0()
{
	const int* formats = g_unk0x549e1c.m_formats;
	int count = g_unk0x549e1c.m_count;
	int i;

	if (m_bpp <= 16) {
		formats = g_unk0x549e00.m_formats;
		count = g_unk0x549e00.m_count;
	}

	m_unk0x24574 = 0;
	m_unk0x24570 = 0;
	for (i = 0; i < count; i++) {
		if (m_d3d->CheckDeviceFormat(m_curAdapter->m_adapter, D3DDEVTYPE_HAL, m_mode.Format, D3DUSAGE_DEPTHSTENCIL,
									 D3DRTYPE_SURFACE, (D3DFORMAT) formats[i]) == D3D_OK) {
			if (formats[i] == D3DFMT_D24S8) {
				m_unk0x24570 = 1;
			}
			m_presentParams.AutoDepthStencilFormat = (D3DFORMAT) formats[i];
			return 1;
		}
	}
	return 0;
}

// Texture memory in megabytes.
// FUNCTION: LEGORACERS2 0x4aec60
int cDisplay::VTable0x194()
{
	return (int) m_textureMem >> 20;
}

// FUNCTION: LEGORACERS2 0x4aec70
int cDisplay::FUN_004aec70()
{
	sAdapterInfo* adapter = m_curAdapter;

	if (!(adapter->m_caps.DevCaps & 0x4000) && adapter->m_caps.MaxTextureBlendStages >= 2 &&
		adapter->m_caps.MaxSimultaneousTextures >= 2) {
		return 1;
	}
	return 0;
}

// GLOBAL: LEGORACERS2 0x549e00
sDepthFormats g_unk0x549e00 = { { 0x50, 0x49, 0x4b, 0x4f, 0x47, 0x4d }, 6 };

// GLOBAL: LEGORACERS2 0x549e1c
sDepthFormats g_unk0x549e1c = { { 0x4b, 0x4f, 0x47, 0x4d, 0x50, 0x49 }, 6 };

// The destructors of the display's member arrays. They are only run by the compiler's teardown of
// g_display (0x4ab470: index buffers, vertex buffers, vertex buffer objects, then m_unk0x245e8, the
// reverse of the declaration order), which expands them inline over each array.
inline sD3DIndexBuffer::~sD3DIndexBuffer()
{
	if (m_alloc) {
		m_alloc->FUN_004ea3e0();
		m_alloc = 0;
	}
	FUN_004e9f20();
	m_flags.m_bit0 = 0;
}

inline cIndexBufferBase::~cIndexBufferBase()
{
	if (m_type == 1 && m_data) {
		cMemorySystem* manager = cMemorySystem::GetMemorySys();
		manager->Free(m_data);
		m_data = 0;
	}
}

inline sD3DVertexBuffer::~sD3DVertexBuffer()
{
	FUN_004ea2f0();
}

inline cVertexBuffer::~cVertexBuffer()
{
	FUN_004e9540();
}

inline sVertexBufferData::~sVertexBufferData()
{
	if (m_owned && m_data) {
		cMemorySystem* manager = cMemorySystem::GetMemorySys();
		manager->Free(m_data);
	}
}

// The destructor of m_unk0x245e8: empty, the linker shares it with the other empty functions (0x479030).
// FUNCTION: LEGORACERS2 0x479030 FOLDED
cUnk0x245e8::~cUnk0x245e8()
{
}

// Out of line and not annotated: the original's copy is folded into the shared function named in the comment
// (an inline body folds into a different shared group in our link).
// Slot 0x164: 0x4abdd0 (cDisplayBase::VTable0x0ac above).
// FUNCTION: LEGORACERS2 0x4abdd0 FOLDED
int cDisplay::VTable0x164(int, int, int)
{
	return 0;
}

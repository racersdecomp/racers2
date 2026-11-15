// Unit 0x4994e0 - 0x49a370: the game's own DirectShow video renderer (a class derived from the SDK's
// CBaseVideoRenderer, which is in the strmbase code at 0x49b000 and later: its constructor is
// 0x49d070, its destructor 0x49d130, and the 49 slots of its primary vtable at 0x53489c, with the
// IBaseFilter / IAMovieSetup / IQualProp / IQualityControl subobject vtables at 0x534860 /
// 0x53484c / 0x534828 / 0x534814, are the SDK's, with the game's overrides at 0x499500 ... 0x499d30).
// 0x4994e0 / 0x4994f0 are the compiler-generated initialiser of this unit's g_twoPi (not annotated).
// 0x4999c0 / 0x4999d0 are the SDK's DECLARE_IUNKNOWN AddRef / Release for the IBaseFilter subobject
// (return GetOwner()->AddRef() / Release(), this adjusted by 8: m_pUnknown); 0x49a300 .. 0x49a360
// are the compiler's adjustor thunks (sub [esp+4], N; jmp) into them and into 0x49d220.
//
// Not decompiled (STUBs in spirit; no annotation because no body exists): the constructor 0x499920,
// the destructor 0x499a00, the deleting destructor 0x4999e0 and the overrides 0x499500 (1046
// bytes), 0x499ac0 (619), 0x499d30 (1200), 0x49a1e0 and 0x49a210. Matching them needs the derived
// class and with it the whole CBaseVideoRenderer vtable (about 50 strmbase functions) defined,
// which nobody has done yet. Layout of the derived class as far as seen: members start at 0x148
// (CBaseVideoRenderer is 0x148 in this SDK); IUnknown* m_a[8] at 0x154 and m_b[8] at 0x174 (the
// destructor releases m_b[i] then m_a[i] for i = count - 1 down to 0); int m_count at 0x194; four
// records of 0x20 bytes from 0x1b8 (an int, then eight zeroed bytes at +8); sizes at 0x1a8 / 0x1ac /
// 0x24c. The constructor is CBaseVideoRenderer(CLSID at 0x549770, NULL, pUnk, phr) followed by
// these member initialisations, then `*phr = 0`.
#include <streams.h>

#include <d3d8.h>

// GUIDs from strmiids.lib referenced by this unit:
// GLOBAL: LEGORACERS2 0x534c88
// FORMAT_VideoInfo

// GLOBAL: LEGORACERS2 0x534cf8
// MEDIATYPE_Video

// GLOBAL: LEGORACERS2 0x534ce8
// MEDIASUBTYPE_RGB24

// A virtual of the derived class (CheckMediaType-like: 0 = RGB24 video, 1 = refuse); `this` is unused,
// so it is written as a __stdcall function here.
// FUNCTION: LEGORACERS2 0x499a70
int __stdcall FUN_00499a70(const AM_MEDIA_TYPE* p_type)
{
	int result = 1;

	if (p_type->formattype == FORMAT_VideoInfo) {
		if (p_type->majortype == MEDIATYPE_Video) {
			if (p_type->subtype == MEDIASUBTYPE_RGB24) {
				result = 0;
			}
		}
	}
	return result;
}

// Polls the filter graph's event queue: true unless the event is EC_COMPLETE (the code is stored in
// the parameter's own slot, see idioms: spilled locals in parameter slots). The caller has not been
// identified.
// FUNCTION: LEGORACERS2 0x49a1e0
int __stdcall FUN_0049a1e0(IMediaEvent* p_events)
{
	LONG_PTR param2;
	LONG_PTR param1;

	p_events->GetEvent((long*) &p_events, &param1, &param2, 0);
	long code = (long) p_events;
	return 1 != code;
}

// Hand-written fill (see display.cpp): the original has the sequence with the destination in a
// spilled local, which a macro reproduces.
#define ZERO_MEMORY(p_dst, p_size, p_label)                                                       \
	{                                                                                              \
		__asm mov edx, p_size __asm mov eax, 0 __asm mov ecx, edx __asm mov edi, p_dst             \
		__asm shr ecx, 2 __asm jecxz p_label##_bytes __asm rep stosd __asm p_label##_bytes:        \
		__asm mov ecx, edx __asm and ecx, 3 __asm je p_label##_done __asm rep stosb                \
		__asm p_label##_done:                                                                      \
	}

// The Direct3D device (0x58b8f0).
extern IDirect3DDevice8* g_unk0x58b8f0;

// The part of the derived renderer that 0x49a210 touches (a view: the real class derives from
// CBaseVideoRenderer).
class cMovieRendererView {
public:
	void FUN_0049a210(); // clears every video texture to black and uploads it

	char m_unk0x00[0x154];
	IDirect3DTexture8* m_sysTextures[8]; // 0x154 locked and cleared
	IDirect3DTexture8* m_textures[8];    // 0x174 the textures they are uploaded to
	int m_numTextures;                   // 0x194
	char m_unk0x198[0x10];
	int m_unk0x1a8;                      // 0x1a8 bytes per pixel
	int m_rows;                          // 0x1ac
	char m_unk0x1b0[0x24c - 0x1b0];
	int m_width;                         // 0x24c
};

// FUNCTION: LEGORACERS2 0x49a210
void cMovieRendererView::FUN_0049a210()
{
	IDirect3DTexture8** tex = m_sysTextures;
	int index;
	int rowBytes;
	int row;
	char* dst;
	D3DLOCKED_RECT locked;

	if (m_sysTextures[0] != 0) {
		index = 0;
		rowBytes = m_width * m_unk0x1a8;
		if (m_numTextures > 0) {
			do {
				if ((*tex)->LockRect(0, &locked, 0, 0) != 0) {
					return;
				}
				row = 0;
				dst = (char*) locked.pBits;
				if (m_rows > 0) {
					do {
						ZERO_MEMORY(dst, rowBytes, row_clear);
						dst += locked.Pitch;
						row++;
					} while (row < m_rows);
				}
				if ((*tex)->UnlockRect(0) != 0) {
					return;
				}
				g_unk0x58b8f0->UpdateTexture(*tex, tex[8]);
				index++;
				tex++;
			} while (index < m_numTextures);
		}
	}
}

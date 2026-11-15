// Placeholder definitions for the engine cluster (renderer, input, terrain, network ...): functions
// that this cluster's decompiled code calls but that are not decompiled yet. Same rules as
// stubs.cpp; kept separate so the cluster branches merge without touching stubs.cpp.

#include "controller.h"
#include "display.h"
#include "joystick.h"
#include "model.h"
#include "network.h"

// STUB: LEGORACERS2 0x473140
LPCDIEFFECT FUN_00473140(int p_type, float p_a, float p_b, float p_c)
{
	return NULL;
}

// STUB: LEGORACERS2 0x4ae480
void cDisplay::FUN_004ae480(int* p_viewport)
{
}

// STUB: LEGORACERS2 0x4ae660
void cTextureEntrySub::FUN_004ae660(int p_format)
{
}

// STUB: LEGORACERS2 0x4aeac0
int cDisplay::FUN_004aeac0(int p_rect, IDirect3DSurface8* p_surface, D3DLOCKED_RECT* p_out)
{
	return 0;
}

// STUB: LEGORACERS2 0x4aeaf0
int cDisplay::FUN_004aeaf0(IDirect3DSurface8* p_surface)
{
	return 0;
}

// STUB: LEGORACERS2 0x4b2670
int cNetwork::FUN_004b2670(int p_a)
{
	return 0;
}

// STUB: LEGORACERS2 0x4b26b0
int cNetwork::FUN_004b26b0()
{
	return 0;
}

// STUB: LEGORACERS2 0x4b26f0
sNetPlayer* cNetwork::FUN_004b26f0()
{
	return 0;
}

// STUB: LEGORACERS2 0x4b2790
void cNetwork::FUN_004b2790(int p_a, int p_b)
{
}

// STUB: LEGORACERS2 0x4b27e0
int cNetwork::FUN_004b27e0()
{
	return 0;
}

// STUB: LEGORACERS2 0x4b9030
void cUnk0x54a330::FUN_004b9030()
{
}

// STUB: LEGORACERS2 0x4b9040
void cUnk0x54a330::FUN_004b9040(unsigned int* p_sec, unsigned int* p_usec)
{
}

// STUB: LEGORACERS2 0x4be5e0
void cUnk0x549dfcView::FUN_004be5e0(cObject* p_object)
{
}

// STUB: LEGORACERS2 0x4d8c90
void cDisplay::FUN_004d8c90(int p_a, int p_b, sTextureEntry* p_entry, D3DLOCKED_RECT* p_rect)
{
}

// STUB: LEGORACERS2 0x4d92a0
int cDisplay::FUN_004d92a0(cTexture* p_texture, sTextureSource* p_source, int p_mode)
{
	return 0;
}

// STUB: LEGORACERS2 0x4d9b70
void cDisplay::FUN_004d9b70(sTextureSource* p_source)
{
}

// STUB: LEGORACERS2 0x4da240
int cDisplay::FUN_004da240(int p_a, int p_b, int p_c)
{
	return 0;
}

// STUB: LEGORACERS2 0x4dbbe0
void cDisplay::FUN_004dbbe0()
{
}

// STUB: LEGORACERS2 0x4e1e60
void cDisplay::FUN_004e1e60(int p_value)
{
}

// STUB: LEGORACERS2 0x4e1fa0
void cDisplay::FUN_004e1fa0()
{
}

// STUB: LEGORACERS2 0x4fb7f0
void sUnk0x4c06d0::FUN_004fb7f0(void* p_out)
{
}

// GLOBAL: LEGORACERS2 0x579114
float g_unk0x579114;

// GLOBAL: LEGORACERS2 0x653080
cInputManager g_unk0x653080;

// GLOBAL: LEGORACERS2 0x654768
char g_unk0x654768[0x240];

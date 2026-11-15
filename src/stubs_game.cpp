// Stubs and placeholder globals the game cluster needs for code outside it (cluster ci-game).
// Remove an entry when the real function or global is merged.

#include "stubs.h"

// ---------------------------------------------------------------------------
// Unit 0x4c1d80 (skeleton.cpp) support
// ---------------------------------------------------------------------------
#include "skeleton.h"

// STUB: LEGORACERS2 0x43f8d0
cUnk0x5308d0::cUnk0x5308d0(cTypeId p_type, sGeneralMobileDesc* p_desc)
	: cGeneralMobile(p_type, p_desc), m_unk0x180(0), m_unk0x184(1), m_unk0x188(0)
{
}

// GLOBAL: LEGORACERS2 0x530c58
float g_unk0x530c58 = 0.0055555557f;

// STUB: LEGORACERS2 0x4e8090
void cUnk0x284::FUN_004e8090()
{
}

// STUB: LEGORACERS2 0x4e82b0
void cUnk0x284::FUN_004e82b0()
{
}

// STUB: LEGORACERS2 0x4f5d60
cUnk0x4f5d60* cUnk0x4f5d60::FUN_004f5d60()
{
	return 0;
}

void cUnk0x4f5d60::VTable0x00()
{
}

int cUnk0x4f5d60::VTable0x04(cUnk0x284* p_object)
{
	return 0;
}

void cUnk0x1e4::VTable0x04() {}
void cUnk0x1e4::VTable0x08() {}
void cUnk0x1e4::VTable0x0c() {}
void cUnk0x1e4::VTable0x10() {}
void cUnk0x1e4::VTable0x14() {}
void cUnk0x1e4::VTable0x18() {}
void cUnk0x1e4::VTable0x1c() {}

// Unit 0x4c77b0 (car.cpp) support
#include "car.h"

// GLOBAL: LEGORACERS2 0x530928
float g_unk0x530928 = 12.0f;

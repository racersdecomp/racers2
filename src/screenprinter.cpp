#include "screenprinter.h"
#include "maths.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

// Static initialisers of this unit: 0x45f750/0x45f760 (2 pi, from maths.h).

// FUNCTION: LEGORACERS2 0x45f770
cScreenPrinter::cScreenPrinter(sObjectDesc* p_desc) : cObject(9, p_desc, 0)
{
}

// sOverlayTextDesc as the original builds it here: the clip rectangle is two plain pairs, so no
// vector constructor iterator runs.
struct sPair {
	sPair() {}
	sPair(float p_x, float p_y) : m_x(p_x), m_y(p_y) {}
	float m_x;
	float m_y;
};

struct sRawTextDesc {
	sRawTextDesc() : m_font(0), m_color(0xffffffff)
	{
		m_clipMin = sPair(0.0f, 0.0f);
		m_clipMax = sPair(1.0f, 1.0f);
		m_flags = 0;
		m_layer = 0;
		m_scale = 1.0f;
		m_speed = 0;
		m_viewport = 0;
	}

	void FUN_inline_SetPos(float p_x, float p_y)
	{
		m_x = p_x;
		m_y = p_y;
	}

	struct sFont* m_font;
	unsigned int m_color;
	float m_x;
	float m_y;
	sPair m_clipMin;
	sPair m_clipMax;
	unsigned int m_flags;
	int m_layer;
	float m_scale;
	float m_speed;
	int m_viewport;
};

// FUNCTION: LEGORACERS2 0x45f7a0
void cScreenPrinter::FUN_004a2f10()
{
	cObject::FUN_004a2f10();

	sRawTextDesc desc;
	desc.m_layer = 14;
	float y = 0;
	for (int i = 0; i < 4; i++) {
		desc.FUN_inline_SetPos(0.1f, y + 0.7f);
		m_texts[i] = g_overlayManager.FUN_004b3470((sOverlayTextDesc*) &desc, -1);
		y = y + 0.04f;
	}
}

// FUNCTION: LEGORACERS2 0x45f870
void cScreenPrinter::FUN_004a2fe0()
{
	for (int i = 3; i >= 0; i--) {
		if (m_texts[i]) {
			m_texts[i]->FUN_004b3920();
			m_texts[i] = 0;
		}
	}
	cObject::FUN_004a2fe0();
}

// FUNCTION: LEGORACERS2 0x45f8a0
int cScreenPrinter::VTable0x18(float p_time)
{
	if (g_unk0x5544c4->m_unk0x00 == 0) {
		for (int i = 0; i < 4; i++) {
			FUN_0045f930(i);
		}
		return 1;
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x45f8d0
void cScreenPrinter::FUN_0045f8d0()
{
	sFont* font = g_unk0x5544c4->m_unk0x00;
	for (int i = 0; i < 4; i++) {
		if (m_texts[i]) {
			m_texts[i]->FUN_004b3e40(font);
		}
	}
}

// FUNCTION: LEGORACERS2 0x45f900
void cScreenPrinter::FUN_0045f900(const char* p_text, int p_slot)
{
	if (g_unk0x5544c4->m_unk0x00) {
		m_texts[p_slot]->FUN_004b3b70(p_text, 0, 0);
	}
}

// FUNCTION: LEGORACERS2 0x45f930
void cScreenPrinter::FUN_0045f930(int p_slot)
{
	if (m_texts[p_slot]) {
		m_texts[p_slot]->FUN_004b3b10(-1, 0, 0);
	}
}

// FUNCTION: LEGORACERS2 0x45f950
void cScreenPrinter::FUN_0045f950(int p_slot, const char* p_format, ...)
{
	char buf[512];
	va_list args;
	va_start(args, p_format);
	vsprintf(buf, p_format, args);
	if (strlen(buf) > 512) {
		FUN_004ab2a0("TempString too small in ScreenPrinter()");
	}
	FUN_0045f900(buf, p_slot);
}

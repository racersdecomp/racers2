#include "speedconv.h"
#include "screenprinter.h"
#include "fontset.h"
#include "maths.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

// Static initialisers of this unit: 0x45f750/0x45f760 (2 pi, from maths.h).

// FUNCTION: LEGORACERS2 0x45f770
cScreenPrint::cScreenPrint(sObjectDesc* p_desc) : cObject(9, p_desc, 0)
{
}

// sOverlayTextDesc as the original builds it here: the clip rectangle is two plain pairs, so no
// vector constructor iterator runs.

struct sRawTextDesc {
	// oa1 (scheduler pre-order): the original's store order is color, the scalars, the clip rectangle, then the
	// font; c2 keeps these independent stores in source order.
	sRawTextDesc()
	{
		m_color = 0xffffffff;
		m_flags = 0;
		m_layer = 0;
		m_scale = 1.0f;
		m_speed = 0;
		m_viewport = 0;
		m_clipMin = sVec2(0.0f, 0.0f);
		m_clipMax = sVec2(1.0f, 1.0f);
		m_font = 0;
	}

	void FUN_inline_SetPos(float p_x, float p_y)
	{
		m_pos = sVec2(p_x, p_y);
	}

	struct cFont* m_font;
	unsigned int m_color;
	sVec2 m_pos;
	sVec2 m_clipMin;
	sVec2 m_clipMax;
	unsigned int m_flags;
	int m_layer;
	float m_scale;
	float m_speed;
	int m_viewport;
};

// FUNCTION: LEGORACERS2 0x45f7a0
void cScreenPrint::InitialiseObject()
{
	cObject::InitialiseObject();

	sRawTextDesc desc;
	desc.m_layer = 14;
	float y = 0;
	for (int i = 0; i < 4; i++) {
		desc.FUN_inline_SetPos(0.1f, y + 0.7f);
		m_texts[i] = g_overlayManager.GetTextString((sOverlayTextDesc*) &desc, -1);
		y = y + 0.04f;
	}
}

// FUNCTION: LEGORACERS2 0x45f870
void cScreenPrint::ShutDownObject()
{
	for (int i = 3; i >= 0; i--) {
		if (m_texts[i]) {
			m_texts[i]->Free();
			m_texts[i] = 0;
		}
	}
	cObject::ShutDownObject();
}

// FUNCTION: LEGORACERS2 0x45f8a0
int cScreenPrint::UpdateObject(float p_time)
{
	if (g_unk0x5544c4->m_pFonts[0] == 0) {
		for (int i = 0; i < 4; i++) {
			ClearString(i);
		}
		return 1;
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x45f8d0
void cScreenPrint::FixUpFonts()
{
	cFont* font = g_unk0x5544c4->m_pFonts[0];
	for (int i = 0; i < 4; i++) {
		if (m_texts[i]) {
			m_texts[i]->SetFont(font);
		}
	}
}

// FUNCTION: LEGORACERS2 0x45f900
void cScreenPrint::SetStringText(const char* p_text, int p_slot)
{
	if (g_unk0x5544c4->m_pFonts[0]) {
		m_texts[p_slot]->FUN_004b3b70(p_text, 0, 0);
	}
}

// FUNCTION: LEGORACERS2 0x45f930
void cScreenPrint::ClearString(int p_slot)
{
	if (m_texts[p_slot]) {
		m_texts[p_slot]->FUN_004b3b10(-1, 0, 0);
	}
}

// FUNCTION: LEGORACERS2 0x45f950
void cScreenPrint::PrintSpec(int p_slot, const char* p_format, ...)
{
	char buf[512];
	va_list args;
	va_start(args, p_format);
	vsprintf(buf, p_format, args);
	if (strlen(buf) > 512) {
		Fatal("TempString too small in ScreenPrinter()");
	}
	SetStringText(buf, p_slot);
}

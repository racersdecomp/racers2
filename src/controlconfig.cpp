#include "controlconfig.h"
#include "engineconsts.h" // g_unk0x52fae0 defined here (external)
#include "gamemanager.h"
#include "gameview.h"
#include "localisation.h"
#include "maths.h"

// ci-ui merge: views of other units forward inline to the real classes.
#include "inputstate.h"
inline int sCtlTimer::FUN_0042b370(int p_type) { return ((cInputState*) this)->FUN_0042b370(p_type); }

// 0x4131b0 (jmp thunk) / 0x4131c0: compiler-generated dynamic initialiser of this unit's copy of
// g_twoPi (0x55ed48), from maths.h. Not annotated. The thunks at 0x4131d0 - 0x415730 and the
// initialisers behind them build the globals below, in this order.

// GLOBAL: LEGORACERS2 0x52fa80
const float g_unk0x52fa80 = 0.75f;
// GLOBAL: LEGORACERS2 0x52fa84
const float g_unk0x52fa84 = 0.02f;
// GLOBAL: LEGORACERS2 0x52fa88
const float g_unk0x52fa88 = 0.1f;
// GLOBAL: LEGORACERS2 0x52fa8c
const int g_unk0x52fa8c[15] = {0xa9, 0x33d, 0xe8, 0xe9, 0x1e4, 0x1e5, 0xea, 0xeb, 0xec, 0xed, 0x338, 0x33e, 0x337, 0x39c, 6};
// GLOBAL: LEGORACERS2 0x52facc
const int g_unk0x52facc[4] = {0xe5, 0xe4, 0xe6, 0xe7};
// GLOBAL: LEGORACERS2 0x52fae0
const float g_unk0x52fae0 = 0.05f;
// GLOBAL: LEGORACERS2 0x52fb18
const float g_unk0x52fb18 = 15.0f;
// GLOBAL: LEGORACERS2 0x52fb1c
const float g_unk0x52fb1c = 0.06f;

// Names of the sixteen pad buttons / the 256 keys: the string id of the key name when the id is
// not -1, otherwise the text. Entries 0 - 15 of the first table all use the same string id.
// GLOBAL: LEGORACERS2 0x55e658
sMenuString g_unk0x55e658[16] = {
	sMenuString(0, 0x23c),
	sMenuString(0, 0x23c),
	sMenuString(0, 0x23c),
	sMenuString(0, 0x23c),
	sMenuString(0, 0x23c),
	sMenuString(0, 0x23c),
	sMenuString(0, 0x23c),
	sMenuString(0, 0x23c),
	sMenuString(0, 0x23c),
	sMenuString(0, 0x23c),
	sMenuString(0, 0x23c),
	sMenuString(0, 0x23c),
	sMenuString(0, 0x23c),
	sMenuString(0, 0x23c),
	sMenuString(0, 0x23c),
	sMenuString(0, 0x23c)
};

// GLOBAL: LEGORACERS2 0x55ed50
sMenuString g_unk0x55ed50[256] = {
	sMenuString(g_unk0x553888, -1),
	sMenuString(0, 844),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString("~~BACK", -1),
	sMenuString(0, 845),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString("E", -1),
	sMenuString("R", -1),
	sMenuString("T", -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString("U", -1),
	sMenuString("I", -1),
	sMenuString("O", -1),
	sMenuString("P", -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString("~~X", -1),
	sMenuString(0, 846),
	sMenuString(g_unk0x553888, -1),
	sMenuString("S", -1),
	sMenuString("D", -1),
	sMenuString("F", -1),
	sMenuString("G", -1),
	sMenuString("H", -1),
	sMenuString("J", -1),
	sMenuString("K", -1),
	sMenuString("L", -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(0, 847),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString("X", -1),
	sMenuString("C", -1),
	sMenuString("V", -1),
	sMenuString("B", -1),
	sMenuString("N", -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(0, 848),
	sMenuString(0, 849),
	sMenuString(0, 850),
	sMenuString(0, 851),
	sMenuString(0, 852),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(0, 853),
	sMenuString(g_unk0x553888, -1),
	sMenuString(0, 854),
	sMenuString(0, 855),
	sMenuString(0, 856),
	sMenuString(0, 857),
	sMenuString(0, 858),
	sMenuString(0, 859),
	sMenuString(0, 860),
	sMenuString(0, 861),
	sMenuString(0, 862),
	sMenuString(0, 863),
	sMenuString(0, 864),
	sMenuString(0, 865),
	sMenuString(0, 866),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(0, 867),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(0, 868),
	sMenuString(0, 869),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(0, 870),
	sMenuString(g_unk0x553888, -1),
	sMenuString(0, 871),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(0, 872),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(0, 873),
	sMenuString(0, 874),
	sMenuString(0, 875),
	sMenuString(g_unk0x553888, -1),
	sMenuString(0, 876),
	sMenuString(g_unk0x553888, -1),
	sMenuString(0, 877),
	sMenuString(g_unk0x553888, -1),
	sMenuString(0, 878),
	sMenuString(0, 879),
	sMenuString(0, 880),
	sMenuString(0, 881),
	sMenuString(0, 882),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1),
	sMenuString(g_unk0x553888, -1)
};

// The characters that the keys 2 - 0x56 produce in the nine languages.
// GLOBAL: LEGORACERS2 0x55e8e8
sKeyMap g_unk0x55e8e8[28] = {
	sKeyMap(2, 49, 49, 49, 49, 38, 49, 49, 49, 49),
	sKeyMap(3, 50, 50, 50, 50, 233, 50, 50, 50, 50),
	sKeyMap(4, 51, 51, 51, 51, 34, 51, 51, 51, 51),
	sKeyMap(5, 52, 52, 52, 52, 39, 52, 52, 52, 52),
	sKeyMap(6, 53, 53, 53, 53, 40, 53, 53, 53, 53),
	sKeyMap(7, 54, 54, 54, 54, 45, 54, 54, 54, 54),
	sKeyMap(8, 55, 55, 55, 55, 232, 55, 55, 55, 55),
	sKeyMap(9, 56, 56, 56, 56, 95, 56, 56, 56, 56),
	sKeyMap(10, 57, 57, 57, 57, 231, 57, 57, 57, 57),
	sKeyMap(11, 48, 48, 48, 48, 224, 48, 48, 48, 48),
	sKeyMap(12, 43, 47, 45, 45, 41, 223, 39, 39, 43),
	sKeyMap(13, 180, 176, 61, 61, 61, 180, 236, 161, 180),
	sKeyMap(16, 113, 113, 113, 113, 97, 113, 113, 113, 113),
	sKeyMap(17, 119, 119, 119, 119, 122, 119, 119, 119, 119),
	sKeyMap(21, 121, 121, 121, 121, 121, 122, 121, 121, 121),
	sKeyMap(26, 229, 168, 91, 91, 94, 252, 232, 96, 229),
	sKeyMap(27, 168, 42, 93, 93, 36, 43, 43, 43, 168),
	sKeyMap(30, 97, 97, 97, 97, 113, 97, 97, 97, 97),
	sKeyMap(39, 230, 43, 59, 59, 109, 246, 242, 241, 246),
	sKeyMap(40, 248, 180, 39, 39, 249, 228, 224, 180, 228),
	sKeyMap(41, 189, 64, 96, 96, 178, 94, 92, 186, 167),
	sKeyMap(43, 39, 60, 35, 92, 42, 35, 249, 231, 39),
	sKeyMap(44, 122, 122, 122, 122, 119, 121, 122, 122, 122),
	sKeyMap(50, 109, 109, 109, 109, 44, 109, 109, 109, 109),
	sKeyMap(51, 44, 44, 44, 44, 59, 44, 44, 44, 44),
	sKeyMap(52, 46, 46, 46, 46, 58, 46, 46, 46, 46),
	sKeyMap(53, 45, 45, 47, 47, 33, 45, 45, 45, 45),
	sKeyMap(86, 60, 93, 92, 92, 60, 60, 60, 60, 60)
};

// GLOBAL: LEGORACERS2 0x55e8a0
sMenuString g_unk0x55e8a0[2] = {
	sMenuString("~~DOWNDIR", -1),
	sMenuString("~~UPDIR", -1)
};

// GLOBAL: LEGORACERS2 0x55e898
float g_unk0x55e898 = g_unk0x52fa80 * g_unk0x52fae0;

// FUNCTION: LEGORACERS2 0x415570
const wchar_t* __stdcall FUN_00415570(sCtlConfig* p_config, int p_index)
{
	return FUN_004155b0(p_config->m_mode, (p_config->m_mode == 3) ? &p_config->m_pairs2[p_index] : &p_config->m_pairs1[p_index]);
}

// FUNCTION: LEGORACERS2 0x4155b0
const wchar_t* FUN_004155b0(int p_type, sCtlPair* p_binding)
{
	sMenuString* table = g_unk0x55ed50;
	if (p_type == 3) {
		table = g_unk0x55e658;
	}

	int index = p_binding->m_value;
	int kind = p_binding->m_kind;
	wchar_t* text = 0;
	if (kind != 0) {
		text = 0;
		sMenuString* entry = &g_unk0x55e8a0[kind - 1];
		if (entry->m_id == -1) {
			text = entry->m_text;
		}
		else {
			g_unk0x679b70->FUN_004b78c0(entry->m_id, &text);
		}
	}
	else {
		if (table != 0) {
			text = 0;
			if (table[index].m_id == -1) {
				text = table[index].m_text;
			}
			else {
				g_unk0x679b70->FUN_004b78c0(table[index].m_id, &text);
				int id = table[index].m_id;
				if ((id == 0x23c || id == 0x390) && p_type == 3 && index != -1) {
					int number = index + 1;
					wchar_t* dest = g_unk0x6ff400;
					wchar_t c;
					do {
						*dest = *text;
						c = *text;
						dest++;
						text++;
					} while (c != 0);
					dest--;
					*dest = 0x20;
					dest++;
					if (number > 9) {
						*dest = (wchar_t) ((number / 10) % 10) + 0x30;
						dest++;
					}
					text = g_unk0x6ff400;
					*dest = (wchar_t) (number % 10) + 0x30;
					dest[1] = 0;
				}
			}
		}
	}

	if (text != 0 && *text != 0) {
		return text;
	}

	int language = ((sCtlResources*) g_unk0x554470)->m_language;
	sKeyMap* map = g_unk0x55e8e8;
	for (int i = 0; (int) map < (int) &g_unk0x55e8e8[28]; i++, map++) {
		if (map->m_key == index) {
			return (const wchar_t*) &g_unk0x55e8e8[i].m_chars[language];
		}
	}

	return text;
}

// FUNCTION: LEGORACERS2 0x415760
cControlConfig::cControlConfig()
	: cHudWidget(-1), m_index(0), m_list1(0), m_list2(0)
{
	for (int i = 0; i < 15; i++) {
		m_texts[i] = 0;
	}

	for (int j = 0; j < 11; j++) {
		m_binds[j] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4157f0
void cControlConfig::VTable0x04(sFont* p_a)
{
	m_font = p_a;
	m_list1 = new cHudChoiceList;
	m_list1->VTable0x04(p_a);
	m_list2 = new cHudChoiceList;
	m_list2->VTable0x04(p_a);
}

// FUNCTION: LEGORACERS2 0x4158b0
void cControlConfig::VTable0x08()
{
	if (m_list2 != 0) {
		m_list2->VTable0x08();
		delete m_list2;
		m_list2 = 0;
	}

	if (m_list1 != 0) {
		m_list1->VTable0x08();
		delete m_list1;
		m_list1 = 0;
	}
}

// FUNCTION: LEGORACERS2 0x415930
void cControlConfig::FUN_00415930(int p_id, sHudVec2* p_pos, int p_index, sCtlConfig* p_config,
                                  sCtlConfig* p_other, int p_wrap)
{
	FUN_00419740();
	m_id = p_id;
	m_wrap = p_wrap;
	m_posX = p_pos->m_x;
	m_posY = p_pos->m_y;
	m_config = *p_config;
	m_editing = -1;
	m_index = p_index;
	m_other = p_other;

	sOverlayTextDesc desc;
	desc.m_font = m_font;
	desc.m_color = 0xffffffff;
	desc.m_flags = 0;
	desc.m_layer = 9;
	desc.m_scale = g_unk0x52fa80;
	desc.m_speed = 0;
	desc.m_viewport = 0;
	m_waiting = 0;
	m_selected = 0;

	for (int i = 0; i < 15; i++) {
		if (m_texts[i] == 0) {
			m_texts[i] = g_overlayManager.FUN_004b3470(&desc, -1);
		}
	}

	for (int j = 0; j < 11; j++) {
		if (m_binds[j] == 0) {
			m_binds[j] = g_overlayManager.FUN_004b3470(&desc, -1);
		}
	}

	VTable0x00();
	FUN_00416210();
}

// FUNCTION: LEGORACERS2 0x415a60
void cControlConfig::VTable0x0c()
{
	if (m_list2 != 0) {
		m_list2->VTable0x0c();
	}

	if (m_list1 != 0) {
		m_list1->VTable0x0c();
	}

	cOverlayText** bind = &m_binds[10];
	for (int i = 0; i < 11; i++, bind--) {
		if (*bind != 0) {
			(*bind)->FUN_004b3920();
			*bind = 0;
		}
	}

	cOverlayText** text = &m_texts[14];
	for (int j = 0; j < 15; j++, text--) {
		if (*text != 0) {
			(*text)->FUN_004b3920();
			*text = 0;
		}
	}

	cMenuItem::VTable0x0c();
}

// FUNCTION: LEGORACERS2 0x415ae0
int cControlConfig::VTable0x10(int* p_out, sInputDeviceRecord* p_input)
{
	sCtlInput* input = (sCtlInput*) p_input;
	int device = 0;
	*p_out = -1;
	if (m_waiting != 0) {
		if (input->m_flags0 & 1) {
			return 0;
		}

		m_waiting = 0;
	}

	if (m_editing > -1) {
		int type = m_config.m_mode;
		int count;
		sMenuString* table;
		if (type == 1) {
			count = 0x100;
			table = g_unk0x55ed50;
		}
		else {
			device = m_config.m_device;
			count = 0x10;
			table = g_unk0x55e658;
		}

		if (table == 0) {
			m_editing = -1;
			return 0;
		}

		cControllerInputDevice* pad = g_unk0x549e80->VTable0x10(device, type);
		if (pad == 0) {
			m_editing = -1;
			return 0;
		}

		int found = 0;
		int pressed = count;
		int i;
		for (i = 0; i < count; i++) {
			if (pad->VTable0x04(i)) {
				pressed = count;
				if (!found) {
					pressed = i;
				}

				found = 1;
			}
		}

		int kind = 0;
		if (pressed >= count) {
			int axes = pad->VTable0x14();
			for (i = 1; i < axes; i++) {
				float v = pad->VTable0x0c(i);
				if (v < -0.5f) {
					kind = 2;
					pressed = i;
					break;
				}

				if (v > 0.5f) {
					kind = 1;
					pressed = i;
					break;
				}
			}
		}

		if (FUN_00416aa0(pressed, kind, type) != 0 || pressed >= count ||
		    pressed == ((sCtlTimer*) g_unk0x554470->m_unk0x78)->FUN_0042b370(type)) {
			if (input->m_buttons == 0 && input->m_nav == 0) {
				return 0;
			}

			*p_out = 2;
			return 0;
		}

		int slot = m_editing;
		sCtlPair* base;
		int row;
		if (type == 1) {
			row = 0;
			if (slot < 2) {
				base = m_config.m_pairs0;
			}
			else {
				base = m_config.m_pairs1;
				slot -= 2;
			}
		}
		else {
			base = m_config.m_pairs2;
			row = 2;
			slot -= 2;
		}

		sCtlPair replacement;
		replacement.m_kind = kind;
		replacement.m_value = pressed;
		sCtlPair old = base[slot];
		const wchar_t* name = FUN_004155b0(type, &replacement);
		if (name == 0 || *name == 0) {
			return 0;
		}

		if (row < 0xb) {
			int offset = row * 8 - 0x10;
			do {
				if (row != m_editing) {
					sCtlPair* other;
					int other_slot;
					if (type == 1) {
						if (offset >= 0) {
							other = m_config.m_pairs1;
							other_slot = row - 2;
						}
						else {
							other = m_config.m_pairs0;
							other_slot = row;
						}
					}
					else {
						other = m_config.m_pairs2;
						other_slot = row - 2;
					}

					if (other[other_slot].m_value == replacement.m_value && other[other_slot].m_kind == replacement.m_kind) {
						other[other_slot] = old;
						const wchar_t* oldName = FUN_004155b0(type, &old);
						if (oldName != 0) {
							m_binds[row]->FUN_004b3980(oldName, 0xd, 0);
						}

						break;
					}
				}

				offset += 8;
				row++;
			} while (offset < 0x48);
		}

		base[slot] = replacement;
		const wchar_t* newName = FUN_004155b0(type, &replacement);
		if (newName != 0) {
			m_binds[m_editing]->FUN_004b3980(newName, 0xd, 0);
		}

		m_editing = -1;
		*p_out = 0;
		return 0;
	}

	if (m_selected == 0) {
		m_list1->VTable0x10(p_out, p_input);
		if (*p_out != -1) {
			int selected = m_list1->m_selected;
			int j = 0;
			for (int k = 0; k < 3; k++) {
				switch (k) {
				case 0:
					if (m_other->m_mode != 3 || m_other->m_device != 0) {
						if (selected == j) {
							m_config.m_mode = 3;
							m_config.m_device = 0;
						}

						j++;
					}
					break;
				case 1:
					if (m_other->m_mode != 3 || m_other->m_device != 1) {
						if (selected == j) {
							m_config.m_mode = 3;
							m_config.m_device = 1;
						}

						j++;
					}
					break;
				case 2:
					if (selected == j) {
						m_config.m_mode = 1;
						m_config.m_device = 0;
					}

					j++;
					break;
				}
			}

			FUN_00416210();
			return 0;
		}
	}

	if (m_selected == 1) {
		m_list2->VTable0x10(p_out, p_input);
		if (*p_out != -1) {
			m_config.m_unk0x08 = m_list2->m_selected == 0;
		}
	}

	int step = 0;
	if (input->m_nav & 4) {
		step = -1;
	}
	else if (input->m_nav & 8) {
		step = 1;
	}

	int current = m_selected;
	int next = current + step;
	while (1) {
		if (next < 0) {
			next = 0xe;
		}
		else if (next >= 0xf) {
			next = 0;
		}

		if (m_texts[next]->m_text[0] != 0) {
			break;
		}

		next += step;
	}

	if (next != current) {
		FUN_00416700(current, 0);
		FUN_00416700(next, 1);
		m_selected = next;
		*p_out = 3;
	}

	if (input->m_buttons & 1) {
		switch (m_selected) {
		case 0:
		case 1:
			break;
		case 0xd: {
			int dev;
			if (m_config.m_mode == 3) {
				dev = m_config.m_device;
			}
			else {
				dev = m_index;
			}

			((cGameManager*) &g_unk0x5543f8)->FUN_0040a000((sControllerConfig*) &m_config, m_config.m_mode, dev);
			FUN_00416210();
			*p_out = 0;
			break;
		}
		case 0xe:
			*p_out = 0;
			return 2;
		default:
			if (m_selected >= 2 && m_selected <= 0xc) {
				int dev = 0;
				if (m_config.m_mode == 3) {
					dev = m_config.m_device;
				}

				if (g_unk0x549e80->VTable0x10(dev, m_config.m_mode)) {
					m_editing = m_selected - 2;
					m_binds[m_editing]->FUN_004b3b10(-1, 0, 0);
					m_waiting = 1;
					*p_out = 0;
				}
			}
		}
	}

	if ((input->m_buttons & 0x202) && m_editing == -1) {
		*p_out = 1;
		return 1;
	}

	if (*p_out == -1 && (input->m_buttons != 0 || input->m_nav != 0)) {
		*p_out = 2;
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x416090
void cControlConfig::VTable0x14(const sVec2* p_a, const sVec2* p_b)
{
	cMenuItem::VTable0x14(p_a, p_b);
	cOverlayText** text = m_texts;
	for (int i = 0; i < 15; i++, text++) {
		if (*text != 0) {
			(*text)->FUN_004b3ee0((sVec2*) p_a, (sVec2*) p_b);
		}
	}

	cOverlayText** bind = m_binds;
	for (int j = 0; j < 11; j++, bind++) {
		if (*bind != 0) {
			(*bind)->FUN_004b3ee0((sVec2*) p_a, (sVec2*) p_b);
		}
	}

	if (m_list1 != 0 && m_list1->m_active != 0) {
		m_list1->VTable0x14(p_a, p_b);
	}

	if (m_list2 != 0 && m_list2->m_active != 0) {
		m_list2->VTable0x14(p_a, p_b);
	}
}

// FUNCTION: LEGORACERS2 0x416130
void cControlConfig::VTable0x00()
{
	m_unk0x38.m_x = 1.0f;
	m_unk0x38.m_y = 1.0f;
	m_unk0x40.m_x = 0.0f;
	m_unk0x40.m_y = 0.0f;
	float width = FUN_00416780();
	float height = FUN_004167e0();
	float diff = (width - height) * 0.5f;
	float margin = g_unk0x52fa88 * 0.5f;
	m_boundsMin.m_x = m_posX;
	m_boundsMin.m_y = m_posY;
	m_boundsMax.m_x = m_posX;
	m_boundsMax.m_y = m_posY;
	m_extentL = (width * 0.5f + margin) - diff;
	m_extentR = height * 0.5f + margin + diff;
	m_boundsMin.m_x = m_boundsMin.m_x - ((margin + width) - diff);
	m_boundsMax.m_x = margin + diff + height + m_boundsMax.m_x;
	float y = g_unk0x55e898 * g_unk0x52fb18 + m_boundsMax.m_y;
	m_boundsMax.m_y = y;
	m_boundsMax.m_y = y + g_unk0x52fa84;
}

// FUNCTION: LEGORACERS2 0x416210
void cControlConfig::FUN_00416210()
{
	int type = m_config.m_mode;
	for (int i = 0; i < 15; i++) {
		m_texts[i]->FUN_004b3b10(-1, 0, 0);
	}

	for (int j = 0; j < 11; j++) {
		m_binds[j]->FUN_004b3b10(-1, 0, 0);
	}

	float left = m_posX - m_extentL;
	float right = m_extentR + m_posX;
	wchar_t number[2];
	number[0] = m_index + 0x31;
	number[1] = 0;
	sHudVec2 pos;
	pos.m_y = g_unk0x52fa84 + m_posY + g_unk0x55e898;
	pos.m_x = left;
	m_texts[0]->FUN_004b3b10(0xa9, 0xd, 0);
	m_texts[0]->FUN_004b3bb0(number, 1);
	m_texts[0]->FUN_004b3d40((sVec2*) &pos, -1);

	int vals[3];
	int ids[3];
	int count = 0;
	int selected = 0;
	for (int k = 0; k < 3; k++) {
		switch (k) {
		case 0:
			if (m_other->m_mode != 3 || m_other->m_device != 0) {
				if (m_config.m_mode == 3 && m_config.m_device == 0) {
					selected = count;
				}

				ids[count] = 0xe4;
				vals[count] = 1;
				count++;
			}
			break;
		case 1:
			if (m_other->m_mode != 3 || m_other->m_device != 1) {
				if (m_config.m_mode == 3 && m_config.m_device == 1) {
					selected = count;
				}

				ids[count] = 0xe4;
				vals[count] = 2;
				count++;
			}
			break;
		case 2:
			if (m_config.m_mode == 1) {
				selected = count;
			}

			ids[count] = 0xe5;
			vals[count] = -1;
			count++;
			break;
		}
	}

	pos.m_x = right;
	if (m_list1->m_active != 0) {
		m_list1->VTable0x0c();
	}

	m_list1->FUN_0041bc20(-1, (sVec2*) &pos, ids, count, selected, vals, 1, g_unk0x52fa80, m_unk0x184, 1);
	if (m_list2->m_active != 0) {
		m_list2->VTable0x0c();
	}

	sCtlPair* pairs;
	int row;
	if (type == 3) {
		pos.m_y = g_unk0x55e898 + pos.m_y;
		pos.m_x = left;
		m_texts[1]->FUN_004b3b10(0x33d, 9, 0);
		m_texts[1]->FUN_004b3d40((sVec2*) &pos, -1);
		int ids2[2];
		ids2[0] = 0xe6;
		ids2[1] = 0xe7;
		pos.m_x = right;
		m_list2->FUN_0041bc20(-1, (sVec2*) &pos, ids2, 2, m_config.m_unk0x08 == 0, 0, 1, g_unk0x52fa80, m_unk0x184, 1);
		pairs = m_config.m_pairs2;
	}
	else if (type == 1) {
		for (row = 0; row < 2; row++) {
			int label = row == 0 ? 0xe8 : 0xe9;
			cOverlayText* text = m_texts[row + 2];
			text->FUN_004b3b10(label, 9, 0);
			pos.m_y = g_unk0x55e898 + pos.m_y;
			pos.m_x = left;
			text->FUN_004b3d40((sVec2*) &pos, -1);
			const wchar_t* name = FUN_004155b0(1, &m_config.m_pairs0[row]);
			cOverlayText* bind = m_binds[row];
			if (name != 0) {
				bind->FUN_004b3980(name, 9, 0);
			}

			pos.m_x = right;
			bind->FUN_004b3d40((sVec2*) &pos, -1);
		}

		pairs = m_config.m_pairs1;
	}
	else {
		pairs = m_config.m_pairs2;
	}

	for (row = 0; row < 9; row++) {
		sCtlPair* pair = &pairs[row];
		int label;
		switch (row) {
		case 0:
			label = 0xea;
			break;
		case 1:
			label = 0xeb;
			break;
		case 2:
			label = 0xec;
			break;
		case 3:
			label = 0xed;
			break;
		case 4:
			label = 0x338;
			break;
		case 5:
			label = 0x33e;
			break;
		case 6:
			label = 0x337;
			break;
		case 7:
			label = 0x1e4;
			break;
		case 8:
			label = 0x1e5;
			break;
		default:
			label = -1;
		}

		cOverlayText* text = m_texts[row + 4];
		text->FUN_004b3b10(label, 9, 0);
		pos.m_y = g_unk0x55e898 + pos.m_y;
		pos.m_x = left;
		text->FUN_004b3d40((sVec2*) &pos, -1);
		const wchar_t* name = FUN_004155b0(type, pair);
		cOverlayText* bind = m_binds[row + 2];
		if (name != 0) {
			bind->FUN_004b3980(name, 0xd, 0);
		}

		pos.m_x = right;
		bind->FUN_004b3d40((sVec2*) &pos, -1);
	}

	cOverlayText* text = m_texts[13];
	text->FUN_004b3b10(0x39c, 9, 0);
	pos.m_y = g_unk0x55e898 + pos.m_y;
	pos.m_x = left;
	text->FUN_004b3d40((sVec2*) &pos, -1);
	text = m_texts[14];
	text->FUN_004b3b10(6, 9, 0);
	pos.m_y = g_unk0x55e898 + pos.m_y;
	pos.m_x = left;
	text->FUN_004b3d40((sVec2*) &pos, -1);

	while (m_texts[m_selected]->m_text[0] == 0) {
		m_selected = m_selected + 1;
		if (m_selected > 0xe) {
			m_selected = 0;
		}
	}

	for (int n = 0; n < 15; n++) {
		if (m_texts[n]->m_text[0] != 0) {
			FUN_00416700(n, n == m_selected);
		}
	}
}

// FUNCTION: LEGORACERS2 0x416700
void cControlConfig::FUN_00416700(int p_index, int p_on)
{
	cOverlayText* text = m_texts[p_index];
	unsigned int colour;
	if (p_on != 0) {
		if ((~((sCtlPlayerState*) g_unk0x5544a8)->m_flags & 1) == 0) {
			colour = *(unsigned int*) &g_unk0x561714;
		}
		else {
			colour = *(unsigned int*) &g_unk0x561238;
		}

		text->FUN_004b3df0(&colour);
		text->m_desc.m_flags |= 0x40;
		return;
	}

	colour = 0xffffffff;
	text->FUN_004b3df0(&colour);
	text->m_desc.m_flags &= 0xffffffbf;
}

// FUNCTION: LEGORACERS2 0x416780
float cControlConfig::FUN_00416780()
{
	cOverlayText* text = m_texts[14];
	float width = 0.0f;
	for (int i = 0; i < 15; i++) {
		text->FUN_004b3b10(g_unk0x52fa8c[i], 0xc, 0);
		if (i == 0) {
			text->FUN_004b3d00("1", 1);
		}

		if (text->m_width > width) {
			width = text->m_width;
		}
	}

	return width;
}

// FUNCTION: LEGORACERS2 0x4167e0
float cControlConfig::FUN_004167e0()
{
	cOverlayText* measure = m_binds[10];
	float widest = 0.0f;
	int i;
	for (i = 0; i < 16; i++) {
		int type = m_config.m_mode;
		wchar_t* text = 0;
		sMenuString* entry = &g_unk0x55e658[i];
		if (entry->m_id == -1) {
			text = entry->m_text;
		}
		else {
			g_unk0x679b70->FUN_004b78c0(entry->m_id, &text);
			if ((entry->m_id == 0x23c || entry->m_id == 0x390) && type == 3 && i != -1) {
				int number = i + 1;
				wchar_t* dest = g_unk0x6ff400;
				wchar_t c;
				do {
					*dest = *text;
					c = *text;
					dest++;
					text++;
				} while (c != 0);
				dest--;
				*dest = 0x20;
				dest++;
				if (number > 9) {
					*dest = (wchar_t) ((number / 10) % 10) + 0x30;
					dest++;
				}
				text = g_unk0x6ff400;
				*dest = (wchar_t) (number % 10) + 0x30;
				dest[1] = 0;
			}
		}

		if (*text != 0) {
			measure->FUN_004b3980(text, 0xc, 0);
			if (measure->m_width > widest) {
				widest = measure->m_width;
			}
		}
	}

	sMenuString* keys = g_unk0x55ed50;
	if (keys != 0) {
		for (i = 0; i < 256; i++) {
			wchar_t* text = 0;
			sMenuString* entry = &keys[i];
			if (entry->m_id == -1) {
				text = entry->m_text;
			}
			else {
				g_unk0x679b70->FUN_004b78c0(entry->m_id, &text);
			}

			if (*text != 0) {
				measure->FUN_004b3980(text, 8, 0);
				if (measure->m_width > widest) {
					widest = measure->m_width;
				}
			}
		}
	}

	for (i = 0; i < 2; i++) {
		wchar_t* text = 0;
		sMenuString* entry = &g_unk0x55e8a0[i];
		if (entry->m_id == -1) {
			text = entry->m_text;
		}
		else {
			g_unk0x679b70->FUN_004b78c0(entry->m_id, &text);
		}

		if (*text != 0) {
			measure->FUN_004b3980(text, 0xc, 0);
			if (measure->m_width > widest) {
				widest = measure->m_width;
			}
		}
	}

	m_unk0x184 = 0.0f;
	for (i = 0; i < 4; i++) {
		measure->FUN_004b3b10(g_unk0x52facc[i], 0xc, 0);
		if (i == 1) {
			measure->FUN_004b3d00("1", 1);
		}

		float w = measure->m_width;
		if (w > m_unk0x184) {
			m_unk0x184 = w;
		}

		w = g_unk0x52fb1c * g_unk0x52fa80 + g_unk0x52fb1c * g_unk0x52fa80 + w;
		if (w > widest) {
			widest = w;
		}
	}

	return widest;
}

// FUNCTION: LEGORACERS2 0x416a80
void cControlConfig::FUN_00416a80(sCtlConfig* p_out)
{
	*p_out = m_config;
}

// FUNCTION: LEGORACERS2 0x416aa0
int cControlConfig::FUN_00416aa0(int p_value, int p_kind, int p_type)
{
	if (p_type != 3) {
		int i = 0;
		int* base = (int*) m_other->m_pairs0;
		int* p = base;
		do {
			if (p[1] == p_value && p[0] == p_kind) {
				return 1;
			}

			i++;
			p += 2;
		} while (i < 2);

		i = 0;
		do {
			if (base[5] == p_value && base[0] == p_kind) {
				return 1;
			}

			i++;
			base += 2;
		} while (i < 9);
	}

	return 0;
}

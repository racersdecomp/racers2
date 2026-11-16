#include "hud.h"

#include "battlemanager.h"

#include "camera.h"
#include "checkpoint.h"
#include "foyerhotspot.h"
#include "bonusgame.h"
#include "chatbox.h"
#include "cheatinput.h"
#include "hudwidget.h"
#include "gamemanager.h"
#include "gameprogress.h"
#include "gameview.h"
#include "laptimes.h"
#include "mousecursor.h"
#include "pickupmanager.h"
#include "startlights.h"
#include "maths.h"
#include "random.h"

#include <math.h>
#include <stdio.h>

// The texture rectangles of the sprite table g_unk0x554488 (mousecursor.h).
typedef sSpriteTexEntry sHudTexRect;

// The lap timer of a racer as the HUD reads it (sHudStats is a view of cLapTimer, laptimes.h).
inline sHudStats* FUN_inline_Stats(sRacerProgress* p_racer)
{
	return (sHudStats*) p_racer->m_timer;
}

// 0x42dd50 / 0x42dd60: g_twoPi initialiser from maths.h. The other compiler-generated initialiser
// thunks of this unit (0x42dd70 ... 0x42df70, each a 5-byte jmp followed by the initialiser) build
// the globals below in the order they are declared.

// GLOBAL: LEGORACERS2 0x56bc80
sName24 g_unk0x56bc80 = sName24("noname");

// GLOBAL: LEGORACERS2 0x53fc48
const float g_unk0x53fc48 = 0.5f;

// GLOBAL: LEGORACERS2 0x56bbbc
float g_unk0x56bbbc = 1.0f / g_unk0x53fc48;

// GLOBAL: LEGORACERS2 0x530738
const float g_unk0x530738 = 0.25f;

// GLOBAL: LEGORACERS2 0x56bc6c
float g_unk0x56bc6c = 1.0f / g_unk0x530738;

// GLOBAL: LEGORACERS2 0x53073c
const float g_unk0x53073c = 0.8f;

// GLOBAL: LEGORACERS2 0x56bbcc
float g_unk0x56bbcc = g_unk0x53073c * 3.0f - g_unk0x53073c;

// GLOBAL: LEGORACERS2 0x530740
const float g_unk0x530740 = 0.25f;

// GLOBAL: LEGORACERS2 0x56bbb8
float g_unk0x56bbb8 = 1.0f / g_unk0x530740;

// GLOBAL: LEGORACERS2 0x56bb78
sVec3C g_unk0x56bb78(0.0f, 11.0f, 20.0f);

// GLOBAL: LEGORACERS2 0x56bbd0
sVec3C g_unk0x56bbd0(0.0f, 15.0f, 20.0f);

// GLOBAL: LEGORACERS2 0x56bbe0
sVec3C g_unk0x56bbe0(0.0f, 5.0f, 20.0f);

// GLOBAL: LEGORACERS2 0x56bd18
sVec3C g_unk0x56bd18(0.0f, 7.0f, -3.0f);

// GLOBAL: LEGORACERS2 0x56bbc0
sVec3C g_unk0x56bbc0(0.0f, 8.0f, 0.0f);

// GLOBAL: LEGORACERS2 0x530744
const float g_unk0x530744 = 80.0f;

// GLOBAL: LEGORACERS2 0x56bc70
float g_unk0x56bc70 = 1.0f / g_unk0x530744;

// GLOBAL: LEGORACERS2 0x530758
const float g_unk0x530758 = 1.0f;

// GLOBAL: LEGORACERS2 0x56bc78
float g_unk0x56bc78 = 1.0f / g_unk0x530758;

// GLOBAL: LEGORACERS2 0x530730
const float g_unk0x530730 = 2.2374146f;

// GLOBAL: LEGORACERS2 0x53075c
const float g_unk0x53075c = 3.83f;

// GLOBAL: LEGORACERS2 0x53076c
const float g_unk0x53076c = 0.3f;

// FUNCTION: LEGORACERS2 0x42dfa0
cHud::cHud(sObjectDesc* p_desc)
	: cObject(9, p_desc, 0), m_unk0x58(7), m_unk0x5c(0), m_manager(*(cHudManager**) &p_desc->m_placement),
	  m_unk0x64(0), m_unk0x68(0), m_unk0x6c(0), m_arrow(0), m_unk0x1a4(0), m_unk0x1a8(0), m_unk0x1b8(0),
	  m_unk0x1bc(0), m_unk0x1c8(0), m_unk0x1cc(0), m_unk0x1e4(0), m_unk0x1fc(0), m_unk0x1d0(-1)
{
	int i;
	for (i = 0; i < 0x11; i++) {
		m_texts[i] = 0;
	}
	for (i = 0; i < 0x3b; i++) {
		m_sprites[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x42e060
cHud::~cHud()
{
}


// GLOBAL: LEGORACERS2 0x53fc4c
const char* g_unk0x53fc4c = "Game Data\\HUD\\Bonus Games\\map.tga";

// The description of the HUD's 3D arrow, built from temporaries like legobrick.cpp's sBrickDescHead.
struct sHudQuatC : public sQuat {
	sHudQuatC(const sVec3& p_v, float p_w)
	{
		sVec3::operator=(p_v);
		m_w = p_w;
	}
};

// SIZE 0x38
struct sHudArrowBody {
	sHudArrowBody(const sPlacementDesc& p_placement, float p_mass, const sVec3& p_scale)
	{
		m_placement = p_placement;
		m_mass = p_mass;
		m_scale = p_scale;
	}

	sPlacementDesc m_placement; // 0x00 (0x34 in the description)
	float m_mass;               // 0x28 (0x5c)
	sVec3 m_scale;              // 0x2c (0x60)
};

// SIZE 0xf0
struct sHudArrowDesc {
	sHudArrowDesc(const sObjectDescHeader& p_head, const sHudArrowBody& p_body, const sFileName& p_model)
		: m_head(p_head), m_body(p_body), m_model(p_model)
	{
		m_bit0 = 0;
		m_bit1 = 0;
		m_rest = 0;
	}

	sObjectDescHeader m_head; // 0x00
	sHudArrowBody m_body;     // 0x34
	sFileName m_model;        // 0x6c
	unsigned int m_bit0 : 1;  // 0xec
	unsigned int m_bit1 : 1;
	unsigned int m_rest : 30;
};

// Argument of sUnk0x5544b4::FUN_00497a90 (the bonus game map).
struct sHudBonusMap {
	sOverlaySprite** m_unk0x00; // &m_sprites[36]
	sOverlaySprite* m_unk0x04;  // the map sprite
	sOverlaySprite** m_unk0x08; // &m_sprites[41]
	sOverlaySprite* m_unk0x0c;
	sOverlaySprite* m_unk0x10;
	sOverlaySprite* m_unk0x14;
	cOverlayText* m_unk0x18;
	int m_unk0x1c;              // the texture
};

// 4-byte colour built from int components.
struct sHudColorC {
	sHudColorC(int p_r, int p_g, int p_b, int p_a)
	{
		m_r = p_r;
		m_g = p_g;
		m_b = p_b;
		m_a = p_a;
	}

	unsigned char m_r; // 0x00
	unsigned char m_g; // 0x01
	unsigned char m_b; // 0x02
	unsigned char m_a; // 0x03
};

// The sprite description as this unit builds it (layout of sOverlaySpriteDesc): the texture handle is
// built by the out-of-line constructor 0x40b840 and the texture coordinates are plain floats.
// SIZE 0x54
struct sHudSpriteDescC {
	sHudSpriteDescC() : m_color(0xffffffff)
	{
		m_rect[0] = m_rect[1] = sVec2(0.0f, 0.0f);
		m_clip[0] = sVec2(0.0f, 0.0f);
		m_clip[1] = sVec2(1.0f, 1.0f);
		m_unk0x40 = 0;
		m_unk0x44 = 0;
		m_mode = 0;
		m_viewport = 0;
		m_layer = 0;
	}

	sVec2 m_rect[2];        // 0x00
	sVec2 m_clip[2];        // 0x10
	float m_tileW;          // 0x20
	float m_tileH;          // 0x24
	unsigned int m_color;   // 0x28
	cUnk0x40b840 m_texture; // 0x2c
	float m_uv[4];          // 0x30
	float m_unk0x40;        // 0x40
	int m_unk0x44;          // 0x44
	int m_mode;             // 0x48
	int m_viewport;         // 0x4c
	int m_layer;            // 0x50
};

// soundmanager.h's sSoundDesc with m_unk0xd8 = 0: the original constructs the HUD's "Power spin"
// description with 0 there (every other sound description has 1). A local copy, because another
// constructor in the shared header moves allocator ties in other units.
// SIZE 0x118
struct sHudSoundDesc {
	sHudSoundDesc(const sName24& p_ownerName, const sName24& p_name, const sFileName& p_file)
		: m_ownerName(p_ownerName), m_name(p_name), m_file(p_file), m_volume(1.0f), m_pan(1.0f), m_pitch(1.0f),
		  m_unk0xd4(0), m_unk0xd8(0), m_unk0xdc(1), m_priority(5), m_unk0xe4(30.0f), m_unk0xe8(150.0f), m_unk0xec(0),
		  m_unk0xf0(0), m_unk0xf4(0), m_unk0xf8(0)
	{
		m_unk0xfc[0] = 0;
		m_unk0xfc[1] = 0;
		m_unk0xfc[2] = 0;
		m_unk0xfc[3] = 0;
		m_unk0xfc[4] = 0;
		m_unk0xfc[5] = 0;
		m_unk0x114 = 0;
		m_unk0xb0 = sName24("Empty");
	}

	sName24 m_ownerName;     // 0x00
	sName24 m_name;          // 0x18
	sFileName m_file;        // 0x30
	sName24 m_unk0xb0;       // 0xb0
	float m_volume;          // 0xc8
	float m_pan;             // 0xcc
	float m_pitch;           // 0xd0
	int m_unk0xd4;           // 0xd4
	int m_unk0xd8;           // 0xd8
	int m_unk0xdc;           // 0xdc
	unsigned int m_priority; // 0xe0
	float m_unk0xe4;         // 0xe4
	float m_unk0xe8;         // 0xe8
	int m_unk0xec;           // 0xec
	int m_unk0xf0;           // 0xf0
	int m_unk0xf4;           // 0xf4
	int m_unk0xf8;           // 0xf8
	float m_unk0xfc[6];      // 0xfc
	int m_unk0x114;          // 0x114
};

// FUNCTION: LEGORACERS2 0x42e070
void cHud::FUN_004a2f10()
{
	cObject::FUN_004a2f10();
	int owner = (int) m_manager->m_unk0x3d0;
	if (owner == 0 || owner == 2) {
		char name[0x38];
		sprintf(name, "%s CPArrow", m_name.m_name);
		sFileName model("game data\\HUD\\3D arrow\\3d arrow.md2");
		sHudArrowDesc desc(
			sObjectDescHeader(0xe, sName24(name), sName24(g_unk0x553888)),
			sHudArrowBody(sPlacementDescC(sVec3C(0.0f, 0.0f, 0.0f), sHudQuatC(sVec3C(0.0f, 0.0f, 0.0f), 1.0f), 0.0f, 0.0f, 0.0f), 1.0f, sVec3C(1.0f, 1.0f, 1.0f)),
			model);
		desc.m_head.m_flags = 0x200e;
		m_arrow = new cHudArrow(9, (sGeneralMobileDesc*) &desc);
		m_arrow->FUN_004a2f10();
		unsigned int& flags = m_arrow->m_flags;
		flags |= 0x400000;
	}

	sOverlayTextDesc textDesc;
	textDesc.m_font = g_unk0x5544c4->m_unk0x0c;
	textDesc.m_color = *(unsigned int*) &sHudColorC(0xff, 0xff, 0xff, 0);
	int i;
	for (i = 0; i < 0x11; i++) {
		m_texts[i] = g_overlayManager.FUN_004b3470(&textDesc, -1);
	}

	sUnk0x554488* table = g_unk0x554488;
	sHudSpriteDescC desc;
	cHudManager* mgr1 = m_manager;
	desc.m_rect[1] = desc.m_rect[0] = *mgr1->m_positions.FUN_0042dd40(0);
	cHudManager* mgr2 = m_manager;
	desc.m_rect[1] += *mgr2->m_positions.FUN_0042dd40(1);
	*(sHudTexRect*) &desc.m_texture = *table->FUN_inline_Entry(1);
	desc.m_unk0x44 = 7;
	desc.m_color = *(unsigned int*) &sHudColorC(0xff, 0xff, 0xff, 0);
	desc.m_unk0x40 = 0;
	desc.m_mode = 0;
	m_sprites[0] = g_overlayManager.FUN_004b33b0((sOverlaySpriteDesc*) &desc);
	m_sprites[0]->FUN_004b2e20(0);
	m_sprites[0]->FUN_004b3070(2);

	cHudManager* mgr3 = m_manager;
	desc.m_rect[1] = desc.m_rect[0] = *mgr3->m_positions.FUN_0042dd40(2);
	cHudManager* mgr4 = m_manager;
	desc.m_rect[1] += *mgr4->m_positions.FUN_0042dd40(3);
	*(sHudTexRect*) &desc.m_texture = *table->FUN_inline_Entry(3);
	desc.m_unk0x44 = 7;
	desc.m_color = *(unsigned int*) &sHudColorC(0xff, 0xff, 0xff, 0);
	desc.m_unk0x40 = 0;
	desc.m_mode = 0;
	m_sprites[1] = g_overlayManager.FUN_004b33b0((sOverlaySpriteDesc*) &desc);
	m_sprites[1]->FUN_004b2e20(0);
	m_sprites[1]->FUN_004b3070(2);

	cHudManager* mgr5 = m_manager;
	desc.m_rect[1] = desc.m_rect[0] = *mgr5->m_positions.FUN_0042dd40(4);
	cHudManager* mgr6 = m_manager;
	desc.m_rect[1] += *mgr6->m_positions.FUN_0042dd40(5);
	*(sHudTexRect*) &desc.m_texture = *table->FUN_inline_Entry(5);
	desc.m_unk0x44 = 7;
	desc.m_color = *(unsigned int*) &sHudColorC(0xff, 0xff, 0xff, 0);
	desc.m_unk0x40 = 0;
	desc.m_mode = 0;
	m_sprites[2] = g_overlayManager.FUN_004b33b0((sOverlaySpriteDesc*) &desc);
	m_sprites[2]->FUN_004b2e20(0);
	m_sprites[2]->FUN_004b3070(2);

	// Six speedometer digits.
	cHudManager* mgr7 = m_manager;
	sVec2 size = *mgr7->m_positions.FUN_0042dd40(7);
	size.m_x *= 0.2f;
	cHudManager* mgr8 = m_manager;
	desc.m_rect[1] = desc.m_rect[0] = *mgr8->m_positions.FUN_0042dd40(6);
	desc.m_rect[1] += size;
	*(sHudTexRect*) &desc.m_texture = *table->FUN_inline_Entry(21);
	desc.m_unk0x44 = 7;
	desc.m_color = *(unsigned int*) &sHudColorC(0xff, 0xff, 0xff, 0);
	desc.m_unk0x40 = 0;
	desc.m_mode = 0;
	for (i = 0; i < 6; i++) {
		m_sprites[3 + i] = g_overlayManager.FUN_004b33b0((sOverlaySpriteDesc*) &desc);
		m_sprites[3 + i]->FUN_004b2e20(0);
		m_sprites[3 + i]->FUN_004b3070(2);
		desc.m_rect[0].m_x += size.m_x;
		desc.m_rect[1].m_x += size.m_x;
	}
	m_unk0x1f4 = 0.0f;
	m_unk0x1f8 = 1.0f;

	// Three digits (m_sprites[10 - 12]).
	cHudManager* mgr9 = m_manager;
	size = *mgr9->m_positions.FUN_0042dd40(0x13);
	size.m_x *= (1.0f / 3.0f);
	cHudManager* mgr10 = m_manager;
	desc.m_rect[1] = desc.m_rect[0] = *mgr10->m_positions.FUN_0042dd40(0x12);
	desc.m_rect[1] += size;
	*(sHudTexRect*) &desc.m_texture = *table->FUN_inline_Entry(30);
	for (i = 0; i < 3; i++) {
		m_sprites[10 + i] = g_overlayManager.FUN_004b33b0((sOverlaySpriteDesc*) &desc);
		m_sprites[10 + i]->FUN_004b2e20(0);
		m_sprites[10 + i]->FUN_004b3070(1);
		desc.m_rect[0].m_x += size.m_x;
		desc.m_rect[1].m_x += size.m_x;
	}

	if (g_unk0x53e3c0->m_unk0x04) {
		cHudManager* mgr11 = m_manager;
		desc.m_rect[1] = desc.m_rect[0] = *mgr11->m_positions.FUN_0042dd40(8);
		cHudManager* mgr12 = m_manager;
		desc.m_rect[1] += *mgr12->m_positions.FUN_0042dd40(9);
		*(sHudTexRect*) &desc.m_texture = *table->FUN_inline_Entry(6);
		desc.m_unk0x44 = 7;
		desc.m_color = *(unsigned int*) &sHudColorC(0xff, 0xff, 0xff, 0);
		desc.m_unk0x40 = 0;
		desc.m_mode = 0;
		m_sprites[9] = g_overlayManager.FUN_004b33b0((sOverlaySpriteDesc*) &desc);
		m_sprites[9]->FUN_004b2e20(0);
		m_sprites[9]->FUN_004b3070(2);
	}

	if (m_manager->m_unk0x3d0 == 0) {
		int position = g_unk0x53e3c0->m_unk0x08 != 3 ? 0x14 : 0x3b;
		cHudManager* mgr13 = m_manager;
		desc.m_rect[1] = desc.m_rect[0] = *mgr13->m_positions.FUN_0042dd40(position);
		cHudManager* mgr14 = m_manager;
		desc.m_rect[1] += *mgr14->m_positions.FUN_0042dd40(0x15);
		*(sHudTexRect*) &desc.m_texture = *table->FUN_inline_Entry(31);
		m_sprites[13] = g_overlayManager.FUN_004b33b0((sOverlaySpriteDesc*) &desc);
		m_sprites[13]->FUN_004b2e20(0);
		m_sprites[13]->FUN_004b3070(1);

		cHudManager* mgr15 = m_manager;
		desc.m_rect[1] = desc.m_rect[0] = *mgr15->m_positions.FUN_0042dd40(0xc);
		cHudManager* mgr16 = m_manager;
		desc.m_rect[1] += *mgr16->m_positions.FUN_0042dd40(0xd);
		*(sHudTexRect*) &desc.m_texture = *table->FUN_inline_Entry(7);
		desc.m_unk0x44 = 7;
		desc.m_color = *(unsigned int*) &sHudColorC(0xff, 0xff, 0xff, 0);
		desc.m_unk0x40 = 0;
		desc.m_mode = 1;
		m_sprites[14] = g_overlayManager.FUN_004b33b0((sOverlaySpriteDesc*) &desc);
		m_sprites[14]->FUN_004b2e20(0);
		m_sprites[14]->FUN_004b3070(2);
		m_sprites[15] = g_overlayManager.FUN_004b33b0((sOverlaySpriteDesc*) &desc);
		m_sprites[15]->FUN_004b2e20(0);
		m_sprites[15]->FUN_004b3070(2);

		desc.m_rect[0] = desc.m_rect[1] = sVec2(0.0f, 0.0f);
		cHudManager* mgr17 = m_manager;
		desc.m_rect[1] += *mgr17->m_positions.FUN_0042dd40(0x11);
		*(sHudTexRect*) &desc.m_texture = *table->FUN_inline_Entry(27);
		desc.m_unk0x44 = 7;
		desc.m_mode = 1;
		m_sprites[16] = g_overlayManager.FUN_004b33b0((sOverlaySpriteDesc*) &desc);
		m_sprites[16]->FUN_004b2e20(0);
		m_sprites[16]->FUN_004b3070(2);

		if (g_unk0x53e3c0->m_unk0x08 != 3) {
			cHudManager* mgr18 = m_manager;
			desc.m_rect[1] = desc.m_rect[0] = *mgr18->m_positions.FUN_0042dd40(0xe);
			cHudManager* mgr19 = m_manager;
			desc.m_rect[1] += *mgr19->m_positions.FUN_0042dd40(0xf);
		}
		else {
			cHudManager* mgr20 = m_manager;
			desc.m_rect[1] = desc.m_rect[0] = *mgr20->m_positions.FUN_0042dd40(0x41);
			cHudManager* mgr21a = m_manager;
			desc.m_rect[1] += *mgr21a->m_positions.FUN_0042dd40(0x42);
		}
		desc.m_color = *(unsigned int*) &sHudColorC(0xff, 0xff, 0xff, 0);
		*(sHudTexRect*) &desc.m_texture = *table->FUN_inline_Entry(28);
		desc.m_unk0x44 = 7;
		desc.m_unk0x40 = 0;
		desc.m_mode = 1;
		m_sprites[17] = g_overlayManager.FUN_004b33b0((sOverlaySpriteDesc*) &desc);
		m_sprites[17]->FUN_004b2e20(0);
		m_sprites[17]->FUN_004b3070(2);

		desc.m_rect[0] = desc.m_rect[1] = sVec2(0.0f, 0.0f);
		cHudManager* mgr21 = m_manager;
		desc.m_rect[1] += *mgr21->m_positions.FUN_0042dd40(0x10);
		*(sHudTexRect*) &desc.m_texture = *table->FUN_inline_Entry(29);
		desc.m_unk0x44 = 7;
		desc.m_color = *(unsigned int*) &sHudColorC(0xff, 0xff, 0xff, 0);
		desc.m_unk0x40 = 0;
		desc.m_mode = 1;
		for (i = 0; i < 8; i++) {
			m_sprites[18 + i] = g_overlayManager.FUN_004b33b0((sOverlaySpriteDesc*) &desc);
			m_sprites[18 + i]->FUN_004b2e20(0);
			m_sprites[18 + i]->FUN_004b3070(3);
		}
		desc.m_unk0x44 = 7;
		desc.m_mode = 1;
		for (i = 0; i < 8; i++) {
			m_sprites[26 + i] = g_overlayManager.FUN_004b33b0((sOverlaySpriteDesc*) &desc);
			m_sprites[26 + i]->FUN_004b2e20(0);
			m_sprites[26 + i]->FUN_004b3070(2);
		}
	}

	if (m_manager->m_unk0x3d0 == (void*) 1) {
		sOverlaySpriteDesc map;
		sHudBonusMap bonus;
		cHudManager* mgr22 = m_manager;
		map.m_rect[1] = map.m_rect[0] = *mgr22->m_positions.FUN_0042dd40(0x41);
		cHudManager* mgr23 = m_manager;
		map.m_rect[1] += *mgr23->m_positions.FUN_0042dd40(0x42);
		map.m_mode = 0;
		map.m_uv[0].m_x = 0.0f;
		map.m_uv[0].m_y = 1.0f;
		map.m_uv[1].m_x = 1.0f;
		map.m_uv[1].m_y = 0.0f;
		int texture = g_renderer->FUN_004c0b70(g_unk0x53fc4c, 0, -1, 1, 1);
		map.m_texture = texture;
		map.m_unk0x44 = 7;
		map.m_color = *(unsigned int*) &sHudColorC(0xff, 0xff, 0xff, 0);
		bonus.m_unk0x04 = m_sprites[34] = g_overlayManager.FUN_004b33b0(&map);
		m_sprites[34]->FUN_004b2e20(0);
		map.m_unk0x44 = 0;
		map.m_color = 0xffffffff;
		for (i = 0; i < 0x18; i++) {
			m_sprites[35 + i] = g_overlayManager.FUN_004b33b0(&map);
			m_sprites[35 + i]->FUN_004b3070(2);
			m_sprites[35 + i]->FUN_004b2e20(0);
		}
		m_sprites[57]->FUN_004b3070(3);
		bonus.m_unk0x00 = &m_sprites[36];
		bonus.m_unk0x08 = &m_sprites[41];
		bonus.m_unk0x0c = m_sprites[57];
		bonus.m_unk0x10 = m_sprites[58];
		bonus.m_unk0x14 = m_sprites[35];
		bonus.m_unk0x18 = m_texts[6];
		bonus.m_unk0x1c = texture;
		g_unk0x5544b4->FUN_00497a90((sBonusHudSetup*) &bonus);
	}

	cSoundManager* sound = FUN_004af2f0(1);
	sName24 sample("Power spin");

	// GLOBAL: LEGORACERS2 0x56bc98
	// ?s_file@?1??FUN_004a2f10@cHud@@QAEXXZ@4VsFileName@@A
	static sFileName s_file("Game Data\\sounds\\front end\\Powrspin.vag");

	// GLOBAL: LEGORACERS2 0x56bd38
	// ?s_desc@?1??FUN_004a2f10@cHud@@QAEXXZ@4VsSoundDesc@@A
	static sHudSoundDesc s_desc(m_name, sample, s_file);

	sound->VTable0x34((sSoundDesc*) &s_desc, this, 0);
	m_unk0x1fc = sound->VTable0x44(this, &sample);
}

// FUNCTION: LEGORACERS2 0x42f140
cHudArrow::cHudArrow(cTypeId p_type, sGeneralMobileDesc* p_desc)
	: cGeneralMobile(p_type, p_desc), m_unk0x180(0), m_unk0x184(1), m_unk0x188(0), m_unk0x190(0), m_unk0x18c(-1)
{
}

// 0x42f3a0: scalar deleting destructor of cUnk0x5308d0 (the inline destructor is part of it).

// FUNCTION: LEGORACERS2 0x42f1d0
int cMobileBody::VTable0x44(sVec3* p_pos, sQuat* p_rot)
{
	*p_pos = m_unk0x5c;
	*p_rot = m_unk0x68;
	return 1;
}

// FUNCTION: LEGORACERS2 0x42f210
int cMobileBody::VTable0x00(int p_a)
{
	if (!p_a) {
		return 1;
	}
	return ~m_unk0x0c & 1;
}

// FUNCTION: LEGORACERS2 0x42f230
int cMobileBody::VTable0x04()
{
	return m_unk0x9c;
}

// FUNCTION: LEGORACERS2 0x42f240
void cMobileBody::VTable0x4c()
{
	sVec3 zero;
	zero.m_x = 0.0f;
	zero.m_y = 0.0f;
	zero.m_z = 0.0f;
	m_unk0xa8 = m_unk0xb4 = m_unk0xc0 = m_unk0xcc = zero;
}

// FUNCTION: LEGORACERS2 0x42f3f0
void cHud::FUN_004a2fe0()
{
	cSoundManager* sound = FUN_004af2f0(1);
	if (m_unk0x1fc) {
		sound->VTable0x3c(m_unk0x1fc);
		m_unk0x1fc = 0;
	}
	sOverlaySprite** sprite = &m_sprites[0x3a];
	int i = 0x3b;
	do {
		if (*sprite) {
			(*sprite)->FUN_004b2e00();
			*sprite = 0;
		}
		sprite--;
		i--;
	} while (i != 0);
	cOverlayText** text = &m_texts[0x10];
	i = 0x11;
	do {
		(*text)->FUN_004b3920();
		*text = 0;
		text--;
		i--;
	} while (i != 0);
	if (m_arrow) {
		m_arrow->FUN_004a2fe0();
		if (m_arrow) {
			delete m_arrow;
		}
	}
	cObject::FUN_004a2fe0();
}

// FUNCTION: LEGORACERS2 0x42f490
void cHud::FUN_0042f490(cHudCar* p_car)
{
	int i;
	sHudRacer* racer;
	cCamera* camera;
	cHudArrow* arrow;
	cCheckPointSupervisor* table;
	float height;
	int count;
	sHudBody* key;
	if (m_manager->m_unk0x3d0 == 0 && g_unk0x554450 == 4) {
		table = g_unk0x554474->m_unk0x64;
		if (!table) {
			return;
		}
		count = table->m_racerCount;
		key = p_car->m_unk0x1e8;
		for (i = 0; i < count; i++) {
			if (table->m_racers[i].m_racer == key) {
				goto found;
			}
		}
		racer = 0;
	store:
		m_unk0x68 = racer;
	}
	m_unk0x64 = p_car;
	camera = p_car->m_unk0xa8;
	m_unk0x6c = camera;
	FUN_004302c0(camera->m_unk0x1c8);
	arrow = m_arrow;
	if (arrow) {
		FUN_inline_SetArrowCamera(arrow, 0, m_unk0x6c);
	}
	m_unk0x1f4 = 0.0f;
	m_unk0x1f8 = 1.0f;
	m_unk0x200 = 0.5f / (float) tan(m_unk0x6c->m_unk0x1d0 * 0.5f);
	m_unk0x58 = 0;
	m_unk0x5c = 0;
	m_unk0x204 = 0.5f / (float) tan(m_unk0x6c->m_unk0x1d4 * 0.5f);
	height = m_unk0x64->m_unk0x190;
	m_unk0x1bc = height;
	m_unk0x1a4 = 0;
	m_unk0x1a8 = 0;
	if (g_unk0x53e3c0->m_unk0x08 == 5) {
		sHudRecord* record = (sHudRecord*) g_unk0x53e3bc->FUN_inline_Records()->FUN_0040afc0(g_unk0x53e3c0->m_unk0x0c, g_unk0x53e3c0->m_unk0x10);
		m_unk0x1c0 = record->m_unk0x14;
		m_unk0x1c4 = -1.0f;
	}
	m_unk0x1d0 = -1;
	if (m_flags & 4) {
		m_flags &= ~4;
	}
	return;
found:
	racer = &table->m_racers[i];
	goto store;
}

// FUNCTION: LEGORACERS2 0x42f600
void cHud::FUN_0042f600()
{
	FUN_00432d90();
	m_unk0x58 = 7;
}

// FUNCTION: LEGORACERS2 0x42f620
void cHud::FUN_0042f620()
{
	int i;
	switch (m_unk0x58) {
	case 4: {
		if (m_manager->m_unk0x3d0 != 0 || g_unk0x554450 != 4 || g_unk0x554474->m_unk0x60 != 0) {
			return;
		}
		int place = m_unk0x68->m_place;
		sFont* font = g_unk0x5544c4->m_unk0x0c;
		int message;
		if (place > 3 || place == g_unk0x53e3c0->m_numPlayers) {
			message = 0x24;
		}
		else if (place == 1) {
			message = 0x21;
		}
		else if (place == 2) {
			message = 0x22;
		}
		else if (place == 3) {
			message = 0x23;
		}
		else {
			message = -1;
		}
		if (message != -1) {
			m_texts[0]->FUN_004b3e40(font);
			m_texts[0]->FUN_004b3b10(message, 1, 0);
			cHudManager* m1 = m_manager;
			m_texts[0]->FUN_004b3e50(m1->m_positions.FUN_0042dd40(0x32)->m_x);
			cHudManager* m2 = m_manager;
			m_texts[0]->FUN_004b3d40(m2->m_positions.FUN_0042dd40(0x31), -1);
			m_texts[0]->FUN_004b3e10(4);
		}
		if (place + 0x2b != -1) {
			m_texts[1]->FUN_004b3e40(font);
			m_texts[1]->FUN_004b3b10(place + 0x2b, 1, 0);
			cHudManager* m3 = m_manager;
			m_texts[1]->FUN_004b3d40(m3->m_positions.FUN_0042dd40(0x33), -1);
			m_texts[1]->FUN_004b3e10(4);
		}
		if (g_unk0x53e3c0->m_unk0x00 == 2) {
			FUN_004307a0();
			return;
		}
		m_texts[3]->FUN_004b3e40(font);
		m_texts[3]->FUN_004b3b10(0x25, 1, 0);
		cHudManager* m4 = m_manager;
		m_texts[3]->FUN_004b3d40(m4->m_positions.FUN_0042dd40(0x34), -1);
		m_texts[3]->FUN_004b3e10(4);
		m_texts[4]->FUN_004b3e40(font);
		m_texts[4]->FUN_004b3b10(0x26, 1, 0);
		cHudManager* m5 = m_manager;
		m_texts[4]->FUN_004b3d40(m5->m_positions.FUN_0042dd40(0x36), -1);
		m_texts[4]->FUN_004b3e10(4);
		float scale = 0.8f;
		if (g_unk0x53e3c0->m_unk0x00 != 1) {
			scale = 1.0f;
		}
		sHudStats* stats = FUN_inline_Stats(m_unk0x68);
		sLapTimeString time(stats->m_unk0x60 + stats->m_unk0x5c, 0x3a);
		m_texts[5]->FUN_004b3e40(font);
		m_texts[5]->FUN_004b3e50(scale);
		m_texts[5]->FUN_004b3b70(time.m_text, 0xd, 0);
		cHudManager* m6 = m_manager;
		m_texts[5]->FUN_004b3d40(m6->m_positions.FUN_0042dd40(0x35), -1);
		m_texts[5]->FUN_004b3e10(4);
		float* lapTimes = stats->m_unk0x7c;
		int laps = stats->m_unk0x78;
		if (laps > 9) {
			laps = 9;
		}
		cHudManager* m7 = m_manager;
		sVec2 pos = *m7->m_positions.FUN_0042dd40(0x37);
		float step = 0.055f;
		if (g_unk0x53e3c0->m_unk0x00 != 1) {
			step = 0.04f;
		}
		if (laps > 0) {
			cOverlayText** text = &m_texts[6];
			do {
				time.FUN_004c16a0(*lapTimes);
				(*text)->FUN_004b3e40(font);
				(*text)->FUN_004b3e50(scale);
				(*text)->FUN_004b3b70(time.m_text, 0xd, 0);
				(*text)->FUN_004b3d40(&pos, -1);
				(*text)->FUN_004b3e10(4);
				pos.m_y += step;
				text++;
				lapTimes++;
				laps--;
			} while (laps != 0);
		}
		break;
	}
	case 1: {
			sFont* font = g_unk0x5544c4->m_unk0x0c;
			m_texts[0]->FUN_004b3e40(font);
			m_texts[0]->FUN_004b3e10(4);
			m_texts[0]->FUN_004b3b10(0x20, 0, 0);
			cHudManager* m8 = m_manager;
			m_texts[0]->FUN_004b3d40(m8->m_positions.FUN_0042dd40(0x27), -1);
			cHudManager* m9 = m_manager;
			m_texts[0]->FUN_004b3e50(m9->m_positions.FUN_0042dd40(0x28)->m_x);
			FUN_00430f60();
			cHudManager* m10 = m_manager;
			float scale = m10->m_positions.FUN_0042dd40(0x2c)->m_x;
			m_texts[1]->FUN_004b3e50(scale);
			m_texts[2]->FUN_004b3e50(scale);
			m_texts[3]->FUN_004b3e50(scale);
			FUN_00430090();
			if (m_manager->m_unk0x3d0 != (void*) 1 && g_unk0x53e3c0->m_unk0x08 != 5) {
				for (i = 0; i < 5; i++) {
					m_sprites[3 + i]->FUN_004b2e20(1);
				}
				FUN_00431f10(0);
			}
			if (g_unk0x53e3c0->m_unk0x04) {
				m_sprites[9]->FUN_004b2e20(1);
				m_texts[16]->FUN_004b3e40(font);
				m_texts[16]->FUN_004b3e10(4);
				cHudManager* m11 = m_manager;
				sVec2 pos = *m11->m_positions.FUN_0042dd40(8);
				cHudManager* m12 = m_manager;
				pos += *m12->m_positions.FUN_0042dd40(0x2d);
				m_texts[16]->FUN_004b3d40(&pos, -1);
				cHudManager* m13 = m_manager;
				m_texts[16]->FUN_004b3e50(m13->m_positions.FUN_0042dd40(0x2e)->m_x);
				FUN_004321f0();
			}
			if (m_manager->m_unk0x3d0 == 0 && g_unk0x554450 == 4) {
				m_texts[4]->FUN_004b3e40(font);
				m_texts[5]->FUN_004b3e40(font);
				m_texts[6]->FUN_004b3e40(font);
				m_texts[7]->FUN_004b3e40(font);
				m_texts[8]->FUN_004b3e40(font);
				m_texts[9]->FUN_004b3e40(font);
				m_texts[4]->FUN_004b3e10(4);
				m_texts[5]->FUN_004b3e10(4);
				m_texts[6]->FUN_004b3e10(4);
				m_texts[7]->FUN_004b3e10(4);
				m_texts[8]->FUN_004b3e10(4);
				m_texts[9]->FUN_004b3e10(4);
				m_texts[4]->FUN_004b3b10(0x1d, 0, 0);
				m_texts[6]->FUN_004b3b10(0x1e, 0, 0);
				m_texts[8]->FUN_004b3b10(0x1f, 0, 0);
				cHudManager* m14 = m_manager;
				m_texts[4]->FUN_004b3d40(m14->m_positions.FUN_0042dd40(0x18), -1);
				cHudManager* m15 = m_manager;
				m_texts[5]->FUN_004b3d40(m15->m_positions.FUN_0042dd40(0x19), -1);
				cHudManager* m16 = m_manager;
				m_texts[6]->FUN_004b3d40(m16->m_positions.FUN_0042dd40(0x1a), -1);
				cHudManager* m17 = m_manager;
				m_texts[7]->FUN_004b3d40(m17->m_positions.FUN_0042dd40(0x1b), -1);
				cHudManager* m18 = m_manager;
				m_texts[8]->FUN_004b3d40(m18->m_positions.FUN_0042dd40(0x1c), -1);
				cHudManager* m19 = m_manager;
				m_texts[9]->FUN_004b3d40(m19->m_positions.FUN_0042dd40(0x1d), -1);
				cHudManager* m20 = m_manager;
				float timeScale = m20->m_positions.FUN_0042dd40(0x1e)->m_x;
				m_texts[4]->FUN_004b3e50(timeScale);
				m_texts[5]->FUN_004b3e50(timeScale);
				m_texts[6]->FUN_004b3e50(timeScale);
				m_texts[7]->FUN_004b3e50(timeScale);
				m_texts[8]->FUN_004b3e50(timeScale);
				m_texts[9]->FUN_004b3e50(timeScale);
				FUN_00430ad0();
				FUN_00430d20();
				cHudManager* m21 = m_manager;
				float placeScale = m21->m_positions.FUN_0042dd40(0x20)->m_x;
				cOverlayText* last = m_texts[6];
				float gap = font->m_unk0x28 * font->m_unk0x14 * placeScale;
				sVec2 pos = *(sVec2*) &last->m_desc.m_x;
				pos.m_x = (gap + gap) + (last->m_width + pos.m_x);
				m_texts[10]->FUN_004b3e40(font);
				m_texts[10]->FUN_004b3e10(4);
				m_texts[10]->FUN_004b3d40(&pos, -1);
				m_texts[10]->FUN_004b3e50(placeScale);
				FUN_004309c0();
				m_texts[11]->FUN_004b3e40(font);
				m_texts[11]->FUN_004b3e10(4);
				cHudManager* m22 = m_manager;
				m_texts[11]->FUN_004b3d40(m22->m_positions.FUN_0042dd40(0x21), -1);
				cHudManager* m23 = m_manager;
				m_texts[11]->FUN_004b3e50(m23->m_positions.FUN_0042dd40(0x22)->m_x);
				FUN_00430ee0();
				cHudManager* m24 = m_manager;
				m_sprites[17]->FUN_004b2e40(m24->m_positions.FUN_0042dd40(0xe));
				m_sprites[17]->FUN_004b2f30((sVec2*) ((char*) m_manager + 0x3e4));
				m_sprites[17]->FUN_004b2e20(1);
				FUN_0042d6e0();
				for (i = 0; i < g_unk0x53e3c0->m_numPlayers; i++) {
					m_sprites[18 + i]->FUN_004b3050(0);
				}
				if (g_unk0x53e3c0->m_unk0x08 == 5) {
					return;
				}
				m_sprites[14]->FUN_004b2e20(1);
				*(sHudTexRect*) &m_sprites[14]->m_desc.m_texture = *g_unk0x554488->FUN_inline_Entry(7);
				m_sprites[14]->FUN_004b3050(0xff);
				m_sprites[15]->FUN_004b2e20(1);
				*(sHudTexRect*) &m_sprites[15]->m_desc.m_texture = *g_unk0x554488->FUN_inline_Entry(7);
				m_sprites[15]->FUN_004b3050(0);
				return;
			}
			if (g_unk0x554450 == 5) {
				cHudManager* m25 = m_manager;
				m_sprites[17]->FUN_004b2e40(m25->m_positions.FUN_0042dd40(0x3a));
				m_sprites[17]->FUN_004b2f30((sVec2*) ((char*) m_manager + 0x3e4));
				m_sprites[17]->FUN_004b2e20(1);
				FUN_0042d6e0();
				for (i = 0; i < g_unk0x53e3c0->m_numPlayers; i++) {
					m_sprites[18 + i]->FUN_004b2e20(1);
					m_sprites[18 + i]->FUN_004b3050(0);
				}
				m_sprites[14]->FUN_004b2e20(1);
				*(sHudTexRect*) &m_sprites[14]->m_desc.m_texture = *g_unk0x554488->FUN_inline_Entry(7);
				m_sprites[14]->FUN_004b3050(0xff);
				m_sprites[15]->FUN_004b2e20(1);
				*(sHudTexRect*) &m_sprites[15]->m_desc.m_texture = *g_unk0x554488->FUN_inline_Entry(7);
				m_sprites[15]->FUN_004b3050(0);
				m_texts[11]->FUN_004b3e40(font);
				m_texts[11]->FUN_004b3e10(4);
				cHudManager* m26 = m_manager;
				m_texts[11]->FUN_004b3d40(m26->m_positions.FUN_0042dd40(0x3c), -1);
				cHudManager* m27 = m_manager;
				m_texts[11]->FUN_004b3e50(m27->m_positions.FUN_0042dd40(0x22)->m_x);
				FUN_00430ee0();
				return;
			}
			if (g_unk0x554450 == 6) {
				m_texts[4]->FUN_004b3e40(font);
				m_texts[5]->FUN_004b3e40(font);
				m_texts[4]->FUN_004b3e10(4);
				m_texts[5]->FUN_004b3e10(4);
				m_texts[4]->FUN_004b3b10(0x89, 0, 0);
				cHudManager* m28 = m_manager;
				m_texts[4]->FUN_004b3d40(m28->m_positions.FUN_0042dd40(0x3f), -1);
				cHudManager* m29 = m_manager;
				m_texts[5]->FUN_004b3d40(m29->m_positions.FUN_0042dd40(0x3d), -1);
				cHudManager* m30 = m_manager;
				m_texts[4]->FUN_004b3e50(m30->m_positions.FUN_0042dd40(0x40)->m_x);
				cHudManager* m31 = m_manager;
				m_texts[5]->FUN_004b3e50(m31->m_positions.FUN_0042dd40(0x3e)->m_x);
				FUN_00430b80();
			}
		break;
	}
	}
}

// FUNCTION: LEGORACERS2 0x430090
void cHud::FUN_00430090()
{
	if (g_unk0x53e3c0->m_unk0x04) {
		sMedals count = g_unk0x554484->m_medals;
		sFont* font = g_unk0x5544c4->m_unk0x0c;
		m_texts[1]->FUN_004b3e40(font);
		m_texts[2]->FUN_004b3e40(font);
		m_texts[3]->FUN_004b3e40(font);
		m_texts[1]->FUN_004b3e10(4);
		m_texts[2]->FUN_004b3e10(4);
		m_texts[3]->FUN_004b3e10(4);
		int i;
		for (i = 0; i < 3; i++) {
			int index;
			int key;
			switch (i) {
			case 1:
				index = 2;
				key = 1;
				break;
			case 2:
				index = 3;
				key = 2;
				break;
			default:
				index = 1;
				key = 0;
				break;
			}
			char buffer[12];
			sprintf(buffer, "%d", count.FUN_00410f50(key));
			m_texts[index]->FUN_004b3b70(buffer, 4, 0);
		}
		cHudManager* m1 = m_manager;
		sVec2 pos = *m1->m_positions.FUN_0042dd40(0);
		cHudManager* m2 = m_manager;
		pos += *m2->m_positions.FUN_0042dd40(0x29);
		m_texts[1]->FUN_004b3d40(&pos, -1);
		cHudManager* m3 = m_manager;
		pos = *m3->m_positions.FUN_0042dd40(2);
		cHudManager* m4 = m_manager;
		pos += *m4->m_positions.FUN_0042dd40(0x2a);
		m_texts[2]->FUN_004b3d40(&pos, -1);
		cHudManager* m5 = m_manager;
		pos = *m5->m_positions.FUN_0042dd40(4);
		cHudManager* m6 = m_manager;
		pos += *m6->m_positions.FUN_0042dd40(0x2b);
		m_texts[3]->FUN_004b3d40(&pos, -1);
		for (int j = 0; j < 3; j++) {
			int sprite;
			int rect;
			int key;
			switch (j) {
			case 1:
				sprite = 1;
				rect = 2;
				key = 1;
				break;
			case 2:
				sprite = 2;
				rect = 4;
				key = 2;
				break;
			default:
				rect = 0;
				sprite = 0;
				key = 0;
				break;
			}
			if (count.FUN_00410e70(key) == 0) {
				rect++;
			}
			*(sHudTexRect*) &m_sprites[sprite]->m_desc.m_texture = *g_unk0x554488->FUN_inline_Entry(rect);
			m_sprites[sprite]->FUN_004b2e20(1);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4302c0
void cHud::FUN_004302c0(int p_value)
{
	int i;
	for (i = 0; i < 0x3b; i++) {
		if (m_sprites[i]) {
			m_sprites[i]->m_desc.m_viewport = p_value;
		}
	}
	for (i = 0; i < 0x11; i++) {
		if (m_texts[i]) {
			m_texts[i]->m_desc.m_viewport = p_value;
		}
	}
}


// FUNCTION: LEGORACERS2 0x430300
int cHud::VTable0x18(float p_time)
{
	int result = 0;
	int i;
	switch (m_unk0x58) {
	case 0: {
		sUnk0x554474* race = g_unk0x554474;
		if (g_unk0x554450 == 4) {
			if (race->m_state == 1) {
				if (race->m_unk0x6c->m_state <= 2) {
					goto finish;
				}
			}
			else if (race->m_state != 2) {
				goto finish;
			}
		}
		m_unk0x5c = 0;
		if (race != 0 && race->m_unk0x60 != 0) {
			m_unk0x58 = 6;
			FUN_0042f620();
			goto finish;
		}
		m_unk0x58 = 1;
		FUN_0042f620();
		goto finish;
	}
	case 1:
		m_unk0x5c = p_time + m_unk0x5c;
		p_time = m_unk0x5c * g_unk0x56bc78;
		if (p_time >= 1.0f) {
			cHudArrow* arrow = m_arrow;
			p_time = 1.0f;
			m_unk0x5c = 0;
			m_unk0x58 = 2;
			if (arrow) {
				FUN_inline_SetHidden(arrow, 1);
			}
		}
		for (i = 0; i < 0x11; i++) {
			if (m_texts[i]) {
				m_texts[i]->FUN_004b3e00(FUN_inline_FloatToInt(p_time * 255.0f));
			}
		}
		for (i = 0; i < 0x3b; i++) {
			if (m_sprites[i]) {
				if (i != 0x22) {
					m_sprites[i]->FUN_004b3050(FUN_inline_FloatToInt(p_time * 255.0f));
				}
				else {
					m_sprites[i]->FUN_004b3050(FUN_inline_FloatToInt(p_time * 128.0f));
				}
			}
		}
		goto finish;
	case 2:
		m_unk0x5c = p_time + m_unk0x5c;
		if (m_manager->m_unk0x3d0 == 0 && g_unk0x554450 == 4) {
			int state = g_unk0x554474->m_unk0x6c->m_state;
			if (state > 2 && state < 5) {
				FUN_004310a0(p_time);
			}
			else if (state == 5) {
				m_unk0x58 = 3;
				m_unk0x5c = 0;
			}
		}
		else {
			m_unk0x58 = 3;
			m_unk0x5c = 0;
		}
		break;
	case 3:
		m_unk0x5c = p_time + m_unk0x5c;
		if (m_manager->m_unk0x3d0 == 0 && g_unk0x554450 == 4) {
			int place = FUN_004309c0();
			if (place <= g_unk0x53e3c0->m_unk0x14) {
				FUN_00430ad0();
				FUN_00430ee0();
				FUN_00430f60();
				FUN_004310a0(p_time);
				FUN_0042d6e0();
				FUN_00431f10(p_time);
				FUN_004321f0();
				FUN_00432310(p_time);
				FUN_004328d0();
				FUN_00432ae0();
				FUN_00430bf0(p_time);
			}
			else {
				FUN_00432d90();
				m_unk0x58 = 4;
				m_unk0x5c = 0;
				FUN_0042f620();
			}
		}
		else if (g_unk0x554450 == 5) {
			if (g_unk0x554478->m_state < 4) {
				if (g_unk0x53e3c0->m_numPlayers == 2) {
					FUN_004310a0(p_time);
				}
				FUN_0042d6e0();
				FUN_00430f60();
				FUN_00431f10(p_time);
				FUN_00432310(p_time);
				FUN_00430ee0();
			}
			else {
				FUN_00432d90();
				m_unk0x58 = 4;
			}
		}
		else if (g_unk0x554450 == 6) {
			FUN_00430f60();
			FUN_00430b80();
			FUN_004321f0();
			g_unk0x5544b4->FUN_00498100();
		}
		else {
			FUN_00430f60();
			FUN_00431f10(p_time);
			FUN_004321f0();
			FUN_004310a0(p_time);
		}
		break;
	case 6:
		if (m_manager->m_unk0x3d0 != 0) {
			goto finish;
		}
		if (m_unk0x68->m_lap <= g_unk0x53e3c0->m_unk0x14) {
			goto finish;
		}
		FUN_00432d90();
		m_unk0x58 = 4;
		m_unk0x5c = 0;
		FUN_0042f620();
		for (i = 0; i < 0x11; i++) {
			if (m_texts[i]) {
				m_texts[i]->FUN_004b3e00(0xff);
			}
		}
		break;
	case 4:
		m_unk0x5c = p_time + m_unk0x5c;
		if (m_manager->m_unk0x3d0 == 0) {
			int done;
			if (g_unk0x53e3c0->m_unk0x00 == 2 && g_unk0x554450 == 4) {
				FUN_004307a0();
			}
			if (g_unk0x554450 == 4) {
				sUnk0x554474* race = g_unk0x554474;
				done = race->m_state == 6;
				if (race->m_unk0x60 != 0) {
					break;
				}
			}
			else {
				done = g_unk0x554478->m_state == 6;
			}
			if (done) {
				m_texts[2]->FUN_004b3e40(g_unk0x5544c4->m_unk0x0c);
				m_texts[2]->FUN_004b3b10(0x2b, 1, 0);
				cHudManager* mgr = m_manager;
				m_texts[2]->FUN_004b3e50(mgr->m_positions.FUN_0042dd40(0x39)->m_x);
				cHudManager* mgr2 = m_manager;
				m_texts[2]->FUN_004b3d40(mgr2->m_positions.FUN_0042dd40(0x38), -1);
				m_texts[2]->FUN_004b3e10(4);
				m_unk0x58 = 5;
				m_unk0x5c = 0;
			}
		}
		break;
	default:
		goto finish;
	}
	result = 1;
	// match-only: every exit jumps here so that VC6 reloads `result` from its stack slot at each exit,
	// as the original does (a direct `return result;` is constant-propagated). Was a volatile device.
finish:
	return result;
}

// FUNCTION: LEGORACERS2 0x4307a0
void cHud::FUN_004307a0()
{
	int count = g_unk0x53e3c0->m_numPlayers;
	sVec2 namePos = *m_manager->m_positions.FUN_0042dd40(0x35);
	sVec2 timePos = *m_manager->m_positions.FUN_0042dd40(0x37);
	cCheckPointSupervisor* table = g_unk0x554474->m_unk0x64;
	sFont* font = g_unk0x5544c4->m_unk0x0c;
	// The matching racer and player persist across places (the original leaves them stale when nobody
	// finished in a given place).
	sHudRacer* finisher = 0;
	sPlayerSlot* player = 0;
	for (int i = 0; i < count; i++) {
		cHudCar** car = ((cHudCar**) g_unk0x53e3c0->m_players);
		for (int n = 0; n < count; n++, car++) {
			sHudRacer* racer = 0;
			for (int k = 0; k < table->m_racerCount; k++) {
				if (table->m_racers[k].m_racer == (*car)->m_unk0x1e8) {
					racer = &table->m_racers[k];
					break;
				}
			}
			if (racer->m_place == i + 1) {
				finisher = racer;
				player = 0;
				for (int k = 0; k < 8; k++) {
					if (g_unk0x5544b0->m_players[k].m_id == (*car)->m_unk0x5c) {
						player = &g_unk0x5544b0->m_players[k];
						break;
					}
				}
			}
		}
		m_texts[3 + i]->FUN_004b3e40(font);
		m_texts[3 + i]->FUN_004b3980((const wchar_t*) player->m_name, 1, 0);
		m_texts[3 + i]->FUN_004b3d40(&namePos, -1);
		m_texts[3 + i]->FUN_004b3e10(4);
		namePos.m_y += 0.05f;
		sLapTimeString time(FUN_inline_Stats(finisher)->m_unk0x60 + FUN_inline_Stats(finisher)->m_unk0x5c, 0x3a);
		m_texts[11 + i]->FUN_004b3e40(font);
		m_texts[11 + i]->FUN_004b3b70(time.m_text, 5, 0);
		m_texts[11 + i]->FUN_004b3d40(&timePos, -1);
		m_texts[11 + i]->FUN_004b3e10(4);
		timePos.m_y += 0.05f;
	}
}

// GLOBAL: LEGORACERS2 0x56bd24
char g_unk0x56bd24[0x10];

// FUNCTION: LEGORACERS2 0x4309c0
int cHud::FUN_004309c0()
{
	int place = m_unk0x68->m_lap;
	char* out = g_unk0x56bd24;
	int count = 2;
	if (g_unk0x53e3c0->m_unk0x08 == 5) {
		count = 1;
	}
	for (int part = 0; part < count; part++) {
		int value;
		if (part == 0) {
			value = place;
		}
		else {
			*out++ = '/';
			value = g_unk0x53e3c0->m_unk0x14;
		}
		int digits[3];
		digits[0] = 0;
		digits[1] = 0;
		digits[2] = 0;
		int n = 0;
		int* d = digits;
		do {
			*d = value % 10;
			value /= 10;
			if (value == 0) {
				break;
			}
			n++;
			d++;
		} while (n < 3);
		bool started = false;
		for (int j = 2; j >= 0; j--) {
			if (digits[j] != 0 || started || j == 0) {
				started = true;
				*out++ = (char) digits[j] + '0';
			}
		}
	}
	*out = 0;
	m_texts[10]->FUN_004b3b70(g_unk0x56bd24, 0xc, 0);
	return place;
}

// FUNCTION: LEGORACERS2 0x430ad0
void cHud::FUN_00430ad0()
{
	sHudStats* stats = FUN_inline_Stats(m_unk0x68);
	sLapTimeString time(0.0f, 0x3a);
	m_manager->m_positions.FUN_0042dd40(0x1e);
	for (int i = 0; i < 3; i++) {
		float value;
		int index;
		switch (i) {
		case 1:
			value = stats->m_unk0x68 + stats->m_unk0x64;
			index = 7;
			break;
		case 2:
			if (stats->m_unk0x84 == 0) {
				value = 0.0f;
			}
			else {
				value = *stats->m_unk0x88;
			}
			index = 9;
			break;
		default:
			value = stats->m_unk0x60 + stats->m_unk0x5c;
			index = 5;
			break;
		}
		time.FUN_004c16a0(value);
		m_texts[index]->FUN_004b3b70(time.m_text, 0xc, 0);
	}
}

// FUNCTION: LEGORACERS2 0x430b80
void cHud::FUN_00430b80()
{
	sLapTimeString time(0.0f, 0x3a);
	time.FUN_004c16a0(FUN_inline_Float(g_unk0x5544b4->m_unk0x64));
	m_texts[5]->FUN_004b3b70(time.m_text, 4, 0);
	cHudManager* mgr = m_manager;
	m_texts[5]->FUN_004b3e50(FUN_inline_Float(mgr->m_positions.FUN_0042dd40(0x3e)->m_x));
}

// FUNCTION: LEGORACERS2 0x430bf0
void cHud::FUN_00430bf0(float p_time)
{
	if (g_unk0x53e3c0->m_unk0x08 == 5) {
		if (m_unk0x1c4 < 0.0f) {
			sHudRacer* racer = m_unk0x64->m_unk0x120;
			unsigned int flags = racer->m_flags;
			if ((flags & 4) && (flags & 8)) {
				float best = FUN_inline_Stats(racer)->m_unk0x6c;
				if (m_unk0x1c0 < 0.0f || best < m_unk0x1c0) {
					m_unk0x1c0 = best;
					m_unk0x1c4 = g_unk0x53075c;
					cOverlayText* text = m_texts[14];
					text->FUN_004b3e40(g_unk0x5544c4->m_unk0x0c);
					text->FUN_004b3e10(4);
					cHudManager* m1 = m_manager;
					text->FUN_004b3e50(m1->m_positions.FUN_0042dd40(0x26)->m_x);
					text->FUN_004b3b10(0x140, 0x49, 0);
					cHudManager* m2 = m_manager;
					text->FUN_004b3d40(m2->m_positions.FUN_0042dd40(0x25), -1);
				}
			}
		}
		else {
			p_time = m_unk0x1c4 - p_time;
			m_unk0x1c4 = p_time;
			if (p_time < 0.0f) {
				m_texts[14]->FUN_004b3b10(-1, 0, 0);
				FUN_00430d20();
				return;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x430d20
void cHud::FUN_00430d20()
{
	if (g_unk0x53e3c0->m_unk0x08 == 5) {
		sFont* font = g_unk0x5544c4->m_unk0x0c;
		m_texts[12]->FUN_004b3e40(font);
		m_texts[13]->FUN_004b3e40(font);
		m_texts[12]->FUN_004b3e10(4);
		m_texts[13]->FUN_004b3e10(4);
		cHudManager* m1 = m_manager;
		sVec2 start = *m1->m_positions.FUN_0042dd40(0x23);
		cHudManager* m2 = m_manager;
		sVec2 end = *m2->m_positions.FUN_0042dd40(0x24);
		m_texts[12]->FUN_004b3d40(&start, -1);
		m_texts[13]->FUN_004b3d40(&end, -1);
		cHudManager* m3 = m_manager;
		float scale = m3->m_positions.FUN_0042dd40(0x1e)->m_x;
		m_texts[12]->FUN_004b3e50(scale);
		m_texts[13]->FUN_004b3e50(scale);
		sHudRecord record = *(sHudRecord*) g_unk0x53e3bc->FUN_inline_Records()->FUN_0040afc0(g_unk0x53e3c0->m_unk0x0c, g_unk0x53e3c0->m_unk0x10);
		sLapTimeString time(record.m_unk0x14, 0x3a);
		m_texts[13]->FUN_004b3b70(time.m_text, 0xc, 0);
		m_texts[12]->FUN_004b3980((const wchar_t*) &record, 8, 0);
		float width = m_texts[12]->m_width;
		float available = (end.m_x - start.m_x) - 0.01f;
		if (width > available) {
			scale = (available / width) * scale;
		}
		m_texts[12]->FUN_004b3e50(scale);
		m_texts[12]->FUN_004b3b10(-1, 0, 0);
		if (!(record.m_unk0x14 < 0.0f)) {
			m_texts[12]->FUN_004b3980((const wchar_t*) &record, 8, 0);
		}
	}
}

// FUNCTION: LEGORACERS2 0x430ee0
void cHud::FUN_00430ee0()
{
	if (g_unk0x53e3c0->m_unk0x08 != 5) {
		int index;
		if (g_unk0x53e3c0->m_unk0x08 == 3) {
			cBattleManager* bm = g_unk0x554478;
			index = bm->FUN_00406980(m_unk0x64);
		}
		else {
			index = m_unk0x68->m_place;
		}
		sHudTexRect* rect = g_unk0x554488->FUN_inline_Entry(30 + index);
		*(sHudTexRect*) &m_sprites[13]->m_desc.m_texture = *rect;
		m_sprites[13]->FUN_004b2e20(1);
		int id = FUN_00432e00(index);
		m_texts[11]->FUN_004b3b10(id, 8, 0);
	}
}

// FUNCTION: LEGORACERS2 0x430f60
void cHud::FUN_00430f60()
{
	sVec3* velocity = m_unk0x64->m_unk0x1e8->FUN_inline_Velocity();
	float speed = (float) sqrt(velocity->FUN_inline_LengthSq()) * g_unk0x530730;
	if (speed < m_unk0x1f4) {
		m_unk0x1f8 = g_unk0x5790d4 + m_unk0x1f8;
	}
	else if (speed > m_unk0x1f4) {
		m_unk0x1f8 = g_unk0x5790d4 + m_unk0x1f8;
	}
	else {
		m_unk0x1f8 = 0;
	}
	if (m_unk0x1f8 > 0.15f) {
		m_unk0x1f4 = speed;
		m_unk0x1f8 = 0;
	}
	int value;
	if (m_unk0x64->m_unk0xdc < 4) {
		value = FUN_inline_FloatToInt(m_unk0x1f4);
	}
	else {
		value = 0;
	}
	sUnk0x554488* table = g_unk0x554488;
	int digit = 2;
	sOverlaySprite** sprite = &m_sprites[12];
	while (1) {
		*(sHudTexRect*) &(*sprite)->m_desc.m_texture = *table->FUN_inline_Entry(30 + value % 10);
		(*sprite)->FUN_004b2e20(1);
		if (digit < 1) {
			break;
		}
		sprite--;
		value /= 10;
		digit--;
		if (digit < 0) {
			break;
		}
	}
}

// GLOBAL: LEGORACERS2 0x530748
const float g_unk0x530748 = 10.0f;

// GLOBAL: LEGORACERS2 0x53074c
const float g_unk0x53074c = 0.5f;

// GLOBAL: LEGORACERS2 0x530750
const float g_unk0x530750 = 0.2f;




// The chase offset of the arrow in front of the camera for the three camera settings.
static inline void FUN_inline_ChaseOffset(sVec3* p_offset, int p_setting)
{
	switch (p_setting) {
	case 2:
		*p_offset = g_unk0x56bbd0;
		break;
	case 1:
		*p_offset = g_unk0x56bbe0;
		break;
	case 0:
		*p_offset = g_unk0x56bb78;
		break;
	}
}

// The cMobileBody part (+0x58) of a game object, as a byte-offset cast: the original makes no null test here.
static inline cMobileBody* FUN_inline_Mobile(void* p_object)
{
	return (cMobileBody*) ((char*) p_object + 0x58);
}

// Sets column p_c of a matrix (by-value floats: the copies go through the FPU).
static inline void FUN_inline_SetColumn(sMatrix33& p_m, int p_c, float p_x, float p_y, float p_z)
{
	p_m.m_m[0][p_c] = p_x;
	p_m.m_m[1][p_c] = p_y;
	p_m.m_m[2][p_c] = p_z;
}

// FUNCTION: LEGORACERS2 0x4310a0
void cHud::FUN_004310a0(float p_time)
{
	sMatrix33 camMatrix;
	sVec3* pos;
	sVec3 camPos;
	if (g_unk0x554470->m_unk0x17c->m_active & 0x400) {
		camMatrix = *FUN_inline_Mobile(m_unk0x64->m_unk0x1e8)->GetMatrix();
		camPos = *FUN_inline_Mobile(m_unk0x64->m_unk0x1e8)->GetPos();
	}
	else {
		camMatrix = *FUN_inline_Mobile(m_unk0x6c)->GetMatrix();
		camPos = *FUN_inline_Mobile(m_unk0x6c)->GetPos();
	}

	// What the arrow points at: delta is the vector to it, targetPos / targetMatrix its placement.
	sVec3 delta;
	sVec3 targetPos;
	sMatrix33 targetMatrix;
	float dist;
	int targetIndex;
	float threshold;
	cUnk0x55447c* game; // match-only: the object is loaded before the argument (G5)
	switch (g_unk0x53e3c0->m_unk0x08) {
	case 7:
		game = g_unk0x55447c;
		if (game->FUN_0043abf0(&targetPos)) {
			delta = targetPos;
			delta -= *FUN_inline_Mobile(m_unk0x64->m_unk0x1e8)->GetPos();
			dist = (float) sqrt(delta.FUN_00431ef0(delta));
			targetIndex = 1;
			targetMatrix = *m_unk0x64->m_unk0x1e8->cObject::m_unk0x54->VTable0x18();
			threshold = 0.0f;
			FUN_inline_SetHidden(m_arrow, 1);
			break;
		}
		FUN_inline_SetHidden(m_arrow, 0);
		return;
	case 3: {
		cHudCar* target = g_unk0x554478->FUN_004067e0(m_unk0x64);
		delta = *FUN_inline_Mobile(target->m_unk0x1e8)->GetPos();
		delta -= *FUN_inline_Mobile(m_unk0x64->m_unk0x1e8)->GetPos();
		sVec3 direction = delta;
		dist = direction.FUN_004a4c80();
		targetIndex = 1;
		targetPos = *FUN_inline_Mobile(target->m_unk0x1e8)->GetPos();
		targetMatrix = *target->m_unk0x1e8->cObject::m_unk0x54->VTable0x18();
		threshold = target->m_unk0x1e8->m_unk0x48->m_unk0x08->m_radius;
		break;
	}
	default: {
		delta = *m_unk0x68->FUN_004bca80();
		dist = m_unk0x68->m_distance;
		targetIndex = m_unk0x68->m_nextCheckPoint;
		cCheckPoint* checkPoint = ((cCheckPointSupervisor*) g_unk0x554474->m_unk0x64)->m_checkPoints[targetIndex - 1];
		targetMatrix = *FUN_inline_Mobile(checkPoint)->GetMatrix();
		targetPos = checkPoint->m_gate.m_centre;
		threshold = checkPoint->m_radius;
		break;
	}
	}

	// Which state the arrow should be in: 2 if it is to hang at the target, 0 if next to the car.
	sVec3 view;
	int changed = 0;
	int wanted;
	if (g_unk0x554450 == 4 && g_unk0x554474->m_state != 2) {
		wanted = 0;
	}
	else if (g_unk0x554470->m_unk0x17c->m_active & 0x400) {
		wanted = 0;
	}
	else if (dist > 100.0f) {
		wanted = 0;
	}
	else {
		view.FUN_inline_Set(camMatrix.m_m[0][2], camMatrix.m_m[1][2], camMatrix.m_m[2][2]);
		float limit;
		float alignment;
		if (dist < threshold) {
			limit = 0.0f;
			// match-only: double locals. The original loads the three values onto the FPU stack once and keeps them
			// there (fchs in place); float locals are copy-propagated back to the matrix. No stores, same arithmetic.
			double x = targetMatrix.m_m[0][2];
			double y = targetMatrix.m_m[1][2];
			double z = targetMatrix.m_m[2][2];
			if ((float) ((delta.m_z * z + delta.m_y * y) + delta.m_x * x) < 0.0f) {
				x = -x;
				y = -y;
				z = -z;
			}
			alignment = (view.m_z * z + view.m_y * y) + view.m_x * x;
		}
		else {
			limit = 0.65f;
			alignment = (delta.m_z * view.m_z + delta.m_y * view.m_y) + view.m_x * delta.m_x;
		}
		if (alignment < limit) {
			wanted = 0;
		}
		else {
			wanted = 2;
		}
	}

	if (m_unk0x1b8 != targetIndex) {
		m_unk0x1b8 = targetIndex;
		if (m_unk0x1a8 == 2 && wanted == 2) {
			wanted = 1;
		}
	}
	if (m_unk0x1a8 != wanted) {
		changed = 1;
		m_unk0x1a8 = wanted != 0 ? 1 : 3;
	}

	// The new position of the arrow in arrowPos, its axes in right / up / forward.
	sVec3 arrowPos;
	sVec3 right;
	sVec3 up;
	sVec3 forward;
	int bob = 1;
	float bobSize = 0.0f;
	int state = m_unk0x1a8;
	if (state == 0) {
		bobSize = g_unk0x53074c;
		FUN_inline_ChaseOffset(&arrowPos, g_unk0x53e3c0->m_splitMode);
		if (g_unk0x554470->m_unk0x17c->m_active & 0x400) {
			arrowPos.FUN_inline_Set(camMatrix.m_m[0][2], 0.0f, camMatrix.m_m[2][2]);
			if (g_unk0x53e3c0->m_unk0x00 == 1) {
				arrowPos.m_x = arrowPos.m_x * 12.0f;
				arrowPos.m_z = arrowPos.m_z * 12.0f;
			}
			else {
				arrowPos.m_x = arrowPos.m_x * 25.0f;
				arrowPos.m_z = arrowPos.m_z * 25.0f;
			}
			arrowPos.m_x = camPos.m_x + arrowPos.m_x;
			arrowPos.m_y = camPos.m_y;
		}
		else {
			arrowPos.FUN_004a4e00(camMatrix);
			arrowPos.m_x = camPos.m_x + arrowPos.m_x;
			arrowPos.m_y = camPos.m_y + arrowPos.m_y;
		}
		arrowPos.m_z = camPos.m_z + arrowPos.m_z;

		if (g_unk0x554470->m_unk0x17c->m_active & 0x400) {
			up = sVec3C(0.0f, 1.0f, 0.0f);
		}
		else {
			up.FUN_inline_Set(camMatrix.m_m[0][1], camMatrix.m_m[1][1], camMatrix.m_m[2][1]);
		}
		float along = (delta.m_z * up.m_z + delta.m_y * up.m_y) + delta.m_x * up.m_x;
		sVec3 offset = up;
		forward = delta;
		offset *= along;
		forward -= offset;
		if ((forward.m_z * forward.m_z + forward.m_x * forward.m_x) + forward.m_y * forward.m_y > 0.001f) {
			forward.FUN_004a4c80();
		}
		else {
			forward.FUN_inline_Set(camMatrix.m_m[0][2], camMatrix.m_m[1][2], camMatrix.m_m[2][2]);
		}
		right.m_z = forward.m_y * up.m_x - forward.m_x * up.m_y;
		right.m_x = forward.m_z * up.m_y - forward.m_y * up.m_z;
		right.m_y = forward.m_x * up.m_z - forward.m_z * up.m_x;
	}
	else if (state == 2) {
		bobSize = g_unk0x530750;
		if (g_unk0x554450 == 4) {
			arrowPos = *FUN_inline_Mobile(m_arrow)->GetPos();
		}
		else {
			arrowPos = g_unk0x56bbc0;
			arrowPos.FUN_004a4e00(targetMatrix);
			arrowPos.m_x = targetPos.m_x + arrowPos.m_x;
			arrowPos.m_y = targetPos.m_y + arrowPos.m_y;
			arrowPos.m_z = targetPos.m_z + arrowPos.m_z;
		}
		up.FUN_inline_Set(camMatrix.m_m[0][2], 0.0f, camMatrix.m_m[2][2]);
		if (up.m_z * up.m_z + up.m_x * up.m_x > 0.001f) {
			up.FUN_004a4c80();
		}
		else {
			up = sVec3C(0.0f, 0.0f, 1.0f);
		}
		forward = sVec3C(0.0f, -1.0f, 0.0f);
		right = sVec3C(up.m_z, 0.0f, -up.m_x);
	}
	else {
		bob = 0;
		sVec3 goal = targetPos;
		if (state == 1) {
			if (g_unk0x554450 == 4) {
				view = g_unk0x56bd18;
			}
			else {
				view = g_unk0x56bbc0;
			}
			view.FUN_004a4e00(targetMatrix);
			view += goal;
		}
		else {
			FUN_inline_ChaseOffset(&view, g_unk0x53e3c0->m_splitMode);
			view.FUN_004a4e00(camMatrix);
			view.m_x = view.m_x + camPos.m_x;
			view.m_y = camPos.m_y + view.m_y;
			view.m_z = camPos.m_z + view.m_z;
		}
		arrowPos = *FUN_inline_Mobile(m_arrow)->GetPos();
		if (changed) {
			sVec3 flight = view;
			flight -= arrowPos;
			float length = (float) sqrt(flight.FUN_inline_LengthSqXzy());
			if (length > 0.001f) {
				flight.FUN_004a4c80();
			}
			else {
				flight = sVec3C(0.0f, 0.0f, 0.0f);
			}
			m_unk0x1ac = flight;
			m_unk0x1ac *= g_unk0x530744;
			m_unk0x1a4 = length * g_unk0x56bc70;
		}
		sVec3 step = m_unk0x1ac;
		step *= p_time;
		arrowPos += step;
		m_unk0x1a4 = m_unk0x1a4 - p_time;
		if (m_unk0x1a4 <= 0.0f) {
			m_unk0x1a4 = 0.0f;
			m_unk0x1a8 = m_unk0x1a8 != 1 ? 0 : 2;
		}
		up = sVec3C(0.0f, 1.0f, 0.0f);
		forward = goal;
		forward -= *FUN_inline_Mobile(m_arrow)->GetPos();
		forward.m_y = 0.0f;
		if (forward.m_z * forward.m_z + forward.m_x * forward.m_x > 0.001f) {
			forward.FUN_004a4c80();
		}
		else {
			forward = sVec3C(0.0f, 0.0f, 1.0f);
		}
		right = sVec3C(forward.m_z, 0.0f, -forward.m_x);
	}

	sMatrix33 orientation;
	FUN_inline_SetColumn(orientation, 0, right.m_x, right.m_y, right.m_z);
	FUN_inline_SetColumn(orientation, 1, up.m_x, up.m_y, up.m_z);
	FUN_inline_SetColumn(orientation, 2, forward.m_x, forward.m_y, forward.m_z);
	sQuat rotation;
	rotation.FUN_004a55f0(orientation);
	sQuat current = *FUN_inline_Mobile(m_arrow)->GetRot();
	rotation.FUN_004a5780(current, rotation, 0.9f);
	if (bob) {
		sVec3 offset;
		offset.m_x = 0.0f;
		offset.m_y = 0.0f;
		m_unk0x1a4 = g_unk0x530748 * p_time + m_unk0x1a4;
		offset.m_z = (float) sin(m_unk0x1a4) * bobSize;
		sMatrix33 bobMatrix;
		bobMatrix.FUN_004a4d30(&rotation);
		offset.FUN_004a4e00(bobMatrix);
		arrowPos.m_x = offset.m_x + arrowPos.m_x;
		arrowPos.m_y = offset.m_y + arrowPos.m_y;
		arrowPos.m_z = offset.m_z + arrowPos.m_z;
	}
	FUN_inline_Mobile(m_arrow)->SetPos(&arrowPos);
	FUN_inline_Mobile(m_arrow)->SetRot(&rotation);
	m_arrow->m_unk0x190 = m_unk0x1a8 == 0;
}

// FUNCTION: LEGORACERS2 0x431ef0
float sVec3::FUN_00431ef0(const sVec3& p_other) const
{
	return (p_other.m_x * m_x) + (p_other.m_y * m_y) + (p_other.m_z * m_z);
}

// GLOBAL: LEGORACERS2 0x530754
const float g_unk0x530754 = 1.0f;

// FUNCTION: LEGORACERS2 0x431f10
void cHud::FUN_00431f10(float p_time)
{
	if (g_unk0x53e3c0->m_unk0x08 != 5) {
		float target = m_unk0x64->m_unk0x190;
		if (target > m_unk0x1bc) {
			float value = g_unk0x530754 * p_time + m_unk0x1bc;
			m_unk0x1bc = value;
			if (value > target) {
				m_unk0x1bc = target;
			}
		}
		else if (target < m_unk0x1bc) {
			float value = m_unk0x1bc - g_unk0x530754 * p_time;
			m_unk0x1bc = value;
			if (value < target) {
				m_unk0x1bc = target;
			}
		}
		float fill = m_unk0x1bc;
		cHudManager* mgr = m_manager;
		sVec2 pos = *mgr->m_positions.FUN_0042dd40(6);
		mgr = m_manager;
		sVec2 size = *mgr->m_positions.FUN_0042dd40(7);
		size.m_x *= 0.2f;
		m_sprites[8]->FUN_004b2e20(0);
		for (int i = 0; i < 5; i++) {
			if (fill >= 0.2f) {
				m_sprites[3 + i]->FUN_004b2f30(&size);
				*(sHudTexRect*) &m_sprites[3 + i]->m_desc.m_texture = *g_unk0x554488->FUN_inline_Entry(22 + i);
			}
			else if (fill <= 0.0f) {
				m_sprites[3 + i]->FUN_004b2f30(&size);
				*(sHudTexRect*) &m_sprites[3 + i]->m_desc.m_texture = *g_unk0x554488->FUN_inline_Entry(21);
			}
			else {
				float f = fill * 5.0f;
				sVec2 part = size;
				part.m_x = f * size.m_x;
				m_sprites[3 + i]->FUN_004b2f30(&part);
				sHudTexRect rect = *g_unk0x554488->FUN_inline_Entry(22 + i);
				rect.m_uv[1].m_x = rect.m_uv[0].m_x + (rect.m_uv[1].m_x - rect.m_uv[0].m_x) * f;
				*(sHudTexRect*) &m_sprites[3 + i]->m_desc.m_texture = rect;
				sVec2 rest = pos;
				rest.m_x = f * size.m_x + pos.m_x;
				m_sprites[8]->FUN_004b2e40(&rest);
				sVec2 restSize = size;
				restSize.m_x = size.m_x - part.m_x;
				m_sprites[8]->FUN_004b2f30(&restSize);
				rect = *g_unk0x554488->FUN_inline_Entry(21);
				rect.m_uv[0].m_x = (rect.m_uv[1].m_x - rect.m_uv[0].m_x) * f + rect.m_uv[0].m_x;
				*(sHudTexRect*) &m_sprites[8]->m_desc.m_texture = rect;
				m_sprites[8]->FUN_004b2e20(1);
			}
			m_sprites[3 + i]->FUN_004b2e20(1);
			pos.m_x += size.m_x;
			fill -= 0.2f;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4321f0
void cHud::FUN_004321f0()
{
	if (g_unk0x53e3c0->m_unk0x04) {
		sUnlocks pair = g_unk0x554484->m_unlocks;
		int count = pair.FUN_00410cb0();
		sName24 buffer;
		sprintf(buffer.m_name, "%d/%d", count, 0x23);
		m_texts[0x10]->FUN_004b3b70(buffer.m_name, 0xc, 0);
	}
}

// FUNCTION: LEGORACERS2 0x432260
float cHud::FUN_00432260(cHudCar* p_car)
{
	float value = 0.0f;
	if (p_car) {
		value = p_car->VTable0x54();
	}
	if (value < g_unk0x53076c) {
		value = g_unk0x53076c;
	}
	return value * 0.16666667f;
}

// FUNCTION: LEGORACERS2 0x4322a0
float cHud::FUN_004322a0(cHudCar* p_car)
{
	float twice = g_unk0x53076c + g_unk0x53076c;
	float value = FUN_00432260(p_car);
	float count = (float) FUN_inline_FloatToInt((1.0f / twice) * value);
	if (count < 0.00001f) {
		return 0.0f;
	}
	return (((value - (count * twice)) / count) + twice) * 0.5f;
}

// GLOBAL: LEGORACERS2 0x530760
const float g_unk0x530760 = 0.1f;

// GLOBAL: LEGORACERS2 0x530764
const float g_unk0x530764 = 0.3f;

// GLOBAL: LEGORACERS2 0x530768
const float g_unk0x530768 = 0.7f;

// GLOBAL: LEGORACERS2 0x530770
const float g_unk0x530770 = 0.7f;

// GLOBAL: LEGORACERS2 0x530774
const float g_unk0x530774 = 1.1f;

// GLOBAL: LEGORACERS2 0x530934
const float g_unk0x530934 = 5.0f;

// FUNCTION: LEGORACERS2 0x432310
void cHud::FUN_00432310(float p_time)
{
	if (g_unk0x53e3c0->m_unk0x08 == 5) {
		return;
	}
	sHudPlayer* player = (sHudPlayer*) g_unk0x5544a4->FUN_00490130(m_unk0x64);
	int flag = 0;
	int icon = 0;
	int kind = -1;
	if (player) {
		icon = player->m_unk0x180;
		switch (player->m_unk0x184) {
		case 2:
			kind = 0;
			break;
		case 3:
			kind = 1;
			break;
		case 5:
			kind = 2;
			break;
		case 4:
			kind = -1;
			break;
		}
	}
	// The two sprites of the place display: the rectangle of each (-1: unchanged), its alpha and scale.
	int rectA = -1;
	int rectB = -1;
	float alphaA;
	float alphaB = 0.0f;
	float scaleA = 1.0f;
	float scaleB = 1.0f;
	switch (m_unk0x1d0) {
	case 0:
		if (m_unk0x1d8 > 10) {
			m_unk0x1dc = p_time * 0.1f + m_unk0x1dc;
			if (m_unk0x1dc > g_unk0x530764) {
				m_unk0x1dc = g_unk0x530764;
			}
		}
		if (kind != 0 && m_unk0x1c8 > m_unk0x1dc) {
			if (m_unk0x1d4 == icon) {
				alphaA = 1.0f;
				rectA = icon + 7;
				m_unk0x1d0 = 1;
				m_unk0x1c8 = 0.0f;
				goto apply;
			}
			flag = 1;
		}
		if (m_unk0x1c8 <= m_unk0x1dc) {
			alphaA = g_unk0x530768 / m_unk0x1dc * m_unk0x1c8;
			alphaB = g_unk0x530768 - alphaA;
			m_unk0x1c8 = p_time + m_unk0x1c8;
			goto alpha;
		}
		else {
			int old = m_unk0x1d4;
			m_unk0x1c8 = 0.0f;
			m_unk0x1d8 = m_unk0x1d8 + 1;
			rectB = old + 7;
			alphaB = g_unk0x530768;
			if (flag) {
				m_unk0x1d4 = icon;
			}
			else {
				int limit = 7;
				if (old != 0) {
					limit = 6;
				}
				cRandom* random = FUN_004b99b0();
				unsigned int next = random->m_int1.m_add + random->m_int1.m_seed * random->m_int1.m_mul;
				random->m_int1.m_seed = next;
				int value = (int) ((next >> 8) * limit) >> 0x18;
				value = value + 1;
				if (!(value < old) && old != 0) {
					value = value + 1;
				}
				m_unk0x1d4 = value;
			}
			rectA = m_unk0x1d4 + 7;
			alphaA = 0.0f;
			p_time = 0.0f;
			if (m_unk0x1fc) {
				m_unk0x1fc->VTable0x38();
				m_unk0x1fc->VTable0x34();
			}
		}
		break;
	case 1:
		if (kind != 1) {
			m_unk0x1d0 = 2;
			m_unk0x1c8 = 0.0f;
			m_unk0x1e4 = 0;
			m_unk0x1cc = 0.0f;
			m_unk0x1e0 = FUN_00432260((cHudCar*) player);
			float step = FUN_004322a0((cHudCar*) player);
			m_unk0x1e8 = step;
			if (step > 0.0f) {
				m_unk0x1ec = 1.0f / step;
			}
		}
		alphaA = 1.0f;
		goto alpha;
	case 2: {
		flag = 0;
		if (m_unk0x1e8 + m_unk0x1e8 < m_unk0x1c8) {
			m_unk0x1c8 = 0.0f;
			flag = 1;
			m_unk0x1f0 = m_unk0x1f0 + 1;
			if (kind != 2) {
				m_unk0x1cc = 0.0f;
				m_unk0x1e0 = g_unk0x53076c;
				m_unk0x1e8 = g_unk0x53076c;
				m_unk0x1ec = 1.0f / g_unk0x53076c;
			}
		}
		if (m_unk0x1cc <= 0.0f) {
			int number = m_unk0x1e4;
			if (number <= 6) {
				rectA = 7;
				if (number != 6) {
					rectA = number + 0xf;
				}
				if (number == 0) {
					rectB = m_unk0x1d4 + 7;
				}
				else {
					rectB = number + 0xe;
				}
				m_unk0x1cc = m_unk0x1e0;
				m_unk0x1e4 = number + 1;
				m_unk0x1f0 = 0;
			}
		}
		float phase = m_unk0x1ec * m_unk0x1c8 * 0.5f;
		float wave = phase + phase;
		if (wave > 1.0f) {
			wave = 2.0f - wave;
		}
		scaleB = scaleA = (g_unk0x530774 - 1.0f) * wave + 1.0f;
		if (m_unk0x1f0 == 0) {
			alphaA = g_unk0x530770 * phase;
			alphaB = (1.0f - phase) * g_unk0x530770;
		}
		else {
			alphaA = g_unk0x530770;
			alphaB = 0.0f;
		}
		m_unk0x1cc = m_unk0x1cc - p_time;
		m_unk0x1c8 = p_time + m_unk0x1c8;
		if (m_unk0x1e4 > 6 && flag) {
			m_unk0x1d0 = 3;
			m_unk0x1c8 = 0.0f;
			m_unk0x1cc = 0.0f;
		}
		break;
	}
	case 3:
		if (m_unk0x1c8 > 0.2f) {
			alphaA = 1.0f;
			m_unk0x1d0 = -1;
			m_unk0x1c8 = 0.0f;
		}
		else {
			alphaA = m_unk0x1c8 * g_unk0x530934 * (1.0f - g_unk0x530770) + g_unk0x530770;
			m_unk0x1c8 = p_time + m_unk0x1c8;
		}
		goto alpha;
	default:
		alphaA = 1.0f;
		rectA = 7;
		if (kind != -1) {
			m_unk0x1d0 = 0;
			m_unk0x1c8 = 100.0f;
			m_unk0x1d4 = 0;
			m_unk0x1d8 = 0;
			m_unk0x1dc = g_unk0x530760;
		}
		goto apply;
	}
apply:
	if (rectA != -1) {
		*(sHudTexRect*) &m_sprites[14]->m_desc.m_texture = *g_unk0x554488->FUN_inline_Entry(rectA);
	}
	if (rectB != -1) {
		*(sHudTexRect*) &m_sprites[15]->m_desc.m_texture = *g_unk0x554488->FUN_inline_Entry(rectB);
	}
alpha:
	m_sprites[14]->FUN_004b3050((int) (alphaA * 255.0f));
	m_sprites[15]->FUN_004b3050((int) (alphaB * 255.0f));
	cHudManager* mgr = m_manager;
	sVec2* base = mgr->m_positions.FUN_0042dd40(0xd);
	sVec2 sizeA = *base;
	sVec2 sizeB = *base;
	sizeA *= scaleA;
	sizeB *= scaleB;
	m_sprites[14]->FUN_004b2f30(&sizeA);
	m_sprites[15]->FUN_004b2f30(&sizeB);
}

// GLOBAL: LEGORACERS2 0x530778
const float g_unk0x530778 = 10.0f;

// GLOBAL: LEGORACERS2 0x53077c
const float g_unk0x53077c = 200.0f;

// GLOBAL: LEGORACERS2 0x530780
const float g_unk0x530780 = 2.0f;

// GLOBAL: LEGORACERS2 0x530784
const float g_unk0x530784 = 0.1f;

// FUNCTION: LEGORACERS2 0x4328d0
void cHud::FUN_004328d0()
{
	cPickupManager* table = g_unk0x5544a4;
	sHudPlayer* me = (sHudPlayer*) table->FUN_00490130(m_unk0x64);
	int hide = 0;
	if (me == 0) {
		hide = 1;
	}
	else {
		if (me->m_unk0x180 != 7) {
			hide = 1;
		}
		if (me->m_unk0x184 != 5 || me->m_unk0x188 != 1) {
			hide = 1;
		}
	}
	for (int i = 0; i < g_unk0x53e3c0->m_numPlayers; i++) {
		cHudCar* car = ((cHudCar**) g_unk0x53e3c0->m_players)[i];
		if (car != m_unk0x64) {
			int show = 0;
			sOverlaySprite* sprite = m_sprites[26 + i];
			sHudPlayer* player;
			sHudScreenPos pos;
			float distance;
			if (!hide && (player = (sHudPlayer*) table->FUN_00490130(car)) != 0 && player->m_unk0x184 == 3
				&& FUN_00432c30(car->m_unk0x1e8, (sVec2*) &pos, &distance) != 0) {
				float clamped = distance;
				if (distance < g_unk0x530778) {
					clamped = g_unk0x530778;
				}
				else if (distance > g_unk0x53077c) {
					clamped = g_unk0x53077c;
				}
				float scale = (g_unk0x530780 * g_unk0x530778) / clamped;
				pos.m_y = pos.m_y - g_unk0x530784 * scale;
				sprite->FUN_004b2e40((sVec2*) &pos);
				cHudManager* mgr = m_manager;
				sVec2 size = *mgr->m_positions.FUN_0042dd40(0xd);
				size *= scale;
				sprite->FUN_004b2f30(&size);
				*(sHudTexRect*) &sprite->m_desc.m_texture = *g_unk0x554488->FUN_inline_Entry(7 + player->m_unk0x180);
				sprite->FUN_004b3050(0x7f);
				show = 1;
			}
			sprite->FUN_004b2e20(show);
		}
	}
}

// FUNCTION: LEGORACERS2 0x432ae0
void cHud::FUN_00432ae0()
{
	int shown = 0;
	sOverlaySprite* sprite = m_sprites[16];
	sHudPlayer* player = (sHudPlayer*) g_unk0x5544a4->FUN_00490130(m_unk0x64);
	m_texts[15]->FUN_004b3b10(-1, 0, 0);
	if (player) {
		cHudCar* car;
		if (player->VTable0x64(&car)) {
			sHudScreenPos pos;
			float distance;
			shown = FUN_00432c30(car->m_unk0x1e8, (sVec2*) &pos, &distance) != 0;
			if (shown) {
				sprite->FUN_004b2e40((sVec2*) &pos);
				shown = 1;
			}
			int place = car->m_unk0x120->m_place;
			if (place >= 1 && place <= 8) {
				char buffer[8];
				sprintf(buffer, ": %d", place);
				int id = FUN_00432e00(place);
				m_texts[15]->FUN_004b3e40(g_unk0x5544c4->m_unk0x0c);
				m_texts[15]->FUN_004b3e10(4);
				m_texts[15]->FUN_004b3e50(m_manager->m_positions.FUN_0042dd40(0x30)->m_x);
				m_texts[15]->FUN_004b3b10(0x347, 8, 0);
				m_texts[15]->FUN_004b3d00(buffer, 0);
				m_texts[15]->FUN_004b3cc0(id, 0);
				m_texts[15]->FUN_004b3d40(m_manager->m_positions.FUN_0042dd40(0x2f), -1);
			}
		}
	}
	sprite->FUN_004b2e20(shown);
}

// GLOBAL: LEGORACERS2 0x530938
const double g_unk0x530938 = 0.001f; // the original widens the float constant

// FUNCTION: LEGORACERS2 0x432c30
int cHud::FUN_00432c30(cObject* p_object, sVec2* p_screen, float* p_distance)
{
	m_unk0x6c->FUN_004ba280();
	if (p_object->FUN_004aa540() != 0 && p_object->m_unk0x54 != 0) {
		sVec3* objPos = FUN_inline_GetPos(*p_object->m_unk0x54);
		sVec3 delta;
		delta.m_x = objPos->m_x;
		delta.m_y = objPos->m_y;
		delta.m_z = objPos->m_z;
		sVec3* camPos = (*m_unk0x6c).GetPos();
		delta.m_x = delta.m_x - camPos->m_x;
		delta.m_y = delta.m_y - camPos->m_y;
		delta.m_z = delta.m_z - camPos->m_z;
		sMatrix33 transposed;
		transposed.FUN_004a5040(*(*m_unk0x6c).GetMatrix());
		sVec3 local = delta;
		local.FUN_004a4e00(transposed);
		if (fabs(local.m_z) >= g_unk0x530938) {
			float inverse = 1.0f / local.m_z;
			float x = local.m_x;
			if (g_unk0x554470->m_unk0x17c->m_active & 0x800) {
				x = x * -1.0f;
			}
			p_screen->m_x = x * m_unk0x200 * inverse + 0.5f;
			p_screen->m_y = 0.5f - local.m_y * m_unk0x204 * inverse;
			*p_distance = (float) sqrt(delta.m_x * delta.m_x + delta.m_y * delta.m_y + delta.m_z * delta.m_z);
			return 1;
		}
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x432d90
void cHud::FUN_00432d90()
{
	int i;
	for (i = 0; i < 0x11; i++) {
		if (m_texts[i]) {
			m_texts[i]->FUN_004b3b10(-1, 0, 0);
		}
	}
	for (i = 0; i < 0x3b; i++) {
		if (m_sprites[i]) {
			m_sprites[i]->FUN_004b2e20(0);
		}
	}
	if (m_arrow) {
		FUN_inline_SetHidden(m_arrow, 0);
	}
}

// FUNCTION: LEGORACERS2 0x432e00
int cHud::FUN_00432e00(int p_a)
{
	int result = -1;
	if (p_a > 3) {
		return 0x27;
	}
	if (p_a == 3) {
		return 0x2a;
	}
	if (p_a == 2) {
		return 0x29;
	}
	if (p_a == 1) {
		result = 0x28;
	}
	return result;
}

// FUNCTION: LEGORACERS2 0x432e40
cHudManager::cHudManager(sObjectDesc* p_desc)
	: cObject(9, p_desc, 0), m_unk0x3d0(*(void**) &p_desc->m_placement)
{
	for (int i = 0; i < 2; i++) {
		m_huds[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x432eb0
cHudManager::~cHudManager()
{
}

// FUNCTION: LEGORACERS2 0x432ec0
void cHudManager::FUN_004a2f10()
{
	cObject::FUN_004a2f10();
	m_positions.FUN_0042d9c0();
	g_unk0x554488->FUN_004342a0(m_unk0x3d0);
	if (m_unk0x3d0 == 0) {
		FUN_0042d270();
	}

	sHudDescHead head(6, sName24("NoName"), sName24(g_unk0x553888));
	sHudDesc desc(head, this);
	if (g_unk0x53e3c0->m_unk0x00 == 1) {
		m_count = 2;
	}
	else {
		m_count = 1;
	}

	for (int i = 0; i < m_count; i++) {
		char name[0x10];
		sprintf(name, "HUD %d", i);
		*(sName24*) desc.m_head.m_name = sName24(name);
		cHud* hud = new cHud((sObjectDesc*) &desc);
		m_huds[i] = hud;
		hud->FUN_004a2f10();
		unsigned int& flags = m_huds[i]->m_flags;
		flags |= 0x400000;
	}
}

// FUNCTION: LEGORACERS2 0x433000
void cHudManager::FUN_004a2fe0()
{
	for (int i = m_count - 1; i >= 0; i--) {
		m_huds[i]->FUN_004a2fe0();
		delete m_huds[i];
	}
	g_unk0x554488->FUN_00434b20(m_unk0x3d0);
	cObject::FUN_004a2fe0();
}

// FUNCTION: LEGORACERS2 0x433050
void cHudManager::FUN_00433050(cHudCar* p_car)
{
	for (int i = 0; i < m_count; i++) {
		if (m_huds[i]->m_unk0x58 == 7) {
			m_huds[i]->FUN_0042f490(p_car);
			return;
		}
	}
}

// FUNCTION: LEGORACERS2 0x433090
void cHudManager::FUN_00433090()
{
	for (int i = 0; i < m_count; i++) {
		if (m_huds[i]->m_unk0x58 != 7) {
			m_huds[i]->FUN_0042f600();
		}
	}
}

// FUNCTION: LEGORACERS2 0x4330c0
void cHudManager::FUN_004330c0(cObject* p_car, int p_flag)
{
	for (int i = 0; i < m_count; i++) {
		if (m_huds[i]->m_unk0x64 == p_car) {
			cHudArrow* arrow = m_huds[i]->m_arrow;
			if (arrow) {
				FUN_inline_SetHidden(arrow, p_flag);
			}
			return;
		}
	}
}

// FUNCTION: LEGORACERS2 0x433130
void cHudManager::FUN_00433130()
{
	for (int i = 0; i < m_count; i++) {
		if (m_huds[i]->m_unk0x58 != 7) {
			m_huds[i]->FUN_00430090();
		}
	}
}

// A four-float temporary: each constructor argument passes through its own stack slot.
struct sHudVec4T {
	float m_v[4];
	sHudVec4T() {}
	sHudVec4T(float p_a, float p_b, float p_c, float p_d)
	{
		m_v[3] = p_d;
		m_v[2] = p_c;
		m_v[1] = p_b;
		m_v[0] = p_a;
	}
};

// FUNCTION: LEGORACERS2 0x433160
void cHudArrow::FUN_004a2f10()
{
	sHudArrowEffect effect;
	effect.m_unk0x48 = 0;
	effect.m_unk0x54 = 0;
	effect.m_unk0x4c = 0;
	cGeneralMobile::FUN_004a2f10();
	*(sHudVec4T*) effect.m_vec[0] = sHudVec4T(0.0f, 0.0f, 0.0f, 0.0f);
	*(sHudVec4T*) effect.m_vec[1] = sHudVec4T(2.0f, 2.0f, 2.0f, 2.0f);
	*(sHudVec4T*) effect.m_vec[2] = sHudVec4T(0.5f, 0.5f, 0.5f, 0.5f);
	*(sHudVec4T*) effect.m_vec[3] = sHudVec4T(0.75f, 0.75f, 0.75f, 0.75f);
	effect.m_unk0x40 = 10.0f;
	*(float*) &effect.m_unk0x44 = 0.0f;
	effect.m_unk0x48 = 7;
	m_unk0x18c = g_renderer->FUN_004c0770(&effect, 1);
}

// FUNCTION: LEGORACERS2 0x4332b0
void cHudArrow::FUN_004a2fe0()
{
	g_renderer->FUN_004c1050(m_unk0x18c);
	cGeneralMobile::FUN_004a2fe0();
}

// FUNCTION: LEGORACERS2 0x4332d0
void cHudArrow::FUN_004aa790()
{
	if (m_unk0x184 || g_unk0x679ef0 == m_unk0x188) {
		if (FUN_004aa540() == 1) {
			if (m_unk0x190 == 1) {
				FUN_00433400(0);
				sVec3* centre = &m_unk0x48->m_bounds->m_centre;
				sVec3 saved = *centre;
				sMatrix33 matrix;
				matrix.FUN_004a4d30(&g_unk0x679ef0->m_rot);
				float dx = matrix.m_m[0][2];
				float dy = matrix.m_m[1][2];
				float dz = matrix.m_m[2][2];
				sVec3 pos = g_unk0x679ef0->m_pos;
				centre = &m_unk0x48->m_bounds->m_centre;
				centre->m_x = pos.m_x + dx;
				centre->m_y = pos.m_y + dy;
				centre->m_z = pos.m_z + dz;
				m_unk0x48->FUN_004a9bd0();
				centre = &m_unk0x48->m_bounds->m_centre;
				*centre = saved;
				return;
			}
			FUN_00433400(1);
			m_unk0x48->FUN_004a9bd0();
		}
	}
}

// FUNCTION: LEGORACERS2 0x433400
void cHudArrow::FUN_00433400(int p_a)
{
	cModel* model = m_unk0x48->m_unk0x08;
	int groups = model->m_numGroups;
	if (groups > 0) {
		int offset = 0;
		do {
			sModelGroup* group = (sModelGroup*) ((char*) model->m_groups + offset);
			int n = group->m_numMeshes;
			unsigned short* p = (unsigned short*) ((char*) group->m_meshes + 6);
			if (n > 0) {
				do {
					n--;
					*p = (*p & 0xfff7) | ((unsigned short) (p_a == 0) * 8);
					p[-1] = (unsigned short) m_unk0x18c;
					p += 0x1e;
				} while (n != 0);
			}
			offset += 0x14;
			groups--;
		} while (groups != 0);
	}
}

// Documented stubs: the bodies are not decompiled yet (see notes/workers/g40.md).

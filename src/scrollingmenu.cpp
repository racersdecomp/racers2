// This unit's pi in .rdata (maths.h g_pi as emitted here); match-only name so reccmp pairs it (rule D3).
// GLOBAL: LEGORACERS2 0x532688
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "speedconv.h"
#include "gamestatics.h"
#include "scrollingmenu.h"

#include "maths.h"

#include "factoryrefs.h"
#include "flare.h"
#include "localisation.h"
#include "memmanager.h"
#include "mousecursor.h"
#include "carbuilderwheel.h"
#include "generalstatic.h"
#include "carbuilderscreen.h"
#include "gameflow.h"
#include "gameview.h"
#include <stdio.h>

#include <math.h>
#include <string.h>

// ci-ui merge: views of other units forward inline to the real classes.
#include "carbrickdisplay.h"

inline void cHudView::Initialise() { ((cCarDisplay*) this)->Initialise(); }
inline void cHudView::ShutDown() { ((cCarDisplay*) this)->ShutDown(); }
inline void cHudView::DestroyCar() { ((cCarDisplay*) this)->DestroyCar(); }
inline void cHudView::SetNewCar(sHudModel* p_model, sHudVec3* p_pos, Quaternion* p_rot, int p_a) { ((cCarDisplay*) this)->SetNewCar((sCarBrickData*) p_model, (Vector*) p_pos, p_rot, p_a); }

// 0x4604c0 / 0x4604d0: compiler-generated dynamic initialiser (pi + pi, from maths.h).

// Float constants of this unit (the pool after pi, 2.237 and 3.6). 0x5326e8 is not annotated because
// camera.cpp uses the same address with a literal (the linker pools identical float constants).

// GLOBAL: LEGORACERS2 0x532698
const float c_unk0x532698 = 13.5f;

// GLOBAL: LEGORACERS2 0x53269c
const float c_unk0x53269c = 1.5f;

// GLOBAL: LEGORACERS2 0x5326a0
const float c_unk0x5326a0 = 80.0f;

// GLOBAL: LEGORACERS2 0x5326a4
const float c_unk0x5326a4 = 0.08f;

// GLOBAL: LEGORACERS2 0x5326a8
const float c_unk0x5326a8 = 0.115f;

// GLOBAL: LEGORACERS2 0x5326ac
const float c_unk0x5326ac = 0.03f;

// GLOBAL: LEGORACERS2 0x5326b0
const float c_unk0x5326b0 = 0.07f;

// GLOBAL: LEGORACERS2 0x5326b4
const float c_unk0x5326b4 = 0.025f;

// GLOBAL: LEGORACERS2 0x5326b8
extern const float c_unk0x5326b8 = 1.3333334f;

// GLOBAL: LEGORACERS2 0x5326bc
const float c_unk0x5326bc = 0.19f;

// GLOBAL: LEGORACERS2 0x5326c0
extern const float c_unk0x5326c0 = 0.3f;

// GLOBAL: LEGORACERS2 0x5326c4
extern const float c_unk0x5326c4 = 0.4f; // also read by unk463b60.cpp

// GLOBAL: LEGORACERS2 0x5326c8
const float c_unk0x5326c8 = 0.2f;

// GLOBAL: LEGORACERS2 0x5326cc
const float c_unk0x5326cc = 0.252f;

// GLOBAL: LEGORACERS2 0x5326d0
const float c_unk0x5326d0 = 0.4f;

// GLOBAL: LEGORACERS2 0x5326d4
const float c_unk0x5326d4 = -0.125f;

// GLOBAL: LEGORACERS2 0x5326d8
const float c_unk0x5326d8 = 1.5384616f;

// GLOBAL: LEGORACERS2 0x5326dc
const float c_unk0x5326dc = 2.8571427f;

// 0x5326e0 (4.166667) and 0x5326e4 (0.24) are literals in 0x463390 (a const global loads first in the X16 compare).

// GLOBAL: LEGORACERS2 0x5326f0
const float c_unk0x5326f0 = 69.0f;

// GLOBAL: LEGORACERS2 0x5326f4
const float c_unk0x5326f4 = 0.0027777778f;

// GLOBAL: LEGORACERS2 0x5326f8
const float c_unk0x5326f8 = 0.49999f;


// 0x4604e0 / 0x4604f0: initialiser of NoName.

// .data of this unit.

// Dynamic initialisers (thunk + function pairs, not annotated):
// 0x460500 / 0x460510: MF_IntoRunBlend = 1.0f / MF_IntoRunTime

// 0x460530 / 0x460540: MF_BuilderAnimBlend = 1.0f / MF_BuilderAnimTime

// 0x460560 / 0x460570
// GLOBAL: LEGORACERS2 0x570cc8
sMenuVec3 g_unk0x570cc8(100.0f, -100.0f, 0.0f);

// 0x460590 / 0x4605a0
// GLOBAL: LEGORACERS2 0x570cd8
sMenuVec3 g_unk0x570cd8 = sMenuVec3(-6.25f, 5.0f, 0.0f);

// 0x4605c0 / 0x4605d0
// GLOBAL: LEGORACERS2 0x570c98
sMenuVec3 g_unk0x570c98(0.0f, 0.0f, 0.0f);

// 0x4605f0 / 0x460600
// GLOBAL: LEGORACERS2 0x570c70
sMenuVec3 g_unk0x570c70(0.0f, 1.0f, 0.0f);

// 0x460620 / 0x460630
// GLOBAL: LEGORACERS2 0x570c88
sVec2 g_unk0x570c88(0.0f, 0.13f);

// 0x460650 / 0x460660
// GLOBAL: LEGORACERS2 0x570c58
sVec2 g_unk0x570c58(1.0f, 0.12f);

// The next three initialisers (0x462120 / 0x462130, 0x462150 / 0x462160, 0x462180 / 0x462190)
// are in the middle of the unit; they are defined further down.

// GLOBAL: LEGORACERS2 0x543e48
const char* g_unk0x543e48 = "Game Data\\Frontend\\Ch Builder Bits\\cross2.tga";

// GLOBAL: LEGORACERS2 0x543e4c
const char* g_unk0x543e4c = "Game Data\\Frontend\\Ch Builder Bits\\Arrows Inactive.tga";

// GLOBAL: LEGORACERS2 0x543e50
const char* g_unk0x543e50 = "Game Data\\Frontend\\Ch Builder Bits\\Arrows Active.tga";

// The icons of the menu (0x5447f8, 3 entries; the count is at 0x5448c4).
// GLOBAL: LEGORACERS2 0x5447f8
sIconDesc g_unk0x5447f8[3] = {
	{ "icon_background", 0.0f, 0.13f, 1.0f, 0.38f, 0.1f, 0.125f, 0xff, 0xff, 0xff, 0xff,
	  "Game Data\\Frontend\\Ch Builder Bits\\red_peg_tile.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 0, 2, 0 },
	{ "icon_background_trans0", 0.0f, 0.13f, 1.0f, 0.25f, 0.0f, 0.0f, 0xff, 0xff, 0xff, 0xc0,
	  "Game Data\\Frontend\\Ch Builder Bits\\ch middle.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 7, 0, 1 },
	{ "string_background", 0.0f, 0.25f, 1.0f, 0.3f, 0.0f, 0.0f, 0xff, 0xff, 0xff, 0xff,
	  "Game Data\\Common\\Textures\\bricktile_1_black.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 0, 0, 5 },
};

// GLOBAL: LEGORACERS2 0x5448c4
int g_unk0x5448c4 = 3;

// FUNCTION: LEGORACERS2 0x460680 FOLDED
cStaticOverlayManager::cStaticOverlayManager()
{
}

// Sprite description as the icon set builds it (layout of sOverlaySpriteDesc; the shapes of
// worldrain.cpp's): position, size, tile and
// uv corners are single vectors, the texture handle is built by the out-of-line constructor
// 0x40b840.
// SIZE 0x54
struct sIconSpriteDesc {
	sIconSpriteDesc() : m_color(0xffffffff)
	{
		m_unk0x40 = 0.0f;
		m_unk0x44 = 0;
		m_mode = 0;
		m_viewport = 0;
		m_layer = 0;
		m_pos = m_size = sVec2(0.0f, 0.0f);
		m_clip[0] = sVec2(0.0f, 0.0f);
		m_clip[1] = sVec2(1.0f, 1.0f);
	}

	sVec2 m_pos;            // 0x00
	sVec2 m_size;           // 0x08
	sVec2 m_clip[2];        // 0x10
	sVec2 m_tile;           // 0x20
	unsigned int m_color;   // 0x28
	cUnk0x40b840 m_texture; // 0x2c
	sVec2 m_uv0;            // 0x30
	sVec2 m_uv1;            // 0x38
	float m_unk0x40;        // 0x40 rotation angle
	int m_unk0x44;          // 0x44
	int m_mode;             // 0x48
	int m_viewport;         // 0x4c
	int m_layer;            // 0x50
};

// FUNCTION: LEGORACERS2 0x460690
void cStaticOverlayManager::Build(const sIconDesc* p_descs, int p_count)
{
	int i;

	m_count = 0;

	sIconSpriteDesc desc;

	for (i = 0; i < p_count; i++, p_descs++) {
		sColor color(p_descs->m_r, p_descs->m_g, p_descs->m_b, p_descs->m_a);
		sVec2 uv0(p_descs->m_unk0x24, p_descs->m_unk0x28);
		sVec2 uv1(p_descs->m_unk0x2c, p_descs->m_unk0x30);
		desc.m_color = *(unsigned int*) &color;
		desc.m_uv0 = uv0;
		desc.m_uv1 = uv1;
		desc.m_texture.m_unk0x00 = g_renderer->LoadTexture(p_descs->m_texture, 0, -1, 1, 1);
		sVec2 pos(p_descs->m_unk0x04, p_descs->m_unk0x08);
		sVec2 size(p_descs->m_unk0x0c, p_descs->m_unk0x10);
		sVec2 tile(p_descs->m_unk0x14, p_descs->m_unk0x18);
		desc.m_unk0x40 = p_descs->m_unk0x34;
		desc.m_unk0x44 = p_descs->m_unk0x38;
		desc.m_pos = pos;
		desc.m_size = size;
		desc.m_tile = tile;
		desc.m_mode = p_descs->m_unk0x3c;

		m_sprites[m_count] = g_overlayManager.GetOverlay((const sOverlaySpriteDesc*) &desc);
		m_sprites[m_count]->SetLayer(p_descs->m_unk0x40);
		m_names[m_count] = p_descs->m_name;
		m_sprites[m_count]->SetVisibility(0);
		m_count++;
	}
}

// FUNCTION: LEGORACERS2 0x4608a0
void cStaticOverlayManager::Show()
{
	int i;

	for (i = 0; i < m_count; i++) {
		m_sprites[i]->SetVisibility(1);
	}
}

// FUNCTION: LEGORACERS2 0x4608d0
void cStaticOverlayManager::Hide()
{
	int i;

	for (i = 0; i < m_count; i++) {
		m_sprites[i]->SetVisibility(0);
	}
}

// FUNCTION: LEGORACERS2 0x460900
void cStaticOverlayManager::Destroy()
{
	int i;

	for (i = 0; i < m_count; i++) {
		m_names[i] = 0;
		m_sprites[i]->SetVisibility(0);
		g_renderer->UnloadTexture(m_sprites[i]->m_desc.m_mat.m_texture, 1);
		m_sprites[i]->Free();
		m_sprites[i] = 0;
	}

	m_count = 0;
}

// FUNCTION: LEGORACERS2 0x460970
cOverlay* cStaticOverlayManager::FUN_00460970(const char* p_name)
{
	int i;

	for (i = 0; i < m_count; i++) {
		if (strcmp(p_name, m_names[i]) == 0) {
			return m_sprites[i];
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4609e0
cScrollingMenu::cScrollingMenu(int p_capacity)
	: m_capacity(p_capacity), m_hasObjects(0), m_hasUnk0x1e60(0), m_unk0x1ebc(0), m_unk0x1ec4(-1),
	  m_current(0), m_icons()
{
	int i;

	for (i = 0; i < 0x32; i++) {
		m_objects[i] = 0;
	}

	for (i = 0; i < 8; i++) {
		m_unk0x1e60[i] = 0;
	}

	for (i = 0; i < 8; i++) {
		m_texts[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x460a50
cScrollingMenu::~cScrollingMenu()
{
	// m_icons' destructor is 0x479030, the bare ret shared by several classes.
}

// FUNCTION: LEGORACERS2 0x460a60
void cScrollingMenu::BeginBuild()
{
	int i;

	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	m_items = (sMenuItem*) mm->GetMemory(m_capacity * sizeof(sMenuItem), "Memory for cScrollingMenu");
	m_numItems = 0;
	m_hasObjects = 0;
	m_hasUnk0x1e60 = 0;

	for (i = 0; i < 2; i++) {
		cScrollingTextString* text = new cScrollingTextString;
		m_labels[i] = text;
		text->Initialise();
	}

	for (int j = 0; j < 0x40; j++) {
		for (int col = 0; col < 5; col++) {
			m_table[j][ROW_COUNT + col] = -1;
		}
	}
}

// FUNCTION: LEGORACERS2 0x460b10
void cScrollingMenu::AddTier(sRowDesc* p_desc)
{
	int* row = m_table[p_desc->m_row];
	int i;

	for (i = 0; i < 5; i++) {
		row[ROW_HEAD + i] = 0;
		row[ROW_TAIL + i] = 0;
		row[ROW_CUR + i] = 0;
		row[ROW_COUNT + i] = 0;
		row[ROW_ACTIVE + i] = 0;
	}

	row[ROW_DIR] = 0;
	row[ROW_PARENT] = p_desc->m_parent;
	row[ROW_UNK6C] = p_desc->m_unk0x6c;
	row[ROW_LOOP] = p_desc->m_loop;
}

// FUNCTION: LEGORACERS2 0x460b60
void cScrollingMenu::AddItem(sItemDesc* p_desc, int p_mask)
{
	int link = p_desc->m_link;
	int row = p_desc->m_row;
	sMenuItem* item = GetNewItem();

	NewLinkedListEntry(row, item, p_mask);

	if (p_desc->m_texture != 0) {
		item->m_unk0x28 = g_renderer->LoadTexture(p_desc->m_texture, 0, -1, 1, 1);
	}
	else {
		item->m_unk0x28 = -1;
	}

	if (p_desc->m_model != 0) {
		item->m_model = cModel::FUN_004a7d40(p_desc->m_model, 0, 0, 1);
		FindModelParams(item->m_model, item);

		float scale = 1.0f;

		if (p_desc->m_size != 0.0f) {
			scale = 1.0f / p_desc->m_size;
		}

		item->m_scale = scale * item->m_scale;
		item->m_offset[1] = p_desc->m_offsetY + item->m_offset[1];
		m_hasObjects = 1;
	}
	else {
		item->m_model = 0;
	}

	if (p_desc->m_unk0x14 != 0) {
		item->m_unk0x30 = p_desc->m_unk0x14;

		if (p_desc->m_size > 0.001f) {
			item->m_scale = 1.0f / p_desc->m_size;
		}
		else {
			item->m_scale = 1.0f;
		}

		float y = p_desc->m_offsetY;
		Vector offset;
		offset.m_x = 0.0f;
		offset.m_y = y;
		offset.m_z = 0.0f;
		*(Vector*) item->m_offset = offset;
		m_hasUnk0x1e60 = 1;
	}
	else {
		item->m_unk0x30 = 0;
	}

	item->m_unk0x48 = p_desc->m_unk0x20;
	item->m_unk0x50 = p_desc->m_unk0x28;
	item->m_unk0x34 = p_desc->m_unk0x18;
	item->m_unk0x38 = p_desc->m_unk0x1c;
	item->m_id = p_desc->m_id;
	item->m_unk0x40 = link;
	item->m_mask = p_mask;

	int i;

	for (i = 0; i < 5; i++) {
		item->m_values[i] = p_desc->m_values[i];
	}
}

// FUNCTION: LEGORACERS2 0x460cd0
void cScrollingMenu::EndBuild()
{
	int i;
	int j;

	for (i = 0; i < 0x40; i++) {
		for (j = 0; j < 5; j++) {
			m_table[i][ROW_CUR + j] = m_table[i][ROW_HEAD + j];
		}
	}

	m_unk0x2300 = g_renderer->LoadTexture(g_unk0x543e48, 0, -1, 1, 1);
	InitIconOverlays();
	InitIconObjects();
	InitIconCarDisplays();
	InitArrows();
	m_icons.Build(g_unk0x5447f8, g_unk0x5448c4);

	cOverlay* background = m_icons.FUN_00460970("icon_background");
	m_unk0x2304 = background->m_desc.m_mat.m_texture;

	sColor color(0xff, 0xff, 0xff, 0xff);
	sMenuPairRaw pos;
	float y = c_unk0x5326cc;
	pos.m_y = y;
	pos.m_x = 0.0f;

	m_labels[0]->m_text->SetColour((unsigned int*) &color);
	m_labels[1]->m_text->SetColour((unsigned int*) &color);
	m_labels[0]->m_text->SetPosition((const sVec2*) &pos, -1);
	m_labels[1]->m_text->SetPosition((const sVec2*) &pos, -1);
	m_labels[0]->m_text->SetLayer(6);
	m_labels[1]->m_text->SetLayer(6);
	m_labels[0]->m_text->SetVisibility(0);
	m_labels[1]->m_text->SetVisibility(0);
}

// FUNCTION: LEGORACERS2 0x460e20
void cScrollingMenu::Show(int p_texture, int p_keep)
{
	int i;

	cOverlay* background = m_icons.FUN_00460970("icon_background");
	background->SetTexturePage(p_texture);
	m_icons.Show();
	m_unk0x2308 = 1;

	if (p_keep == 0) {
		m_labels[0]->m_text->SetVisibility(1);
		m_labels[1]->m_text->SetVisibility(1);

		for (i = 0; i < 2; i++) {
			m_arrows[i]->SetVisibility(1);
		}

		m_unk0x2308 = 0;
		m_row = 0;
		m_previousRow = -1;
		m_current = (sMenuItem*) m_table[m_row][ROW_CUR + m_table[m_row][ROW_DIR]];

		int id = m_current->m_unk0x38;

		if (id != -1) {
			m_labels[0]->SetText(id, 0, 0);
		}
		else {
			m_labels[0]->SetText(m_table[0][ROW_UNK6C], 0, 0);
		}
		m_flip = 0;
		m_time = 0;
		m_speed = 1.0f;
		m_state = 0;
		m_pending = 0;
		SetUpCamera();
	}
}

// FUNCTION: LEGORACERS2 0x460f10
void cScrollingMenu::Hide()
{
	int i;

	m_icons.Hide();
	m_labels[0]->m_text->SetVisibility(0);
	m_labels[1]->m_text->SetVisibility(0);

	for (i = 0; i < 0x20; i++) {
		m_sprites[i]->SetVisibility(0);
	}

	for (i = 0; i < 0x32; i++) {
		if (m_objects[i]) {
			FUN_inline_HideObject(m_objects[i]);
		}
	}

	for (i = 0; i < 8; i++) {
		if (m_unk0x1e60[i]) {
			m_unk0x1e60[i]->DestroyCar();
		}
	}

	for (i = 0; i < 2; i++) {
		m_arrows[i]->SetVisibility(0);
	}

	ReturnCamera();
}

// FUNCTION: LEGORACERS2 0x460fd0
void cScrollingMenu::SetUpCamera()
{
	if (m_unk0x1ec4 == -1) {
		m_unk0x1ec4 = g_unk0x554470->GetCamera3D((cObject**) &m_camera);
	}

	sDisplayOptions* options = gpDisplayChars;
	float width = (float) options->m_width;
	float height = (float) options->m_height;
	int y0 = FUN_inline_FloatToInt(g_unk0x570c58.m_y * height);
	int x1 = FUN_inline_FloatToInt(g_unk0x570c58.m_x * width);
	int y1 = FUN_inline_FloatToInt(g_unk0x570c88.m_y * height);
	int x0 = FUN_inline_FloatToInt(g_unk0x570c88.m_x * width);

	m_camera->SetDimensions(sViewport(x0, y1, x1, y0));

	float fov = c_unk0x5326a0;
	m_camera->m_fov = fov;
	m_camera->SetCameraActive();

	Vector target = g_unk0x570cc8;
	Vector position = g_unk0x570cc8;

	target.m_x = g_unk0x570cd8.m_x + g_unk0x570cc8.m_x;
	target.m_y = g_unk0x570cd8.m_y + target.m_y;
	float z = target.m_z;
	target.m_z = g_unk0x570cd8.m_z + z;
	m_camera->PointAtThereFromHere(target, position, g_unk0x570c70);
}

// FUNCTION: LEGORACERS2 0x461110
void cScrollingMenu::ReturnCamera()
{
	if (m_unk0x1ec4 != -1) {
		g_unk0x554470->ReturnCamera3D((cObject**) &m_camera, m_unk0x1ec4);
		m_camera = 0;
		m_unk0x1ec4 = -1;
	}
}

// FUNCTION: LEGORACERS2 0x461150
void cScrollingMenu::ShowText()
{
	if (m_state == 0) {
		m_flip = (m_flip == 0);
		m_state = 5;
		m_time = c_unk0x5326c8;
		m_invTime = 1.0f / c_unk0x5326c8;
		m_labels[0]->m_text->SetVisibility(1);
		m_labels[1]->m_text->SetVisibility(1);
	}
}

// FUNCTION: LEGORACERS2 0x4611c0
void cScrollingMenu::HideText()
{
	m_flip = (m_flip == 0);
	m_labels[m_flip]->SetText(-1, 0, 0);
	m_labels[m_flip]->m_text->SetVisibility(1);
	m_state = 5;
	m_time = c_unk0x5326c8;
	m_invTime = 1.0f / c_unk0x5326c8;
}

// FUNCTION: LEGORACERS2 0x461230
void cScrollingMenu::HideIcons()
{
	int i;

	for (i = 0; i < 2; i++) {
		m_arrows[i]->SetVisibility(0);
	}

	m_unk0x2308 = 1;
}

// FUNCTION: LEGORACERS2 0x461260
void cScrollingMenu::SetFont(cFont* p_font)
{
	m_labels[0]->SetFontAndSize(p_font, c_unk0x5326d0);
	m_labels[1]->SetFontAndSize(p_font, c_unk0x5326d0);
}

// FUNCTION: LEGORACERS2 0x4612a0
void cScrollingMenu::Destroy()
{
	int i;

	cOverlay* background = m_icons.FUN_00460970("icon_background");
	background->SetTexturePage(m_unk0x2304);
	m_icons.Destroy();
	ShutDownArrows();

	cMenuEffect** effect = &m_unk0x1e60[7];

	for (i = 8; i != 0; i--, effect--) {
		if (*effect) {
			(*effect)->ShutDown();
			delete *effect;
			*effect = 0;
		}
	}

	cObject** object = &m_objects[0x31];

	for (i = 0x32; i != 0; i--, object--) {
		if (*object) {
			((int*) (*object)->m_unk0x48)[2] = m_unk0x1ebc;
			(*object)->ShutDownObject();
			delete *object;
			*object = 0;
		}
	}

	for (i = 0; i < 0x20; i++) {
		m_sprites[i]->Free();
	}

	g_renderer->UnloadTexture(m_unk0x2300, 1);

	int last = m_numItems;
	sMenuItem* items = m_items;

	last--;

	if (last >= 0) {
		int* field = &items[last].m_unk0x28;
		int count = last + 1;

		do {
			if (field[1]) {
				if (ModelTracker.DeleteModel((cModel*) field[1])) {
					field[1] = 0;
				}
			}

			if (*field > -1) {
				g_renderer->UnloadTexture(*field, 1);
			}

			field -= 0x1d;
			count--;
		} while (count != 0);
	}

	for (i = 1; i >= 0; i--) {
		m_labels[i]->ShutDown();

		cScrollingTextString* label = m_labels[i];

		if (label) {
			((cGameManager*) label)->FUN_00479030();
			delete label;
		}
	}

	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	mm->Free(m_items);
}

// FUNCTION: LEGORACERS2 0x461410
int cScrollingMenu::MoveLeft()
{
	if (m_state != 0) {
		if (m_pending == 0) {
			m_pending = 1;
		}

		return 0;
	}

	sMenuItem* start = m_current;
	int found = 0;
	int dir = m_table[m_row][ROW_DIR];
	sMenuItem* item = start->m_prev[dir];

	if (item) {
		do {
			int value = item->m_values[dir];

			if (value >= 0) {
				found = 1;
			}

			if ((item->m_mask & (1 << dir)) && value < 0) {
				if (!item) {
					return 0;
				}

				m_current = item;

				if (item->m_unk0x38 != -1) {
					m_flip = (m_flip == 0);
					m_labels[m_flip]->SetText(item->m_unk0x38, 0, 0);
					m_labels[m_flip]->m_text->SetVisibility(1);
				}
				else if (start->m_unk0x38 != -1) {
					m_flip = (m_flip == 0);
					m_labels[m_flip]->SetText(m_table[m_row][ROW_UNK6C], 0, 0);
					m_labels[m_flip]->m_text->SetVisibility(1);
				}

				m_arrows[0]->SetTexturePage(m_arrowTex1);
				m_state = 1;
				m_time = c_unk0x5326c0;
				m_invTime = 1.0f / c_unk0x5326c0;

				if (found) {
					m_speed = 2.0f;
				}
				else {
					m_speed = 1.0f;
				}

				return 1;
			}

			item = item->m_prev[dir];
		} while (item);
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4615a0
int cScrollingMenu::MoveRight()
{
	if (m_state != 0) {
		if (m_pending == 0) {
			m_pending = 2;
		}

		return 0;
	}

	sMenuItem* start = m_current;
	int found = 0;
	int dir = m_table[m_row][ROW_DIR];
	sMenuItem* item = start->m_next[dir];

	if (item) {
		do {
			int value = item->m_values[dir];

			if (value >= 0) {
				found = 1;
			}

			if ((item->m_mask & (1 << dir)) && value < 0) {
				if (!item) {
					return 0;
				}

				m_current = item;

				if (item->m_unk0x38 != -1) {
					m_flip = (m_flip == 0);
					m_labels[m_flip]->SetText(item->m_unk0x38, 0, 0);
					m_labels[m_flip]->m_text->SetVisibility(1);
				}
				else if (start->m_unk0x38 != -1) {
					m_flip = (m_flip == 0);
					m_labels[m_flip]->SetText(m_table[m_row][ROW_UNK6C], 0, 0);
					m_labels[m_flip]->m_text->SetVisibility(1);
				}

				m_arrows[1]->SetTexturePage(m_arrowTex1);
				m_state = 2;
				m_time = c_unk0x5326c0;
				m_invTime = 1.0f / c_unk0x5326c0;

				if (found) {
					m_speed = 2.0f;
				}
				else {
					m_speed = 1.0f;
				}

				return 1;
			}

			item = item->m_next[dir];
		} while (item);
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x461740
void cScrollingMenu::MoveUp()
{
	if (m_state != 0) {
		if (m_pending == 0) {
			m_pending = 3;
		}

		return;
	}

	int row = m_row;

	if (m_table[row][ROW_PARENT] != -1) {
		m_previousRow = row;
		m_previous = m_current;
		((int*) this)[ROW_CUR + m_table[row][ROW_DIR] + row * 0x1d] = (int) m_current;

		int parent = m_table[m_row][ROW_PARENT];

		while (parent != -1) {
			m_row = parent;
			int* entry = m_table[parent];

			if (((int*) this)[ROW_ACTIVE + entry[ROW_DIR] + parent * 0x1d] > 1) {
				break;
			}

			parent = entry[ROW_PARENT];
		}

		m_current = (sMenuItem*) ((int*) this)[ROW_CUR + m_table[m_row][ROW_DIR] + m_row * 0x1d];
		MakeSureCurrentItemIsEnabled();
		m_flip = (m_flip == 0);

		if (m_current->m_unk0x38 != -1) {
			m_labels[m_flip]->SetText(m_current->m_unk0x38, 0, 0);
		}
		else {
			m_labels[m_flip]->SetText(m_table[m_row][ROW_UNK6C], 0, 0);
		}
		m_labels[m_flip]->m_text->SetVisibility(1);
		m_state = 3;
		m_time = c_unk0x5326c4;
		m_invTime = 1.0f / c_unk0x5326c4;
		m_speed = 1.0f;
	}
}

// The row a move goes to: the given one, or the current item's link (0x4618d0).
static inline int FUN_inline_TargetRow(const sMenuItem* p_current, int p_row)
{
	int target;

	if (p_row == -1) {
		target = p_current->m_unk0x40;
	}
	else {
		target = p_row;
	}

	return target;
}

// FUNCTION: LEGORACERS2 0x4618d0
void cScrollingMenu::MoveDown(int p_row)
{
	if (m_state != 0) {
		if (m_pending == 0) {
			m_pending = 4;
		}

		return;
	}

	if (p_row != -1 || ((m_current->m_mask & (1 << m_table[m_row][ROW_DIR])) != 0 && m_current->m_unk0x40 != -1)) {
		int row = m_row;
		int target;

		m_previousRow = row;
		m_previous = m_current;
		((int*) this)[ROW_CUR + m_table[row][ROW_DIR] + row * 0x1d] = (int) m_current;

		do {
			target = FUN_inline_TargetRow(m_current, p_row);

			if (target == -1) {
				break;
			}

			if (g_unk0x554470->m_state != 6 && p_row == -1) {
				m_table[target][ROW_PARENT] = m_row;
			}

			m_row = target;
			m_current = (sMenuItem*) ((int*) this)[ROW_CUR + m_table[target][ROW_DIR] + target * 0x1d];
		} while (((int*) this)[ROW_ACTIVE + m_table[target][ROW_DIR] + target * 0x1d] <= 1);

		MakeSureCurrentItemIsEnabled();
		m_flip = (m_flip == 0);
		if (m_current->m_unk0x38 != -1) {
			m_labels[m_flip]->SetText(m_current->m_unk0x38, 0, 0);
		}
		else {
			m_labels[m_flip]->SetText(m_table[m_row][ROW_UNK6C], 0, 0);
		}
		m_labels[m_flip]->m_text->SetVisibility(1);
		m_state = 4;
		m_time = c_unk0x5326c4;
		m_invTime = 1.0f / c_unk0x5326c4;
		m_speed = 1.0f;
	}
}

// FUNCTION: LEGORACERS2 0x461aa0
void cScrollingMenu::MakeSureCurrentItemIsEnabled()
{
	sMenuItem* start = m_current;
	int dir = m_table[m_row][ROW_DIR];
	sMenuItem* item = start;

	while (!(item->m_mask & (1 << dir)) || item->m_values[dir] >= 0) {
		item = item->m_next[dir];

		if (!item) {
			break;
		}
	}

	if (!item) {
		item = start;

		while (!(item->m_mask & (1 << dir)) || item->m_values[dir] >= 0) {
			item = item->m_prev[dir];

			if (!item) {
				break;
			}
		}
	}

	if (item) {
		m_current = item;
	}
}

// FUNCTION: LEGORACERS2 0x461b10
int cScrollingMenu::GetCurrentSelection(sMenuSelection* p_out)
{
	if (!m_current) {
		return 0;
	}

	p_out->m_id = m_current->m_id;
	p_out->m_unk0x04 = m_current->m_unk0x40;
	p_out->m_row = m_row;
	p_out->m_unk0x0c = m_current->m_unk0x28;
	p_out->m_unk0x10 = (int) m_current->m_model;
	p_out->m_unk0x14 = m_current->m_unk0x30;
	p_out->m_scale = m_current->m_scale;
	return 1;
}

// FUNCTION: LEGORACERS2 0x461b80
void cScrollingMenu::SetDefaultSelection(int p_row, int p_id, int p_dir)
{
	int index = p_row * 0x1d + p_dir;
	sMenuItem* item;

	if (((int*) this)[index + ROW_COUNT] != 0) {
		if (p_id == -1) {
			item = ((sMenuItem*) ((int*) this)[index + ROW_CUR])->m_next[p_dir];
		}
		else {
			item = FindTierItemWithId(p_row, p_id, p_dir);
		}

		((int*) this)[index + ROW_CUR] = (int) item;

		if (m_row == p_row) {
			m_current = item;
		}
	}
}

// FUNCTION: LEGORACERS2 0x461be0
void cScrollingMenu::SetCurrList(int p_row, int p_dir)
{
	if (((int*) this)[p_row * 0x1d + p_dir + ROW_COUNT] != 0) {
		m_table[p_row][ROW_DIR] = p_dir;
	}
}

// FUNCTION: LEGORACERS2 0x461c20
void cScrollingMenu::SetItemEnabled(int p_row, int p_id, int p_set, int p_dir)
{
	int index = p_row * 0x1d + p_dir;
	int i = 0;
	sMenuItem* item = (sMenuItem*) ((int*) this)[index + ROW_HEAD];
	int step = p_set ? 1 : -1;
	int count = ((int*) this)[index + ROW_COUNT];

	while (i < count) {
		if (item->m_id == p_id) {
			unsigned int bit = 1 << p_dir;

			if (p_set != ((item->m_mask & bit) != 0)) {
				((int*) this)[index + ROW_ACTIVE] += step;
			}

			item->m_mask = p_set ? item->m_mask | bit : item->m_mask & ~bit;
			item = item->m_next[p_dir];
		}
		else {
			item = item->m_next[p_dir];
		}

		i++;
	}
}

// FUNCTION: LEGORACERS2 0x461cc0
int cScrollingMenu::CheckMouseActivation(cMouseControl* p_in)
{
	int i = 0;
	if ((p_in == 0) || (p_in->m_enabled == 0)) {
		return 0;
	}
	p_in->SetCursorActive(0);
	unsigned int pressed = p_in->m_pressed & 1;
	int result = 0;
	cOverlay** arrow = m_arrows;
	do {
		if ((p_in->IsCursorWithinOverlayBounds(*arrow) != 0) && (p_in->SetCursorActive(1), pressed != 0)) {
			result = (i != 0) + 1;
		}
		i++;
		arrow++;
	} while (i < 2);
	float half = c_unk0x5326a8 * 0.5f;
	float x0 = 0.5f - half;
	float x1 = c_unk0x5326a8 + x0;
	float y0 = c_unk0x5326bc - half;
	float y1 = c_unk0x5326a8 + y0;
	sMenuPairRaw pos;
	p_in->GetCursorPosition((sVec2*) &pos);
	if ((((pos.m_x >= x0) && (pos.m_x <= x1)) && (pos.m_y >= y0)) && ((pos.m_y <= y1 && (p_in->SetCursorActive(1), pressed != 0)))) {
		result = 3;
	}
	return result;
}

// FUNCTION: LEGORACERS2 0x461de0
int cScrollingMenu::FUN_00461de0(float p_dt)
{
	int i;
	cScrollingTextString** label = m_labels;
	for (i = 2; i != 0; i--) {
		(*label)->FUN_00463af0(p_dt);
		label++;
	}
	m_numSprites = 0;
	m_numObjects = 0;
	m_numUnk0x1e60 = 0;
	m_numTexts = 0;
	if (m_time > p_dt) {
		m_time = m_time - p_dt;
		switch (m_state) {
		case 1:
			DoMoveLeft();
			break;
		case 2:
			DoMoveRight();
			break;
		case 3:
			DoMoveUp();
			break;
		case 4:
			DoMoveDown();
			break;
		case 5:
			DoFadeText();
		}
		if (m_state != 5) {
			FUN_inline_HideUnused();
		}
		return 0;
	}
	if (m_unk0x2308 == 0) {
		SetTierIconPositions(m_row, m_current, 0.0f, 0.0f);
	}
	FUN_inline_HideUnused();
	m_labels[m_flip == 0]->m_text->SetVisibility(0);
	m_state = 0;
	cOverlay** arrow = m_arrows;
	for (i = 2; i != 0; i--) {
		(*arrow)->SetTexturePage(m_arrowTex0);
		arrow++;
	}
	switch (m_pending) {
	case 1:
		MoveLeft();
		break;
	case 2:
		MoveRight();
		break;
	case 3:
		MoveUp();
		break;
	case 4:
		MoveDown(-1);
	}
	m_pending = 0;
	return 1;
}

// 0x462120 / 0x462130
// GLOBAL: LEGORACERS2 0x570cc0
float g_unk0x570cc0 = 1.0f / (c_unk0x5326a8 - c_unk0x5326a4);

// 0x462150 / 0x462160
// GLOBAL: LEGORACERS2 0x570c7c
float g_unk0x570c7c = 1.0f / c_unk0x5326ac;

// 0x462180 / 0x462190
// GLOBAL: LEGORACERS2 0x570c60
sVec2 g_unk0x570c60(0.0537f, 0.1224f);

// FUNCTION: LEGORACERS2 0x4621b0
sMenuItem* cScrollingMenu::GetNewItem()
{
	return &m_items[m_numItems++];
}

// FUNCTION: LEGORACERS2 0x4621e0
void cScrollingMenu::NewLinkedListEntry(int p_row, sMenuItem* p_item, unsigned int p_mask)
{
	int dir;

	for (dir = 0; dir < 5; dir++) {
		if ((1 << dir) & p_mask) {
			if (m_table[p_row][ROW_COUNT + dir] == 0) {
				m_table[p_row][ROW_HEAD + dir] = (int) p_item;
				m_table[p_row][ROW_TAIL + dir] = (int) p_item;

				if (m_table[p_row][ROW_LOOP] != 0) {
					p_item->m_next[dir] = p_item;
					p_item->m_prev[dir] = p_item;
				}
				else {
					p_item->m_next[dir] = 0;
					p_item->m_prev[dir] = 0;
				}
			}
			else {
				sMenuItem* head = (sMenuItem*) m_table[p_row][ROW_HEAD + dir];
				sMenuItem* last = (sMenuItem*) m_table[p_row][ROW_TAIL + dir];

				last->m_next[dir] = p_item;
				p_item->m_prev[dir] = last;

				if (m_table[p_row][ROW_LOOP] != 0) {
					head->m_prev[dir] = p_item;
					p_item->m_next[dir] = head;
				}
				else {
					p_item->m_next[dir] = 0;
				}

				m_table[p_row][ROW_TAIL + dir] = (int) p_item;
			}

			m_table[p_row][ROW_COUNT + dir]++;
			m_table[p_row][ROW_ACTIVE + dir]++;
		}
	}
}

// FUNCTION: LEGORACERS2 0x462310
sMenuItem* cScrollingMenu::FindTierItemWithId(int p_row, int p_id, int p_dir)
{
	int index = p_row * 0x1d + p_dir;
	int i = 0;
	sMenuItem* item = (sMenuItem*) ((int*) this)[index + ROW_HEAD];
	int count = ((int*) this)[index + ROW_COUNT];

	while (i < count) {
		if (item->m_id == p_id) {
			return item;
		}

		item = item->m_next[p_dir];
		i++;
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x462350
void cScrollingMenu::InitIconOverlays()
{
	sScrollSpriteDesc desc;
	int i;

	desc.m_unk0x10[0] = sMenuPair(0.0f, 0.0f);
	desc.m_unk0x10[1] = sMenuPair(1.0f, 1.0f);
	desc.m_unk0x00 = sMenuPair(0.0f, 0.0f);
	desc.m_unk0x08 = sMenuPair(c_unk0x5326a4, c_unk0x5326a4 * c_unk0x5326b8);
	sColor color(0xff, 0xff, 0xff, 0xff);
	desc.m_unk0x28 = *(unsigned int*) &color;
	desc.m_unk0x2c.m_unk0x00 = -1;
	desc.m_unk0x40 = 0;
	desc.m_unk0x4c = 0;
	desc.m_unk0x50 = 0;
	desc.m_unk0x48 = 1;
	desc.m_unk0x30[0] = sMenuPair(0.0f, 1.0f);
	desc.m_unk0x30[1] = sMenuPair(1.0f, 0.0f);
	desc.m_unk0x44 = 7;

	cOverlay** sprite = m_sprites;

	for (i = 0x20; i != 0; i--) {
		cOverlay* icon = g_overlayManager.GetOverlay((const sOverlaySpriteDesc*) &desc);
		icon->SetLayer(2);
		icon->SetVisibility(0);
		icon->SetTexturePage(-1);
		*sprite = icon;
		sprite++;
	}
}

// match-only (I10): inline twins of the description constructors of carbuilderwheel.h (0x404100 - 0x404260).
// The original expands them inline in 0x4624c0 (vector temporaries stored and reloaded, the flag word folded
// to 0xe) and calls the out-of-line copies elsewhere; the shared declarations are not inline in our tree.
struct sMenuDVec3 : public Vector {
	sMenuDVec3(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
};

struct sMenuDQuat : public Quaternion {
	sMenuDQuat(const Vector& p_v, float p_w)
	{
		*(Vector*) this = p_v;
		m_w = p_w;
	}
};

struct sMenuDPlacement : public sPlacementDesc {
	sMenuDPlacement(const Vector& p_pos, const Quaternion& p_rot, float p_a, float p_b, float p_c)
	{
		m_pos = p_pos;
		m_rot = p_rot;
		m_unk0x1c = p_a;
		m_unk0x20 = p_b;
		m_unk0x24 = p_c;
	}
};

struct sMenuDHead {
	// The parent name comes before the name: the arguments are evaluated right to left, and the original
	// constructs the "NoName" temporary first.
	sMenuDHead(unsigned int p_flags, const String24& p_parentName, const String24& p_name)
		: m_flags(p_flags), m_name(p_name), m_parentName(p_parentName)
	{
	}

	unsigned int m_flags;  // 0x00
	String24 m_name;        // 0x04
	String24 m_parentName;  // 0x1c
};

// SIZE 0xdc
struct sMenuDDesc {
	sMenuDDesc(const sMenuDHead& p_head, const sPlacementDesc& p_placement, sFileName p_model)
		: m_head(p_head), m_placement(p_placement), m_model(p_model)
	{
	}

	sMenuDHead m_head;       // 0x00
	sPlacementDesc m_placement; // 0x34
	sFileName m_model;          // 0x5c
};

// FUNCTION: LEGORACERS2 0x4624c0
void cScrollingMenu::InitIconObjects()
{
	if (m_hasObjects) {
		sMenuDPlacement placement(sMenuDVec3(0.0f, 0.0f, 0.0f), sMenuDQuat(sMenuDVec3(0.0f, 0.0f, 0.0f), 1.0f), 0.0f, 0.0f, 0.0f);
		sMenuDHead head(0xe, String24(g_unk0x553888), String24("NoName"));
		sMenuDDesc desc(head, placement, sFileName("Game Data\\Objects\\bricks\\square\\1X1 red.MD2"));

		cObject** object = m_objects;
		int i;
		for (i = 0x32; i != 0; i--) {
			*object = new cGeneralStatic(9, (sObjectDesc*) &desc);
			(*object)->InitialiseObject();
			unsigned int& flags = (*object)->m_flags;
			flags |= 0x400000;
			object++;
		}
		m_unk0x1ebc = ((int*) m_objects[0]->m_unk0x48)[2];
	}
}

// FUNCTION: LEGORACERS2 0x462680
void cScrollingMenu::InitIconCarDisplays()
{
	if (m_hasUnk0x1e60) {
		cMenuEffect** effect = m_unk0x1e60;
		int i;

		for (i = 8; i != 0; i--) {
			*effect = new cMenuEffect;
			(*effect)->Initialise();
			effect++;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4626e0
void cScrollingMenu::SetTierIconPositions(int p_row, sMenuItem* p_item, float p_x, float p_y)
{
	float y = c_unk0x5326bc + p_y;
	float x = p_x + 0.5f;
	sMenuItem* startItem = p_item;
	float step = c_unk0x5326a4 + c_unk0x5326b0;
	int dir = m_table[p_row][ROW_DIR];
	float startX = x;
	int backward = 0;
	int done = 0;

	while (1) {
		if (x > -0.1f && x < 1.1f) {
			float size = c_unk0x5326a4;
			if (0.5f - c_unk0x5326ac <= x && x <= c_unk0x5326ac + 0.5f) {
				size = (((c_unk0x5326ac - FUN_inline_AbsBits(x - 0.5f)) * g_unk0x570c7c) * (c_unk0x5326a8 - c_unk0x5326a4)) + c_unk0x5326a4;
			}
			if (p_item->m_unk0x34 == 0) {
				cOverlay* sprite = m_sprites[m_numSprites];
				sMenuPairRaw spos;
				spos.m_x = x;
				m_numSprites++;
				spos.m_y = y;
				sprite->SetPosition((const sVec2*) &spos);
				sprite->SetTexturePage(p_item->m_unk0x28);
				sMenuPairRaw ssize;
				ssize.m_y = (c_unk0x5326b8 * (size));     // match-only DOUBLE-PAREN (single outer op_59 here): likely ASPECT(x) (c_aspect * (x))
				ssize.m_x = size;
				sprite->SetSize((const sVec2*) &ssize);
				sprite->SetVisibility(1);
			}
			else if (p_item->m_unk0x34 == 1) {
				cObject* obj = m_objects[m_numObjects];
				float fx = x; // match-only: opsplit (ilsolve), fx = x - 0.5f as copy then -=
				fx -= 0.5f;
				m_numObjects++;
				((int*) obj->m_unk0x48)[2] = (int) p_item->m_model;
				Vector pos = g_unk0x570cc8;
				pos.m_z = g_unk0x570cc8.m_z - fx * c_unk0x532698;
				pos.m_y -= c_unk0x532698 * p_y;
				Vector v = pos;
				cCamera* camera = m_camera;
				v -= *(Vector*) ((cUnk0x54*) ((char*) camera + 0x58))->GetPos();
				Vector w = v;
				float s = (1.0f - (size - c_unk0x5326a4) * (1.0f - 1.0f / c_unk0x53269c) * g_unk0x570cc0) * p_item->m_scale - 1.0f;
				float wx = w.m_x;
				w.m_x = wx * s;
				w.m_y = w.m_y * s;
				w.m_z = s * w.m_z;
				pos.m_x = pos.m_x + w.m_x;
				pos.m_y = w.m_y + pos.m_y;
				pos.m_z = w.m_z + pos.m_z;
				pos.m_x = pos.m_x + p_item->m_offset[0];
				pos.m_y = pos.m_y + p_item->m_offset[1];
				pos.m_z = pos.m_z + p_item->m_offset[2];
				cUnk0x54* body = (cUnk0x54*) ((char*) obj + 0x58);
				body->SetPos(&pos);
				Quaternion quat;
				CalculateRotationQuat(quat, p_item->m_unk0x50);
				body->SetRot(&quat);
				FUN_inline_ShowObject(obj);

				int index = p_item->m_unk0x48;
				if (index != -1) {
					sCarBuilderEntry* entry = &ChassisTable[index];
					cCarBuilderManager* cb = g_unk0x554470->m_unk0x6c; // match-only: names the chain load
					int wheel = cb->GetStoredWheelModel(entry->m_type);
					if (wheel != 0) {
						Quaternion flip;
						*(Vector*) &flip = sVec3C(0.0f, 1.0f, 0.0f);
						flip.m_w = 0.0f;
						flip.FUN_004a5500(quat);
						for (int i = 0; i < 4; i++) {
							obj = m_objects[m_numObjects];
							m_numObjects++;
							((int*) obj->m_unk0x48)[2] = wheel;
							Vector wv;
							if (entry->m_type >= 2 && entry->m_type <= 8) {
								switch (i) {
								case 0:
									wv.m_x = entry->m_b.m_x + entry->m_a.m_x;
									wv.m_z = entry->m_b.m_z + entry->m_a.m_z;
									break;
								case 2:
									wv.m_x = entry->m_b.m_x + entry->m_a.m_x;
									wv.m_z = entry->m_a.m_z - entry->m_b.m_z;
									break;
								case 3:
									wv.m_x = entry->m_a.m_x - entry->m_b.m_x;
									wv.m_z = entry->m_a.m_z - entry->m_b.m_z;
									break;
								default:
									wv.m_x = entry->m_a.m_x - entry->m_b.m_x;
									wv.m_z = entry->m_b.m_z + entry->m_a.m_z;
								}
							}
							else {
								switch (i) {
								case 1:
									wv.m_x = entry->m_b.m_x + entry->m_a.m_x;
									wv.m_z = entry->m_b.m_z + entry->m_a.m_z;
									break;
								case 2:
									wv.m_x = entry->m_a.m_x - entry->m_b.m_x;
									wv.m_z = entry->m_a.m_z - entry->m_b.m_z;
									break;
								case 3:
									wv.m_x = entry->m_b.m_x + entry->m_a.m_x;
									wv.m_z = entry->m_a.m_z - entry->m_b.m_z;
									break;
								default:
									wv.m_x = entry->m_a.m_x - entry->m_b.m_x;
									wv.m_z = entry->m_b.m_z + entry->m_a.m_z;
								}
							}
							wv.m_y = entry->m_a.m_y;
							Matrix matrix;
							matrix.FUN_004a4d30(&quat);
							wv.FUN_004a4e00(matrix);
							wv.m_x = wv.m_x + pos.m_x;
							wv.m_y = wv.m_y + pos.m_y;
							wv.m_z = wv.m_z + pos.m_z;
							cUnk0x54* wbody = (cUnk0x54*) ((char*) obj + 0x58);
							wbody->SetPos(&wv);
							if (i & 1) wbody->SetRot(&quat);
							else wbody->SetRot(&flip);
							if (entry->m_type <= 8) {
								FUN_inline_ShowObject(obj);
							}
							else {
								FUN_inline_HideObject(obj);
							}
						}
					}
				}
			}
			else if (p_item->m_unk0x34 == 2) {
				cMenuEffect* effect = m_unk0x1e60[m_numUnk0x1e60];
				float fx = x - 0.5f;
				m_numUnk0x1e60++;
				Vector pos = g_unk0x570cc8;
				pos.m_z = g_unk0x570cc8.m_z - fx * c_unk0x532698;
				pos.m_y -= c_unk0x532698 * p_y;
				Vector v = pos;
				cCamera* camera = m_camera;
				v -= *(Vector*) ((cUnk0x54*) ((char*) camera + 0x58))->GetPos();
				Vector center;
				FindCarDisplayOffset((sMenuBox*) p_item->m_unk0x30, &center);
				Vector w = v;
				float s = ((1.0f - (size - c_unk0x5326a4) * (1.0f - 1.0f / c_unk0x53269c) * g_unk0x570cc0) * 8.0f) * p_item->m_scale - 1.0f;
				float wx = w.m_x;
				w.m_x = wx * s;
				w.m_y = w.m_y * s;
				w.m_z = s * w.m_z;
				pos.m_x = pos.m_x + w.m_x;
				pos.m_y = w.m_y + pos.m_y;
				pos.m_z = w.m_z + pos.m_z;
				pos.m_x = center.m_x + pos.m_x;
				pos.m_y = center.m_y + pos.m_y;
				pos.m_z = pos.m_z + center.m_z;
				pos.m_x = pos.m_x + p_item->m_offset[0];
				pos.m_y = pos.m_y + p_item->m_offset[1];
				pos.m_z = pos.m_z + p_item->m_offset[2];
				Quaternion quat;
				CalculateRotationQuat(quat, p_item->m_unk0x50);
				effect->SetNewCar((sHudModel*) p_item->m_unk0x30, (sHudVec3*) &pos, &quat, 0);
			}

			if (p_item->m_values[dir] >= 0) {
				if (m_texts[m_numTexts] == 0) {
					sOverlayTextDesc desc;
					desc.m_font = (cFont*) g_unk0x5544c4->m_font;
					desc.m_layer = 3;
					m_texts[m_numTexts] = g_overlayManager.GetTextString(&desc, -1);
				}
				cTextString* text = m_texts[m_numTexts];
				m_numTexts++;
				String24 name;
				sprintf((char*) &name, "%d", p_item->m_values[dir]);
				text->SetScale(0.7f);
				sMenuPairRaw tpos;
				tpos.m_x = x;
				tpos.m_y = y - 0.04f;
				text->SetPosition((const sVec2*) &tpos, -1);
				text->FUN_004b3b70((const char*) &name, 9, 0);
			}
		}
		float limit = 1.1f - step;
	test:
		if (x <= limit) {
			if (backward) {
				goto back;
			}
			if (p_item != 0) {
				goto forward;
			}
		}
		backward = 1;
		p_item = startItem;
		x = startX;
	back:
		if (p_item == 0) {
			if (backward) {
				done = 1;
				goto check;
			}
		}
		else if (backward) {
			p_item = p_item->m_prev[dir];
			x = x - step;
			goto found;
		}
	forward:
		p_item = p_item->m_next[dir];
		x = step + x;
	found:
		if (p_item != 0) {
			unsigned int bit = 1 << dir;
			while (1) {
				if (p_item->m_mask & bit) {
					break;
				}
				if (backward) {
					p_item = p_item->m_prev[dir];
				}
				else {
					p_item = p_item->m_next[dir];
				}
				if (p_item == 0) {
					break;
				}
			}
			if (p_item != 0 && (p_item->m_mask & bit)) {
				goto check;
			}
		}
		goto test;
	check:
		if (x < -0.1f || done) {
			return;
		}
	}
}

// FUNCTION: LEGORACERS2 0x463060
void cScrollingMenu::DoMoveLeft()
{
	float frac = m_invTime * m_time;

	SetTierIconPositions(m_row, m_current, -((c_unk0x5326a4 + c_unk0x5326b0) * m_speed * frac), 0.0f);
	DoTextCrossFade(frac);
}

// FUNCTION: LEGORACERS2 0x4630c0
void cScrollingMenu::DoMoveRight()
{
	float frac = m_invTime * m_time;

	SetTierIconPositions(m_row, m_current, (c_unk0x5326a4 + c_unk0x5326b0) * m_speed * frac, 0.0f);
	DoTextCrossFade(frac);
}

// FUNCTION: LEGORACERS2 0x463120
void cScrollingMenu::DoMoveUp()
{
	float local;
	float other;
	float value;
	float frac = m_invTime * m_time;

	if (frac > 0.65f) {
		local = (frac - 0.65f) * c_unk0x5326dc;
		value = (c_unk0x5326a4 + c_unk0x5326b4) * c_unk0x5326b8 * local;
		other = (1.0f - local) * (c_unk0x5326a4 + c_unk0x5326b4) * c_unk0x5326b8;
	}
	else {
		float wave = (float) sin((frac * c_pi) * c_unk0x5326d8);
		local = wave * 0.03f;
		value = -(wave * 0.03f);
		other = (c_unk0x5326a4 + c_unk0x5326b4) * c_unk0x5326b8 + local;
	}

	SetTierIconPositions(m_row, m_current, 0.0f, -value);
	SetTierIconPositions(m_previousRow, m_previous, 0.0f, other);
	DoTextCrossFade(local);
}

// FUNCTION: LEGORACERS2 0x463200
void cScrollingMenu::DoMoveDown()
{
	float local;
	float first;
	float second;
	float frac = m_invTime * m_time;

	if (frac > 0.65f) {
		local = (frac - 0.65f) * c_unk0x5326dc;
		first = (c_unk0x5326a4 + c_unk0x5326b4) * c_unk0x5326b8 * local;
		second = (1.0f - local) * (c_unk0x5326a4 + c_unk0x5326b4) * c_unk0x5326b8;
	}
	else {
		float wave = (float) sin((frac * c_pi) * c_unk0x5326d8);
		local = wave * 0.03f;
		first = -(wave * 0.03f);
		second = (c_unk0x5326a4 + c_unk0x5326b4) * c_unk0x5326b8 + local;
	}

	SetTierIconPositions(m_row, m_current, 0.0f, first);
	SetTierIconPositions(m_previousRow, m_previous, 0.0f, -second);
	DoTextCrossFade(local);
}

// FUNCTION: LEGORACERS2 0x4632f0
void cScrollingMenu::DoFadeText()
{
	DoTextCrossFade(m_invTime * m_time);
}

// FUNCTION: LEGORACERS2 0x463310
void cScrollingMenu::DoTextCrossFade(float p_alpha)
{
	if (m_labels[m_flip == 0]->m_text->m_flags & 2) {
		sColor color(0xff, 0xff, 0xff, 0);
		color.m_a = (unsigned char) (int) (p_alpha * 255.0f);
		m_labels[m_flip == 0]->m_text->SetColour((unsigned int*) &color);
		color.m_a = 0xff - color.m_a;
		m_labels[m_flip]->m_text->SetColour((unsigned int*) &color);
	}
}

// FUNCTION: LEGORACERS2 0x463390
void cScrollingMenu::FindModelParams(cModel* p_model, sMenuItem* p_item)
{
	float min[3];
	float max[3];
	min[0] = 3.4028235e+38f;
	min[1] = 3.4028235e+38f;
	min[2] = 3.4028235e+38f;
	max[0] = -3.4028235e+38f;
	max[1] = -3.4028235e+38f;
	max[2] = -3.4028235e+38f;

	int meshes = p_model->m_groups->m_numMeshes;
	for (int i = 0; i < meshes; i++) {
		cVertexBufferView* vb = p_model->m_groups->m_meshes[i].m_unk0x0c;
		int count = vb->VTable0x30();
		vb->VTable0x04(0, count, 0, 0);
		int vert;
		for (vert = 0; vert < count; vert++) {
			vb->VTable0x4c(vert);
			float* pos = (float*) vb->VTable0x58();
			if (pos[0] > max[0]) {
				max[0] = pos[0];
			}
			if (pos[0] < min[0]) {
				min[0] = pos[0];
			}
			if (pos[1] > max[1]) {
				max[1] = pos[1];
			}
			if (pos[1] < min[1]) {
				min[1] = pos[1];
			}
			if (pos[2] > max[2]) {
				max[2] = pos[2];
			}
			if (pos[2] < min[2]) {
				min[2] = pos[2];
			}
		}
		vb->VTable0x08(0);
	}

	float height = max[1] - min[1];
	if (height > 0.24f) {
		p_item->m_scale = height * 4.166667f;
	}
	else {
		p_item->m_scale = 1.0f;
	}
	*(Vector*) p_item->m_offset = *(Vector*) min;
	*(Vector*) p_item->m_offset += *(Vector*) max;
	*(Vector*) p_item->m_offset *= -0.5f;
}

// FUNCTION: LEGORACERS2 0x463550
void cScrollingMenu::FindCarDisplayOffset(sMenuBox* p_box, Vector* p_out)
{
	*p_out = p_box->m_a;
	p_out->m_x = p_box->m_b.m_x + p_out->m_x;
	p_out->m_y = p_box->m_b.m_y + p_out->m_y;
	p_out->m_z = p_box->m_b.m_z + p_out->m_z;
	p_out->m_x = p_out->m_x * 0.5f;
	p_out->m_z = p_out->m_z * 0.5f;
	p_out->m_y = p_out->m_y * -0.5f;
}

// Sprite description as the arrow set-up builds it (layout of sOverlaySpriteDesc; the shapes
// of worldrain.cpp's): position, size and uv corners are single vectors, the texture handle is
// built by the out-of-line constructor 0x40b840.
// SIZE 0x54
struct sArrowSpriteDesc {
	sArrowSpriteDesc() : m_color(0xffffffff)
	{
		m_unk0x40 = 0.0f;
		m_unk0x44 = 0;
		m_mode = 0;
		m_viewport = 0;
		m_layer = 0;
		m_pos = m_size = sVec2(0.0f, 0.0f);
		m_clip[0] = sVec2(0.0f, 0.0f);
		m_clip[1] = sVec2(1.0f, 1.0f);
	}

	sVec2 m_pos;            // 0x00
	sVec2 m_size;           // 0x08 bottom right corner
	sVec2 m_clip[2];        // 0x10
	float m_tileW;          // 0x20
	float m_tileH;          // 0x24
	unsigned int m_color;   // 0x28
	cUnk0x40b840 m_texture; // 0x2c
	sVec2 m_uv0;            // 0x30
	sVec2 m_uv1;            // 0x38
	float m_unk0x40;        // 0x40
	int m_unk0x44;          // 0x44
	int m_mode;             // 0x48
	int m_viewport;         // 0x4c
	int m_layer;            // 0x50
};

// FUNCTION: LEGORACERS2 0x4635c0
void cScrollingMenu::InitArrows()
{
	int i;

	m_arrowTex0 = g_renderer->LoadTexture(g_unk0x543e4c, 0, -1, 1, 1);
	m_arrowTex1 = g_renderer->LoadTexture(g_unk0x543e50, 0, -1, 1, 1);

	sArrowSpriteDesc desc;

	desc.m_size = desc.m_pos = sVec2(0.0f, 0.0f);
	desc.m_size += g_unk0x570c60;
	desc.m_mode = 1;
	desc.m_texture.m_unk0x00 = m_arrowTex0;

	for (i = 0; i < 2; i++) {
		float x;

		if (i == 0) {
			x = 3.0f;
		}
		else {
			x = c_unk0x5326f0;
		}

		desc.m_uv0 = sVec2(x * 0.0078125f, 0.1328125f);
		desc.m_uv1 = sVec2((x + 55.0f) * 0.0078125f, 0.8671875f);

		m_arrows[i] = g_overlayManager.GetOverlay((const sOverlaySpriteDesc*) &desc);
		m_arrows[i]->SetLayer(0xe);
		m_arrows[i]->SetVisibility(0);

		sMenuPairRaw pos;
		pos.m_x = ((c_unk0x5326a4 + c_unk0x5326a8) * 0.5f + c_unk0x5326b0) * 0.5f;

		if (i == 0) {
			pos.m_x = 0.5f - pos.m_x;
		}
		else {
			pos.m_x = pos.m_x + 0.5f;
		}

		pos.m_y = c_unk0x5326bc + 0.002f;
		m_arrows[i]->SetPosition((const sVec2*) &pos);
	}
}

// FUNCTION: LEGORACERS2 0x4637a0
void cScrollingMenu::ShutDownArrows()
{
	int i;

	for (i = 1; i >= 0; i--) {
		m_arrows[i]->Free();
		m_arrows[i] = 0;
	}

	g_renderer->UnloadTexture(m_arrowTex1, 1);
	g_renderer->UnloadTexture(m_arrowTex0, 1);
}

// A unit axis built in place (stands in for the PS2 Vector(x, y, z) constructor).
struct sMenuAxis : public Vector {
	sMenuAxis(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
};

// Vector * scalar by value (PS2 Vector operator*(float)). The result is a named Vector that is
// returned: the 0 * s of the x and z parts is one folded value, stored once to x and kept in a
// temporary for z (the original's `fld 0.0; fst [t]; fstp [q.x]`).
inline Vector FUN_inline_MenuScaled(const Vector& p_v, float p_s)
{
	Vector r;
	r.m_x = p_v.m_x * p_s;
	r.m_y = p_v.m_y * p_s;
	r.m_z = p_v.m_z * p_s;
	return r;
}

// Rotation of p_angle (already halved) about p_axis: PS2 Quaternion::Quaternion(const Vector&, float).
inline void FUN_inline_MenuAxisAngle(Quaternion& p_q, const Vector& p_axis, float p_angle)
{
	float s = (float) sin(p_angle);
	(Vector&) p_q = FUN_inline_MenuScaled(p_axis, s);
	p_q.m_w = (float) cos(p_angle);
}

// FUNCTION: LEGORACERS2 0x4637f0
void cScrollingMenu::CalculateRotationQuat(Quaternion& p_out, int p_degrees)
{
	float turns = (float) (p_degrees % 360);
	turns = turns * c_unk0x5326f4;
	float angle = turns * (c_pi + c_pi) * 0.5f;
	Quaternion rot;
	FUN_inline_MenuAxisAngle(rot, sMenuAxis(0.0f, 1.0f, 0.0f), angle);
	p_out = rot;
}

// FUNCTION: LEGORACERS2 0x463870
cScrollingTextString::cScrollingTextString()
{
	m_text = 0;
	m_scale = 1.0f;
}

// FUNCTION: LEGORACERS2 0x463880
void cScrollingTextString::Initialise()
{
	sScrollTextDesc desc;

	desc.m_font = 0;
	desc.m_unk0x04 = -1;
	desc.m_clip0 = sMenuPair(0.0f, 0.0f);
	desc.m_unk0x20 = 0;
	desc.m_unk0x24 = 0;
	desc.m_unk0x28 = 1.0f;
	desc.m_unk0x2c = 0.0f;
	desc.m_unk0x30 = 0;
	desc.m_clip1 = sMenuPair(1.0f, 1.0f);

	m_text = g_overlayManager.GetTextString((const sOverlayTextDesc*) &desc, -1);
	m_width = 0.0f;
}

// FUNCTION: LEGORACERS2 0x463900
void cScrollingTextString::ShutDown()
{
	if (m_text) {
		m_text->Free();
		m_text = 0;
	}
}

// FUNCTION: LEGORACERS2 0x463920
void cScrollingTextString::MovePosition(const sVec2* p_pos)
{
	sUnkFloat2 pos = *(sUnkFloat2*) &m_text->m_desc.m_x;

	pos.m_x += p_pos->m_x;
	pos.m_y += p_pos->m_y;

	if (pos.m_x <= -m_width) {
		pos.m_x = 0.0f;
	}

	if (pos.m_x >= m_width) {
		pos.m_x = 0.0f;
	}

	m_text->SetPosition((const sVec2*) &pos, -1);
}

// FUNCTION: LEGORACERS2 0x4639a0
void cScrollingTextString::SetFontAndSize(cFont* p_font, float p_scale)
{
	m_text->SetFont(p_font);
	m_text->SetScale(p_scale);
	m_scale = p_scale;
}

// FUNCTION: LEGORACERS2 0x4639d0
void cScrollingTextString::SetText(int p_id, unsigned int p_flags, float p_speed)
{
	if (p_id == -1) {
		m_text->FUN_004b3b10(-1, 0, 0);
	}
	else {
		cLocalisationStringsManager* localisation = g_unk0x679b70;

		if (!localisation->GetString(p_id, (wchar_t**) &p_id)) {
			return;
		}

		RepeatString((const wchar_t*) p_id, p_flags, p_speed);
	}

	sUnkFloat2 pos = *(sUnkFloat2*) &m_text->m_desc.m_x;

	pos.m_x = 0.0f;
	m_text->SetPosition((const sVec2*) &pos, -1);
	m_text->SetScale(m_scale);
}

// FUNCTION: LEGORACERS2 0x463a60
void cScrollingTextString::RepeatString(const wchar_t* p_text, unsigned int p_flags, float p_speed)
{
	m_text->FUN_004b3980(p_text, p_flags, p_speed);
	m_text->SetScale(m_scale);

	int count = 0;
	float width = m_text->m_width;
	m_width = width;
	if (width > 0.0001f) {
		count = FUN_inline_FloatToInt(1.0f / width + c_unk0x5326f8);
	}

	for (int i = 0; i < count; i++) {
		m_text->FUN_004b3bb0(p_text, 0);
		m_text->SetScale(m_scale);
	}
}

// FUNCTION: LEGORACERS2 0x463af0
void cScrollingTextString::FUN_00463af0(float p_dt)
{
	float delta[2];

	delta[0] = c_unk0x5326d4 * p_dt;
	delta[1] = 0.0f;
	MovePosition((const sVec2*) delta);
}

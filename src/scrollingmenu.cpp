#include "speedconv.h"
#include "gamestatics.h"
#include "scrollingmenu.h"
#include "fontset.h"
#include "mathmacros.h"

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
#include "modelinstance.h"
#include "mobilebody.h"
#include <stdio.h>

#include <math.h>
#include <string.h>

#include "carbrickdisplay.h"
#include "display.h"
#include "profile.h"
#include "camera.h"
#include "vec2.h"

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
const float cScrollingMenu::ICON_SIZE = 0.08f;

// GLOBAL: LEGORACERS2 0x5326a8
const float cScrollingMenu::ENLARGED_ICON_SIZE = 0.115f;

// GLOBAL: LEGORACERS2 0x5326ac
const float cScrollingMenu::SCALE_AREA_X = 0.03f;

// GLOBAL: LEGORACERS2 0x5326b0
const float cScrollingMenu::ICON_SPACING = 0.07f;

// GLOBAL: LEGORACERS2 0x5326b4
const float cScrollingMenu::ICON_SPACING_Y = 0.025f;

// GLOBAL: LEGORACERS2 0x5326b8
const float cScrollingMenu::ASPECT_RATIO = 1.3333334f;

// GLOBAL: LEGORACERS2 0x5326bc
const float cScrollingMenu::ICON_Y_POSITION = 0.19f;

// GLOBAL: LEGORACERS2 0x5326c0
const float cScrollingMenu::LEFT_RIGHT_TIME = 0.3f;

// GLOBAL: LEGORACERS2 0x5326c4
const float cScrollingMenu::UP_DOWN_TIME = 0.4f;

// GLOBAL: LEGORACERS2 0x5326c8
const float cScrollingMenu::FADE_TEXT_TIME = 0.2f;

// GLOBAL: LEGORACERS2 0x5326cc
const float cScrollingMenu::TEXT_Y_POSITION = 0.252f;

// GLOBAL: LEGORACERS2 0x5326d0
const float cScrollingMenu::TEXT_SCALE = 0.4f;

// GLOBAL: LEGORACERS2 0x5326d4
const float cScrollingTextString::TEXT_SCROLL_SPEED = -0.125f;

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
const Vector IconObjectCentrePos(100.0f, -100.0f, 0.0f);

// 0x460590 / 0x4605a0
// GLOBAL: LEGORACERS2 0x570cd8
const Vector IconObjectCamOffset = Vector(-6.25f, 5.0f, 0.0f);

// 0x4605c0 / 0x4605d0
// GLOBAL: LEGORACERS2 0x570c98
const Vector IconObjectCamTargetOffset(0.0f, 0.0f, 0.0f);

// 0x4605f0 / 0x460600
// GLOBAL: LEGORACERS2 0x570c70
const Vector IconObjectCamUpDir(0.0f, 1.0f, 0.0f);

// 0x460620 / 0x460630
// GLOBAL: LEGORACERS2 0x570c88
const sPoint IconObjectCamViewPortPos(0.0f, 0.13f);

// 0x460650 / 0x460660
// GLOBAL: LEGORACERS2 0x570c58
const sPoint IconObjectCamViewPortSize(1.0f, 0.12f);

// The next three initialisers (0x462120 / 0x462130, 0x462150 / 0x462160, 0x462180 / 0x462190)
// are in the middle of the unit; they are defined further down.

// GLOBAL: LEGORACERS2 0x543e48
const char* cScrollingMenu::DISABLED_ICON_NAME = "Game Data\\Frontend\\Ch Builder Bits\\cross2.tga";

// GLOBAL: LEGORACERS2 0x543e4c
const char* cScrollingMenu::ARROW_INACTIVE_NAME = "Game Data\\Frontend\\Ch Builder Bits\\Arrows Inactive.tga";

// GLOBAL: LEGORACERS2 0x543e50
const char* cScrollingMenu::ARROW_ACTIVE_NAME = "Game Data\\Frontend\\Ch Builder Bits\\Arrows Active.tga";

// The icons of the menu (0x5447f8, 3 entries; the count is at 0x5448c4).
// GLOBAL: LEGORACERS2 0x5447f8
sInitOverlayProps ScrollingMenuProps[3] = {
	{ "icon_background", 0.0f, 0.13f, 1.0f, 0.38f, 0.1f, 0.125f, 0xff, 0xff, 0xff, 0xff,
	  "Game Data\\Frontend\\Ch Builder Bits\\red_peg_tile.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 0, 2, 0 },
	{ "icon_background_trans0", 0.0f, 0.13f, 1.0f, 0.25f, 0.0f, 0.0f, 0xff, 0xff, 0xff, 0xc0,
	  "Game Data\\Frontend\\Ch Builder Bits\\ch middle.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 7, 0, 1 },
	{ "string_background", 0.0f, 0.25f, 1.0f, 0.3f, 0.0f, 0.0f, 0xff, 0xff, 0xff, 0xff,
	  "Game Data\\Common\\Textures\\bricktile_1_black.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 0, 0, 5 },
};

// GLOBAL: LEGORACERS2 0x5448c4
int NumScrollingMenuProps = 3;

// FUNCTION: LEGORACERS2 0x460680 FOLDED
cStaticOverlayManager::cStaticOverlayManager()
{
}

// FUNCTION: LEGORACERS2 0x460690
void cStaticOverlayManager::Build(sInitOverlayProps* p_descs, int p_count)
{
	int i;

	m_count = 0;

	sOverlayProps desc;

	for (i = 0; i < p_count; i++, p_descs++) {
		cBGRA color(p_descs->m_b, p_descs->m_g, p_descs->m_r, p_descs->m_a);
		cTextureUV uv0(p_descs->m_u0, p_descs->m_v0);
		cTextureUV uv1(p_descs->m_u1, p_descs->m_v1);
		desc.m_color = color;
		desc.m_texture.m_uv[0] = uv0;
		desc.m_texture.m_uv[1] = uv1;
		desc.m_texture.m_page = gpRenderer->LoadTexture(p_descs->m_texture, tMapTypeBase, -1, 1, 1);
		sPoint pos(p_descs->m_x, p_descs->m_y);
		sPoint size(p_descs->m_width, p_descs->m_height);
		sPoint tile(p_descs->m_tileX, p_descs->m_tileY);
		desc.m_angle = p_descs->m_angle;
		desc.m_transparency = (eTransparencyType) p_descs->m_transparency;
		desc.m_rect[0] = pos;
		desc.m_rect[1] = size;
		desc.m_tile = tile;
		desc.m_mode = p_descs->m_mode;

		m_sprites[m_count] = g_overlayManager.GetOverlay(desc);
		m_sprites[m_count]->SetLayer(p_descs->m_layer);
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
		gpRenderer->UnloadTexture(m_sprites[i]->m_desc.m_texture.m_page, 1);
		m_sprites[i]->Free();
		m_sprites[i] = 0;
	}

	m_count = 0;
}

// FUNCTION: LEGORACERS2 0x460970
cOverlay* cStaticOverlayManager::GetOverlay(const char* p_name)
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
	: m_capacity(p_capacity), m_hasObjects(0), m_hasCarDisplays(0), m_iconModel(0), m_upCamera(-1),
	  m_current(0), m_icons()
{
	int i;

	for (i = 0; i < 0x32; i++) {
		m_objects[i] = 0;
	}

	for (i = 0; i < 8; i++) {
		m_carDisplays[i] = 0;
	}

	for (i = 0; i < 8; i++) {
		m_texts[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x460a50
cScrollingMenu::~cScrollingMenu()
{
}

// FUNCTION: LEGORACERS2 0x460a60
void cScrollingMenu::BeginBuild()
{
	int i;

	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	m_items = (sMenuItemInternal*) mm->GetMemory(m_capacity * sizeof(sMenuItemInternal), "Memory for cScrollingMenu");
	m_numItems = 0;
	m_hasObjects = 0;
	m_hasCarDisplays = 0;

	for (i = 0; i < 2; i++) {
		cScrollingTextString* text = new cScrollingTextString;
		m_labels[i] = text;
		text->Initialise();
	}

	for (int j = 0; j < 0x40; j++) {
		for (int col = 0; col < 5; col++) {
			m_tiers[j].m_count[col] = -1;
		}
	}
}

// FUNCTION: LEGORACERS2 0x460b10
void cScrollingMenu::AddTier(sInitScrollingMenuTier& p_desc)
{
	sScrollingMenuTier* tier = &m_tiers[p_desc.m_row];
	int i;

	for (i = 0; i < 5; i++) {
		tier->m_head[i] = 0;
		tier->m_tail[i] = 0;
		tier->m_cur[i] = 0;
		tier->m_count[i] = 0;
		tier->m_active[i] = 0;
	}

	tier->m_dir = 0;
	tier->m_parent = p_desc.m_parent;
	tier->m_textId = p_desc.m_textId;
	tier->m_loop = p_desc.m_loop;
}

// FUNCTION: LEGORACERS2 0x460b60
void cScrollingMenu::AddItem(cScrollingMenu::sInitScrollingMenuItem& p_desc, int p_mask)
{
	int link = p_desc.m_link;
	int row = p_desc.m_row;
	sMenuItemInternal* item = GetNewItem();

	NewLinkedListEntry(row, item, p_mask);

	if (p_desc.m_texture != 0) {
		item->m_texture = gpRenderer->LoadTexture(p_desc.m_texture, tMapTypeBase, -1, 1, 1);
	}
	else {
		item->m_texture = -1;
	}

	if (p_desc.m_model != 0) {
		item->m_model = cModel::Read(p_desc.m_model, 0, 0, 1);
		FindModelParams(item->m_model, item);

		float scale = 1.0f;

		if (p_desc.m_size != 0.0f) {
			scale = 1.0f / p_desc.m_size;
		}

		item->m_scale = scale * item->m_scale;
		item->m_offset.m_y = p_desc.m_offsetY + item->m_offset.m_y;
		m_hasObjects = 1;
	}
	else {
		item->m_model = 0;
	}

	if (p_desc.m_creation != 0) {
		item->m_creation = p_desc.m_creation;

		if (p_desc.m_size > 0.001f) {
			item->m_scale = 1.0f / p_desc.m_size;
		}
		else {
			item->m_scale = 1.0f;
		}

		float y = p_desc.m_offsetY;
		Vector offset;
		offset.m_x = 0.0f;
		offset.m_y = y;
		offset.m_z = 0.0f;
		item->m_offset = offset;
		m_hasCarDisplays = 1;
	}
	else {
		item->m_creation = 0;
	}

	item->m_chassisIndex = p_desc.m_chassisIndex;
	item->m_rotation = p_desc.m_rotation;
	item->m_type = p_desc.m_type;
	item->m_textId = p_desc.m_textId;
	item->m_id = p_desc.m_id;
	item->m_link = link;
	item->m_mask = p_mask;

	int i;

	for (i = 0; i < 5; i++) {
		item->m_values[i] = p_desc.m_values[i];
	}
}

// FUNCTION: LEGORACERS2 0x460cd0
void cScrollingMenu::EndBuild()
{
	int i;
	int j;

	for (i = 0; i < 0x40; i++) {
		for (j = 0; j < 5; j++) {
			m_tiers[i].m_cur[j] = m_tiers[i].m_head[j];
		}
	}

	m_disabledIconTexture = gpRenderer->LoadTexture(cScrollingMenu::DISABLED_ICON_NAME, tMapTypeBase, -1, 1, 1);
	InitIconOverlays();
	InitIconObjects();
	InitIconCarDisplays();
	InitArrows();
	m_icons.Build(ScrollingMenuProps, NumScrollingMenuProps);

	cOverlay* background = m_icons.GetOverlay("icon_background");
	m_backgroundTexture = background->m_desc.m_texture.m_page;

	cBGRA color(0xff, 0xff, 0xff, 0xff);
	sPoint pos;
	float y = cScrollingMenu::TEXT_Y_POSITION;
	pos.m_y = y;
	pos.m_x = 0.0f;

	m_labels[0]->m_text->SetColour(color);
	m_labels[1]->m_text->SetColour(color);
	m_labels[0]->m_text->SetPosition(pos, -1);
	m_labels[1]->m_text->SetPosition(pos, -1);
	m_labels[0]->m_text->SetLayer(6);
	m_labels[1]->m_text->SetLayer(6);
	m_labels[0]->m_text->SetVisibility(0);
	m_labels[1]->m_text->SetVisibility(0);
}

// FUNCTION: LEGORACERS2 0x460e20
void cScrollingMenu::Show(int p_texture, int p_keep)
{
	int i;

	cOverlay* background = m_icons.GetOverlay("icon_background");
	background->SetTexturePage(p_texture);
	m_icons.Show();
	m_iconsHidden = 1;

	if (p_keep == 0) {
		m_labels[0]->m_text->SetVisibility(1);
		m_labels[1]->m_text->SetVisibility(1);

		for (i = 0; i < 2; i++) {
			m_arrows[i]->SetVisibility(1);
		}

		m_iconsHidden = 0;
		m_row = 0;
		m_previousRow = -1;
		m_current = m_tiers[m_row].m_cur[m_tiers[m_row].m_dir];

		int id = m_current->m_textId;

		if (id != -1) {
			m_labels[0]->SetText(id, 0, 0);
		}
		else {
			m_labels[0]->SetText(m_tiers[0].m_textId, 0, 0);
		}
		m_flip = 0;
		m_time = 0;
		m_speed = 1.0f;
		m_state = eScrollingMenuState_Idle;
		m_pending = eScrollingMenuState_Idle;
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
		if (m_carDisplays[i]) {
			m_carDisplays[i]->DestroyCar();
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
	if (m_upCamera == -1) {
		m_upCamera = gTheGameManager.m_pSecondaryManager->GetCamera3D(m_camera);
	}

	sDisplayOptions* options = gpDisplayChars;
	float width = (float) options->m_width;
	float height = (float) options->m_height;
	int y0 = FloatToInt(IconObjectCamViewPortSize.m_y * height);
	int x1 = FloatToInt(IconObjectCamViewPortSize.m_x * width);
	int y1 = FloatToInt(IconObjectCamViewPortPos.m_y * height);
	int x0 = FloatToInt(IconObjectCamViewPortPos.m_x * width);

	m_camera->SetDimensions(cRect(x0, y1, x1, y0));

	float fov = c_unk0x5326a0;
	m_camera->m_fov = fov;
	m_camera->SetCameraActive();

	Vector target = IconObjectCentrePos;
	Vector position = IconObjectCentrePos;

	target += IconObjectCamOffset;
	m_camera->PointAtThereFromHere(target, position, IconObjectCamUpDir);
}

// FUNCTION: LEGORACERS2 0x461110
void cScrollingMenu::ReturnCamera()
{
	if (m_upCamera != -1) {
		gTheGameManager.m_pSecondaryManager->ReturnCamera3D(m_camera, m_upCamera);
		m_camera = 0;
		m_upCamera = -1;
	}
}

// FUNCTION: LEGORACERS2 0x461150
void cScrollingMenu::ShowText()
{
	if (m_state == eScrollingMenuState_Idle) {
		m_flip = (m_flip == 0);
		m_state = eScrollingMenuState_FadeText;
		m_time = cScrollingMenu::FADE_TEXT_TIME;
		m_invTime = 1.0f / cScrollingMenu::FADE_TEXT_TIME;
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
	m_state = eScrollingMenuState_FadeText;
	m_time = cScrollingMenu::FADE_TEXT_TIME;
	m_invTime = 1.0f / cScrollingMenu::FADE_TEXT_TIME;
}

// FUNCTION: LEGORACERS2 0x461230
void cScrollingMenu::HideIcons()
{
	int i;

	for (i = 0; i < 2; i++) {
		m_arrows[i]->SetVisibility(0);
	}

	m_iconsHidden = 1;
}

// FUNCTION: LEGORACERS2 0x461260
void cScrollingMenu::SetFont(cFont* p_font)
{
	m_labels[0]->SetFontAndSize(p_font, cScrollingMenu::TEXT_SCALE);
	m_labels[1]->SetFontAndSize(p_font, cScrollingMenu::TEXT_SCALE);
}

// FUNCTION: LEGORACERS2 0x4612a0
void cScrollingMenu::Destroy()
{
	int i;

	cOverlay* background = m_icons.GetOverlay("icon_background");
	background->SetTexturePage(m_backgroundTexture);
	m_icons.Destroy();
	ShutDownArrows();

	cCarDisplay** effect = &m_carDisplays[7];

	for (i = 8; i != 0; i--, effect--) {
		if (*effect) {
			(*effect)->ShutDown();
			delete *effect;
			*effect = 0;
		}
	}

	cGeneralStatic** object = &m_objects[0x31];

	for (i = 0x32; i != 0; i--, object--) {
		if (*object) {
			(*object)->m_pRenderObject->m_pModel = m_iconModel;
			(*object)->ShutDownObject();
			delete *object;
			*object = 0;
		}
	}

	for (i = 0; i < 0x20; i++) {
		m_sprites[i]->Free();
	}

	gpRenderer->UnloadTexture(m_disabledIconTexture, 1);

	sMenuItemInternal* items = m_items;

	for (i = m_numItems - 1; i >= 0; i--) {
		cModel* model = items[i].m_model;
		if (model) {
			if (ModelTracker.DeleteModel(model)) {
				items[i].m_model = 0;
			}
		}

		if (items[i].m_texture > -1) {
			gpRenderer->UnloadTexture(items[i].m_texture, 1);
		}
	}

	for (i = 1; i >= 0; i--) {
		m_labels[i]->ShutDown();
		delete m_labels[i];
	}

	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	mm->FreeMemory(m_items);
}

// FUNCTION: LEGORACERS2 0x461410
int cScrollingMenu::MoveLeft()
{
	if (m_state != eScrollingMenuState_Idle) {
		if (m_pending == eScrollingMenuState_Idle) {
			m_pending = eScrollingMenuState_MoveLeft;
		}

		return 0;
	}

	sMenuItemInternal* start = m_current;
	int found = 0;
	int dir = m_tiers[m_row].m_dir;
	sMenuItemInternal* item = start->m_prev[dir];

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

				if (item->m_textId != -1) {
					m_flip = (m_flip == 0);
					m_labels[m_flip]->SetText(item->m_textId, 0, 0);
					m_labels[m_flip]->m_text->SetVisibility(1);
				}
				else if (start->m_textId != -1) {
					m_flip = (m_flip == 0);
					m_labels[m_flip]->SetText(m_tiers[m_row].m_textId, 0, 0);
					m_labels[m_flip]->m_text->SetVisibility(1);
				}

				m_arrows[0]->SetTexturePage(m_arrowTex1);
				m_state = eScrollingMenuState_MoveLeft;
				m_time = cScrollingMenu::LEFT_RIGHT_TIME;
				m_invTime = 1.0f / cScrollingMenu::LEFT_RIGHT_TIME;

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
	if (m_state != eScrollingMenuState_Idle) {
		if (m_pending == eScrollingMenuState_Idle) {
			m_pending = eScrollingMenuState_MoveRight;
		}

		return 0;
	}

	sMenuItemInternal* start = m_current;
	int found = 0;
	int dir = m_tiers[m_row].m_dir;
	sMenuItemInternal* item = start->m_next[dir];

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

				if (item->m_textId != -1) {
					m_flip = (m_flip == 0);
					m_labels[m_flip]->SetText(item->m_textId, 0, 0);
					m_labels[m_flip]->m_text->SetVisibility(1);
				}
				else if (start->m_textId != -1) {
					m_flip = (m_flip == 0);
					m_labels[m_flip]->SetText(m_tiers[m_row].m_textId, 0, 0);
					m_labels[m_flip]->m_text->SetVisibility(1);
				}

				m_arrows[1]->SetTexturePage(m_arrowTex1);
				m_state = eScrollingMenuState_MoveRight;
				m_time = cScrollingMenu::LEFT_RIGHT_TIME;
				m_invTime = 1.0f / cScrollingMenu::LEFT_RIGHT_TIME;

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
	if (m_state != eScrollingMenuState_Idle) {
		if (m_pending == eScrollingMenuState_Idle) {
			m_pending = eScrollingMenuState_MoveUp;
		}

		return;
	}

	int row = m_row;

	if (m_tiers[row].m_parent != -1) {
		m_previousRow = row;
		m_previous = m_current;
		m_tiers[row].m_cur[m_tiers[row].m_dir] = m_current;

		int parent = m_tiers[m_row].m_parent;

		while (parent != -1) {
			m_row = parent;

			if (m_tiers[parent].m_active[m_tiers[parent].m_dir] > 1) {
				break;
			}

			parent = m_tiers[parent].m_parent;
		}

		m_current = m_tiers[m_row].m_cur[m_tiers[m_row].m_dir];
		MakeSureCurrentItemIsEnabled();
		m_flip = (m_flip == 0);

		if (m_current->m_textId != -1) {
			m_labels[m_flip]->SetText(m_current->m_textId, 0, 0);
		}
		else {
			m_labels[m_flip]->SetText(m_tiers[m_row].m_textId, 0, 0);
		}
		m_labels[m_flip]->m_text->SetVisibility(1);
		m_state = eScrollingMenuState_MoveUp;
		m_time = cScrollingMenu::UP_DOWN_TIME;
		m_invTime = 1.0f / cScrollingMenu::UP_DOWN_TIME;
		m_speed = 1.0f;
	}
}

// FUNCTION: LEGORACERS2 0x4618d0
void cScrollingMenu::MoveDown(int p_row)
{
	if (m_state != eScrollingMenuState_Idle) {
		if (m_pending == eScrollingMenuState_Idle) {
			m_pending = eScrollingMenuState_MoveDown;
		}

		return;
	}

	if (p_row != -1 || ((m_current->m_mask & (1 << m_tiers[m_row].m_dir)) != 0 && m_current->m_link != -1)) {
		int row = m_row;
		int target;

		m_previousRow = row;
		m_previous = m_current;
		m_tiers[row].m_cur[m_tiers[row].m_dir] = m_current;

		do {
			target = m_current->GetTargetRow(p_row);

			if (target == -1) {
				break;
			}

			if (gTheGameManager.m_pSecondaryManager->m_secState != tSSCharacterBuilder && p_row == -1) {
				m_tiers[target].m_parent = m_row;
			}

			m_row = target;
			m_current = m_tiers[target].m_cur[m_tiers[target].m_dir];
		} while (m_tiers[target].m_active[m_tiers[target].m_dir] <= 1);

		MakeSureCurrentItemIsEnabled();
		m_flip = (m_flip == 0);
		if (m_current->m_textId != -1) {
			m_labels[m_flip]->SetText(m_current->m_textId, 0, 0);
		}
		else {
			m_labels[m_flip]->SetText(m_tiers[m_row].m_textId, 0, 0);
		}
		m_labels[m_flip]->m_text->SetVisibility(1);
		m_state = eScrollingMenuState_MoveDown;
		m_time = cScrollingMenu::UP_DOWN_TIME;
		m_invTime = 1.0f / cScrollingMenu::UP_DOWN_TIME;
		m_speed = 1.0f;
	}
}

// FUNCTION: LEGORACERS2 0x461aa0
void cScrollingMenu::MakeSureCurrentItemIsEnabled()
{
	sMenuItemInternal* start = m_current;
	int dir = m_tiers[m_row].m_dir;
	sMenuItemInternal* item = start;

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
int cScrollingMenu::GetCurrentSelection(sScrollingMenuItem& p_out)
{
	if (!m_current) {
		return 0;
	}

	p_out.m_id = m_current->m_id;
	p_out.m_link = m_current->m_link;
	p_out.m_row = m_row;
	p_out.m_texture = m_current->m_texture;
	p_out.m_unk0x10 = (int) m_current->m_model;
	p_out.m_creation = m_current->m_creation;
	p_out.m_scale = m_current->m_scale;
	return 1;
}

// FUNCTION: LEGORACERS2 0x461b80
void cScrollingMenu::SetDefaultSelection(int p_row, int p_id, int p_dir)
{
	sMenuItemInternal* item;

	if (m_tiers[p_row].m_count[p_dir] != 0) {
		if (p_id == -1) {
			item = m_tiers[p_row].m_cur[p_dir]->m_next[p_dir];
		}
		else {
			item = FindTierItemWithId(p_row, p_id, p_dir);
		}

		m_tiers[p_row].m_cur[p_dir] = item;

		if (m_row == p_row) {
			m_current = item;
		}
	}
}

// FUNCTION: LEGORACERS2 0x461be0
void cScrollingMenu::SetCurrList(int p_row, int p_dir)
{
	if (m_tiers[p_row].m_count[p_dir] != 0) {
		m_tiers[p_row].m_dir = p_dir;
	}
}

// FUNCTION: LEGORACERS2 0x461c20
void cScrollingMenu::SetItemEnabled(int p_row, int p_id, int p_set, int p_dir)
{
	sMenuItemInternal* item = m_tiers[p_row].m_head[p_dir];
	int i = 0;
	int step = p_set ? 1 : -1;

	while (i < m_tiers[p_row].m_count[p_dir]) {
		if (item->m_id == p_id) {
			unsigned int bit = 1 << p_dir;

			if (p_set != ((item->m_mask & bit) != 0)) {
				m_tiers[p_row].m_active[p_dir] += step;
			}

			if (p_set) {
				item->m_mask |= bit;
			}
			else {
				item->m_mask &= ~bit;
			}
		}

		item = item->m_next[p_dir];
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
	float half = cScrollingMenu::ENLARGED_ICON_SIZE * 0.5f;
	float x0 = 0.5f - half;
	float x1 = cScrollingMenu::ENLARGED_ICON_SIZE + x0;
	float y0 = cScrollingMenu::ICON_Y_POSITION - half;
	float y1 = cScrollingMenu::ENLARGED_ICON_SIZE + y0;
	sPoint pos;
	p_in->GetCursorPosition(pos);
	if ((((pos.m_x >= x0) && (pos.m_x <= x1)) && (pos.m_y >= y0)) && ((pos.m_y <= y1 && (p_in->SetCursorActive(1), pressed != 0)))) {
		result = 3;
	}
	return result;
}

// FUNCTION: LEGORACERS2 0x461de0
int cScrollingMenu::Update(float p_dt)
{
	int i;
	cScrollingTextString** label = m_labels;
	for (i = 2; i != 0; i--) {
		(*label)->Update(p_dt);
		label++;
	}
	m_numSprites = 0;
	m_numObjects = 0;
	m_numCarDisplays = 0;
	m_numTexts = 0;
	if (m_time > p_dt) {
		m_time = m_time - p_dt;
		switch (m_state) {
		case eScrollingMenuState_MoveLeft:
			DoMoveLeft();
			break;
		case eScrollingMenuState_MoveRight:
			DoMoveRight();
			break;
		case eScrollingMenuState_MoveUp:
			DoMoveUp();
			break;
		case eScrollingMenuState_MoveDown:
			DoMoveDown();
			break;
		case eScrollingMenuState_FadeText:
			DoFadeText();
		}
		if (m_state != eScrollingMenuState_FadeText) {
			FUN_inline_HideUnused();
		}
		return 0;
	}
	if (m_iconsHidden == 0) {
		SetTierIconPositions(m_row, m_current, 0.0f, 0.0f);
	}
	FUN_inline_HideUnused();
	m_labels[m_flip == 0]->m_text->SetVisibility(0);
	m_state = eScrollingMenuState_Idle;
	cOverlay** arrow = m_arrows;
	for (i = 2; i != 0; i--) {
		(*arrow)->SetTexturePage(m_arrowTex0);
		arrow++;
	}
	switch (m_pending) {
	case eScrollingMenuState_MoveLeft:
		MoveLeft();
		break;
	case eScrollingMenuState_MoveRight:
		MoveRight();
		break;
	case eScrollingMenuState_MoveUp:
		MoveUp();
		break;
	case eScrollingMenuState_MoveDown:
		MoveDown(-1);
	}
	m_pending = eScrollingMenuState_Idle;
	return 1;
}

// 0x462120 / 0x462130
// GLOBAL: LEGORACERS2 0x570cc0
float cScrollingMenu::INV_GROW_SIZE = 1.0f / (cScrollingMenu::ENLARGED_ICON_SIZE - cScrollingMenu::ICON_SIZE);

// 0x462150 / 0x462160
// GLOBAL: LEGORACERS2 0x570c7c
float cScrollingMenu::INV_SCALE_AREA_X = 1.0f / cScrollingMenu::SCALE_AREA_X;

// 0x462180 / 0x462190
// GLOBAL: LEGORACERS2 0x570c60
const sPoint cScrollingMenu::ARROW_SIZE = sPoint(0.0537f, 0.1224f);

// FUNCTION: LEGORACERS2 0x4621b0
cScrollingMenu::sMenuItemInternal* cScrollingMenu::GetNewItem()
{
	return &m_items[m_numItems++];
}

// FUNCTION: LEGORACERS2 0x4621e0
void cScrollingMenu::NewLinkedListEntry(int p_row, sMenuItemInternal* p_item, int p_mask)
{
	int dir;

	for (dir = 0; dir < 5; dir++) {
		if ((1 << dir) & p_mask) {
			if (m_tiers[p_row].m_count[dir] == 0) {
				m_tiers[p_row].m_head[dir] = p_item;
				m_tiers[p_row].m_tail[dir] = p_item;

				if (m_tiers[p_row].m_loop != 0) {
					p_item->m_next[dir] = p_item;
					p_item->m_prev[dir] = p_item;
				}
				else {
					p_item->m_next[dir] = 0;
					p_item->m_prev[dir] = 0;
				}
			}
			else {
				sMenuItemInternal* head = m_tiers[p_row].m_head[dir];
				sMenuItemInternal* last = m_tiers[p_row].m_tail[dir];

				last->m_next[dir] = p_item;
				p_item->m_prev[dir] = last;

				if (m_tiers[p_row].m_loop != 0) {
					head->m_prev[dir] = p_item;
					p_item->m_next[dir] = head;
				}
				else {
					p_item->m_next[dir] = 0;
				}

				m_tiers[p_row].m_tail[dir] = p_item;
			}

			m_tiers[p_row].m_count[dir]++;
			m_tiers[p_row].m_active[dir]++;
		}
	}
}

// FUNCTION: LEGORACERS2 0x462310
cScrollingMenu::sMenuItemInternal* cScrollingMenu::FindTierItemWithId(int p_row, int p_id, int p_dir)
{
	int i = 0;
	sMenuItemInternal* item = m_tiers[p_row].m_head[p_dir];
	int count = m_tiers[p_row].m_count[p_dir];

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
	sOverlayProps desc;
	int i;

	desc.m_clip[0] = sPoint(0.0f, 0.0f);
	desc.m_clip[1] = sPoint(1.0f, 1.0f);
	desc.m_rect[0] = sPoint(0.0f, 0.0f);
	desc.m_rect[1] = sPoint(cScrollingMenu::ICON_SIZE, cScrollingMenu::ICON_SIZE * cScrollingMenu::ASPECT_RATIO);
	desc.m_color = cBGRA(0xff, 0xff, 0xff, 0xff);
	desc.m_texture.m_page = -1;
	desc.m_angle = 0;
	desc.m_viewport = tOverlayCameraFull;
	desc.m_layer = 0;
	desc.m_mode = tOverlayFlagCentred;
	desc.m_texture.m_uv[0] = cTextureUV(0.0f, 1.0f);
	desc.m_texture.m_uv[1] = cTextureUV(1.0f, 0.0f);
	desc.m_transparency = tAdditiveAlphaOptimised;

	cOverlay** sprite = m_sprites;

	for (i = 0x20; i != 0; i--) {
		cOverlay* icon = g_overlayManager.GetOverlay(desc);
		icon->SetLayer(2);
		icon->SetVisibility(0);
		icon->SetTexturePage(-1);
		*sprite = icon;
		sprite++;
	}
}

// Create the icon objects. The head stays a temporary nested in the description's arguments: that order
// builds "NoName" before the parent name.
// FUNCTION: LEGORACERS2 0x4624c0
void cScrollingMenu::InitIconObjects()
{
	if (m_hasObjects) {
		sPlacementDesc placement(Vector(0.0f, 0.0f, 0.0f), Quaternion(Vector(0.0f, 0.0f, 0.0f), 1.0f), 0.0f, 0.0f, 0);
		sInitGeneralStatic desc(sInitCObject(cObjectControl(1, 1, 1, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_emptyName)), placement,
			sFileName("Game Data\\Objects\\bricks\\square\\1X1 red.MD2"));

		cGeneralStatic** object = m_objects;
		int i;
		for (i = 0x32; i != 0; i--) {
			*object = new cGeneralStatic(9, &desc);
			(*object)->InitialiseObject();
			cObjectControl& flags = (*object)->GetControl(); // UNSURE-REF: reference local reproduces original order; author intent unverified
			flags.SetNoAutoDelete(1);
			object++;
		}
		m_iconModel = m_objects[0]->m_pRenderObject->m_pModel;
	}
}

// FUNCTION: LEGORACERS2 0x462680
void cScrollingMenu::InitIconCarDisplays()
{
	if (m_hasCarDisplays) {
		cCarDisplay** effect = m_carDisplays;
		int i;

		for (i = 8; i != 0; i--) {
			*effect = new cCarDisplay;
			(*effect)->Initialise();
			effect++;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4626e0
void cScrollingMenu::SetTierIconPositions(int p_row, sMenuItemInternal* p_item, float p_x, float p_y)
{
	float y = cScrollingMenu::ICON_Y_POSITION + p_y;
	float x = p_x + 0.5f;
	sMenuItemInternal* startItem = p_item;
	float step = cScrollingMenu::ICON_SIZE + cScrollingMenu::ICON_SPACING;
	int dir = m_tiers[p_row].m_dir;
	float startX = x;
	int backward = 0;
	int done = 0;

	while (1) {
		if (x > -0.1f && x < 1.1f) {
			float size = cScrollingMenu::ICON_SIZE;
			if (0.5f - cScrollingMenu::SCALE_AREA_X <= x && x <= cScrollingMenu::SCALE_AREA_X + 0.5f) {
				size = (((cScrollingMenu::SCALE_AREA_X - AbsBits(x - 0.5f)) * cScrollingMenu::INV_SCALE_AREA_X) * (cScrollingMenu::ENLARGED_ICON_SIZE - cScrollingMenu::ICON_SIZE)) + cScrollingMenu::ICON_SIZE;
			}
			if (p_item->m_type == eScrollingMenuItemType_Sprite) {
				cOverlay* sprite = m_sprites[m_numSprites];
				{
				sPoint spos;
				spos.m_x = x;
				m_numSprites++;
				spos.m_y = y;
				sprite->SetPosition(spos);
				}
				sprite->SetTexturePage(p_item->m_texture);
				sPoint ssize;
				ssize.m_y = FMUL(cScrollingMenu::ASPECT_RATIO, size);     // aspect scaling
				ssize.m_x = size;
				sprite->SetSize(ssize);
				sprite->SetVisibility(1);
			}
			else if (p_item->m_type == eScrollingMenuItemType_Model) {
				cGeneralStatic* obj = m_objects[m_numObjects];
				float fx = x;
				fx -= 0.5f;
				m_numObjects++;
				obj->m_pRenderObject->m_pModel = p_item->m_model;
				Vector pos = IconObjectCentrePos;
				pos.m_z = IconObjectCentrePos.m_z - fx * c_unk0x532698;
				pos.m_y -= c_unk0x532698 * p_y;
				Vector v = pos;
				cCamera* camera = m_camera;
				v -= *camera->GetPos();
				Vector w = v;
				float s = (1.0f - (size - cScrollingMenu::ICON_SIZE) * (1.0f - 1.0f / c_unk0x53269c) * cScrollingMenu::INV_GROW_SIZE) * p_item->m_scale - 1.0f;
				float wx = w.m_x;
				w.m_x = wx * s;
				w.m_y = w.m_y * s;
				w.m_z = s * w.m_z;
				pos.m_x = pos.m_x + w.m_x;
				pos.m_y = w.m_y + pos.m_y;
				pos.m_z = w.m_z + pos.m_z;
				pos.m_x = pos.m_x + p_item->m_offset.m_x;
				pos.m_y = pos.m_y + p_item->m_offset.m_y;
				pos.m_z = pos.m_z + p_item->m_offset.m_z;
				obj->SetPos(pos);
				Quaternion quat;
				CalculateRotationQuat(quat, p_item->m_rotation);
				obj->SetRot(quat);
				FUN_inline_ShowObject(obj);

				int index = p_item->m_chassisIndex;
				if (index != -1) {
					sCarBuilderEntry* entry = &WheelData[index];
					cCarBuilderManager* cb = gTheGameManager.m_pSecondaryManager->m_pCarBuilder; // local keeps the manager read ahead of the argument
					cModel* wheel = cb->GetStoredWheelModel(entry->m_type);
					if (wheel != 0) {
						Quaternion flip;
						Vector& axis = flip.V; // UNSURE-REF: the Vector part of the quaternion
						axis = Vector(0.0f, 1.0f, 0.0f);
						flip.R = 0.0f;
						flip *= quat;
						for (int i = 0; i < 4; i++) {
							obj = m_objects[m_numObjects];
							m_numObjects++;
							obj->m_pRenderObject->m_pModel = wheel;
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
							matrix = quat;
							wv *= matrix;
							wv.m_x = wv.m_x + pos.m_x;
							wv.m_y = wv.m_y + pos.m_y;
							wv.m_z = wv.m_z + pos.m_z;
							obj->SetPos(wv);
							if (i & 1) obj->SetRot(quat);
							else obj->SetRot(flip);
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
			else if (p_item->m_type == eScrollingMenuItemType_CarDisplay) {
				cCarDisplay* effect = m_carDisplays[m_numCarDisplays];
				float fx = x - 0.5f;
				m_numCarDisplays++;
				Vector pos = IconObjectCentrePos;
				pos.m_z = IconObjectCentrePos.m_z - fx * c_unk0x532698;
				pos.m_y -= c_unk0x532698 * p_y;
				Vector v = pos;
				cCamera* camera = m_camera;
				v -= *camera->GetPos();
				Vector center;
				FindCarDisplayOffset((sBrickCreationWrapper*) p_item->m_creation, center);
				Vector w = v;
				float s = ((1.0f - (size - cScrollingMenu::ICON_SIZE) * (1.0f - 1.0f / c_unk0x53269c) * cScrollingMenu::INV_GROW_SIZE) * 8.0f) * p_item->m_scale - 1.0f;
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
				pos.m_x = pos.m_x + p_item->m_offset.m_x;
				pos.m_y = pos.m_y + p_item->m_offset.m_y;
				pos.m_z = pos.m_z + p_item->m_offset.m_z;
				Quaternion quat;
				CalculateRotationQuat(quat, p_item->m_rotation);
				effect->SetNewCar((sBrickCreationWrapper*) p_item->m_creation, pos, quat, 0);
			}

			if (p_item->m_values[dir] >= 0) {
				if (m_texts[m_numTexts] == 0) {
					sTextStringProps desc;
					desc.m_font = gTheGameManager.m_pFontManager->m_pFonts[FontHandleMenuTitle];
					desc.m_layer = 3;
					m_texts[m_numTexts] = g_overlayManager.GetTextString(desc, -1);
				}
				cTextString* text = m_texts[m_numTexts];
				m_numTexts++;
				String24 name;
				sprintf(name.m_name, "%d", p_item->m_values[dir]);
				text->SetScale(0.7f);
				sPoint tpos;
				tpos.m_x = x;
				tpos.m_y = y - 0.04f;
				text->SetPosition(tpos, -1);
				text->SetText((unsigned char*) name.m_name, 9, 0);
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

	SetTierIconPositions(m_row, m_current, -((cScrollingMenu::ICON_SIZE + cScrollingMenu::ICON_SPACING) * m_speed * frac), 0.0f);
	DoTextCrossFade(frac);
}

// FUNCTION: LEGORACERS2 0x4630c0
void cScrollingMenu::DoMoveRight()
{
	float frac = m_invTime * m_time;

	SetTierIconPositions(m_row, m_current, (cScrollingMenu::ICON_SIZE + cScrollingMenu::ICON_SPACING) * m_speed * frac, 0.0f);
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
		value = (cScrollingMenu::ICON_SIZE + cScrollingMenu::ICON_SPACING_Y) * cScrollingMenu::ASPECT_RATIO * local;
		other = (1.0f - local) * (cScrollingMenu::ICON_SIZE + cScrollingMenu::ICON_SPACING_Y) * cScrollingMenu::ASPECT_RATIO;
	}
	else {
		float wave = sinf((frac * g_pi) * c_unk0x5326d8);
		local = wave * 0.03f;
		value = -(wave * 0.03f);
		other = (cScrollingMenu::ICON_SIZE + cScrollingMenu::ICON_SPACING_Y) * cScrollingMenu::ASPECT_RATIO + local;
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
		first = (cScrollingMenu::ICON_SIZE + cScrollingMenu::ICON_SPACING_Y) * cScrollingMenu::ASPECT_RATIO * local;
		second = (1.0f - local) * (cScrollingMenu::ICON_SIZE + cScrollingMenu::ICON_SPACING_Y) * cScrollingMenu::ASPECT_RATIO;
	}
	else {
		float wave = sinf((frac * g_pi) * c_unk0x5326d8);
		local = wave * 0.03f;
		first = -(wave * 0.03f);
		second = (cScrollingMenu::ICON_SIZE + cScrollingMenu::ICON_SPACING_Y) * cScrollingMenu::ASPECT_RATIO + local;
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
		cBGRA color(0xff, 0xff, 0xff, 0);
		color.m_alpha = (unsigned char) (int) (p_alpha * 255.0f);
		m_labels[m_flip == 0]->m_text->SetColour(color);
		color.m_alpha = 0xff - color.m_alpha;
		m_labels[m_flip]->m_text->SetColour(color);
	}
}

// FUNCTION: LEGORACERS2 0x463390
void cScrollingMenu::FindModelParams(cModel* p_model, sMenuItemInternal* p_item)
{
	Vector min;
	Vector max;
	min.m_x = 3.4028235e+38f;
	min.m_y = 3.4028235e+38f;
	min.m_z = 3.4028235e+38f;
	max.m_x = -3.4028235e+38f;
	max.m_y = -3.4028235e+38f;
	max.m_z = -3.4028235e+38f;

	int meshes = p_model->m_groups->m_numMeshes;
	for (int i = 0; i < meshes; i++) {
		cVertexBuffer* vb = p_model->m_groups->m_meshes[i].m_pVertexBuffer;
		int count = vb->GetNumVertices();
		vb->Open(0, count, 0, 0);
		int vert;
		for (vert = 0; vert < count; vert++) {
			vb->SetVertex(vert);
			float* pos = (float*) vb->GetVector();
			if (pos[0] > max.m_x) {
				max.m_x = pos[0];
			}
			if (pos[0] < min.m_x) {
				min.m_x = pos[0];
			}
			if (pos[1] > max.m_y) {
				max.m_y = pos[1];
			}
			if (pos[1] < min.m_y) {
				min.m_y = pos[1];
			}
			if (pos[2] > max.m_z) {
				max.m_z = pos[2];
			}
			if (pos[2] < min.m_z) {
				min.m_z = pos[2];
			}
		}
		vb->Close(0);
	}

	float height = max.m_y - min.m_y;
	if (height > 0.24f) {
		p_item->m_scale = height * 4.166667f;
	}
	else {
		p_item->m_scale = 1.0f;
	}
	p_item->m_offset = min;
	p_item->m_offset += max;
	p_item->m_offset *= -0.5f;
}

// FUNCTION: LEGORACERS2 0x463550
void cScrollingMenu::FindCarDisplayOffset(sBrickCreationWrapper* p_box, Vector& p_out)
{
	p_out = p_box->m_min;
	p_out.m_x = p_box->m_max.m_x + p_out.m_x;
	p_out.m_y = p_box->m_max.m_y + p_out.m_y;
	p_out.m_z = p_box->m_max.m_z + p_out.m_z;
	p_out.m_x = p_out.m_x * 0.5f;
	p_out.m_z = p_out.m_z * 0.5f;
	p_out.m_y = p_out.m_y * -0.5f;
}

// FUNCTION: LEGORACERS2 0x4635c0
void cScrollingMenu::InitArrows()
{
	int i;

	m_arrowTex0 = gpRenderer->LoadTexture(cScrollingMenu::ARROW_INACTIVE_NAME, tMapTypeBase, -1, 1, 1);
	m_arrowTex1 = gpRenderer->LoadTexture(cScrollingMenu::ARROW_ACTIVE_NAME, tMapTypeBase, -1, 1, 1);

	sOverlayProps desc;

	desc.m_rect[1] = desc.m_rect[0] = sPoint(0.0f, 0.0f);
	desc.m_rect[1] += cScrollingMenu::ARROW_SIZE;
	desc.m_mode = tOverlayFlagCentred;
	desc.m_texture.m_page = m_arrowTex0;

	for (i = 0; i < 2; i++) {
		float x;

		if (i == 0) {
			x = 3.0f;
		}
		else {
			x = c_unk0x5326f0;
		}

		desc.m_texture.m_uv[0] = cTextureUV(x * 0.0078125f, 0.1328125f);
		desc.m_texture.m_uv[1] = cTextureUV((x + 55.0f) * 0.0078125f, 0.8671875f);

		m_arrows[i] = g_overlayManager.GetOverlay(desc);
		m_arrows[i]->SetLayer(0xe);
		m_arrows[i]->SetVisibility(0);

		sPoint pos;
		pos.m_x = ((cScrollingMenu::ICON_SIZE + cScrollingMenu::ENLARGED_ICON_SIZE) * 0.5f + cScrollingMenu::ICON_SPACING) * 0.5f;

		if (i == 0) {
			pos.m_x = 0.5f - pos.m_x;
		}
		else {
			pos.m_x = pos.m_x + 0.5f;
		}

		pos.m_y = cScrollingMenu::ICON_Y_POSITION + 0.002f;
		m_arrows[i]->SetPosition(pos);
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

	gpRenderer->UnloadTexture(m_arrowTex1, 1);
	gpRenderer->UnloadTexture(m_arrowTex0, 1);
}


// FUNCTION: LEGORACERS2 0x4637f0
void cScrollingMenu::CalculateRotationQuat(Quaternion& p_out, int p_degrees)
{
	float turns = (float) (p_degrees % 360);
	turns = turns * c_unk0x5326f4;
	float angle = turns * (g_pi + g_pi) * 0.5f;
	Vector axis(0.0f, 1.0f, 0.0f);
	axis *= sinf(angle);
	Quaternion rot(axis, cosf(angle));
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
	sTextStringProps desc;

	desc.m_font = 0;
	desc.m_color = 0xffffffff;
	desc.m_clip[0] = sPoint(0.0f, 0.0f);
	desc.m_flags = 0;
	desc.m_layer = 0;
	desc.m_scale = 1.0f;
	desc.m_speed = 0.0f;
	desc.m_viewport = tOverlayCameraFull;
	desc.m_clip[1] = sPoint(1.0f, 1.0f);

	m_text = g_overlayManager.GetTextString(desc, -1);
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
void cScrollingTextString::MovePosition(const sPoint* p_pos)
{
	sPoint pos = m_text->m_desc.m_pos;

	pos.m_x += p_pos->m_x;
	pos.m_y += p_pos->m_y;

	if (pos.m_x <= -m_width) {
		pos.m_x = 0.0f;
	}

	if (pos.m_x >= m_width) {
		pos.m_x = 0.0f;
	}

	m_text->SetPosition(pos, -1);
}

// FUNCTION: LEGORACERS2 0x4639a0
void cScrollingTextString::SetFontAndSize(cFont* p_font, float p_scale)
{
	m_text->SetFont(*p_font);
	m_text->SetScale(p_scale);
	m_scale = p_scale;
}

// FUNCTION: LEGORACERS2 0x4639d0
void cScrollingTextString::SetText(int p_id, int p_flags, float p_speed)
{
	if (p_id == -1) {
		m_text->SetText(-1, 0, 0);
	}
	else {
		cLocalisationStringsManager* localisation = g_overlayManager.m_pLocalisationManager;

		wchar_t* string;

		if (!localisation->GetString(p_id, string)) {
			return;
		}

		RepeatString(string, p_flags, p_speed);
	}

	sPoint pos = m_text->m_desc.m_pos;

	pos.m_x = 0.0f;
	m_text->SetPosition(pos, -1);
	m_text->SetScale(m_scale);
}

// FUNCTION: LEGORACERS2 0x463a60
void cScrollingTextString::RepeatString(wchar_t* p_text, int p_flags, float p_speed)
{
	m_text->SetText(p_text, p_flags, p_speed);
	m_text->SetScale(m_scale);

	int count = 0;
	float width = m_text->StringWidth;
	m_width = width;
	if (width > 0.0001f) {
		count = FloatToInt(1.0f / width + c_unk0x5326f8);
	}

	for (int i = 0; i < count; i++) {
		m_text->CatText(p_text, 0);
		m_text->SetScale(m_scale);
	}
}

// FUNCTION: LEGORACERS2 0x463af0
void cScrollingTextString::Update(float p_dt)
{
	float delta[2];

	delta[0] = cScrollingTextString::TEXT_SCROLL_SPEED * p_dt;
	delta[1] = 0.0f;
	MovePosition((const sPoint*) delta);
}

// FUNCTION: LEGORACERS2 0x479030 FOLDED
cStaticOverlayManager::~cStaticOverlayManager()
{
}

// FUNCTION: LEGORACERS2 0x479030 FOLDED
cScrollingTextString::~cScrollingTextString()
{
}

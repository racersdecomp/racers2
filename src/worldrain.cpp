#include "speedconv.h"
#include "cheatinput.h"
#include "worldrain.h"

#include "d3dbuffer.h"
#include "display.h"
#include "gameview.h"
#include "hudwidget.h"
#include "maths.h"
#include "memmanager.h"
#include "reverb.h"
#include "soundmanager.h"

#include <math.h>

// Compiler-generated: the maths.h 2 pi initialiser (0x46b300 / 0x46b2f0, DOUBLE_PI at 0x571a10).

extern float g_unk0x579128; // frame time scale (mobilebody.cpp)

// Next random value in [1, 2) from the second generator of the global random object.
inline float FUN_inline_Rand()
{
	return GetRandomWrapper()->m_float1.FUN_inline_Next();
}

// Calls a vertex buffer slot that cVertexBuffer declares without a return value.
inline int FUN_inline_VertexBufferSlot(cVertexBuffer* p_buffer, int p_slot)
{
	typedef int(__fastcall * tSlot)(void*, int);
	return ((tSlot)(*(void***) p_buffer)[p_slot / 4])(p_buffer, 0);
}

// FUNCTION: LEGORACERS2 0x46b310
void sRainSplash::FUN_0046b310(float p_aspect)
{
	float x = (FUN_inline_Rand() - 1.0f) * 0.01f;
	x += 0.015f;
	sVec2 pos(((FUN_inline_Rand() - 1.0f) - 0.1f) * 1.2f, ((FUN_inline_Rand() - 1.0f) - 0.1f) * 1.2f);
	m_a->SetPosition(&pos);

	{
		sVec2 size(x, x * p_aspect);
		m_a->SetSize(&size);
	}

	m_b->SetPosition(&pos);
	m_b->SetSize(&sVec2(x, x * p_aspect));

	m_life = FUN_inline_FloatToInt(((FUN_inline_Rand() - 1.0f) * 100.0f) + 100.0f);
	m_cur = 0;
	m_age = 0;
	m_target = 0;
}

// FUNCTION: LEGORACERS2 0x46b470
cWorldRain::cWorldRain(sWorldRainDesc* p_desc, cObject* p_owner)
	: m_drops(0), m_flash(0), m_lines(0), m_quads(0)
{
	m_numDrops = p_desc->m_numDrops;
	m_owner = (cCamera*) p_owner;
}

// The thunder sounds are shared by all rains (function-local statics of cWorldRain::VTable0x00 in
// the original, built on first use in three groups).
struct sThunderNames {
	sThunderNames() : m_a("Thunder1"), m_b("Thunder2"), m_c("Thunder3") {}
	String24 m_a, m_b, m_c;
};

struct sThunderFiles {
	sThunderFiles()
		: m_a("Game Data\\sounds\\common\\weather\\thund_02.vag"),
		  m_b("Game Data\\sounds\\common\\weather\\thund_03.vag"),
		  m_c("Game Data\\sounds\\common\\weather\\thund_04.vag")
	{
	}
	sFileName m_a, m_b, m_c;
};

struct sThunderDescs {
	sThunderDescs(sThunderNames& p_names, sThunderFiles& p_files)
		: m_a(p_names.m_a, p_files.m_a, "NON C OBJECT"), m_b(p_names.m_b, p_files.m_b, "NON C OBJECT"),
		  m_c(p_names.m_c, p_files.m_c, "NON C OBJECT")
	{
	}
	sSoundDesc m_a, m_b, m_c;
};

// The texture part of the sprite description (0x2c - 0x40) as the rain builds it: one temporary
// copied as a block.
// SIZE 0x14
struct sRainSpriteTex {
	sRainSpriteTex(int p_texture, const sVec2& p_uv0, const sVec2& p_uv1) : m_texture(p_texture)
	{
		m_uv0 = p_uv0;
		m_uv1 = p_uv1;
	}

	int m_texture; // 0x00
	sVec2 m_uv0;   // 0x04
	sVec2 m_uv1;   // 0x0c
};

// The clip rectangle of a sprite description as a struct of its own.
// match-only: the original calls the vector constructor iterator for the clip pair here; one more
// inline level around the array (this struct's implicit constructor) reproduces that. What the
// original's extra level was is unknown (fxclients.cpp's description has the plain array).
// SIZE 0x10
struct sRainClip {
	sVec2 m_v[2];
};

// Sprite description as this unit builds it (layout of sOverlaySpriteDesc): the clip rectangle
// is a struct holding an array, the texture handle is built by the out-of-line constructor
// 0x40b840, the other pairs are single vectors.
// SIZE 0x54
struct sRainSpriteDesc {
	sRainSpriteDesc() : m_color(0xffffffff)
	{
		m_unk0x40 = 0.0f;
		m_unk0x44 = 0;
		m_mode = 0;
		m_viewport = 0;
		m_layer = 0;
		m_pos = m_size = sVec2(0.0f, 0.0f);
		m_clip.m_v[0] = sVec2(0.0f, 0.0f);
		m_clip.m_v[1] = sVec2(1.0f, 1.0f);
	}

	sVec2 m_pos;            // 0x00
	sVec2 m_size;           // 0x08 bottom right corner
	sRainClip m_clip;       // 0x10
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

// Material description passed to the renderer's FUN_004be050 (layout of sMaterialParams, the
// three colours as byte quads and the three values stored as integers).
// SIZE 0x1c
struct sRainMaterialParams {
	int m_blend;       // 0x00
	sColor m_diffuse;  // 0x04
	sColor m_ambient;  // 0x08
	sColor m_specular; // 0x0c
	int m_emissive;    // 0x10
	int m_power;       // 0x14
	int m_opacity;     // 0x18
};

// Stores a mesh count or id (16 bits) from an integer.
inline void FUN_inline_RainSetShort(short* p_dst, int p_value)
{
	*p_dst = (short) p_value;
}

// Sets the texture handle of a sprite description.
// match-only: the original has at least three more inline call sites after the second mesh than
// plain member stores give (its second cRenderGroup constructor calls the layer constructor 0x43b860
// in a loop: a nested inline share between the iterator and the inlined loop, measured with
// tools/inlprobe.py); the handle class probably had an inline setter like this one.
inline void FUN_inline_RainSetTexture(cUnk0x40b840& p_handle, int p_texture)
{
	p_handle.m_unk0x00 = p_texture;
}

// The locked index data of an index buffer.
// match-only: one of the extra inline call sites after the second mesh (see FUN_inline_RainSetTexture).
inline short* FUN_inline_RainIndices(cIndexBufferView* p_ib)
{
	return p_ib->m_unk0x10;
}

// Vector assignment through an inline helper that returns the destination (the shape of a
// user-defined operator=, matching_rules S6 / Q1): the copy goes through a pointer of its own, so
// the member stores around it keep their source order, as in the original.
// match-only: the snow's init (worldsnow.cpp) matches with plain assignments, so this steers the
// scheduling here rather than reconstructing a known helper.
inline Vector& FUN_inline_RainCopy(Vector& p_dst, const Vector& p_src)
{
	p_dst = p_src;
	return p_dst;
}

// Empties the layer list of a mesh.
inline void FUN_inline_RainResetLayers(sModelMeshLayers* p_layers)
{
	p_layers->m_mask = 0;
	p_layers->m_count = 0;
	p_layers->m_unk0x07 = 1;
}

// Appends a layer, written field by field into its slot.
inline void FUN_inline_RainAddLayer(sModelMeshLayers* p_layers, int p_id, int p_texture, int p_a, int p_b)
{
	if (p_layers->m_count < 4) {
		sUnk0x08* layer = &p_layers->m_layers[p_layers->m_count++];
		layer->m_unk0x00 = p_id;
		layer->m_unk0x04.m_unk0x00 = (short) p_texture;
		layer->m_unk0x04.m_unk0x02 = (unsigned char) p_a;
		layer->m_unk0x04.m_unk0x03 = (unsigned char) p_b;
		p_layers->m_mask |= 1 << p_id;
	}
}

extern const float g_unk0x531560; // 1.3 (legobrick.cpp)

// FUNCTION: LEGORACERS2 0x46b4d0
void cWorldRain::Initialise()
{
	int i;
	cIndexBufferView* ib;
	sRainSpriteDesc desc;

	m_gustTimer = -300;
	FUN_inline_RainCopy(m_pos, FUN_inline_Vec3(0.0f, 0.0f, 0.0f));
	FUN_inline_RainCopy(m_prevPos, FUN_inline_Vec3(0.0f, 0.0f, 0.0f));
	FUN_inline_RainCopy(m_vel, FUN_inline_Vec3(0.0f, -0.3f, 0.0f));
	m_thunderTimer = g_unk0x579140 * 7;
	m_outside = 1;
	m_intensity = 1.0f;
	m_aspect = ((float) m_owner->m_viewport.m_width / (float) m_owner->m_viewport.m_height) * g_unk0x531560;
	m_detail = 1;
	m_lineMode = 1;
	m_detail = g_renderer->m_unk0x4d0 > 6;

	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	m_drops = (Vector*) mm->GetMemory(m_numDrops * 0xc, "Rain drops");
	SetupRainDrops();

	sRainMaterialParams materialDesc;
	materialDesc.m_diffuse = sColor(0, 0, 0, 0);
	materialDesc.m_ambient = sColor(0, 0, 0, 0);
	materialDesc.m_specular = sColor(0, 0, 0, 0);
	materialDesc.m_emissive = 0;
	materialDesc.m_power = 0;
	materialDesc.m_opacity = 0;
	materialDesc.m_blend = 2;
	m_material = ((cRenderer*) gpRenderer)->FUN_004be050((sMaterialParams*) &materialDesc, 0);
	m_texScale = g_renderer->LoadTexture("game data\\common\\effects\\common\\textures\\rain scale.tga", 0, -1, 1, 1);

	// The line mesh: one line (two vertices) per drop, in a vertex buffer with room for six
	// vertices per drop.
	m_lines = new cRenderGroup;
	FUN_inline_RainSetShort(&m_lines->m_unk0x00, m_numDrops);
	FUN_inline_RainSetShort(&m_lines->m_unk0x02, m_numDrops * 2);
	m_lines->m_unk0x0c = (cVertexBufferView*) ((cDisplay*) gpRenderer)->FUN_004e94b0(9, m_numDrops * 6, 1, 1);
	FUN_inline_RainSetShort(&m_lines->m_unk0x04, m_material);
	m_lines->m_flags.m_word |= 0x20;
	FUN_inline_RainResetLayers(&m_lines->m_layers);
	FUN_inline_RainAddLayer(&m_lines->m_layers, 0, m_texScale, 0, 0);

	cVertexBuffer* vb = (cVertexBuffer*) m_lines->m_unk0x0c;
	if (vb->FUN_004e9770(0, 0, 1, 0) == 1) {
		vb->VTable0x4c(0);
		for (i = 0; i < m_numDrops; i++) {
			vb->VTable0x78(&sVec3C(0.0f, 0.0f, 0.0f));
			vb->VTable0x90(0, &sVec2(0.5f, 1.0f));
			vb->VTable0x50();

			vb->VTable0x78(&sVec3C(0.0f, 0.0f, 0.0f));
			vb->VTable0x90(0, &sVec2(0.5f, 0.0f));
			vb->VTable0x50();

			// The four corners of the drop's quad.
			vb->VTable0x78(&sVec3C(0.0f, 0.0f, 0.0f));
			vb->VTable0x90(0, &sVec2(1.0f, 0.2f));
			vb->VTable0x50();

			vb->VTable0x78(&sVec3C(0.0f, 0.0f, 0.0f));
			vb->VTable0x90(0, &sVec2(1.0f, 0.2f));
			vb->VTable0x50();

			vb->VTable0x78(&sVec3C(0.0f, 0.0f, 0.0f));
			vb->VTable0x90(0, &sVec2(1.0f, 0.2f));
			vb->VTable0x50();

			vb->VTable0x78(&sVec3C(0.0f, 0.0f, 0.0f));
			vb->VTable0x90(0, &sVec2(1.0f, 0.2f));
			vb->VTable0x50();
		}
		vb->FUN_004e9810(1);
	}

	if (m_lineMode == 1) {
		m_lines->m_unk0x10 = (cIndexBufferView*) g_renderer->VTable0x100(3, m_numDrops * 2);
		ib = m_lines->m_unk0x10;
		if (ib->VTable0x04(0, 0, 1) == 1) {
			short* index = FUN_inline_RainIndices(ib);
			for (i = 0; i < m_numDrops; i++) {
				int base = i * 6;
				*index++ = base;
				*index++ = base + 1;
			}
			ib->VTable0x08(1, 1);
		}
	}

	g_renderer->VTable0x48(m_lines);

	if (m_detail) {
		// The quad mesh shares the vertex buffer: four more vertices per drop.
		m_quads = new cRenderGroup;
		FUN_inline_RainSetShort(&m_quads->m_unk0x00, m_numDrops * 4);
		FUN_inline_RainSetShort(&m_quads->m_unk0x02, m_numDrops * 6);
		m_quads->m_unk0x0c = (cVertexBufferView*) vb;
		m_quads->m_unk0x10 = (cIndexBufferView*) g_renderer->VTable0x100(0, m_numDrops * 12);
		FUN_inline_RainSetShort(&m_quads->m_unk0x04, m_material);
		m_quads->m_flags.m_word |= 0x20;
		FUN_inline_RainResetLayers(&m_quads->m_layers);
		FUN_inline_RainAddLayer(&m_quads->m_layers, 0, m_texScale, 0, 0);

		ib = m_quads->m_unk0x10;
		if (ib->VTable0x04(0, 0, 1) == 1) {
			short* index = FUN_inline_RainIndices(ib);
			for (i = 0; i < m_numDrops; i++) {
				int base = i * 6;
				*index++ = base;
				*index++ = base + 1;
				*index++ = base + 2;
				*index++ = base;
				*index++ = base + 1;
				*index++ = base + 3;
				*index++ = base;
				*index++ = base + 1;
				*index++ = base + 4;
				*index++ = base;
				*index++ = base + 1;
				*index++ = base + 5;
			}
			ib->VTable0x08(1, 1);
		}
		g_renderer->VTable0x48(m_quads);
	}

	m_texDrop1 = g_renderer->LoadTexture("game data\\common\\effects\\common\\textures\\raindrop1.tga", 0, -1, 1, 1);
	m_texDrop2 = g_renderer->LoadTexture("game data\\common\\effects\\common\\textures\\raindrop2.tga", 0, -1, 1, 1);

	// The splash sprites, hidden until a splash starts.
	desc.m_color = 0xffffffff;
	desc.m_mode = 0;
	desc.m_viewport = 3;
	*(sRainSpriteTex*) &desc.m_texture = sRainSpriteTex(m_texDrop1, sVec2(0.0f, 1.0f), sVec2(1.0f, 0.0f));
	desc.m_unk0x40 = 0.0f;
	for (i = 0; i < 32; i++) {
		desc.m_pos = desc.m_size = sVec2(0.0f, 0.0f);
		desc.m_size += sVec2(0.05f, 0.05f); // VC6 folds x (0 + 0.05) and keeps the y add
		FUN_inline_RainSetTexture(desc.m_texture, m_texDrop2);
		desc.m_unk0x44 = 2;
		m_splash[i].m_a = g_overlayManager.GetOverlay((sOverlaySpriteDesc*) &desc);
		m_splash[i].m_a->SetVisibility(0);

		FUN_inline_RainSetTexture(desc.m_texture, m_texDrop1);
		desc.m_unk0x44 = 6;
		m_splash[i].m_b = g_overlayManager.GetOverlay((sOverlaySpriteDesc*) &desc);
		m_splash[i].m_b->SetVisibility(0);
		m_splash[i].m_active = 0;
	}

	// The lightning flash covers the whole screen.
	desc.m_color = *(unsigned int*) &sColor(0xff, 0xc0, 0xc0, 0);
	FUN_inline_RainSetTexture(desc.m_texture, -1);
	desc.m_viewport = 3;
	desc.m_pos = sVec2(0.0f, 0.0f);
	desc.m_size = sVec2(1.0f, 1.0f);
	desc.m_unk0x44 = 3;
	m_flash = g_overlayManager.GetOverlay((sOverlaySpriteDesc*) &desc);
	m_flash->SetVisibility(0);

	// match-only names: the statics are laid out by the hash of their decorated names (matching_rules
	// D10); these names put the names right after the descriptions, as in the original, so that the
	// loop's end address (the end of the descriptions) is the same symbol on both sides. The key holds
	// the function's name (Initialise@cWorldRain), so renaming the function or the class means re-choosing
	// these (tools/staticorder.py names; b213; re-chosen for cRain -> cWorldRain, naming pass stage b).
	static sThunderNames s_nameTable;
	static sThunderFiles fileTable;
	static sThunderDescs thunderDescs(s_nameTable, fileTable);

	cPS2SoundInterface* sound = FUN_004af2f0(1);
	sSoundDesc* descs = &thunderDescs.m_a;
	String24* names = &s_nameTable.m_a;
	for (i = 0; i < 3; i++) {
		sound->VTable0x34(&descs[i], (cObject*) (void*) this, 0);
		cSoundVoice* voice = sound->VTable0x44((cObject*) (void*) this, &names[i]);
		m_sounds[i] = voice;
		voice->VTable0x08(0x100);
	}
}

// The camera's body (cMobilePhysics base at +0x58), without the null test of a base-class conversion.
inline cMobilePhysics* FUN_inline_RainBody(cCamera* p_camera)
{
	return (cMobilePhysics*) ((char*) p_camera + 0x58);
}

// Third column of a matrix (the body's forward axis) by value: the original keeps the three
// components on the FPU across both direction tests, which a by-value return does.
static inline sVec3C FUN_inline_Column2(const Matrix& p_m)
{
	return sVec3C(p_m.m_m[0][2], p_m.m_m[1][2], p_m.m_m[2][2]);
}

// FUNCTION: LEGORACERS2 0x46c360
int cWorldRain::VTable0x04()
{
	int spawn = 0;
	Vector delta;
	Vector hi = m_pos;
	Vector lo = m_pos;

	if (g_unk0x67bafc != 0) {
		m_outside = ((int*) g_unk0x67bafc)[3] != 1;
	}

	if (m_outside == 1) {
		m_outside = g_unk0x5544bc->IsOutsideAllAreas(m_owner);
	}
	if (m_outside == 1) {
		if (m_intensity < 1.0f) {
			m_intensity = g_unk0x579128 * 0.008333334f + m_intensity;
		}
		if (m_intensity > 1.0f) {
			m_intensity = 1.0f;
		}
	}
	else {
		if (m_intensity > 0.0f) {
			m_intensity = m_intensity - g_unk0x579128 * 0.06666667f;
		}
		if (m_intensity < 0.0f) {
			m_intensity = 0.0f;
		}
	}

	hi += sVec3C(10.0f, 10.0f, 10.0f);
	lo -= sVec3C(10.0f, 10.0f, 10.0f);

	if (m_gustTimer == -300) {
		float r = FUN_inline_Rand();
		if (r - 1.0f > 0.995f) {
			m_gust = sVec3C(((FUN_inline_Rand() - 1.0f) - 0.5f) * 0.15f, -0.3f, ((FUN_inline_Rand() - 1.0f) - 0.5f) * 0.15f);
			m_gust -= m_vel;
			m_gustTimer = 400;
			m_gust *= 0.0025f;
		}
	}
	else {
		m_gustTimer--;
		if (m_gustTimer > 0) {
			m_vel += m_gust;
		}
	}

	// Keep the drops in the box around the camera and move them.
	int i;
	Vector* drop = m_drops;
	for (i = 0; i < m_numDrops; i++, drop++) {
		if (drop->m_x > hi.m_x) {
			drop->m_x = drop->m_x - 20.0f;
		}
		else if (drop->m_x < lo.m_x) {
			drop->m_x = drop->m_x + 20.0f;
		}
		if (drop->m_y > hi.m_y) {
			drop->m_y = drop->m_y - 20.0f;
		}
		else if (drop->m_y < lo.m_y) {
			drop->m_y = drop->m_y + 20.0f;
		}
		if (drop->m_z > hi.m_z) {
			drop->m_z = drop->m_z - 20.0f;
		}
		else if (drop->m_z < lo.m_z) {
			drop->m_z = drop->m_z + 20.0f;
		}
		drop->m_x = drop->m_x + m_vel.m_x;
		drop->m_y = m_vel.m_y + drop->m_y;
		drop->m_z = drop->m_z + m_vel.m_z;
	}

	if (m_owner != 0) {
		delta = *FUN_inline_RainBody(m_owner)->GetPos();
		delta -= m_prevPos;
		m_prevPos = *FUN_inline_RainBody(m_owner)->GetPos();
		m_speed = (float) sqrt(delta.FUN_00431ef0(delta));
		Matrix m = *FUN_inline_RainBody(m_owner)->GetMatrix();
		sVec3C fwd = FUN_inline_Column2(m);

		if (m_speed > 0.005f) {
			if ((fwd.m_y * delta.m_y + fwd.m_z * delta.m_z) + fwd.m_x * delta.m_x > 0.0f) {
				float r = FUN_inline_Rand() - 1.0f;
				if (r > 1.0f - (m_speed < 1.0f ? m_speed : 1.0f) * 0.5f) {
					spawn = 1;
				}
			}
		}
		else if ((fwd.m_z * m_vel.m_z + fwd.m_y * m_vel.m_y) + fwd.m_x * m_vel.m_x < 0.0f &&
				 FUN_inline_Rand() - 1.0f > 0.95f) {
			spawn = 1;
		}
	}

	for (i = 0; i < 32; i++) {
		sRainSplash* s = &m_splash[i];
		if (s->m_active == 1) {
			if (s->m_age++ >= 30) {
				s->m_target = FUN_inline_FloatToInt((FUN_inline_Rand() - 1.0f) * 8.0f) + 2;
				s->m_age = 0;
			}
			if (s->m_cur < s->m_target) {
				s->m_cur++;
			}
			else if (s->m_cur > s->m_target) {
				s->m_cur--;
			}

			sVec2 pos = s->m_a->m_desc.m_rect[0];
			sVec2 move;
			move.m_y = (float) s->m_cur * 0.000125f;
			move.m_x = (pos.m_x - 0.5f) * (m_speed * 0.012f);
			move.m_y += (pos.m_y + 1.0f) * (m_speed * 0.005f);
			s->m_a->MovePosition(&move);
			s->m_b->MovePosition(&move);

			if (--s->m_life <= 0) {
				s->m_active = 0;
			}
		}
		else if (spawn == 1) {
			spawn = 0;
			if (m_outside == 1) {
				s->FUN_0046b310(m_aspect);
				s->m_active = 1;
			}
		}

		unsigned int color;
		unsigned char alpha = (unsigned char) s->m_life;
		((unsigned char*) &color)[3] = alpha;
		((unsigned char*) &color)[0] = alpha;
		((unsigned char*) &color)[1] = alpha;
		((unsigned char*) &color)[2] = alpha;
		s->m_a->SetColour(&color);
		s->m_b->SetColour(&color);
	}

	// Thunder.
	if (--m_thunderTimer < -0x78 && m_outside == 1) {
		m_thunderTimer = FUN_inline_FloatToInt(((FUN_inline_Rand() - 1.0f) * (float) (int) g_unk0x579140) * 30.0f);
	}

	if (m_thunderTimer == 0) {
		m_flashing = FUN_inline_FloatToInt(FUN_inline_Rand() - 1.0f);
		m_sounds[m_flashing]->VTable0x34();
		if (m_flashing == 1) {
			float r = FUN_inline_Rand();
			if ((r - 1.0f) * 4.0f <= 2.5f) {
				m_flashing = 0;
			}
		}
	}

	if (m_thunderTimer == -0x78) {
		m_sounds[2]->VTable0x34();
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x46cad0
void cWorldRain::VTable0x08()
{
	int i;
	if (m_owner != gpCurrentCamera) {
		for (i = 0; i < 32; i++) {
			m_splash[i].m_a->SetVisibility(0);
			m_splash[i].m_b->SetVisibility(0);
		}
	}
	else {
		for (i = 0; i < 32; i++) {
			m_splash[i].m_a->SetVisibility(m_splash[i].m_active);
			m_splash[i].m_b->SetVisibility(m_splash[i].m_active);
		}
		cUnk0x549dfcEffectView* view2 = FUN_inline_EffectView();
		view2->m_unk0x7c->VTable0x00(4, 0, this, 1);
	}

	int t = m_thunderTimer;
	if (0 < t || t <= -0x32 || m_flashing != 1) {
		m_flash->SetVisibility(0);
		return;
	}

	int alpha = t * 4 + 200;
	if (alpha >= 0xff) {
		alpha = 0xff;
	}
	m_flash->SetAlpha(alpha);
	m_flash->SetVisibility(1);
}

// The renderer's light selection for a position: a mask and three more words (the constructor
// marks the mask unset; the original builds it before the draw set-up).
struct sRainLights {
	sRainLights() : m_mask(-1), m_unk0x04(0), m_unk0x08(0), m_unk0x0c(0) {}
	int m_mask;
	int m_unk0x04;
	int m_unk0x08;
	int m_unk0x0c;
};

// RGBA colour of four floats, scaled as a unit (the material colour at +0x30).
struct sRainColor {
	sRainColor& operator*=(float p_s)
	{
		m_r *= p_s;
		m_g *= p_s;
		m_b *= p_s;
		m_a *= p_s;
		return *this;
	}
	float m_r;
	float m_g;
	float m_b;
	float m_a;
};

// Moves one coordinate of a corner (an inline call: the two steps of a corner are not merged).
inline void FUN_inline_RainSub(float& p_v, float p_d)
{
	p_v -= p_d;
}

inline void FUN_inline_RainAdd(float& p_v, float p_d)
{
	p_v += p_d;
}

// FUNCTION: LEGORACERS2 0x46cba0
void cWorldRain::VTable0x0c(int p_a)
{
	Matrix* matrix = FUN_inline_RainBody(m_owner)->GetMatrix();
	Vector dir;
	dir.FUN_inline_Set(matrix->m_m[0][2], matrix->m_m[1][2], matrix->m_m[2][2]);
	dir *= 10.0f;

	Vector* camPos = FUN_inline_RainBody(m_owner)->GetPos();
	Vector cpos = *camPos;
	Vector side = *camPos;
	side += dir;

	Vector* pos = &m_pos;
	Vector d = *pos;
	*pos = side;
	d -= side;
	if ((float) sqrt(d.FUN_00431ef0(d)) > 5.0f) {
		SetupRainDrops();
	}

	if (m_intensity <= 0.0f) {
		return;
	}

	int drawn = 0;
	sRainLights lights;
	sUnk0x4c06d0* material = g_renderer->GetMaterial(m_material);

	sRainColor color;
	color.m_r = 0.75f;
	color.m_g = 0.75f;
	color.m_b = 1.0f;
	color.m_a = 1.0f;
	Quaternion identity;
	*(Vector*) &identity = sVec3C(0.0f, 0.0f, 0.0f);
	identity.m_w = 1.0f;
	Vector zero;
	zero.m_x = 0.0f;
	zero.m_y = 0.0f;
	zero.m_z = 0.0f;
	g_renderer->VTable0x2c(&identity, &zero);

	lights.m_mask = 0;
	g_renderer->VTable0x3c(&sVec3C(0.0f, 0.0f, 0.0f), 0.0f, 0, &lights.m_mask);

	// Horizontal direction from the point ahead to the camera.
	side = cpos;
	side.m_y = 0.0f;
	side.m_x = cpos.m_x - pos->m_x;
	side.m_z -= pos->m_z;
	if (side.m_x * side.m_x + side.m_z * side.m_z == 0.0f) {
		side = sVec3C(1.0f, 0.0f, 1.0f);
	}
	if (g_unk0x554470->m_unk0x17c->m_active & 0x400) {
		side = sVec3C(0.0f, -1.0f, 0.0f);
	}
	side.FUN_004a4c80();

	float s = m_speed < 0.5f ? m_speed : 0.5f;
	d.m_y = 0.0f;
	side *= s;
	dir = m_vel;
	dir *= 1.5f;
	side += dir;
	dir = side;
	dir *= 0.8f;

	cVertexBufferView* vb = (cVertexBufferView*) m_lines->m_unk0x0c;
	vb->VTable0x1c(1);
	if (vb->VTable0x04(0, 0, 1, 1) == 1) {
		char* out = vb->VTable0x38(0) + vb->VTable0x3c();
		int stride = vb->VTable0x2c();
		Vector* drop = m_drops;
		for (int i = 0; i < m_numDrops; i++, drop++) {
			d.m_x = drop->m_x - cpos.m_x;
			d.m_z = drop->m_z - cpos.m_z;
			if (d.m_y * d.m_y + (d.m_x * d.m_x + d.m_z * d.m_z) >= 2.25f) {
				Vector* v = (Vector*) out;
				*v = *drop;
				out += stride;

				v = (Vector*) out;
				v->m_x = side.m_x + drop->m_x;
				v->m_y = side.m_y + drop->m_y;
				v->m_z = side.m_z + drop->m_z;
				out += stride;

				if (m_detail) {
					Vector p;
					p.m_y = dir.m_y + drop->m_y;
					float x = dir.m_x + drop->m_x;
					p.m_x = x;
					float z = dir.m_z + drop->m_z;
					p.m_z = z;
					Vector q = p;

					p.m_z = z - 0.015f;
					v = (Vector*) out;
					*v = p;
					out += stride;

					q.m_x = x - 0.015f;
					v = (Vector*) out;
					*v = q;
					out += stride;

					FUN_inline_RainAdd(p.m_z, 0.03f);
					v = (Vector*) out;
					*v = p;
					out += stride;

					FUN_inline_RainAdd(q.m_x, 0.03f);
					v = (Vector*) out;
					*v = q;
					out += stride;
				}
				else {
					out += stride * 4;
				}
				drawn++;
			}
		}
		vb->VTable0x08(1);
	}
	vb->VTable0x1c(0);

	m_lines->m_unk0x00 = (short) drawn;
	m_lines->m_unk0x02 = (short) (drawn * 6);
	if (drawn > 0) {
		if (m_lineMode) {
			float f = m_intensity;
			if (m_detail) {
				f *= 0.125f;
			}
			else {
				f *= 0.25f;
			}
			sRainColor c = color;
			c *= f;
			*(sRainColor*) ((char*) material + 0x30) = c;
			g_renderer->VTable0x4c(m_lines);
		}

		if (m_detail) {
			m_quads->m_unk0x00 = (short) (drawn * 4);
			m_quads->m_unk0x02 = (short) (drawn * 6);
			float f = m_intensity;
			if (m_lineMode) {
				f *= 0.125f;
			}
			else {
				f *= 0.25f;
			}
			sRainColor c = color;
			c *= f;
			*(sRainColor*) ((char*) material + 0x30) = c;
			g_renderer->VTable0x4c(m_quads);
		}
	}
}

// FUNCTION: LEGORACERS2 0x46d2d0
void cWorldRain::VTable0x10()
{
	int i;
	cPS2SoundInterface* sound = FUN_004af2f0(1);
	sound->VTable0x40((cObject*) (void*) this);

	m_flash->Free();
	for (i = 0; i < 32; i++) {
		m_splash[i].m_a->Free();
		m_splash[i].m_b->Free();
	}

	g_renderer->UnloadTexture(m_texDrop2, 1);
	g_renderer->UnloadTexture(m_texDrop1, 1);

	if (m_quads != 0) {
		m_quads->m_unk0x0c = 0;
		if (m_quads != 0) {
			delete m_quads;
		}
		m_quads = 0;
	}

	if (m_lines != 0) {
		delete m_lines;
		m_lines = 0;
	}

	g_renderer->UnloadTexture(m_texScale, 1);
	g_renderer->UnloadMaterial(m_material);

	if (m_drops != 0) {
		cMemorySystem* mm = cMemorySystem::GetMemorySys();
		mm->Free(m_drops);
	}
}

// A vector built in place (Vector is an aggregate).
struct sRainVec3C : public Vector {
	sRainVec3C(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
};

// FUNCTION: LEGORACERS2 0x46d3c0
void cWorldRain::SetupRainDrops()
{
	int i;
	if (g_unk0x67bafc != 0) {
		m_outside = ((int*) g_unk0x67bafc)[3] != 1;
	}
	if (m_outside == 1) {
		cReverbAreaManager* areas = g_unk0x5544bc;
		cCamera* owner = m_owner;
		m_outside = areas->IsOutsideAllAreas(owner);
	}

	m_intensity = (m_outside == 0) ? 0.0f : 1.0f;

	Vector* drop = m_drops;
	for (i = 0; i < m_numDrops; i++, drop++) {
		sRainVec3C offset((FUN_inline_Rand() - 1.0f - 0.5f) * 20.0f, (FUN_inline_Rand() - 1.0f - 0.5f) * 20.0f,
			(FUN_inline_Rand() - 1.0f - 0.5f) * 20.0f);
		*drop = m_pos;
		*drop += offset;
	}
}

// FUNCTION: LEGORACERS2 0x46d540
cWorldRainManager::cWorldRainManager(sObjectDesc* p_desc)
	: cObject(9, p_desc, 0), m_count(0)
{
	m_desc = *(sWorldRainDesc*) p_desc;
}

// FUNCTION: LEGORACERS2 0x46d5d0
void cWorldRainManager::InitialiseObject()
{
	int i;
	int detail = g_renderer->m_unk0x4d0;
	float scale = 1.0f;
	cObjectList* list = cObjectList::GetpObjList();
	cObject::InitialiseObject();

	m_count = list->GetNumWorldCameras();
	if (m_count > 4) {
		m_count = 4;
	}

	if (m_count != 0) {
		int perCamera = m_desc.m_numDrops / m_count;
		m_desc.m_numDrops = perCamera;
		if (detail <= 6) {
			scale = 1.0f - (float) (6 - detail) * 0.15f;
		}
		else if (detail >= 8) {
			scale = (float) (detail - 8) * 0.2f + 1.0f;
		}
		m_desc.m_numDrops = FUN_inline_FloatToInt((float) perCamera * scale);

		for (i = 0; i < m_count; i++) {
			cWorldRain* rain = new cWorldRain(&m_desc, list->GetWorldCamera(i));
			m_rain[i] = rain;
			rain->Initialise();
		}
	}
}

// FUNCTION: LEGORACERS2 0x46d6f0 FOLDED
int cWorldRainManager::VTable0x18(float p_time)
{
	int i;
	for (i = 0; i < m_count; i++) {
		m_rain[i]->VTable0x04();
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x46d730
void cWorldRainManager::ShutDownObject()
{
	int i;
	for (i = m_count - 1; i >= 0; i--) {
		m_rain[i]->VTable0x10();
		if (m_rain[i] != 0) {
			delete m_rain[i];
		}
	}
	cObject::ShutDownObject();
}

// 0x46d770 / 0x46d780: compiler-generated static initialiser of the factory below.
// GLOBAL: LEGORACERS2 0x5719f0
cRegisterWorldRain g_worldRainFactory = cRegisterWorldRain("cWorldRain");

// GLOBAL: LEGORACERS2 0x546fc4
cObjectFactory* g_unk0x546fc4 = &g_worldRainFactory;

// FUNCTION: LEGORACERS2 0x46d7a0
cObject* cRegisterWorldRain::MakeGameObj(int p_unused, sObjectDesc* p_desc)
{
	return new cWorldRainManager(p_desc);
}

// 0x46ead0 is shared with the snow's identical slot 12 and is not in this unit.
// FUNCTION: LEGORACERS2 0x46ead0 FOLDED
void cWorldRainManager::Render()
{
	int i;
	for (i = 0; i < m_count; i++) {
		m_rain[i]->VTable0x08();
	}
}

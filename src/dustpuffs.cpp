#include "speedconv.h"
#include "dustpuffs.h"

#include "debug.h"
#include "maths.h"

#include <string.h>

// Compiler-generated: the maths.h 2 pi initialiser (0x4706f0/0x470700, DOUBLE_PI at 0x571c94).

// The original path of this file, as its assertions embed it (see LR2_ASSERT_AT in stubs.h).
#define DUSTPUFFS_FILE "C:\\Dev\\Lego Racers 2\\Game Code\\Effects\\Dust Puffs.cpp"

// FUNCTION: LEGORACERS2 0x470710
cEffectDustPuffs::cEffectDustPuffs() : m_head(0), m_tail(0), m_texture(-1)
{
}

// FUNCTION: LEGORACERS2 0x470740
void cEffectDustPuffs::Initialise()
{
	for (int i = 0; i < 0x200; i++) {
		m_nodes[i] = 0;
	}

	// Original line 47 of Dust Puffs.cpp.
	LR2_ASSERT_AT(47, DUSTPUFFS_FILE, !IsInitialised(), "Object Already Initialised");

	m_texture = cRenderer::Instance()->LoadTexture("game data\\common\\textures\\Smoke\\smoke001.tga", 0, -1, 1, 1);
	m_head = 0;
	m_tail = 0;
	gParticleManager.RegisterRenderer(this);
}

// FUNCTION: LEGORACERS2 0x4707b0
int cEffectDustPuffs::IsInitialised() const
{
	return m_texture != -1;
}

// FUNCTION: LEGORACERS2 0x4707c0
void cEffectDustPuffs::FreeAllParticles()
{
	for (unsigned int i = 0; i < 0x200; i++) {
		m_head = i;
		if (ParticleIsValid(m_nodes[i])) {
			FreeParticle(i);
		}
		m_nodes[i] = 0;
	}

	m_head = 0;
	m_tail = 0;
}

// FUNCTION: LEGORACERS2 0x470810
void cEffectDustPuffs::Shutdown()
{
	FreeAllParticles();
	gParticleManager.UnregisterRenderer(this);
	cRenderer::Instance()->UnloadTexture(m_texture, 1);
	m_texture = -1;
}

// FUNCTION: LEGORACERS2 0x470850
int cEffectDustPuffs::Update()
{
	unsigned int end = FUN_inline_End();
	for (unsigned int i = m_head; i < end; i++) {
		cParticle* node = m_nodes[i & 0x1ff];
		if (!UpdateParticle(node)) {
			FreeParticle(i & 0x1ff);
		}
	}

	return 1;
}

// The fade rates are function-local statics with dynamic (guarded) initialisers whose values the
// optimiser folds, which an inline call in the initialiser reproduces.
inline float FUN_inline_Recip(float p_x)
{
	return 1.0f / p_x;
}

// FUNCTION: LEGORACERS2 0x4708c0
int cEffectDustPuffs::UpdateParticle(cParticle* p_node)
{
	if (!ParticleIsValid(p_node)) {
		return 0;
	}

	// static locals in the original: s_fadeOut 0x571c90, DOUBLE_PI 0x571c94, s_fadeIn 0x571c98, guard $S5
	// 0x571c8c (not reccmp GLOBALs: D8). NECESSARY names (originals unknown): their buckets (D10/D37, key
	// ?s_...@?4??UpdateParticle@cEffectDustPuffs@@...) put the guard between the two floats so that s_fadeIn
	// is +0x8 from s_fadeOut as in the original (tools/staticorder.py names); renaming the function or the
	// class means re-choosing them.

	static float s_fadeInFactor = FUN_inline_Recip(5.0f);

	static float s_fadeOutFactor = FUN_inline_Recip(10.0f);

	int age = p_node->m_userInts[0];
	if (age >= 15) {
		return 0;
	}

	float fade;
	if (age < 5) {
		fade = age * s_fadeInFactor;
	}
	else {
		fade = 1.0f - (age - 5) * s_fadeOutFactor;
	}

	fade *= 255.0f;
	cBGRA color = p_node->GetColourStore();
	unsigned int alpha = FUN_inline_ClampByte(FloatToInt(fade));
	color.FUN_inline_Scale(alpha);
	p_node->m_colour = color;
	p_node->m_userInts[0]++;
	return 1;
}

// FUNCTION: LEGORACERS2 0x4709e0
void cEffectDustPuffs::Render()
{
	cRenderer::Instance()->m_caches[0]->Add(tEffectRenderer, 0, this, 0);
}

// FUNCTION: LEGORACERS2 0x470a00
void cEffectDustPuffs::RenderDirectly(void* p_a)
{
	cRenderer::Instance()->SetRenderPipeline(tParticleRendering);

	unsigned int end = FUN_inline_End();
	unsigned int i = m_head;

	for (; i < end; i++) {
		cParticle* node = m_nodes[i & 0x1ff];
		if (ParticleIsValid(node)) {
			cRenderer::Instance()->SetupParticleRendering(node->m_texture.m_page, node->m_transparency, node->FUN_inline_GetXSize(), node->FUN_inline_GetMaxSize());
			break;
		}
	}

	for (i = m_head; i < end; i++) {
		cParticle* node = m_nodes[i & 0x1ff];
		if (ParticleIsValid(node)) {
			cRenderer::Instance()->RenderParticle(*node);
		}
	}

	cRenderer::Instance()->SetRenderPipeline(tUndoParticleRendering);
}

// Colour setters taking the cBGRA by value (no user copy constructor: the temporary binds without a copy).
static inline void FUN_inline_SetDustColor(cParticle* p_node, cBGRA p_color)
{
	p_node->m_colour = p_color;
}

static inline void FUN_inline_SetDustBaseColor(cParticle* p_node, cBGRA p_color)
{
	p_node->m_colourStore = p_color;
}

// FUNCTION: LEGORACERS2 0x470ad0
void cEffectDustPuffs::MakeDustParticle(const Vector& p_pos, const cBGRA& p_color, float p_size, float p_unused)
{
	if (cRenderer::Instance()->m_detailLevel > 3) {
		cParticle* node = GetFreeParticle();
		if (node) {
			FUN_inline_SetDustColor(node, p_color);
			FUN_inline_SetDustBaseColor(node, p_color);
			node->FUN_inline_SetSize(p_size, p_size);
			node->m_maxSize = 0.25f;
			node->GetPosition() = p_pos;
			node->m_userInts[0] = 0;
			node->m_transparency = tAdditiveColour;
			node->m_texture = cTextureRect(m_texture, sVec2(0.0f, 0.0f), sVec2(1.0f, 1.0f));
		}
	}
}

// FUNCTION: LEGORACERS2 0x470ba0
int cEffectDustPuffs::ParticleIsValid(cParticle* p_node) const
{
	return p_node != 0;
}

// FUNCTION: LEGORACERS2 0x470bb0
int cEffectDustPuffs::FreeParticle(unsigned int p_index)
{
	if (!ParticleIsValid(m_nodes[p_index])) {
		return 0;
	}

	gParticleManager.FreeParticle(m_nodes[p_index]);
	m_nodes[p_index] = 0;
	m_head++;
	return 1;
}

// FUNCTION: LEGORACERS2 0x470c00
cParticle* cEffectDustPuffs::GetFreeParticle()
{
	cParticle* node = gParticleManager.GetParticle();
	if (!node) {
		return 0;
	}

	if (m_tail >= 0xffffffff) {
		FreeAllParticles();
	}

	unsigned int index = m_tail++ & 0x1ff;
	if (ParticleIsValid(m_nodes[index])) {
		FreeParticle(index);
	}

	m_nodes[index] = node;
	return node;
}

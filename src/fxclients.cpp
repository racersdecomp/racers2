#include "fxclients.h"

#include "engineconsts.h"
#include "maths.h"

#include "profile.h"
#include "random.h"

#include <math.h>

// A float rounded with the FPU's current mode (hand-written fistp, which gives the callers an
// ebp frame).
inline int FUN_inline_FxFloatToInt(float p_f)
{
	int i;
	__asm fld p_f
	__asm fistp i
	return i;
}

// The next value of a cRandomFloat generator, in [1, 2).
inline float FUN_inline_FxNextFloat(cRandomFloat* p_rf)
{
	p_rf->m_seed = p_rf->m_seed * p_rf->m_mul + p_rf->m_add;
	unsigned int bits = (p_rf->m_seed & p_rf->m_mask) | *(unsigned int*) &p_rf->m_scale;
	return *(float*) &bits;
}

// Own-unit constants.
// GLOBAL: LEGORACERS2 0x532d48
const float c_fxTimeScale = 0.001f;
// GLOBAL: LEGORACERS2 0x532d54
const float c_fxSixtieth = 1.0f / 60.0f;

// The camera at g_unk0x679ef0 as far as the sprites need it.
struct sFxCamera {
	char m_unk0x00[0x58];
	cFxHostPart m_part; // 0x58
	char m_unk0x5c[0x1cc - 0x5c];
	int m_unk0x1cc;     // 0x1cc
};

// Compiler-generated: the maths.h 2 pi initialiser pair (0x471160 thunk, 0x471170).

// FUNCTION: LEGORACERS2 0x471190
void cFxFlipbook::VTable0x14()
{
	g_unk0x67a318.FUN_004bd590(m_node);
	m_node = 0;
}

// FUNCTION: LEGORACERS2 0x4711b0
int cFxFlipbook::VTable0x04()
{
	sFxTex tex;
	tex.m_tex = 0;
	sUnk0x67a318Node* node = m_node;
	if (node == 0) {
		return 0;
	}

	m_age++;
	if (m_age == m_life) {
		g_unk0x67a318.FUN_004bd590(node);
		m_node = 0;
		return 0;
	}

	m_phase += m_step;
	if (m_phase >= m_limit) {
		m_phase -= m_limit;
	}

	tex.m_tex = m_tex;
	tex.m_u0 = (float) ((m_phase >> 16) & 3) * g_unk0x52f49c;
	tex.m_v0 = 1.0f - (float) (m_phase >> 18) * g_unk0x52f49c;
	tex.m_u1 = tex.m_u0 + g_unk0x52f49c;
	tex.m_v1 = tex.m_v0 - g_unk0x52f49c;
	*(sFxTex*) &node->m_unk0x20 = tex;
	return 1;
}

// FUNCTION: LEGORACERS2 0x471280
void cFxFlipbook::VTable0x08()
{
	if (m_node != 0) {
		int key = ((cUnk0x549dfcView*) g_unk0x549dfc)->FUN_004bdf00(&m_pos);
		((cUnk0x549dfcView*) g_unk0x549dfc)->m_unk0x7c->VTable0x00(2, 0, (sModelMesh*) m_node, key);
	}
}

// FUNCTION: LEGORACERS2 0x4712c0
void cFxFlipbook::FUN_004712c0(sVec3* p_pos, float p_speed, int p_frames, int p_tex)
{
	m_age = 0;
	float time = (float) p_frames * p_speed * c_fxTimeScale;
	m_pos = *p_pos;
	int life = FUN_inline_FxFloatToInt(time * (int) g_unk0x579140);
	m_phase = 0;
	m_life = life;
	int step;
	if (p_speed > 0.0f) {
		step = FUN_inline_FxFloatToInt((g_unk0x579114 / p_speed) * 65536.0f);
	} else {
		step = 0;
	}

	m_step = step;
	m_limit = p_frames << 16;
	m_tex = p_tex;
	m_node = g_unk0x67a318.FUN_004bd4f0();
	if (m_node != 0) {
		m_node->m_unk0x38 = 5.0f;
		m_node->m_unk0x3c = 5.0f;
		m_node->m_unk0x34 = 2.0f;
		float white = 255.0f;
		int c = FUN_inline_FxFloatToInt(white);
		unsigned char col[4];
		col[3] = (unsigned char) c;
		col[0] = (unsigned char) c;
		col[1] = (unsigned char) c;
		col[2] = (unsigned char) c;
		m_node->m_unk0x1c = *(int*) col;
		m_node->m_unk0x10 = *(sVec3*) &m_pos;
		sVec2 a(0.0f, 1.0f);
		sVec2 b(1.0f, 0.0f);
		sFxTex tex;
		tex.m_tex = -1;
		tex.m_u0 = a.m_x;
		tex.m_v0 = a.m_y;
		tex.m_u1 = b.m_x;
		tex.m_v1 = b.m_y;
		*(sFxTex*) &m_node->m_unk0x20 = tex;
		m_node->m_unk0x48 = 4;
		sFxVec3 zero(0.0f, 0.0f, 0.0f);
		m_node->m_unk0x00 = *(sVec3*) &zero;
		*(float*) &m_node->m_unk0x44 = -0.005f;
		VTable0x04();
	}
}

// FUNCTION: LEGORACERS2 0x471450
void cFxBurst::VTable0x00()
{
	sUnk0x67a318Node** node = m_nodes;
	for (int i = 0; i < m_count; i++, node++) {
		*node = 0;
	}

	m_count = 0;
}

// FUNCTION: LEGORACERS2 0x471480
void cFxBurst::VTable0x14()
{
	sUnk0x67a318Node** node = m_nodes;
	for (int i = 0; i < m_count; i++, node++) {
		g_unk0x67a318.FUN_004bd590(*node);
		*node = 0;
	}

	m_count = 0;
}

// FUNCTION: LEGORACERS2 0x4714d0
int cFxBurst::VTable0x04()
{
	m_time = m_time + 1.0f;
	if (m_time >= m_duration) {
		sUnk0x67a318Node** freeNode = m_nodes;
		for (int j = 0; j < m_count; j++, freeNode++) {
			g_unk0x67a318.FUN_004bd590(*freeNode);
			*freeNode = 0;
		}

		m_count = 0;
		return 0;
	}

	for (int i = 0; i < m_count; i++) {
		sUnk0x67a318Node* node = m_nodes[i];
		node->m_unk0x10.m_x += node->m_unk0x00.m_x;
		node->m_unk0x10.m_y = node->m_unk0x00.m_y + node->m_unk0x10.m_y;
		node->m_unk0x10.m_z = node->m_unk0x00.m_z + node->m_unk0x10.m_z;
		node = m_nodes[i];
		node->m_unk0x00.m_x = node->m_unk0x00.m_x * 0.99f;
		node->m_unk0x00.m_y = node->m_unk0x00.m_y * 0.99f;
		node->m_unk0x00.m_z = node->m_unk0x00.m_z * 0.99f;
		node = m_nodes[i];
		float y = node->m_unk0x00.m_y - 0.0005f;
		*(volatile int*) &node->m_unk0x00.m_x = *(volatile int*) &node->m_unk0x00.m_x;
		*(volatile int*) &node->m_unk0x00.m_z = *(volatile int*) &node->m_unk0x00.m_z;
		node->m_unk0x00.m_y = y;
	}

	m_phase = m_phaseStep + m_phase;
	return 1;
}

// FUNCTION: LEGORACERS2 0x4715d0
void cFxBurst::VTable0x08()
{
	if (m_count > 0) {
		sVec3 delta = m_pos;
		sUnk0x67a318Node* node = m_nodes[0];
		delta -= node->m_unk0x10;
		float size = node->m_unk0x3c < node->m_unk0x38 ? node->m_unk0x38 : node->m_unk0x3c;
		float radius = -(sqrt(delta.m_z * delta.m_z + delta.m_y * delta.m_y + delta.m_x * delta.m_x) + size);
		sCameraFrustum* frustum = &g_unk0x679ef0->m_unk0x270; // world space
		for (sVec3* normal = frustum->m_normals; normal < frustum->m_normalsEnd; normal++) {
			sVec3* point = normal + 6;
			float dist = (m_pos.m_x - point->m_x) * normal->m_x;
			dist += (m_pos.m_y - point->m_y) * normal->m_y;
			dist += (m_pos.m_z - point->m_z) * normal->m_z;
			if (dist <= radius) {
				return;
			}
		}

		int key = ((cUnk0x549dfcView*) g_unk0x549dfc)->FUN_004bdf00(&m_pos);
		((cUnk0x549dfcView*) g_unk0x549dfc)->m_unk0x7c->VTable0x00(4, 0, (sModelMesh*) this, key);
	}
}

// STUB: LEGORACERS2 0x4718d0
void cFxBurst::FUN_004718d0(sVec3* p_pos, float p_a, int p_b, int p_c, int p_d, int p_e, float p_f)
{
}

// STUB: LEGORACERS2 0x4716e0
void cFxBurst::VTable0x0c(int p_a)
{
}

// FUNCTION: LEGORACERS2 0x471b80
void cFxTrail::VTable0x00()
{
	for (int i = 0; i < 24; i++) {
		sFxTrailEntry* entry = &m_entries[i];
		entry->m_unk0x08 = -1;
		entry->m_unk0x1c = 0;
		entry->m_unk0x34 = 1.0f;
		entry->m_unk0x4c = 0.0f;
		entry->m_unk0x64 = 1.0f;
		entry->m_unk0x20 = 0;
		entry->m_unk0x38 = 0.0f;
		entry->m_unk0x50 = 1.0f;
		entry->m_unk0x68 = 1.0f;
		entry->m_unk0x00 = 4;
	}
}

// FUNCTION: LEGORACERS2 0x471bc0
int cFxTrail::VTable0x04()
{
	m_unk0xa94 = m_unk0xaa0 + m_unk0xa94;
	m_unk0xaac += m_unk0xab0;
	m_unk0xaa4 = m_unk0xaa8 + m_unk0xaa4;
	if (m_unk0xaac >= m_unk0xab4) {
		m_unk0xaac -= m_unk0xab4;
	}

	if (m_unk0xa94 >= m_unk0xa98) {
		return 0;
	}

	return 1;
}

// STUB: LEGORACERS2 0x471c30
void cFxTrail::VTable0x08()
{
}

// FUNCTION: LEGORACERS2 0x471f40
void cFxTrail::FUN_00471f40(sVec3* p_pos, float p_a, float p_b, float p_c, int p_d, float p_e, int p_f, int p_g,
							unsigned int p_col1, unsigned int p_col2, sVec3* p_follow)
{
	m_unk0xac4 = p_follow;
	if (p_follow == 0) {
		p_follow = p_pos;
	}

	*(sVec3*) ((char*) this + 0xa88) = *p_follow;
	m_unk0xaa4 = 0;
	*(int*) &m_unk0xa98 = *(int*) &p_a;
	*(int*) &m_unk0xa9c = *(int*) &p_b;
	m_unk0xaac = 0;
	m_unk0xaa0 = p_a / p_c;
	m_unk0xaa8 = (float) p_d;
	m_unk0xa94 = p_b * 0.1f;
	int step;
	if (p_e > 0.0f) {
		step = FUN_inline_FxFloatToInt((g_unk0x579114 / p_e) * 65536.0f);
	} else {
		step = 0;
	}

	m_unk0xab0 = step;
	m_unk0xab4 = p_f << 16;
	m_unk0xab8 = p_g;
	sColor zero(0, 0, 0, 0);
	if (p_col1 == *(unsigned int*) &zero && p_col2 == *(unsigned int*) &zero) {
		cRandomFloat* rf = &FUN_004b99b0()->m_float1;
		int n = FUN_inline_FxFloatToInt((FUN_inline_FxNextFloat(rf) - 1.0f) * 4.0f);
		switch (n) {
		case 0:
			m_unk0xabc = 0xffff0000;
			m_unk0xac0 = 0xffffff00;
			VTable0x04();
			return;
		case 1:
			m_unk0xabc = 0xff00ff00;
			m_unk0xac0 = 0xffffff00;
			VTable0x04();
			return;
		case 2:
			m_unk0xabc = 0xff0000ff;
			m_unk0xac0 = 0xffff00ff;
			VTable0x04();
			return;
		default:
			m_unk0xabc = 0xff0000ff;
			m_unk0xac0 = 0xffffff00;
			VTable0x04();
			return;
		}
	}

	m_unk0xabc = p_col1;
	m_unk0xac0 = p_col2;
	VTable0x04();
}

// FUNCTION: LEGORACERS2 0x472110
void cFxHosted::VTable0x00()
{
	for (int i = 0; i < 110; i++) {
		m_nodes[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x472120
void cFxHosted::VTable0x14()
{
	for (int i = 0; i < 110; i++) {
		g_unk0x67a318.FUN_004bd590(m_nodes[i]);
		m_nodes[i] = 0;
	}

	unsigned int* flags = &m_host->m_flags;
	if ((*flags & 1) != 1) {
		*flags = (*flags & 0xfffffffe) ^ 1;
	}

	m_host->FUN_004a2f10();
	cFxHost* host = m_host;
	host->m_unk0x180 = 0;
	host->m_unk0x184 = 0;
	flags = &m_host->m_flags;
	*flags = *flags | 0x400000;
	FUN_00472c80(0);
}

// STUB: LEGORACERS2 0x4721b0
int cFxHosted::VTable0x04()
{
	return 0;
}

// FUNCTION: LEGORACERS2 0x472490
void cFxHosted::VTable0x08()
{
	int key = ((cUnk0x549dfcView*) g_unk0x549dfc)->FUN_004bdf00(m_host->m_part.VTable0x14());
	((cUnk0x549dfcView*) g_unk0x549dfc)->m_unk0x7c->VTable0x00(4, 0, (sModelMesh*) this, key);
}

// FUNCTION: LEGORACERS2 0x4724d0
void cFxHosted::VTable0x0c(int p_a)
{
	((cUnk0x549dfcView*) g_unk0x549dfc)->VTable0x124(5);
	int i = 0;
	sUnk0x67a318Node** node = m_nodes;
	do {
		if (*node != 0) {
			sUnk0x67a318Node* first = *node;
			((cUnk0x549dfcView*) g_unk0x549dfc)->VTable0x144(m_unk0x1e4, first->m_unk0x48, first->m_unk0x38, first->m_unk0x34);
			break;
		}

		i++;
		node++;
	} while (i < 110);

	if (m_unk0x1dc == 0) {
		if (i < 110) {
			int left = 110 - i;
			do {
				if (*node != 0) {
					((cUnk0x549dfcView*) g_unk0x549dfc)->VTable0x148(*node);
				}

				node++;
				left--;
			} while (left != 0);
		}
	} else if (i < 110) {
		int left = 110 - i;
		do {
			if (*node != 0) {
				FUN_00472b70(*node);
				((cUnk0x549dfcView*) g_unk0x549dfc)->VTable0x148(*node);
			}

			node++;
			left--;
		} while (left != 0);
	}

	((cUnk0x549dfcView*) g_unk0x549dfc)->VTable0x124(6);
}

// FUNCTION: LEGORACERS2 0x4725a0
void cFxHosted::VTable0x10()
{
	for (int i = 0; i < 110; i++) {
		g_unk0x67a318.FUN_004bd590(m_nodes[i]);
		m_nodes[i] = 0;
	}
}

// STUB: LEGORACERS2 0x4725d0
void cFxHosted::FUN_004725d0(cFxHost* p_host, int p_a, float p_b, int p_c, float p_d, float p_e, float p_f)
{
}

// STUB: LEGORACERS2 0x472900
sUnk0x67a318Node* cFxHosted::FUN_00472900()
{
	return 0;
}

// FUNCTION: LEGORACERS2 0x472b70
void cFxHosted::FUN_00472b70(sUnk0x67a318Node* p_node)
{
	sFxTex tex;
	if (m_unk0x1dc != 0) {
		int packed = *(int*) ((char*) &p_node->m_unk0x4c + 8);
		tex.m_tex = m_unk0x1e4;
		tex.m_u0 = (float) ((packed >> 16) & 3) * 0.25f;
		tex.m_v0 = 1.0f - (float) (packed >> 18) * 0.5f;
		tex.m_u1 = tex.m_u0 + 0.25f;
		tex.m_v1 = tex.m_v0 - 0.5f;
		int age = *(int*) &p_node->m_unk0x4c;
		*(sFxTex*) &p_node->m_unk0x20 = tex;
		float size = 1.5f - (float) age * c_fxSixtieth;
		p_node->m_unk0x38 = size;
		p_node->m_unk0x3c = size;
	} else {
		sVec2 a(0.0f, 1.0f);
		sVec2 b(1.0f, 0.0f);
		tex.m_tex = m_unk0x1e4;
		tex.m_u0 = a.m_x;
		tex.m_v0 = a.m_y;
		tex.m_u1 = b.m_x;
		tex.m_v1 = b.m_y;
		*(sFxTex*) &p_node->m_unk0x20 = tex;
	}
}

// FUNCTION: LEGORACERS2 0x472c80
void cFxHosted::FUN_00472c80(int p_a)
{
	cFxHost* host = m_host;
	int id = host->m_unk0x60;
	unsigned int flags = host->m_flags;
	if (p_a == 1) {
		if ((flags & 8) != 0) {
			host->m_flags = flags & 0xfffffff7;
			host->m_flags = (flags & 0xfffffff7) | 0x2000000;
		}

		unsigned int* ptr = &m_host->m_flags;
		flags = *ptr;
		if ((flags & 4) != 0) {
			*ptr = flags & 0xfffffffb;
		}

		ptr = &m_host->m_flags;
		flags = *ptr;
		if ((flags & 2) != 0) {
			*ptr = flags & 0xfffffffd;
		}

		FUN_004b9850(id);
		host = m_host;
		host->m_unk0x180 = 0;
		host->m_unk0x184 = 0;
		return;
	}

	if ((flags & 8) != 8) {
		host->m_flags = flags | 8;
	}

	unsigned int* ptr = &m_host->m_flags;
	flags = *ptr;
	if ((flags & 4) != 4) {
		*ptr = flags | 4;
	}

	ptr = &m_host->m_flags;
	flags = *ptr;
	if ((flags & 2) != 2) {
		*ptr = flags | 2;
	}

	FUN_004b9830((cUnk0x4d7eb0*) id);
}

// FUNCTION: LEGORACERS2 0x472d60
void cFxHost::VTable0x30()
{
	if (FUN_004aa540() == 1) {
		cUnk0x48View* inst = (cUnk0x48View*) m_unk0x48;
		*(float*) &inst->m_unk0xc0 = *(float*) &m_unk0x184;
		cUnk0x48View* view = (cUnk0x48View*) m_unk0x48;
		float distance = view->m_unk0xb8;
		float radius = view->m_model->m_radius;
		view->m_unk0xbc = ((cUnk0x549dfcView*) g_unk0x549dfc)->VTable0x58(radius, distance);
		((cUnk0x48View*) m_unk0x48)->m_unk0xd4 = -1;
		if (*(float*) &m_unk0x184 == 0.0f) {
			VTable0x34(0);
		} else {
			int key = ((cUnk0x549dfcView*) g_unk0x549dfc)->FUN_004bdf00(m_part.VTable0x14());
			((cUnk0x549dfcView*) g_unk0x549dfc)->m_unk0x7c->VTable0x00(5, 0, (sModelMesh*) this, key);
		}
	}
}

// FUNCTION: LEGORACERS2 0x472e20
void cFxHost::VTable0x34(int p_a)
{
	cUnk0x48View* inst = (cUnk0x48View*) m_unk0x48;
	inst->m_model->FUN_004a7510((cUnk0x48*) inst);
}

// FUNCTION: LEGORACERS2 0x472e30
void cFxSprite::VTable0x00()
{
	sUnk0x4b33b0Desc desc;
	sFxTex tex;
	tex.m_tex = -1;
	tex.m_u0 = 0.0f;
	tex.m_v0 = 1.0f;
	tex.m_u1 = 1.0f;
	tex.m_v1 = 0.0f;
	desc.m_unk0x28 = 0xffff8000;
	desc.m_unk0x44 = 3;
	desc.m_unk0x4c = 3;
	*(sFxTex*) &desc.m_unk0x2c = tex;
	sVec2 lo(0.0f, 0.0f);
	sVec2 hi(1.0f, 1.0f);
	desc.m_unk0x00 = lo;
	desc.m_unk0x08 = hi;
	m_sprite = g_overlayManager.FUN_004b33b0((const sOverlaySpriteDesc*) &desc);
	m_sprite->FUN_004b2e20(0);
}

// FUNCTION: LEGORACERS2 0x472f70
void cFxSprite::VTable0x14()
{
	m_sprite->FUN_004b2e20(0);
}

// FUNCTION: LEGORACERS2 0x472f80
int cFxSprite::VTable0x04()
{
	if (m_alpha > 0.0f) {
		m_sprite->FUN_004b3050((unsigned char) FUN_inline_FxFloatToInt(m_alpha * 255.0f));
		m_sprite->FUN_004b2e20(1);
		m_alpha = m_alpha - m_fade;
		return 1;
	}

	m_sprite->FUN_004b2e20(0);
	return 0;
}

// FUNCTION: LEGORACERS2 0x472ff0
void cFxSprite::VTable0x08()
{
	sFxCamera* camera = (sFxCamera*) g_unk0x679ef0;
	if (camera->m_unk0x1cc != 0) {
		if (m_hasPos != 1) {
			return;
		}

		sVec3 delta = *camera->m_part.VTable0x14();
		delta -= m_pos;
		float length = delta.FUN_inline_LengthSq();
		if (length > 0.01f) {
			length = (float) sqrt(length);
		} else {
			length = 0.0f;
		}

		float alpha = (1.0f - length / m_range) * m_alpha;
		if (alpha > 0.0f) {
			m_sprite->FUN_004b3050((unsigned char) FUN_inline_FxFloatToInt(alpha * 255.0f));
			m_sprite->FUN_004b2e20(1);
			return;
		}
	}

	m_sprite->FUN_004b2e20(0);
}

// FUNCTION: LEGORACERS2 0x4730d0
void cFxSprite::VTable0x10()
{
	m_sprite->FUN_004b2e00();
}

// FUNCTION: LEGORACERS2 0x4730e0
void cFxSprite::FUN_004730e0(unsigned int p_color, float p_alpha, float p_fade, sVec3* p_pos, float p_range)
{
	m_sprite->FUN_004b3040(&p_color);
	m_range = p_range;
	m_alpha = p_alpha;
	m_fade = p_fade;
	if (p_pos != 0) {
		m_pos = *p_pos;
		m_hasPos = 1;
	} else {
		m_hasPos = 0;
	}
}

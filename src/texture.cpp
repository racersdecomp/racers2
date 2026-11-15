#include "texture.h"
#include "maths.h"
#include <string.h>

// Hand-written fistp of the frame time step (the caller gets an ebp frame).
inline int FUN_inline_StepToInt()
{
	int i;
	__asm fld g_unk0x579114
	__asm fistp i
	return i;
}

// FUNCTION: LEGORACERS2 0x4bffb0
int FUN_004bffb0(char* p_str)
{
	int sum = 0;
	char c = *p_str;
	while (c != 0) {
		sum += c;
		c = *++p_str;
	}
	return sum & 0xff;
}

// FUNCTION: LEGORACERS2 0x4bfce0
void cTextureItem::FUN_004bfce0(char* p_name, short p_a, unsigned char p_flag)
{
	unsigned char hash;
	m_unk0x90 = (short) (char) (p_flag & 1) | (m_unk0x90 & 0xfffe);
	strcpy(m_name, p_name);
	m_unk0x90 &= 0xfffd;
	m_unk0x8c = p_a;
	m_unk0x8e = 0;
	hash = FUN_004bffb0(m_name);
	m_unk0x06 = (hash << 6) | (m_unk0x06 & 0xc03f);
}

// FUNCTION: LEGORACERS2 0x4bffd0
int cTextureItem::FUN_004bffd0(char* p_name, unsigned int p_hash, int p_b)
{
	if ((m_unk0x06 & 1) != 0 && (m_unk0x90 & 1) != 0 && ((m_unk0x06 & 0x3fc0) >> 6) == p_hash) {
		if (strcmp(m_name, p_name) == 0 && m_unk0x8c == p_b) {
			return 1;
		}
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x4c0050
void cTextureItem::FUN_004c0050()
{
	((cRendererSlots*) g_unk0x549dfc)->VTable0x0e4(m_id);
}

// FUNCTION: LEGORACERS2 0x4c0070
int cTextureItem::FUN_004c0070(char* p_name)
{
	strcpy(m_name, p_name);
	m_id = g_renderer->FUN_004c0b70(g_unk0x553888, 0, 0, 0, 0);
	return 1;
}

// FUNCTION: LEGORACERS2 0x4c03c0
void cTextureSequence::FUN_004c03c0()
{
	int i;
	unsigned int time;
	if (0 < m_frameCount) {
		time = m_pos % m_length;
		m_pos += FUN_inline_StepToInt();
		i = 0;
		if (0 < m_frameCount) {
			short* end = m_times;
			do {
				if (!((short) time < *end)) {
					i++;
					end++;
				} else {
					((cRendererSlots*) g_unk0x549dfc)->VTable0x11c(m_id, m_frames[i]);
					return;
				}
			} while (i < m_frameCount);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4c0450
void cTextureSequence::FUN_004c0450()
{
	int i;
	short* frame;
	g_renderer->FUN_004c0ee0(m_id, 0);
	i = 0;
	if (0 < m_frameCount) {
		frame = m_frames;
		do {
			g_renderer->FUN_004c0ee0(*frame, 1);
			i++;
			frame++;
		} while (i < m_frameCount);
	}
}

// FUNCTION: LEGORACERS2 0x4c04a0
void cTextureSequence::FUN_004c04a0(unsigned int p_pos)
{
	((cRendererSlots*) g_unk0x549dfc)->VTable0x11c(m_id, m_frames[(m_frameCount * (int) (p_pos & 0xffff)) >> 16]);
}

// FUNCTION: LEGORACERS2 0x4c04e0
void sUnk0x4c06d0::FUN_004c04e0(char* p_name)
{
	strcpy(&m_unk0x4c, p_name);
}

// FUNCTION: LEGORACERS2 0x4c0670
int sUnk0x4c06d0::FUN_004c0670(tMaterialCallback p_callback)
{
	if (m_unk0x4c == 0) {
		return 0;
	}
	if (m_unk0x54 != 0) {
		return 0;
	}
	m_unk0x54 = p_callback;
	return 1;
}

// FUNCTION: LEGORACERS2 0x4c06a0
int sUnk0x4c06d0::FUN_004c06a0(tMaterialCallback p_callback)
{
	if (m_unk0x4c == 0) {
		return 0;
	}
	if (m_unk0x54 != p_callback) {
		return 0;
	}
	m_unk0x54 = 0;
	return 1;
}

// FUNCTION: LEGORACERS2 0x4c06d0
sUnk0x4c06d0* cUnk0x549dfcView::FUN_004c06d0(int p_id)
{
	return m_unk0x88 + p_id;
}

// FUNCTION: LEGORACERS2 0x4c0910
void cUnk0x549dfc::FUN_004c0910()
{
	cUnk0x549dfcView* view = (cUnk0x549dfcView*) this;
	int i = 0;
	if (0 < view->m_unk0x9c) {
		do {
			view->m_unk0x98[i]->m_object->VTable0x08();
			i++;
		} while (i < view->m_unk0x9c);
	}
	i = 0;
	if (0 < view->m_unk0xa4) {
		do {
			sUnk0x4c06d0* material = view->m_unk0xa0[i];
			if (material->m_unk0x54 != 0) {
				material->m_unk0x54(material, 3);
			}
			i++;
		} while (i < view->m_unk0xa4);
	}
	i = 0;
	if (0 < view->m_unk0xa4) {
		do {
			sUnk0x4c06d0* material = view->m_unk0xa0[i];
			if (material->m_unk0x54 != 0) {
				material->m_unk0x54(material, 1);
			}
			i++;
		} while (i < view->m_unk0xa4);
	}
}

// FUNCTION: LEGORACERS2 0x4c06f0
sUnk0x4c06d0* cUnk0x549dfcView::FUN_004c06f0(char* p_name)
{
	int i = 0;
	char* name = &m_unk0x88->m_unk0x4c;
	for (; i < 0x7d; i++, name += 0x5c) {
		if (name[0xc] != 0) {
			if (strcmp(name, p_name) == 0) {
				goto found;
			}
		}
	}
	return 0;
found:
	return (sUnk0x4c06d0*) ((int) m_unk0x88 + i * 0x5c);
}

// FUNCTION: LEGORACERS2 0x4c0a60
int cUnk0x549dfcView::FUN_004c0a60(cTextureObject* p_object, short p_flags)
{
	sModelTextureEntry* entry;
	if (p_object == 0) {
		return -1;
	}
	entry = FUN_004c0b30(p_object);
	if (entry == 0) {
		entry = &m_unk0x8c[m_unk0x90];
		m_unk0x90++;
		entry->m_object = p_object;
		entry->m_refs = 0;
		entry->m_flags = p_flags;
		if (p_object->VTable0x10() != 0) {
			m_unk0x98[m_unk0x9c] = entry;
			m_unk0x9c++;
		}
	}
	entry->m_refs++;
	return p_object->m_id;
}

// FUNCTION: LEGORACERS2 0x4c0ae0
sModelTextureEntry* cUnk0x549dfcView::FUN_004c0ae0(int p_id, unsigned int p_flags)
{
	int i = 0;
	int count = m_unk0x90;
	if (0 < count) {
		sModelTextureEntry* entry = m_unk0x8c;
		for (; i < count; i++, entry++) {
			if (!(entry->m_object->m_id != p_id || entry->m_flags != p_flags)) {
				goto found;
			}
		}
	}
	return 0;
found:
	return &m_unk0x8c[i];
}

// FUNCTION: LEGORACERS2 0x4c0b30
sModelTextureEntry* cUnk0x549dfcView::FUN_004c0b30(cTextureObject* p_object)
{
	int i = 0;
	int count = m_unk0x90;
	if (0 < count) {
		sModelTextureEntry* entry = m_unk0x8c;
		for (; i < count; i++, entry++) {
			if (!(entry->m_object != p_object || entry->m_flags == 0)) {
				goto found;
			}
		}
	}
	return 0;
found:
	return &m_unk0x8c[i];
}

// FUNCTION: LEGORACERS2 0x4c0ec0
void cUnk0x549dfcView::FUN_004c0ec0(int p_id)
{
	if (p_id != -1) {
		sModelTextureEntry* entry = FUN_004c0ae0(p_id, 1);
		if (entry != 0) {
			entry->m_refs++;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4c1050
void cUnk0x549dfcView::FUN_004c1050(int p_id)
{
	sUnk0x4c06d0* material;
	int count;
	int i;
	sUnk0x4c06d0** list;
	sUnk0x4c06d0** entry;
	if (p_id != -1 && (material = (sUnk0x4c06d0*) ((int) m_unk0x88 + p_id * 0x5c), *(char*) ((int) m_unk0x88 + 0x58 + p_id * 0x5c) != 0) && (material->m_unk0x5a = material->m_unk0x5a - 1, material->m_unk0x5a == 0)) {
		if (material->m_unk0x4c != 0) {
			count = m_unk0xa4;
			i = 0;
			if (0 < count) {
				list = m_unk0xa0;
				entry = list;
				while (*entry != material) {
					i++;
					entry++;
					if (count <= i) {
						material->m_unk0x58 = 0;
						return;
					}
				}
				m_unk0xa4 = count - 1;
				list[i] = list[count - 1];
			}
		}
		material->m_unk0x58 = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4c10d0
void cUnk0x549dfcView::FUN_004c10d0(char* p_name, tMaterialCallback p_callback)
{
	sUnk0x4c06d0* material;
	m_unk0xa8[m_unk0xac].m_callback = p_callback;
	strcpy(m_unk0xa8[m_unk0xac].m_name, p_name);
	m_unk0xac++;
	material = FUN_004c06f0(p_name);
	if (material != 0) {
		material->FUN_004c0670(p_callback);
	}
}

// FUNCTION: LEGORACERS2 0x4c1150
void cUnk0x549dfcView::FUN_004c1150(tMaterialCallback p_callback)
{
	int i = 0;
	int count;
	sUnk0x4c06d0* material;
	sMaterialHook* last;
	sMaterialHook* hook;
	if (0 < m_unk0xac) {
		sMaterialHook* entry = m_unk0xa8;
		while (entry->m_callback != p_callback) {
			i++;
			entry++;
			if (m_unk0xac <= i) {
				return;
			}
		}
		material = FUN_004c06f0(m_unk0xa8[i].m_name);
		if (material != 0) {
			material->FUN_004c06a0(p_callback);
		}
		count = m_unk0xac - 1;
		m_unk0xac = count;
		if (i < count) {
			last = &m_unk0xa8[count];
			hook = &m_unk0xa8[i];
			*hook = *last;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4c14f0
void cUnk0x549dfcView::FUN_004c14f0(int p_flag)
{
	int i;
	m_unk0xb0 = p_flag;
	if (p_flag == 0 && (i = 0, 0 < m_unk0x90)) {
		do {
			cTextureObject* object = m_unk0x8c[i].m_object;
			if ((object->m_flags & 2) == 2) {
				object->VTable0x04();
			}
			i++;
		} while (i < m_unk0x90);
	}
}

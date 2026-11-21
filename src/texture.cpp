#include "texture.h"
#include "maths.h"

#include "file.h"
#include "memmanager.h"

#include <stdlib.h>
#include <string.h>

// The mip file extension: a const array of this unit (.rdata, after its maths constants), read by all
// four users below. The pooled ".MIP" literal belongs to image.cpp (D14).
// GLOBAL: LEGORACERS2 0x5363c0
extern const char g_unk0x5363c0[] = ".MIP";

// Hand-written fistp of the frame time step (the caller gets an ebp frame).
inline int FUN_inline_StepToInt()
{
	int i;
	__asm fld g_unk0x579114
	__asm fistp i
	return i;
}

// Hand-written fistp of a float (the caller gets an ebp frame).
inline int FUN_inline_Round(float p_value)
{
	int i;
	__asm fld p_value
	__asm fistp i
	return i;
}

// Sky box face suffixes: the file names (0x4bfd70) and the name endings (0x4c1540).
// GLOBAL: LEGORACERS2 0x54a50c
char* g_unk0x54a50c[6] = {"_RT.TGA", "_LF.TGA", "_DN.TGA", "_UP.TGA", "_BK.TGA", "_FR.TGA"};

// GLOBAL: LEGORACERS2 0x54a524
char* g_unk0x54a524[6] = {"_RT.", "_LF.", "_DN.", "_UP.", "_BK.", "_FR."};

// FUNCTION: LEGORACERS2 0x4bf920
int cTextureItem::FUN_004bf920(char* p_name, sTgaImage* p_image)
{
	char name[0x88];
	int len = strlen(p_name);
	FUN_inline_Memcpy(name, p_name, len + 1);
	char* suffix = name + len - 4;
	strcpy(suffix, "_NM");
	strcat(suffix, g_unk0x5363c0);
	if (p_image->FUN_004f54a0(name, 0) == 0) {
		if (p_image->FUN_004f54a0(p_name, 0) == 0) {
			return 0;
		}
		strcpy(suffix, "_NM.TGA");
		g_renderer->VTable0xdc(name, p_image);
		p_image->FUN_004f59c0();
		return FUN_004bfa60(name, p_image);
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x4bfa60
int cTextureItem::FUN_004bfa60(char* p_name, sTgaImage* p_image)
{
	char name[0x84];
	int len = strlen(p_name);
	FUN_inline_Memcpy(name, p_name, len + 1);
	strcpy(name + len - 4, g_unk0x5363c0);
	if (p_image->FUN_004f54a0(name, 0) == 0) {
		if (p_image->FUN_004f54a0(p_name, 0) == 0) {
			return 0;
		}
		g_renderer->VTable0xd8(p_name, g_unk0x5363c0, p_image);
		p_image->FUN_004f59c0();
		if (p_image->FUN_004f54a0(name, 0) == 0) {
			return 0;
		}
	}
	return 1;
}

// p_index and p_flags are not used.
// FUNCTION: LEGORACERS2 0x4bfb50
cTextureObject* cUnk0x549dfcView::FUN_004bfb50(char* p_name, int p_type, int p_index, int p_mode, int p_flags, int p_load)
{
	int i;
	cTextureItem* item;
	int hash = FUN_004bffb0(p_name);
	sTgaImage image;
	if (*p_name == 0) {
		p_mode = 0;
	}
	else if (p_mode == 1) {
		if (m_unk0xb4[hash] != 0 && ((cTextureItem*) m_unk0xb4[hash])->FUN_004bffd0(p_name, hash, p_type) != 0) {
			return m_unk0xb4[hash];
		}
		for (i = 0; i < 800; i++) {
			if (((cTextureItem*) VTable0x114(i))->FUN_004bffd0(p_name, hash, p_type) != 0) {
				return VTable0x114(i);
			}
		}
	}
	for (i = 0; i < 800; i++) {
		if ((VTable0x114(i)->m_flags & 1) == 0) {
			item = (cTextureItem*) VTable0x114(i);
			item->m_unk0x06 |= 3;
			item->FUN_004bfce0(p_name, p_type, p_mode);
			item->m_id = i;
			if (p_load == 0 || item->VTable0x04() != 0) {
				m_unk0xb4[hash] = item;
				return item;
			}
			item->m_unk0x06 &= 0xfffe;
			break;
		}
	}
	return 0;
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

// FUNCTION: LEGORACERS2 0x4bfd70
int cTextureItem::FUN_004bfd70()
{
	m_unk0x06 &= 0xfffd;
	if (m_name[0] != 0) {
		int len = strlen(m_name);
		sTgaImage image;
		if (m_unk0x8c == 9) {
			int i;
			for (i = len; i >= 0 && m_name[i] != '\\'; i--) {
			}
			m_unk0x90 = ((short) (char) ((strcmp(m_name + i + 1, "DEFAULT SKY BOX.TGA") == 0) & 1) << 1) | (m_unk0x90 & 0xfffd);
		}
		if (m_unk0x8c == 9 && g_renderer->VTable0xe8() == 1) {
			char name[0x84];
			FUN_inline_Memcpy(name, m_name, len + 1);
			int face;
			for (face = 0; face < 6; face++) {
				strcpy(name + len - 4, g_unk0x54a50c[face]);
				if (FUN_004bfa60(name, &image) != 1) {
					return 0;
				}
				g_renderer->VTable0xec(m_id, &image, name, face);
				image.FUN_004f59c0();
			}
		}
		else {
			int result;
			if (m_unk0x8c == 3) {
				result = FUN_004bf920(m_name, &image);
			}
			else {
				result = FUN_004bfa60(m_name, &image);
			}
			if (result != 1) {
				return 0;
			}
			g_renderer->VTable0xe0(m_id, &image, m_unk0x8c, m_name);
			image.FUN_004f59c0();
		}
	}
	return 1;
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
	g_renderer->VTable0xe4(m_id);
}

// FUNCTION: LEGORACERS2 0x4c0070
int cTextureSequence::FUN_004c0070(char* p_name)
{
	strcpy(m_name, p_name);
	m_id = g_renderer->FUN_004c0b70(g_unk0x553888, 0, 0, 0, 0);
	return 1;
}

// FUNCTION: LEGORACERS2 0x4c00c0
int cTextureSequence::FUN_004c00c0()
{
	char path[0x80];
	char digits[0xc];
	char* lineEnd;
	char* end;
	char* name;
	char* ext;
	char* p;
	char* buf;
	char* line;
	float scale;
	int i;

	cFile file(m_name, 0, 0);
	cMemManager* memory = cMemManager::GetInstance();
	buf = (char*) memory->FUN_004a40d0(file.FUN_004a22c0(), "Temporary IFL file");
	end = buf + file.FUN_004a22c0();
	p = buf;
	m_unk0x06 &= 0xfffd;
	name = path;
	m_pos = 0;
	m_frameCount = 0;
	file.FUN_004a2290(buf, file.FUN_004a22c0(), 1);
	file.FUN_004a22b0();
	strcpy(path, m_name);
	for (i = strlen(m_name) - 1; i > 0; i--) {
		if (path[i] == '\\') {
			name = path + i + 1;
			break;
		}
	}

	if (buf < end) {
		do {
			line = p;
			while (*p >= ' ' && p < end) {
				p++;
			}
			lineEnd = p;
			if (p > line && *line != ';') {
				*p = 0;
				_strupr(line);
				ext = strstr(line, ".TGA");
				if (ext != 0) {
					ext[4] = 0;
					strcpy(name, line);
					m_frames[m_frameCount] = g_renderer->FUN_004c0b70(path, 0, -1, 1, 1);
					char* d = digits;
					for (p = ext + 5; p < lineEnd; p++) {
						if (*p >= '0' && *p <= '9') {
							*d++ = *p;
						}
						if (d >= digits + 9) {
							break;
						}
					}
					*d = 0;
					m_times[m_frameCount] = strlen(digits) != 0 ? atoi(digits) : 1;
					m_frameCount++;
				}
			}
			while (*p < ' ') {
				if (p >= end) {
					goto done;
				}
				p++;
			}
		} while (p < end);
	}
done:
	cMemManager::GetInstance()->Free(buf);
	if (m_frameCount > 0) {
		scale = (float) (int) g_unk0x579140 * (1.0f / 30.0f);
		scale *= g_unk0x579114;
		g_renderer->VTable0x11c(m_id, m_frames[0]);
		for (i = 1; i < m_frameCount; i++) {
			m_times[i] += m_times[i - 1];
		}
		for (i = 0; i < m_frameCount; i++) {
			m_times[i] = FUN_inline_Round((float) m_times[i] * scale);
		}
		m_length = m_times[m_frameCount - 1];
		return 1;
	}

	return 0;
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
					g_renderer->VTable0x11c(m_id, m_frames[i]);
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
	g_renderer->VTable0x11c(m_id, m_frames[(m_frameCount * (int) (p_pos & 0xffff)) >> 16]);
}

// FUNCTION: LEGORACERS2 0x4c04e0
void sMaterialInfo::FUN_004c04e0(char* p_name)
{
	strcpy(&m_unk0x4c, p_name);
}

// FUNCTION: LEGORACERS2 0x4c0510
void sUnk0x4c06d0::FUN_004c0510(sMaterialInfo* p_desc, unsigned char p_shared)
{
	m_unk0x58 = 1;
	m_unk0x5a = 0;
	m_diffuse = p_desc->m_diffuse;
	m_ambient = p_desc->m_ambient;
	m_specular = p_desc->m_specular;
	m_emissive = p_desc->m_emissive;
	m_power = p_desc->m_power;
	m_unk0x44 = p_desc->m_unk0x44;
	m_unk0x48 = p_desc->m_unk0x48;
	strcpy(&m_unk0x4c, &p_desc->m_unk0x4c);
	m_unk0x54 = 0;
	m_unk0x59 = p_shared;
}

// Address of the first dword of the D3DMATERIAL8 part that differs from p_desc, or 0 (file-local:
// model.h's member copy has a different shape and changing it flips G10 ties in other units).
static inline int* FUN_inline_MaterialDifference(sUnk0x4c06d0* p_material, sMaterialInfo* p_desc)
{
	int* a = (int*) p_material;
	int* b = (int*) p_desc;
	int* end = (int*) &p_material->m_unk0x4c;
	while (a != end) {
		if (*a != *b) {
			return a;
		}
		a++;
		b++;
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x4c05e0
int sUnk0x4c06d0::FUN_004c05e0(sMaterialInfo* p_desc)
{
	if (m_unk0x58 == 0 || m_unk0x59 == 0) {
		return 0;
	}
	if (FUN_inline_MaterialDifference(this, p_desc) != 0) {
		return 0;
	}
	return strcmp(&m_unk0x4c, &p_desc->m_unk0x4c) == 0;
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

// Returns the id of the new (or, with p_shared == 1, an identical shared) material; 0 when all
// 0x7d slots are in use.
static inline sUnk0x4c06d0* FUN_inline_MatAddRef(sUnk0x4c06d0* p_material)
{
	p_material->m_unk0x5a++;
	return p_material;
}

// FUNCTION: LEGORACERS2 0x4c0770
int cUnk0x549dfcView::FUN_004c0770(sMaterialInfo* p_desc, int p_shared)
{
	int i;
	int j;
	if (p_shared == 1) {
		for (i = 0; i < 0x7d; i++) {
			if (m_unk0x88[i].FUN_004c05e0(p_desc) != 0) {
				FUN_inline_MatAddRef(&m_unk0x88[i]);
				return i;
			}
		}
	}
	for (i = 0; i < 0x7d; i++) {
		if (m_unk0x88[i].m_unk0x58 == 0) {
			m_unk0x88[i].FUN_004c0510(p_desc, p_shared);
			FUN_inline_MatAddRef(&m_unk0x88[i]);
			if (p_desc->m_unk0x4c != 0) {
				m_unk0xa0[m_unk0xa4] = &m_unk0x88[i];
				m_unk0xa4++;
				for (j = 0; j < m_unk0xac; j++) {
					if (strcmp(m_unk0xa8[j].m_name, &m_unk0x88[i].m_unk0x4c) == 0) {
						m_unk0x88[i].FUN_004c0670(m_unk0xa8[j].m_callback);
						sUnk0x4c06d0* material = &m_unk0x88[i];
						if (material->m_unk0x54 != 0) {
							material->m_unk0x54(material, 2);
						}
						break;
					}
				}
			}
			return i;
		}
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x4c09a0
cTextureObject* cUnk0x549dfcView::FUN_004c09a0(char* p_name, int p_load)
{
	cTextureSequence* list = (cTextureSequence*) m_unk0x94;
	int i;
	for (i = 0; i < 0x20; i++) {
		if ((list[i].m_flags & 1) != 0 && strcmp(p_name, list[i].m_name) == 0) {
			return &list[i];
		}
	}
	for (i = 0; i < 0x20; i++) {
		if ((list[i].m_flags & 1) == 0) {
			cTextureSequence* sequence = &list[i];
			sequence->m_unk0x06 |= 3; // 16-bit OR (VC6 narrows it to `or byte ptr`)
			sequence->VTable0x00(p_name);
			if (p_load != 0) {
				sequence->VTable0x04();
			}
			return sequence;
		}
	}
	return 0;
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

// Load (or share) a texture and return its id, -1 on failure. p_a: type (passed to VTable0x6c,
// stored in the slot), p_b: slot used directly when VTable0x6c(p_a) == 1, p_c: 1 = share an already
// loaded texture of the same name and type, p_d: flags of the texture list entry. .IFL names give
// an animated sequence, .AVI names VTable0x118. With high-res textures on (VTable0x178), a
// "HighRes\<name>.MIP" next to the file is used when it exists.
// FUNCTION: LEGORACERS2 0x4c0b70
int cUnk0x549dfcView::FUN_004c0b70(const char* p_name, int p_a, int p_b, int p_c, int p_d)
{
	char name[0x8c];
	int len = strlen(p_name);
	int load = m_unk0xb0 != 1;
	FUN_inline_Memcpy(name, p_name, len + 1);
	_strupr(name);
	char* ext = name + len - 4;
	if (ext < name) {
		ext = name;
	}
	if (*ext == 0 || strcmp(ext, ".TGA") == 0) {
		if (VTable0x6c(p_a) == 1) {
			if (p_b != -1) {
				cTextureItem* item = (cTextureItem*) VTable0x114(p_b);
				item->m_unk0x8e = p_a;
				return FUN_004c0a60(item, p_d);
			}
			return -1;
		}

		if (VTable0x178() == 1) {
			int i = strlen(name);
			while (i >= 0 && name[i] != '\\') {
				i--;
			}
			i++;
			strcpy(name + i, "HighRes\\");
			strcpy(name + i + 8, p_name + i);
			i = strlen(name);
			strcpy(name + i - 4, g_unk0x5363c0);
			if (cFile::FUN_004a2300(name) == 0) {
				FUN_inline_Memcpy(name, p_name, len + 1);
			}
			else {
				strcpy(name + i - 4, ".tga");
			}
			_strupr(name);
		}
		return FUN_004c0a60(FUN_004bfb50(name, p_a, p_b, p_c, p_d, load), p_d);
	}
	if (strcmp(ext, ".IFL") == 0) {
		return FUN_004c0a60(FUN_004c09a0(name, load), p_d);
	}
	if (strcmp(ext, ".AVI") == 0) {
		return FUN_004c0a60(VTable0x118(name, load), p_d);
	}
	return -1;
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

// Release one reference of a texture list entry; the last one releases the texture slot.
// FUNCTION: LEGORACERS2 0x4c0ee0
void cUnk0x549dfcView::FUN_004c0ee0(int p_id, int p_flag)
{
	sModelTextureEntry* entry;
	if (p_id != -1 && (entry = FUN_004c0ae0(p_id, p_flag)) != 0 && --entry->m_refs == 0) {
		cTextureObject* object = entry->m_object;
		int i;
		if ((object->m_flags & 1) != 0) {
			if (object->VTable0x10() != 0) {
				for (i = 0; i < m_unk0x9c; i++) {
					if (m_unk0x98[i] == entry) {
						m_unk0x9c--;
						m_unk0x98[i] = m_unk0x98[m_unk0x9c];
						break;
					}
				}
			}
			if (m_unk0x4dc == 1) {
				for (i = 0; i < 6; i++) {
					if (m_unk0x4e0[i] == object->m_id) {
						m_unk0x4dc = 0;
						break;
					}
				}
			}
			cTextureObject** slot = &m_unk0xb4[(object->m_unk0x06 >> 6) & 0xff];
			if (*slot == object) {
				*slot = 0;
			}
			object->VTable0x0c();
			entry = FUN_004c0ae0(p_id, p_flag);
			entry->m_object->m_unk0x06 &= 0xfffe;
		}
		sModelTextureEntry* last = &m_unk0x8c[m_unk0x90 - 1];
		if (entry < last) {
			*entry = *last;
			if (last->m_object->VTable0x10() != 0) {
				for (i = 0; i < m_unk0x9c; i++) {
					if (m_unk0x98[i] == last) {
						m_unk0x98[i] = entry;
						break;
					}
				}
			}
		}
		m_unk0x90--;
	}
}

// FUNCTION: LEGORACERS2 0x4c1050
void cUnk0x549dfcView::FUN_004c1050(int p_id)
{
	if (p_id != -1) {
		sUnk0x4c06d0* material = &m_unk0x88[p_id];
		if (material->m_unk0x58 != 0 && --material->m_unk0x5a == 0) {
			if (material->m_unk0x4c != 0) {
				for (int i = 0; i < m_unk0xa4; i++) {
					if (m_unk0xa0[i] == material) {
						m_unk0xa4--;
						m_unk0xa0[i] = m_unk0xa0[m_unk0xa4];
						break;
					}
				}
			}
			material->m_unk0x58 = 0;
		}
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
	for (int i = 0; i < m_unk0xac; i++) {
		if (m_unk0xa8[i].m_callback == p_callback) {
			sUnk0x4c06d0* material = FUN_004c06f0(m_unk0xa8[i].m_name);
			if (material != 0) {
				material->FUN_004c06a0(p_callback);
			}
			m_unk0xac--;
			if (i < m_unk0xac) {
				m_unk0xa8[i] = m_unk0xa8[m_unk0xac];
			}
			return;
		}
	}
}

// Whether all four components of a material colour are zero.
static inline int IsBlack(const sMaterialColourValue& p_c)
{
	return p_c.m_r == 0.0f && p_c.m_g == 0.0f && p_c.m_b == 0.0f && p_c.m_a == 0.0f;
}

// Fill the description from compact parameters: colour bytes (top four bits used), diffuse * 3,
// specular * 0.75, emissive = ambient * scale (or the scale itself without an ambient colour),
// power * 192.
// FUNCTION: LEGORACERS2 0x4c11e0
void sMaterialInfo::FUN_004c11e0(sMaterialParams p_params)
{
	p_params.m_diffuse.m_r &= 0xf0;
	p_params.m_diffuse.m_g &= 0xf0;
	p_params.m_diffuse.m_b &= 0xf0;
	p_params.m_ambient.m_r &= 0xf0;
	p_params.m_ambient.m_g &= 0xf0;
	p_params.m_ambient.m_b &= 0xf0;
	p_params.m_ambient.m_a &= 0xf0;
	p_params.m_specular.m_r &= 0xf0;
	p_params.m_specular.m_g &= 0xf0;
	p_params.m_specular.m_b &= 0xf0;
	p_params.m_specular.m_a &= 0xf0;
	m_diffuse.m_r = (float) p_params.m_diffuse.m_r * (1.0f / 255.0f);
	m_diffuse.m_g = (float) p_params.m_diffuse.m_g * (1.0f / 255.0f);
	m_diffuse.m_b = (float) p_params.m_diffuse.m_b * (1.0f / 255.0f);
	m_ambient.m_r = (float) p_params.m_ambient.m_r * (1.0f / 255.0f);
	m_ambient.m_g = (float) p_params.m_ambient.m_g * (1.0f / 255.0f);
	m_ambient.m_b = (float) p_params.m_ambient.m_b * (1.0f / 255.0f);
	m_ambient.m_a = (float) p_params.m_ambient.m_a * (1.0f / 255.0f);
	m_specular.m_r = (float) p_params.m_specular.m_r * (1.0f / 255.0f);
	m_specular.m_g = (float) p_params.m_specular.m_g * (1.0f / 255.0f);
	m_specular.m_b = (float) p_params.m_specular.m_b * (1.0f / 255.0f);
	m_specular.m_a = (float) p_params.m_specular.m_a * (1.0f / 255.0f);
	m_power = p_params.m_power;
	m_unk0x44 = p_params.m_opacity;
	m_unk0x48 = p_params.m_blend;
	// match-only: integer stores keep the earlier (dead) float stores of these fields (inventory row)
	*(int*) &m_specular.m_a = 0;
	*(int*) &m_ambient.m_a = 0;
	*(int*) &m_diffuse.m_a = 0;
	if (IsBlack(m_ambient)) {
		m_emissive.m_r = p_params.m_emissive;
		m_emissive.m_g = p_params.m_emissive;
		m_emissive.m_b = p_params.m_emissive;
		m_emissive.m_a = p_params.m_emissive;
	}
	else {
		sMaterialColourValue* e = &m_emissive;
		*e = m_ambient;
		m_emissive.m_r = p_params.m_emissive * m_emissive.m_r;
		m_emissive.m_g = p_params.m_emissive * m_emissive.m_g;
		m_emissive.m_b = p_params.m_emissive * m_emissive.m_b;
		m_emissive.m_a = p_params.m_emissive * m_emissive.m_a;
	}
	m_diffuse.m_r *= 3.0f;
	m_diffuse.m_a = 0.0f;
	m_specular.m_a = 0.0f;
	m_diffuse.m_g *= 3.0f;
	m_diffuse.m_b *= 3.0f;
	m_specular.m_r *= 0.75f;
	m_specular.m_g *= 0.75f;
	m_specular.m_b *= 0.75f;
	m_power = p_params.m_power * 192.0f;
	if (IsBlack(m_specular)) {
		m_power = 0.0f;
	}
	if (p_params.m_opacity == 0.0f && p_params.m_blend == 1) {
		m_unk0x48 = 0;
	}
	m_unk0x4c = 0;
	m_unk0x54 = 0;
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

// Look up the six sky box faces ("..._RT.", "_LF.", ...) among the textures of p_resources; all six
// found: m_unk0x4dc = 1 and m_unk0x4f8 = p_value.
// FUNCTION: LEGORACERS2 0x4c1540
void cUnk0x549dfcView::FUN_004c1540(sModelResources* p_resources, int p_value)
{
	for (int k = 0; k < 6; k++) {
		int i;
		for (i = 0; i < p_resources->m_count0; i++) {
			cTextureObject* texture = VTable0x114(p_resources->FUN_004a97e0(i));
			if (texture != 0) {
				char* end = texture->m_name;
				int len = strlen(end);
				end += len;
				if (len > 7) {
					int j;
					for (j = 0; j < 4; j++) {
						if (end[j - 7] != g_unk0x54a524[k][j]) {
							break;
						}
					}
					if (j == 4) {
						m_unk0x4e0[k] = p_resources->FUN_004a97e0(i);
						break;
					}
				}
			}
		}
		if (i == p_resources->m_count0) {
			m_unk0x4dc = 0;
			return;
		}
	}
	m_unk0x4dc = 1;
	m_unk0x4f8 = p_value;
}

// Copies the material into a D3DMATERIAL8 (diffuse, ambient, specular, emissive, power). The diffuse and
// ambient colours are swapped and every alpha is 1 - opacity.
// FUNCTION: LEGORACERS2 0x4fb7f0
void sUnk0x4c06d0::FUN_004fb7f0(void* p_out)
{
	float* out = (float*) p_out;
	float* in = (float*) this;
	float alpha = 1.0f - in[0x11];
	out[4] = in[0];
	out[5] = in[1];
	out[6] = in[2];
	out[7] = alpha;
	out[0] = in[4];
	out[1] = in[5];
	out[2] = in[6];
	out[3] = alpha;
	out[12] = in[12];
	out[13] = in[13];
	out[14] = in[14];
	out[15] = alpha;
	out[8] = in[8];
	out[9] = in[9];
	out[10] = in[10];
	out[11] = alpha;
	out[0x10] = in[0x10];
}

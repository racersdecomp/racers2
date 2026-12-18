#include "speedconv.h"
#include "texture.h"
#include "maths.h"

#include "file.h"
#include "app.h"
#include "atomphysics.h"
#include "memmanager.h"
#include "display.h"
#include "image.h"
#include "name.h"

#include <stdlib.h>
#include <string.h>

// The mip file extension: a const array of this unit (.rdata, after its maths constants), read by all
// four users below. The pooled ".MIP" literal belongs to image.cpp (D14).
// GLOBAL: LEGORACERS2 0x5363c0
extern const char MIPExtention[] = ".MIP";

// FUNCTION: LEGORACERS2 0x4bf920
int cTexture::LoadNormalMapMIPFile(char* p_name, cTGABitmap* p_image)
{
	char name[0x88];
	int len = strlen(p_name);
	fmemcpy(name, p_name, len + 1);
	char* suffix = name + len - 4;
	strcpy(suffix, "_NM");
	strcat(suffix, MIPExtention);
	if (p_image->LoadFile(name, 0) == 0) {
		if (p_image->LoadFile(p_name, 0) == 0) {
			return 0;
		}
		strcpy(suffix, "_NM.TGA");
		gpRenderer->CreateNormalMap(name, p_image);
		p_image->ReleaseBitmap();
		return LoadMIPFile(name, *p_image);
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x4bfa60
int cTexture::LoadMIPFile(const char* p_name, cTGABitmap& p_image)
{
	char name[0x84];
	int len = strlen(p_name);
	fmemcpy(name, p_name, len + 1);
	strcpy(name + len - 4, MIPExtention);
	if (p_image.LoadFile(name, 0) == 0) {
		if (p_image.LoadFile(p_name, 0) == 0) {
			return 0;
		}
		gpRenderer->CreateMipMaps(p_name, MIPExtention, &p_image);
		p_image.ReleaseBitmap();
		if (p_image.LoadFile(name, 0) == 0) {
			return 0;
		}
	}
	return 1;
}

// p_index and p_flags are not used.
// FUNCTION: LEGORACERS2 0x4bfb50
cTextureObject* cRenderer::CreateTGATexture(const char* p_name, eMapType p_type, int p_index, int p_mode, int p_flags, int p_load)
{
	int i;
	cTexture* item;
	int hash = ComputeHash(p_name);
	cTGABitmap image;
	if (*p_name == 0) {
		p_mode = 0;
	}
	else if (p_mode == 1) {
		if (m_pHashTable[hash] != 0 && ((cTexture*) m_pHashTable[hash])->IsTextureTheSame(p_name, hash, p_type) != 0) {
			return m_pHashTable[hash];
		}
		for (i = 0; i < 800; i++) {
			if (GetTexture(i)->IsTextureTheSame(p_name, hash, p_type) != 0) {
				return GetTexture(i);
			}
		}
	}
	for (i = 0; i < 800; i++) {
		// The flag test goes through its own local and the slot is fetched again for the item.
		cTexture* slot = GetTexture(i);
		if ((slot->m_flags & 1) == 0) {
			item = GetTexture(i);
			item->m_statusWord |= 3;
			item->Initialise(p_name, p_type, p_mode);
			item->m_id = i;
			if (p_load == 0 || item->Load() != 0) {
				m_pHashTable[hash] = item;
				return item;
			}
			item->m_statusWord &= 0xfffe;
			break;
		}
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x4bfce0
void cTexture::Initialise(const char* p_name, eMapType p_type, int p_flag)
{
	unsigned char hash;
	m_shared = (short) (char) (p_flag & 1) | (m_shared & 0xfffe);
	strcpy(m_name, p_name);
	m_shared &= 0xfffd;
	m_mapType = p_type;
	m_alphaMapType = 0;
	hash = ComputeHash(m_name);
	m_statusWord = (hash << 6) | (m_statusWord & 0xc03f);
}

// FUNCTION: LEGORACERS2 0x4bfd70
int cTexture::Load()
{
	// 0x54a50c (PS2 pSuffixes$, Textures.cpp): the sky box face file name endings
	static char* pSuffixes[6] = {"_RT.TGA", "_LF.TGA", "_DN.TGA", "_UP.TGA", "_BK.TGA", "_FR.TGA"};

	m_statusWord &= 0xfffd;
	if (m_name[0] != 0) {
		int len = strlen(m_name);
		cTGABitmap image;
		if (m_mapType == tMapTypeReflect) {
			int i;
			for (i = len; i >= 0 && m_name[i] != '\\'; i--) {
			}
			m_shared = ((short) (char) ((strcmp(m_name + i + 1, "DEFAULT SKY BOX.TGA") == 0) & 1) << 1) | (m_shared & 0xfffd);
		}
		if (m_mapType == tMapTypeReflect && gpRenderer->AreCubeTexturesAvailable() == 1) {
			char name[0x84];
			fmemcpy(name, m_name, len + 1);
			int face;
			for (face = 0; face < 6; face++) {
				strcpy(name + len - 4, pSuffixes[face]);
				if (LoadMIPFile(name, image) != 1) {
					return 0;
				}
				gpRenderer->UploadCubeTexture(m_id, image, name, face);
				image.ReleaseBitmap();
			}
		}
		else {
			int result;
			// DUP-TAIL (fr8): the check / upload / release tail is written in both arms
			if (m_mapType == tMapTypeBump) {
				result = LoadNormalMapMIPFile(m_name, &image);
				if (result != 1) {
					return 0;
				}
				gpRenderer->UploadTexture(m_id, image, m_mapType, m_name);
				image.ReleaseBitmap();
			}
			else {
				result = LoadMIPFile(m_name, image);
				if (result == 1) {
					gpRenderer->UploadTexture(m_id, image, m_mapType, m_name);
					image.ReleaseBitmap();
				}
				else {
					return 0;
				}
			}
		}
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x4bffb0
int ComputeHash(const char* p_str)
{
	int sum = 0;
	char ch = *p_str;
	while (ch != 0) {
		sum += ch;
		ch = *++p_str;
	}
	return sum & 0xff;
}

// FUNCTION: LEGORACERS2 0x4bffd0
int cTexture::IsTextureTheSame(const char* p_name, unsigned int p_hash, eMapType p_type)
{
	if ((m_statusWord & 1) != 0 && (m_shared & 1) != 0 && ((m_statusWord & 0x3fc0) >> 6) == p_hash) {
		if (strcmp(m_name, p_name) == 0 && m_mapType == p_type) {
			return 1;
		}
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x4c0050
void cTexture::Remove()
{
	gpRenderer->RemoveTexture(m_id);
}

// FUNCTION: LEGORACERS2 0x4c0070 FOLDED
int cMultiFrameTexture::Initialise(const char* p_name)
{
	strcpy(m_name, p_name);
	m_id = gpRenderer->LoadTexture(g_emptyName, tMapTypeBase, 0, 0, 0);
	return 1;
}

// The base implementation of the pure Initialise: the same body as cMultiFrameTexture's, so the link folds the two
// into 0x4c0070 (ICF). cDisplay::CreateAVIVideoFile (0x4ea460) calls it on a movie slot, whose own vtable slot 0 is
// _purecall (0x5356f0).
int cTextureObject::Initialise(const char* p_name)
{
	strcpy(m_name, p_name);
	m_id = gpRenderer->LoadTexture(g_emptyName, tMapTypeBase, 0, 0, 0);
	return 1;
}

// FUNCTION: LEGORACERS2 0x4c00c0
int cMultiFrameTexture::Load()
{
	char path[0x80];
	char digits[0xc];
	char* lineEnd;
	char* end;
	char* name;
	char* ext;
	char* cursor;
	char* buf;
	char* line;
	float scale;
	int i;

	cFile file(m_name, tFileRead, 0);
	cMemorySystem* memory = cMemorySystem::GetMemorySys();
	buf = (char*) memory->GetMemoryHigh(file.Size(), "Temporary IFL file");
	end = buf + file.Size();
	cursor = buf;
	m_statusWord &= 0xfffd;
	name = path;
	m_pos = 0;
	NumFrames = 0;
	file.Read(buf, file.Size(), 1);
	file.CloseFile();
	strcpy(path, m_name);
	for (i = strlen(m_name) - 1; i > 0; i--) {
		if (path[i] == '\\') {
			name = path + i + 1;
			break;
		}
	}

	if (buf < end) {
		do {
			line = cursor;
			while (*cursor >= ' ' && cursor < end) {
				cursor++;
			}
			lineEnd = cursor;
			if (cursor > line && *line != ';') {
				*cursor = 0;
				strupr(line);
				ext = strstr(line, ".TGA");
				if (ext != 0) {
					ext[4] = 0;
					strcpy(name, line);
					m_frames[NumFrames] = gpRenderer->LoadTexture(path, tMapTypeBase, -1, 1, 1);
					char* digit = digits;
					for (cursor = ext + 5; cursor < lineEnd; cursor++) {
						if (*cursor >= '0' && *cursor <= '9') {
							*digit++ = *cursor;
						}
						if (digit >= digits + 9) {
							break;
						}
					}
					*digit = 0;
					Intervals[NumFrames] = strlen(digits) != 0 ? atoi(digits) : 1;
					NumFrames++;
				}
			}
			while (*cursor < ' ') {
				if (cursor >= end) {
					goto done;
				}
				cursor++;
			}
		} while (cursor < end);
	}
done:
	cMemorySystem::GetMemorySys()->FreeMemory(buf);
	if (NumFrames > 0) {
		scale = (float) (int) cAtomPhysics::PhysicsFPS * (1.0f / 30.0f);
		scale *= cAtomPhysics::PhysicsDeltaMS;
		gpRenderer->SetupTextureRedirection(m_id, m_frames[0]);
		for (i = 1; i < NumFrames; i++) {
			Intervals[i] += Intervals[i - 1];
		}
		for (i = 0; i < NumFrames; i++) {
			Intervals[i] = FloatToInt((float) Intervals[i] * scale);
		}
		m_length = Intervals[NumFrames - 1];
		return 1;
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4c03c0
void cMultiFrameTexture::Update()
{
	int i;
	unsigned int time;
	if (0 < NumFrames) {
		time = m_pos % m_length;
		m_pos += FloatToInt(cAtomPhysics::PhysicsDeltaMS);
		i = 0;
		if (0 < NumFrames) {
			short* end = Intervals;
			do {
				if (!((short) time < *end)) {
					i++;
					end++;
				} else {
					gpRenderer->SetupTextureRedirection(m_id, m_frames[i]);
					return;
				}
			} while (i < NumFrames);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4c0450
void cMultiFrameTexture::Remove()
{
	int i;
	short* frame;
	gpRenderer->UnloadTexture(m_id, 0);
	i = 0;
	if (0 < NumFrames) {
		frame = m_frames;
		do {
			gpRenderer->UnloadTexture(*frame, 1);
			i++;
			frame++;
		} while (i < NumFrames);
	}
}

// FUNCTION: LEGORACERS2 0x4c04a0
void cMultiFrameTexture::SetAnimationFrame(unsigned int p_pos)
{
	gpRenderer->SetupTextureRedirection(m_id, m_frames[(NumFrames * (int) (p_pos & 0xffff)) >> 16]);
}

// FUNCTION: LEGORACERS2 0x4c04e0
void cMaterialProps::SetAnimName(char* p_name)
{
	strcpy(m_animName, p_name);
}

// FUNCTION: LEGORACERS2 0x4c0510
void cMaterial::Allocate(const cMaterialProps* p_desc, unsigned char p_shared)
{
	m_inUse = 1;
	m_referenceCount = 0;
	m_diffuse = p_desc->m_diffuse;
	m_ambient = p_desc->m_ambient;
	m_specular = p_desc->m_specular;
	m_emissive = p_desc->m_emissive;
	m_power = p_desc->m_power;
	m_transparency = p_desc->m_transparency;
	m_transparencyType = p_desc->m_transparencyType;
	strcpy(m_animName, p_desc->m_animName);
	m_pCallback = 0;
	m_shared = p_shared;
}

// FUNCTION: LEGORACERS2 0x4c05e0
int cMaterial::IsMaterialTheSame(const cMaterialProps* p_desc)
{
	if (m_inUse == 0 || m_shared == 0) {
		return 0;
	}
	if (FindDifference(p_desc) != 0) {
		return 0;
	}
	return strcmp(m_animName, p_desc->m_animName) == 0;
}

// FUNCTION: LEGORACERS2 0x4c0670
int cMaterial::SetUpdateCallback(tMaterialCallback p_callback)
{
	if (m_animName[0] == 0) {
		return 0;
	}
	if (m_pCallback != 0) {
		return 0;
	}
	m_pCallback = p_callback;
	return 1;
}

// FUNCTION: LEGORACERS2 0x4c06a0
int cMaterial::RemoveUpdateCallback(tMaterialCallback p_callback)
{
	if (m_animName[0] == 0) {
		return 0;
	}
	if (m_pCallback != p_callback) {
		return 0;
	}
	m_pCallback = 0;
	return 1;
}

// FUNCTION: LEGORACERS2 0x4c06d0
cMaterial* cRenderer::GetMaterial(int p_id)
{
	return m_pMaterials + p_id;
}

// FUNCTION: LEGORACERS2 0x4c06f0
cMaterial* cRenderer::GetMaterial(unsigned char* p_name)
{
	int i = 0;
	char* name = m_pMaterials->m_animName;
	for (; i < 0x7d; i++, name += 0x5c) {
		if (name[0xc] != 0) {
			if (strcmp(name, (char*) p_name) == 0) {
				goto found;
			}
		}
	}
	return 0;
found:
	return (cMaterial*) ((int) m_pMaterials + i * 0x5c);
}

// Returns the id of the new (or, with p_shared == 1, an identical shared) material; 0 when all
// 0x7d slots are in use.

// FUNCTION: LEGORACERS2 0x4c0770
int cRenderer::LoadMaterial(const cMaterialProps& p_desc, int p_shared)
{
	int i;
	int j;
	if (p_shared == 1) {
		for (i = 0; i < 0x7d; i++) {
			if (m_pMaterials[i].IsMaterialTheSame(&p_desc) != 0) {
				m_pMaterials[i].AddRef();
				return i;
			}
		}
	}
	for (i = 0; i < 0x7d; i++) {
		if (m_pMaterials[i].m_inUse == 0) {
			m_pMaterials[i].Allocate(&p_desc, p_shared);
			m_pMaterials[i].AddRef();
			if (p_desc.m_animName[0] != 0) {
				m_pAnimatedMaterials[m_numAnimatedMaterials] = &m_pMaterials[i];
				m_numAnimatedMaterials++;
				for (j = 0; j < m_numMaterialAnimators; j++) {
					if (strcmp(m_pMaterialAnimators[j].m_name, m_pMaterials[i].m_animName) == 0) {
						m_pMaterials[i].SetUpdateCallback(m_pMaterialAnimators[j].m_callback);
						cMaterial* material = &m_pMaterials[i];
						if (material->m_pCallback != 0) {
							material->m_pCallback(material, tMaterialCallbackCreate);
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

// FUNCTION: LEGORACERS2 0x4c0910
void cRenderer::UpdateResources()
{
	int i = 0;
	if (0 < m_numAnimatedTextures) {
		do {
			m_pAnimatedTextures[i]->m_object->Update();
			i++;
		} while (i < m_numAnimatedTextures);
	}
	i = 0;
	if (0 < m_numAnimatedMaterials) {
		do {
			cMaterial* material = m_pAnimatedMaterials[i];
			if (material->m_pCallback != 0) {
				material->m_pCallback(material, tMaterialCallbackPreUpdate);
			}
			i++;
		} while (i < m_numAnimatedMaterials);
	}
	i = 0;
	if (0 < m_numAnimatedMaterials) {
		do {
			cMaterial* material = m_pAnimatedMaterials[i];
			if (material->m_pCallback != 0) {
				material->m_pCallback(material, tMaterialCallbackUpdate);
			}
			i++;
		} while (i < m_numAnimatedMaterials);
	}
}

// FUNCTION: LEGORACERS2 0x4c09a0
cTextureObject* cRenderer::CreateMultiFrameTexture(const char* p_name, int p_load)
{
	cMultiFrameTexture* list = (cMultiFrameTexture*) m_pMultiFrameTextures;
	int i;
	for (i = 0; i < 0x20; i++) {
		if ((list[i].m_flags & 1) != 0 && strcmp(p_name, list[i].m_name) == 0) {
			return &list[i];
		}
	}
	for (i = 0; i < 0x20; i++) {
		if ((list[i].m_flags & 1) == 0) {
			cMultiFrameTexture* sequence = &list[i];
			sequence->m_statusWord |= 3; // 16-bit OR (VC6 narrows it to `or byte ptr`)
			sequence->Initialise((char*) p_name);
			if (p_load != 0) {
				sequence->Load();
			}
			return sequence;
		}
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x4c0a60
int cRenderer::GetTextureIndex(cTextureObject* p_object, short p_flags)
{
	sModelTextureEntry* entry;
	if (p_object == 0) {
		return -1;
	}
	entry = GetTextureBind(p_object);
	if (entry == 0) {
		entry = &m_pBaseTextures[m_numBaseTextures];
		m_numBaseTextures++;
		entry->m_object = p_object;
		entry->m_refs = 0;
		entry->m_flags = p_flags;
		if (p_object->IsAnimated() != 0) {
			m_pAnimatedTextures[m_numAnimatedTextures] = entry;
			m_numAnimatedTextures++;
		}
	}
	entry->m_refs++;
	return p_object->m_id;
}

// FUNCTION: LEGORACERS2 0x4c0ae0
sModelTextureEntry* cRenderer::GetTextureBind(int p_id, int p_flags)
{
	int i = 0;
	int count = m_numBaseTextures;
	if (0 < count) {
		sModelTextureEntry* entry = m_pBaseTextures;
		for (; i < count; i++, entry++) {
			if (!(entry->m_object->m_id != p_id || entry->m_flags != p_flags)) {
				goto found;
			}
		}
	}
	return 0;
found:
	return &m_pBaseTextures[i];
}

// FUNCTION: LEGORACERS2 0x4c0b30
sModelTextureEntry* cRenderer::GetTextureBind(cTextureObject* p_object)
{
	int i = 0;
	int count = m_numBaseTextures;
	if (0 < count) {
		sModelTextureEntry* entry = m_pBaseTextures;
		for (; i < count; i++, entry++) {
			if (!(entry->m_object != p_object || entry->m_flags == 0)) {
				goto found;
			}
		}
	}
	return 0;
found:
	return &m_pBaseTextures[i];
}

// Load (or share) a texture and return its id, -1 on failure. p_a: type (passed to VTable0x6c,
// stored in the slot), p_b: slot used directly when VTable0x6c(p_a) == 1, p_c: 1 = share an already
// loaded texture of the same name and type, p_d: flags of the texture list entry. .IFL names give
// an animated sequence, .AVI names CreateAVIVideoFile. With high-res textures on (UseHighResolutionTextures), a
// "HighRes\<name>.MIP" next to the file is used when it exists.
// FUNCTION: LEGORACERS2 0x4c0b70
int cRenderer::LoadTexture(const char* p_name, eMapType p_mapType, int p_b, int p_c, int p_d)
{
	char name[0x8c];
	int len = strlen(p_name);
	int load = m_delayedTextureLoading != 1;
	fmemcpy(name, p_name, len + 1);
	strupr(name);
	char* ext = name + len - 4;
	if (ext < name) {
		ext = name;
	}
	if (*ext == 0 || strcmp(ext, ".TGA") == 0) {
		if (DoesMapTypeUseAlphaChannel(p_mapType) == 1) {
			if (p_b != -1) {
				cTexture* item = GetTexture(p_b);
				item->m_alphaMapType = p_mapType;
				return GetTextureIndex(item, p_d);
			}
			return -1;
		}

		if (UseHighResolutionTextures() == 1) {
			int i = strlen(name);
			while (i >= 0 && name[i] != '\\') {
				i--;
			}
			i++;
			strcpy(name + i, "HighRes\\");
			strcpy(name + i + 8, p_name + i);
			i = strlen(name);
			strcpy(name + i - 4, MIPExtention);
			if (cFile::FileExists(name) == 0) {
				fmemcpy(name, p_name, len + 1);
			}
			else {
				strcpy(name + i - 4, ".tga");
			}
			strupr(name);
		}
		return GetTextureIndex(CreateTGATexture(name, p_mapType, p_b, p_c, p_d, load), p_d);
	}
	if (strcmp(ext, ".IFL") == 0) {
		return GetTextureIndex(CreateMultiFrameTexture(name, load), p_d);
	}
	if (strcmp(ext, ".AVI") == 0) {
		return GetTextureIndex(CreateAVIVideoFile(name, load), p_d);
	}
	return -1;
}

// FUNCTION: LEGORACERS2 0x4c0ec0
void cRenderer::LoadTexture(int p_id)
{
	if (p_id != -1) {
		sModelTextureEntry* entry = GetTextureBind(p_id, 1);
		if (entry != 0) {
			entry->m_refs++;
		}
	}
}

// Release one reference of a texture list entry; the last one releases the texture slot.
// FUNCTION: LEGORACERS2 0x4c0ee0
void cRenderer::UnloadTexture(int p_id, int p_flag)
{
	sModelTextureEntry* entry;
	if (p_id != -1 && (entry = GetTextureBind(p_id, p_flag)) != 0 && --entry->m_refs == 0) {
		cTextureObject* object = entry->m_object;
		int i;
		if ((object->m_flags & 1) != 0) {
			if (object->IsAnimated() != 0) {
				for (i = 0; i < m_numAnimatedTextures; i++) {
					if (m_pAnimatedTextures[i] == entry) {
						m_numAnimatedTextures--;
						m_pAnimatedTextures[i] = m_pAnimatedTextures[m_numAnimatedTextures];
						break;
					}
				}
			}
			if (m_defaultSkyBox == 1) {
				for (i = 0; i < 6; i++) {
					if (m_defaultSkyBoxTextures[i] == object->m_id) {
						m_defaultSkyBox = 0;
						break;
					}
				}
			}
			cTextureObject** slot = &m_pHashTable[(object->m_statusWord >> 6) & 0xff];
			if (*slot == object) {
				*slot = 0;
			}
			object->Remove();
			entry = GetTextureBind(p_id, p_flag);
			entry->m_object->m_statusWord &= 0xfffe;
		}
		sModelTextureEntry* last = &m_pBaseTextures[m_numBaseTextures - 1];
		if (entry < last) {
			*entry = *last;
			if (last->m_object->IsAnimated() != 0) {
				for (i = 0; i < m_numAnimatedTextures; i++) {
					if (m_pAnimatedTextures[i] == last) {
						m_pAnimatedTextures[i] = entry;
						break;
					}
				}
			}
		}
		m_numBaseTextures--;
	}
}

// FUNCTION: LEGORACERS2 0x4c1050
void cRenderer::UnloadMaterial(int p_id)
{
	if (p_id != -1) {
		cMaterial* material = &m_pMaterials[p_id];
		if (material->m_inUse != 0 && --material->m_referenceCount == 0) {
			if (material->m_animName[0] != 0) {
				for (int i = 0; i < m_numAnimatedMaterials; i++) {
					if (m_pAnimatedMaterials[i] == material) {
						m_numAnimatedMaterials--;
						m_pAnimatedMaterials[i] = m_pAnimatedMaterials[m_numAnimatedMaterials];
						break;
					}
				}
			}
			material->m_inUse = 0;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4c10d0
void cRenderer::RegisterMaterialAnimator(unsigned char* p_name, tMaterialCallback p_callback)
{
	cMaterial* material;
	m_pMaterialAnimators[m_numMaterialAnimators].m_callback = p_callback;
	strcpy(m_pMaterialAnimators[m_numMaterialAnimators].m_name, (char*) p_name);
	m_numMaterialAnimators++;
	material = GetMaterial(p_name);
	if (material != 0) {
		material->SetUpdateCallback(p_callback);
	}
}

// FUNCTION: LEGORACERS2 0x4c1150
void cRenderer::UnregisterMaterialAnimator(tMaterialCallback p_callback)
{
	for (int i = 0; i < m_numMaterialAnimators; i++) {
		if (m_pMaterialAnimators[i].m_callback == p_callback) {
			cMaterial* material = GetMaterial((unsigned char*) m_pMaterialAnimators[i].m_name);
			if (material != 0) {
				material->RemoveUpdateCallback(p_callback);
			}
			m_numMaterialAnimators--;
			if (i < m_numMaterialAnimators) {
				m_pMaterialAnimators[i] = m_pMaterialAnimators[m_numMaterialAnimators];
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
void cMaterialProps::Convert(cShadeProps p_params)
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
	sMaterialColourValue* ambient = &m_ambient;
	ambient->m_r = (float) p_params.m_ambient.m_r * (1.0f / 255.0f);
	ambient->m_g = (float) p_params.m_ambient.m_g * (1.0f / 255.0f);
	ambient->m_b = (float) p_params.m_ambient.m_b * (1.0f / 255.0f);
	ambient->m_a = (float) p_params.m_ambient.m_a * (1.0f / 255.0f);
	sMaterialColourValue* specular = &m_specular;
	specular->m_r = (float) p_params.m_specular.m_r * (1.0f / 255.0f);
	specular->m_g = (float) p_params.m_specular.m_g * (1.0f / 255.0f);
	specular->m_b = (float) p_params.m_specular.m_b * (1.0f / 255.0f);
	specular->m_a = (float) p_params.m_specular.m_a * (1.0f / 255.0f);
	m_power = p_params.m_power;
	m_transparency = p_params.m_opacity;
	m_transparencyType = p_params.m_blend;
	m_specular.m_a = 0.0f;
	m_ambient.m_a = 0.0f;
	m_diffuse.m_a = 0.0f;
	if (IsBlack(m_ambient)) {
		m_emissive.m_r = p_params.m_emissive;
		m_emissive.m_g = p_params.m_emissive;
		m_emissive.m_b = p_params.m_emissive;
		m_emissive.m_a = p_params.m_emissive;
	}
	else {
		sMaterialColourValue* emissive = &m_emissive;
		*emissive = m_ambient;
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
	if (p_params.m_opacity == 0.0f && p_params.m_blend == tAdditiveAlpha) {
		m_transparencyType = tNotTransparent;
	}
	m_animName[0] = 0;
	m_pCallback = 0;
}

// FUNCTION: LEGORACERS2 0x4c14f0
void cRenderer::SetDelayedTextureLoading(int p_flag)
{
	int i;
	m_delayedTextureLoading = p_flag;
	if (p_flag == 0 && (i = 0, 0 < m_numBaseTextures)) {
		do {
			cTextureObject* object = m_pBaseTextures[i].m_object;
			if ((object->m_flags & 2) == 2) {
				object->Load();
			}
			i++;
		} while (i < m_numBaseTextures);
	}
}

// Look up the six sky box faces ("..._RT.", "_LF.", ...) among the textures of p_resources; all six
// found: m_unk0x4dc = 1 and m_unk0x4f8 = p_value.
// FUNCTION: LEGORACERS2 0x4c1540
void cRenderer::SetDefaultEnvironmentMap(const cModelResources& p_resources, int p_value)
{
	// 0x54a524 (PS2 pSuffixes$, Textures.cpp): the sky box face name endings
	static char* pSuffixes[6] = {"_RT.", "_LF.", "_DN.", "_UP.", "_BK.", "_FR."};

	for (int face = 0; face < 6; face++) {
		int i;
		for (i = 0; i < p_resources.NumTextureIndices; i++) {
			cTextureObject* texture = GetTexture(p_resources.GetTexture(i));
			if (texture != 0) {
				char* end = texture->m_name;
				int len = strlen(end);
				end += len;
				if (len > 7) {
					int j;
					for (j = 0; j < 4; j++) {
						if (end[j - 7] != pSuffixes[face][j]) {
							break;
						}
					}
					if (j == 4) {
						m_defaultSkyBoxTextures[face] = p_resources.GetTexture(i);
						break;
					}
				}
			}
		}
		if (i == p_resources.NumTextureIndices) {
			m_defaultSkyBox = 0;
			return;
		}
	}
	m_defaultSkyBox = 1;
	m_defaultEnvironmentMap = p_value;
}

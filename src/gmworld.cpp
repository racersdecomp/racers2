#include "gamemgr.h"

#include "app.h"
#include "asmmem.h"
#include "file.h"
#include "memmanager.h"
#include "objectfactory.h"
#include "vizshapes.h"

#include <stdio.h>
#include <string.h>

// The world object (cLegoWorld) in the application unit 0x49ae10 - 0x49b5a0: it loads a world file
// (.WRL) and creates, initialises, shuts down and deletes its objects layer by layer. The file
// format and the load order are described in notes/workers/z1.md.


// FUNCTION: LEGORACERS2 0x49ae10
cLegoWorld::cLegoWorld(const char* p_name)
	: cWorld(*(const sFileName*) p_name), m_numRecords(0), pLayerManager(NULL), m_numObjects(0),
	  NumLayerMasksLoaded(0)
{
}

// Memory tag of the world file buffers ("Loading world <file>").
// GLOBAL: LEGORACERS2 0x57865c
static char s_tag[MAX_PATH];

// Loads the world file: reads it whole into a temporary block, drops the records the game does
// not want (every cAIQuad, and the detail objects when the detail level is low), copies the
// others into one buffer, then creates and initialises the layer manager. The other objects are
// created later, per layer, by LoadLayerMask.
// FUNCTION: LEGORACERS2 0x49ae80
void cLegoWorld::InitialiseObject()
{
	if (!(m_flags & 0x800000)) {
		int size = GetApp()->VTable0x64() * sizeof(cObject*);
		m_objects = (cObject**) cMemorySystem::GetMemorySys()->GetMemory(size, "cObject Pointer List");
		ppSortedObjects = (cObject**) cMemorySystem::GetMemorySys()->GetMemory(size, "cObject Pointer sorted List");
	}

	cObject::InitialiseObject();

	sObjectDesc* layerDesc = NULL;
	sGmWorldRecord* layerRecord;
	int layerDescSize;

	cFile file(m_fileName.m_name, 0, 0);
	int fileSize = file.FUN_004a22c0();

	sprintf(s_tag, "Loading world %s", m_fileName.m_name);

	char* data = (char*) cMemorySystem::GetMemorySys()->GetMemoryHigh(fileSize, s_tag);
	file.FUN_004a2290(data, fileSize, 1);

	char* first = data + 8; // after the file header ('RC2W', version)
	int keptSize = 0;
	int skippedSize = 0;
	char* end = data + fileSize;
	char* dst;
	char* next;

	for (next = first; next < end;) {
		sObjectRecordHeader* header = (sObjectRecordHeader*) next;
		next += sizeof(sObjectRecordHeader);
		int descSize = *(int*) next;
		next += sizeof(int);
		dst = next;
		next += descSize;

		int drop = !strcmp(header->m_name.m_name, "cAIQuad") ||
			((((sObjectDesc*) dst)->m_flags & 0xc000000) && gpRenderer->m_unk0x4d0 <= 1);
		if (drop) {
			((sObjectDesc*) dst)->m_flags |= 0x1000000;
		}
		else {
			((sObjectDesc*) dst)->m_flags &= ~0x1000000;
			keptSize += descSize + sizeof(sObjectRecordHeader) + sizeof(int);
		}
	}

	pWorldFile = (sGmWorldRecord*) cMemorySystem::GetMemorySys()->GetMemory(fileSize, s_tag);
	dst = (char*) pWorldFile;

	for (next = first; next < end;) {
		char* record = next;
		next += sizeof(sObjectRecordHeader);
		int descSize = *(int*) next;
		next += sizeof(int);
		sObjectDesc* desc = (sObjectDesc*) next;
		next += descSize;

		if (desc->m_flags & 0x1000000) {
			skippedSize += descSize + sizeof(sObjectRecordHeader) + sizeof(int);
			continue;
		}

		int recordSize = descSize + sizeof(sObjectRecordHeader) + sizeof(int);
		COPY_VARS(dst, record, recordSize, gmCopy);
		m_records[m_numRecords] = (sGmWorldRecord*) dst;

		if (!strcmp(desc->m_name.m_name, "ceLayerManager")) {
			layerDesc = &((sGmWorldRecord*) dst)->m_desc;
			layerRecord = (sGmWorldRecord*) dst;
			layerDescSize = descSize;
		}

		dst += recordSize;
		m_numRecords++;
	}

	cMemorySystem::GetMemorySys()->Free(data);

	pLayerManager = (cLayerManager*) g_objectFactoryList.ObjectFactory(
		layerRecord->m_header.m_name.m_name,
		layerDescSize,
		layerDesc,
		1
	);
	pLayerManager->InitialiseObject();
}

// FUNCTION: LEGORACERS2 0x49b120
void cLegoWorld::ShutDownObject()
{
	if (pLayerManager != NULL) {
		pLayerManager->ShutDownObject();

		if (pLayerManager != NULL) {
			delete pLayerManager;
		}
	}

	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	mm->Free(pWorldFile);
	cObject::ShutDownObject();
	mm = cMemorySystem::GetMemorySys();
	mm->Free(ppSortedObjects);
	mm = cMemorySystem::GetMemorySys();
	mm->Free(m_objects);
}

// Pushes a frame for the layer p_name and creates every kept object whose layer (description
// flags bits 5-12) is in that layer's mask. Bit 0xfd of the mask is forced to p_a.
// FUNCTION: LEGORACERS2 0x49b190
void cLegoWorld::LoadLayerMask(const String24& p_name, int p_a)
{
	m_frames[NumLayerMasksLoaded].m_name = p_name;
	m_frames[NumLayerMasksLoaded].m_first = m_numObjects;
	m_frames[NumLayerMasksLoaded].m_unk0x20 = p_a;

	cLayerMask mask;
	for (int j = 0; j < 8; j++) {
		mask.m_bits[j] = 0;
	}

	pLayerManager->GetLayerMask(p_name.m_name, &mask);

	if (mask.IsLayerOn(0xfd) != p_a) {
		mask.FlipLayer(0xfd);
	}

	for (int i = 0; i < m_numRecords; i++) {
		sObjectDesc* desc = &m_records[i]->m_desc;

		unsigned char layer = desc->m_flags >> 5;
		if (mask.IsLayerOn(layer)) {
			const char* name = m_records[i]->m_header.m_name.m_name;
			m_objects[m_numObjects] = g_objectFactoryList.ObjectFactory(
				name,
				m_records[i]->m_descSize,
				desc,
				1
			);

			// A factory may return 1 for "nothing to keep".
			if (m_objects[m_numObjects] != (cObject*) 1) {
				m_numObjects++;
			}
		}
	}

	m_frames[NumLayerMasksLoaded].m_count = m_numObjects - m_frames[NumLayerMasksLoaded].m_first;
	NumLayerMasksLoaded++;
}

// Pops the newest frame and destroys the objects it owns (the name argument is not used).
// FUNCTION: LEGORACERS2 0x49b2e0
void cLegoWorld::RemoveLayerMask(const String24& p_name)
{
	NumLayerMasksLoaded--;
	int count = m_frames[NumLayerMasksLoaded].m_count;

	for (int i = 0; i < count; i++) {
		m_numObjects--;
		cObject* object = m_objects[m_numObjects];

		if (object != NULL) {
			delete object;
		}

		m_objects[m_numObjects] = NULL;
	}
}

// Sorts the objects by type category (stable insertion sort), then for every frame, oldest first,
// initialises (slot 4) every object in that frame's layer mask, advancing the loading bar from
// p_from to p_to.
// FUNCTION: LEGORACERS2 0x49b340
void cLegoWorld::InitialiseGameObjects(float p_from, float p_to)
{
	int i;
	cObject** dst = ppSortedObjects;
	cObject** src = m_objects;

	for (i = m_numObjects; i > 0; i--) {
		*dst++ = *src++;
	}

	for (i = 0; i < m_numObjects; i++) {
		cObject** p = &ppSortedObjects[i];
		cObject* object = *p;
		int category = (int) object->m_type.m_id >> 8;

		for (int j = i; j > 0 && category < ((int) p[-1]->m_type.m_id >> 8); j--, p--) {
			*p = p[-1];
		}

		*p = object;
	}

	float step = p_to - p_from;
	if (m_numObjects != 0) {
		step = step / m_numObjects;
	}

	cLoadingScreensManager* progress = g_unk0x5544cc;
	sFrame* frame = m_frames;

	for (int f = NumLayerMasksLoaded; f > 0; f--, frame++) {
		cLayerMask mask;
		for (int j = 0; j < 8; j++) {
			mask.m_bits[j] = 0;
		}

		pLayerManager->GetLayerMask(frame->m_name.m_name, &mask);

		if (mask.IsLayerOn(0xfd) != frame->m_unk0x20) {
			mask.FlipLayer(0xfd);
		}

		cObject** objects = ppSortedObjects;
		for (int n = m_numObjects; n > 0; n--, objects++) {
			cObject* object = *objects;

			if (mask.IsLayerOn(object->m_flags >> 5)) {
				object->InitialiseObject();
				p_from += step;
				progress->FUN_00502a10(p_from);
				progress->Update(0);
			}
		}
	}
}

// For every frame, newest first, shuts down (slot 7) every object in that frame's layer mask,
// walking the sorted list backwards.
// FUNCTION: LEGORACERS2 0x49b4d0
void cLegoWorld::ShutdownGameObjects()
{
	sFrame* frame = &m_frames[NumLayerMasksLoaded - 1];

	for (int f = NumLayerMasksLoaded; f > 0; f--, frame--) {
		cLayerMask mask;
		for (int j = 0; j < 8; j++) {
			mask.m_bits[j] = 0;
		}

		pLayerManager->GetLayerMask(frame->m_name.m_name, &mask);

		if (mask.IsLayerOn(0xfd) != frame->m_unk0x20) {
			mask.FlipLayer(0xfd);
		}

		cObject** objects = &ppSortedObjects[m_numObjects - 1];
		for (int n = m_numObjects; n > 0; n--, objects--) {
			cObject* object = *objects;

			if (mask.IsLayerOn(object->m_flags >> 5)) {
				object->ShutDownObject();
			}
		}
	}
}

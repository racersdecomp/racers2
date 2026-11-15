#include "gamemgr.h"

#include "app.h"
#include "file.h"
#include "memmanager.h"
#include "objectfactory.h"
#include "vizshapes.h"

#include <stdio.h>
#include <string.h>

// The world object (cGmWorld) in the application unit 0x49ae10 - 0x49b5a0: it loads a world file
// (.WRL) and creates, initialises, shuts down and deletes its objects layer by layer. The file
// format and the load order are described in notes/workers/z1.md.

// The progress display's "set value" is folded with cVizBatch::FUN_00502a10 (annotated there);
// calling the real function, not the empty generated stub of cUnk0x4338c0::FUN_00502a10.
typedef void (cUnk0x4338c0::*tGmWorldSetFloat)(float);
inline void cUnk0x4338c0::FUN_00502a10(float p_a)
{
	void (cVizBatch::*set)(void*) = &cVizBatch::FUN_00502a10;
	(this->*(*(tGmWorldSetFloat*) &set))(p_a);
}

// FUNCTION: LEGORACERS2 0x49ae10
cGmWorld::cGmWorld(const char* p_name)
	: cUnk0x534b18(*(const sFileName*) p_name), m_numRecords(0), m_layerManager(NULL), m_numObjects(0),
	  m_numFrames(0)
{
}

// Loads the world file: reads it whole into a temporary block, drops the records the game does
// not want (every cAIQuad, and the detail objects when the detail level is low), copies the
// others into one buffer, then creates and initialises the layer manager. The other objects are
// created later, per layer, by FUN_0049b190.
// FUNCTION: LEGORACERS2 0x49ae80
void cGmWorld::FUN_004a2f10()
{
	if (!(m_flags & 0x800000)) {
		int size = FUN_0049a760()->VTable0x64() * sizeof(cObject*);
		m_objects = (cObject**) cMemManager::GetInstance()->Alloc(size, "cObject Pointer List");
		m_sortedObjects = (cObject**) cMemManager::GetInstance()->Alloc(size, "cObject Pointer sorted List");
	}

	cObject::FUN_004a2f10();

	sObjectDesc* layerDesc = NULL;
	sGmWorldRecord* layerRecord;
	int layerDescSize;

	cFile file(m_fileName.m_name, 0, 0);
	int fileSize = file.FUN_004a22c0();

	// GLOBAL: LEGORACERS2 0x57865c
	static char s_tag[MAX_PATH];
	sprintf(s_tag, "Loading world %s", m_fileName.m_name);

	char* data = (char*) cMemManager::GetInstance()->FUN_004a40d0(fileSize, s_tag);
	file.FUN_004a2290(data, fileSize, 1);

	int keptSize = 0;
	int skippedSize = 0;
	char* end = data + fileSize;
	char* first = data + 8; // after the file header ('RC2W', version)
	char* next;
	sGmWorldRecord* record;

	for (next = first; next < end;) {
		record = (sGmWorldRecord*) next;
		int descSize = record->m_descSize;
		next = (char*) &record->m_desc + descSize;

		if (!strcmp(record->m_header.m_name.m_name, "cAIQuad") ||
			((record->m_desc.m_flags & 0xc000000) && g_unk0x549dfc->m_unk0x4d0 <= 1)) {
			record->m_desc.m_flags |= 0x1000000;
		}
		else {
			record->m_desc.m_flags &= ~0x1000000;
			keptSize += descSize + sizeof(sObjectRecordHeader) + sizeof(int);
		}
	}

	char* out = (char*) cMemManager::GetInstance()->Alloc(keptSize, s_tag);
	m_recordBuffer = (sGmWorldRecord*) out;

	for (next = first; next < end;) {
		record = (sGmWorldRecord*) next;
		int descSize = record->m_descSize;
		next = (char*) &record->m_desc + descSize;

		if (record->m_desc.m_flags & 0x1000000) {
			skippedSize += descSize + sizeof(sObjectRecordHeader) + sizeof(int);
			continue;
		}

		int recordSize = descSize + sizeof(sObjectRecordHeader) + sizeof(int);
		memcpy(out, record, recordSize);
		m_records[m_numRecords] = (sGmWorldRecord*) out;

		if (!strcmp(record->m_desc.m_name.m_name, "ceLayerManager")) {
			layerDesc = &((sGmWorldRecord*) out)->m_desc;
			layerRecord = (sGmWorldRecord*) out;
			layerDescSize = descSize;
		}

		out += recordSize;
		m_numRecords++;
	}

	cMemManager::GetInstance()->Free(data);

	m_layerManager = (cLayerManager*) g_objectFactoryList.FUN_004bd1b0(
		layerRecord->m_header.m_name.m_name,
		layerDescSize,
		layerDesc,
		1
	);
	m_layerManager->FUN_004a2f10();
}

// FUNCTION: LEGORACERS2 0x49b120
void cGmWorld::FUN_004a2fe0()
{
	if (m_layerManager != NULL) {
		m_layerManager->FUN_004a2fe0();

		if (m_layerManager != NULL) {
			delete m_layerManager;
		}
	}

	cMemManager::GetInstance()->Free(m_recordBuffer);
	cObject::FUN_004a2fe0();
	cMemManager::GetInstance()->Free(m_sortedObjects);
	cMemManager::GetInstance()->Free(m_objects);
}

// Pushes a frame for the layer p_name and creates every kept object whose layer (description
// flags bits 5-12) is in that layer's mask. Bit 0xfd of the mask is forced to p_a.
// FUNCTION: LEGORACERS2 0x49b190
void cGmWorld::FUN_0049b190(const sName24& p_name, int p_a)
{
	m_frames[m_numFrames].m_name = p_name;
	m_frames[m_numFrames].m_first = m_numObjects;
	m_frames[m_numFrames].m_unk0x20 = p_a;

	cBitSet mask;
	for (int j = 0; j < 8; j++) {
		mask.m_bits[j] = 0;
	}

	m_layerManager->FUN_004e6610(p_name.m_name, &mask);

	if (mask.FUN_004a3a20(0xfd) != p_a) {
		mask.FUN_004a3a60(0xfd);
	}

	for (int i = 0; i < m_numRecords; i++) {
		sObjectDesc* desc = &m_records[i]->m_desc;

		if (mask.FUN_004a3a20(desc->m_flags >> 5)) {
			m_objects[m_numObjects] = g_objectFactoryList.FUN_004bd1b0(
				m_records[i]->m_header.m_name.m_name,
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

	m_frames[m_numFrames].m_count = m_numObjects - m_frames[m_numFrames].m_first;
	m_numFrames++;
}

// Pops the newest frame and destroys the objects it owns (the name argument is not used).
// FUNCTION: LEGORACERS2 0x49b2e0
void cGmWorld::FUN_0049b2e0(const sName24& p_name)
{
	m_numFrames--;
	int count = m_frames[m_numFrames].m_count;

	if (count > 0) {
		do {
			m_numObjects--;
			cObject* object = m_objects[m_numObjects];

			if (object != NULL) {
				delete object;
			}

			m_objects[m_numObjects] = NULL;
			count--;
		} while (count != 0);
	}
}

// Sorts the objects by type category (stable insertion sort), then for every frame, oldest first,
// initialises (slot 4) every object in that frame's layer mask, advancing the loading bar from
// p_from to p_to.
// FUNCTION: LEGORACERS2 0x49b340
void cGmWorld::FUN_0049b340(float p_from, float p_to)
{
	int i;
	cObject** src = m_objects;
	cObject** dst = m_sortedObjects;

	for (i = m_numObjects; i > 0; i--) {
		*dst++ = *src++;
	}

	for (i = 0; i < m_numObjects; i++) {
		cObject** p = &m_sortedObjects[i];
		cObject* object = *p;
		int category = (int) object->m_type.m_id >> 8;

		for (int j = i; j > 0 && category < ((int) p[-1]->m_type.m_id >> 8); j--) {
			*p = p[-1];
			p--;
		}

		*p = object;
	}

	float step = p_to - p_from;
	if (m_numObjects != 0) {
		step = step / m_numObjects;
	}

	cUnk0x4338c0* progress = g_unk0x5544cc;
	sFrame* frame = m_frames;

	for (int f = m_numFrames; f > 0; f--, frame++) {
		cBitSet mask;
		for (int j = 0; j < 8; j++) {
			mask.m_bits[j] = 0;
		}

		m_layerManager->FUN_004e6610(frame->m_name.m_name, &mask);

		if (mask.FUN_004a3a20(0xfd) != frame->m_unk0x20) {
			mask.FUN_004a3a60(0xfd);
		}

		cObject** objects = m_sortedObjects;
		for (int n = m_numObjects; n > 0; n--, objects++) {
			cObject* object = *objects;

			if (mask.FUN_004a3a20(object->m_flags >> 5)) {
				object->FUN_004a2f10();
				p_from += step;
				progress->FUN_00502a10(p_from);
				progress->FUN_004339e0(0);
			}
		}
	}
}

// For every frame, newest first, shuts down (slot 7) every object in that frame's layer mask,
// walking the sorted list backwards.
// FUNCTION: LEGORACERS2 0x49b4d0
void cGmWorld::FUN_0049b4d0()
{
	sFrame* frame = &m_frames[m_numFrames - 1];

	for (int f = m_numFrames; f > 0; f--, frame--) {
		cBitSet mask;
		for (int j = 0; j < 8; j++) {
			mask.m_bits[j] = 0;
		}

		m_layerManager->FUN_004e6610(frame->m_name.m_name, &mask);

		if (mask.FUN_004a3a20(0xfd) != frame->m_unk0x20) {
			mask.FUN_004a3a60(0xfd);
		}

		cObject** objects = &m_sortedObjects[m_numObjects - 1];
		for (int n = m_numObjects; n > 0; n--, objects--) {
			cObject* object = *objects;

			if (mask.FUN_004a3a20(object->m_flags >> 5)) {
				object->FUN_004a2fe0();
			}
		}
	}
}

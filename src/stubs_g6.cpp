// Placeholder definitions for the callees declared in stubs_g6.h (worker g6). The // STUB: addresses
// let reccmp resolve call targets; the bodies are dummies.

#include "stubs_g6.h"

// GLOBAL: LEGORACERS2 0x56fa28
sShotStateData g_unk0x56fa28;

// GLOBAL: LEGORACERS2 0x53e3c0
sUnk0x53e3c0* g_unk0x53e3c0;

// GLOBAL: LEGORACERS2 0x5435c4
void* g_unk0x5435c4;

// GLOBAL: LEGORACERS2 0x55448c
cUnk0x55448c* g_unk0x55448c;

// GLOBAL: LEGORACERS2 0x679b70
cUnk0x679b70* g_unk0x679b70;

// GLOBAL: LEGORACERS2 0x554490
cUnk0x554490* g_unk0x554490;

// GLOBAL: LEGORACERS2 0x5544a0
sUnk0x5544a0* g_unk0x5544a0;

// GLOBAL: LEGORACERS2 0x55449c
sUnk0x55449c* g_unk0x55449c;

// STUB: LEGORACERS2 0x45ba20
cCinematicCamera* FUN_0045ba20()
{
	return 0;
}

// STUB: LEGORACERS2 0x45bcc0
void cCinematicCamera::FUN_0045bcc0(int p_index, sShotState* p_shot) {}

// STUB: LEGORACERS2 0x4d7460
void cEventMobile::FUN_004d7460() {}

// STUB: LEGORACERS2 0x47fe40
void cEventList::FUN_0047fe40(int p_a) {}

// STUB: LEGORACERS2 0x4801a0
cEventObject* cEventList::FUN_004801a0(int p_index)
{
	return 0;
}

// STUB: LEGORACERS2 0x47d0b0
float cEventList::FUN_0047d0b0(float p_a, int p_b)
{
	return 0;
}

// STUB: LEGORACERS2 0x480060
void cEventList::FUN_00480060() {}

// STUB: LEGORACERS2 0x4800f0
void cEventList::FUN_004800f0() {}

// STUB: LEGORACERS2 0x480140
void cEventList::FUN_00480140(int p_a, int p_b, int p_c, int p_d, float p_e) {}

// STUB: LEGORACERS2 0x480210
void cEventList::FUN_00480210(float p_a, float p_b) {}

// STUB: LEGORACERS2 0x480270
void cEventList::FUN_00480270(float p_a, float p_b, float p_c) {}

// STUB: LEGORACERS2 0x47c780
void cEventActor::FUN_0047c780(const sName24* p_name, float p_a, float p_b) {}

// STUB: LEGORACERS2 0x47c870
void cEventActor::FUN_0047c870(int p_a, float p_b) {}

// STUB: LEGORACERS2 0x47c900
void cEventActor::FUN_0047c900(int p_a) {}

// STUB: LEGORACERS2 0x47c940
void cEventActor::FUN_0047c940(sVec3* p_a) {}

// STUB: LEGORACERS2 0x47c970
void cEventActor::FUN_0047c970(sVec3* p_a) {}

// STUB: LEGORACERS2 0x47c9c0
void cEventActor::FUN_0047c9c0(int p_a, sVec3* p_b) {}

// STUB: LEGORACERS2 0x45dc40
cEventBuffer* cEventBuffer::FUN_0045dc40(int p_a)
{
	return this;
}

// STUB: LEGORACERS2 0x439060
float cUnk0x55448c::FUN_00439060()
{
	return 0;
}

// STUB: LEGORACERS2 0x4b7910
void cUnk0x679b70::FUN_004b7910(const sName24* p_name, int* p_out) {}

// STUB: LEGORACERS2 0x45feb0
void cUnk0x554490::FUN_0045feb0(int p_a, const sName24* p_name, float p_b, int p_c) {}

// STUB: LEGORACERS2 0x478dd0
void cUnk0x478dd0::FUN_00478dd0(int p_a, int p_b) {}

// STUB: LEGORACERS2 0x470630
void cUnk0x470630::FUN_00470630(sVec3* p_pos) {}

// STUB: LEGORACERS2 0x46ff90
void cUnk0x46ff90::FUN_0046ff90(float p_a, float p_b, int p_c) {}

// STUB: LEGORACERS2 0x45fe80
int FUN_0045fe80(int p_a)
{
	return 0;
}

// STUB: LEGORACERS2 0x4b9830
void FUN_004b9830(int p_a) {}

// STUB: LEGORACERS2 0x4bce10
cGeneralMobile::cGeneralMobile(cTypeId p_type, sGeneralMobileDesc* p_desc)
	: cObject(p_type, (sObjectDesc*) p_desc, 0), cMobileBody(this, &p_desc->m_placement)
{
}

// STUB: LEGORACERS2 0x4bcea0
cGeneralMobile::~cGeneralMobile() {}

// STUB: LEGORACERS2 0x4bced0
void cGeneralMobile::FUN_004a2f10() {}

// STUB: LEGORACERS2 0x4bcef0
void cGeneralMobile::FUN_004a2fe0() {}

// STUB: LEGORACERS2 0x4bcf10
int cGeneralMobile::VTable0x20()
{
	return 0;
}

// STUB: LEGORACERS2 0x4bcf20
int cGeneralMobile::VTable0x24()
{
	return 0;
}

// STUB: LEGORACERS2 0x4bcf30
void cGeneralMobile::VTable0x4c(int p_a) {}

// STUB: LEGORACERS2 0x4a6070
cMobileBody::cMobileBody(cObject* p_owner, sPlacementDesc* p_desc) {}

#include "pickup.h"

// STUB: LEGORACERS2 0x473b10
cPickup::~cPickup() {}

// STUB: LEGORACERS2 0x451be0
void cPickup::FUN_004a2fe0() {}

// STUB: LEGORACERS2 0x4ba130
void cPickup::VTable0x54() {}

// STUB: LEGORACERS2 0x490170
void cPickupManager::FUN_00490170(cObject* p_pickup, int p_a) {}

// STUB: LEGORACERS2 0x4901b0
void cPickupManager::FUN_004901b0(cObject* p_pickup, int p_a) {}

// STUB: LEGORACERS2 0x490210
void cPickupManager::FUN_00490210(cObject* p_pickup, int p_a) {}

// STUB: LEGORACERS2 0x490250
void cPickupManager::FUN_00490250(cObject* p_pickup, int p_a) {}

// STUB: LEGORACERS2 0x409190
sVec2::sVec2() {}

// STUB: LEGORACERS2 0x40b840
sTexHandle::sTexHandle() {}

// GLOBAL: LEGORACERS2 0x655228
cOverlayMgr g_unk0x655228;

// GLOBAL: LEGORACERS2 0x67a318
cParticlePool g_unk0x67a318;

// STUB: LEGORACERS2 0x4b33b0
sOverlaySprite* cOverlayMgr::FUN_004b33b0(const sOverlaySpriteDesc* p_desc)
{
	return 0;
}

// STUB: LEGORACERS2 0x4b2e00
void sOverlaySprite::FUN_004b2e00() {}

// STUB: LEGORACERS2 0x4b2e20
void sOverlaySprite::FUN_004b2e20(int p_visible) {}

// STUB: LEGORACERS2 0x4b2e40
void sOverlaySprite::FUN_004b2e40(const sVec2* p_pos) {}

// STUB: LEGORACERS2 0x4b3070
void sOverlaySprite::FUN_004b3070(int p_layer) {}

// STUB: LEGORACERS2 0x4bd4f0
sUnk0x67a318Node* cParticlePool::FUN_004bd4f0()
{
	return 0;
}

// STUB: LEGORACERS2 0x4bd590
void cParticlePool::FUN_004bd590(sUnk0x67a318Node* p_node) {}

// Callees of scripttrigger.cpp (declared in scripttrigger.h). Provisional; the cutscene ones belong to cutscene.cpp.
#include "scripttrigger.h"

// STUB: LEGORACERS2 0x4801c0
int cCutscene::FUN_004801c0() { return 0; }

// STUB: LEGORACERS2 0x4801e0
cObject* cCutscene::FUN_004801e0() { return 0; }

// STUB: LEGORACERS2 0x480200
int cCutscene::FUN_00480200() { return 0; }

// STUB: LEGORACERS2 0x47fa00
void cCutscene::FUN_0047fa00(void* p_target, int p_a) {}

// STUB: LEGORACERS2 0x47f820
cCutscene* FUN_0047f820(const char* p_name) { return 0; }

// STUB: LEGORACERS2 0x47f910
void FUN_0047f910(const char* p_name) {}

// STUB: LEGORACERS2 0x4119b0
int cUnk0x554484::FUN_004119b0(int p_a) { return 0; }

// STUB: LEGORACERS2 0x4bdf00
int cUnk0x549dfcExt::FUN_004bdf00(sVec3* p_pos) { return 0; }

// STUB: LEGORACERS2 0x4b8250
void cUnk0x54a330Ext::FUN_004b8250(cTriggerPlayer* p_player, void* p_out, int p_a, int p_b) {}

// GLOBAL: LEGORACERS2 0x554470
sUnk0x554470* g_unk0x554470;

// GLOBAL: LEGORACERS2 0x572f94
int g_unk0x572f94;

// GLOBAL: LEGORACERS2 0x554484
cUnk0x554484* g_unk0x554484;

// STUB: LEGORACERS2 0x4aa540
int cObject::FUN_004aa540() { return 0; }

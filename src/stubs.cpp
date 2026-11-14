// Placeholder definitions for functions that decompiled code calls but that are not decompiled
// yet. The // STUB: addresses let reccmp resolve call targets; the bodies are dummies. Remove a
// stub (and move its declaration out of stubs.h) when the real function is decompiled.
//
// Virtual functions of placeholder classes are left unannotated: they are only reached through
// vtables, and many of the original slots point at shared trivial functions (0x4038d0 ...).

#include "app.h"
#include "collisionupdate.h"
#include "display.h"
#include "enginefactoryrefs.h"
#include "collision.h"
#include "factoryrefs.h"
#include "file.h"
#include "generalstatic.h"
#include "inputtail.h"
#include "localisation.h"
#include "model.h"
#include "objectfactory.h"
#include "objectlist.h"
#include "overlay.h"
#include "profile.h"
#include "random.h"
#include "rendergroupcache.h"
#include "renderstate.h"
#include "soundmanager.h"
#include "engineconsts.h"
#include "slizerdisk.h"
#include "stealth.h"
#include "unk679e34.h"
#include "worldproperties.h"
#include "stubs.h"

#include <streams.h>

// Compiler-generated COMDAT, emitted by the first unit that needed it.
// LIBRARY: LEGORACERS2 0x401020
// `vector constructor iterator'

// LIBRARY: LEGORACERS2 0x519f5e
// _atexit

// LIBRARY: LEGORACERS2 0x51a0a0
// _strrchr

// LIBRARY: LEGORACERS2 0x51a319
// _rand

// LIBRARY: LEGORACERS2 0x51a870
// __alldiv

// LIBRARY: LEGORACERS2 0x51aa30
// __allmul

// LIBRARY: LEGORACERS2 0x51aa70
// _strncpy

// LIBRARY: LEGORACERS2 0x51ab6e
// _malloc

// LIBRARY: LEGORACERS2 0x51aca8
// _free

// LIBRARY: LEGORACERS2 0x524eb0
// __strcmpi

// LIBRARY: LEGORACERS2 0x524f80
// __strnicmp

// GLOBAL: LEGORACERS2 0x53ef20
extern const char g_unk0x53ef20[] = "Saved Games";

// cMapMarker factory
// GLOBAL: LEGORACERS2 0x53fb90
cObjectFactory* g_unk0x53fb90;

// cAwardDisplay factory
// GLOBAL: LEGORACERS2 0x541b64
cObjectFactory* g_unk0x541b64;

// cBonusVortex factory
// GLOBAL: LEGORACERS2 0x541b78
cObjectFactory* g_unk0x541b78;

// cGoldenBrick factory
// GLOBAL: LEGORACERS2 0x541e68
cObjectFactory* g_unk0x541e68;

// cMiniFig factory
// GLOBAL: LEGORACERS2 0x541fec
cObjectFactory* g_unk0x541fec;

// cFlare factory
// GLOBAL: LEGORACERS2 0x54220c
cObjectFactory* g_unk0x54220c;

// cFlareCircle factory
// GLOBAL: LEGORACERS2 0x542210
cObjectFactory* g_unk0x542210;

// cReverbArea factory
// GLOBAL: LEGORACERS2 0x542260
cObjectFactory* g_unk0x542260;

// cReverbGateway factory
// GLOBAL: LEGORACERS2 0x542264
cObjectFactory* g_unk0x542264;

// cReverbInit factory
// GLOBAL: LEGORACERS2 0x542268
cObjectFactory* g_unk0x542268;

// cLegoTerrain factory
// GLOBAL: LEGORACERS2 0x542ee0
cObjectFactory* g_unk0x542ee0;

// cThePits factory
// GLOBAL: LEGORACERS2 0x543508
cObjectFactory* g_unk0x543508;

// cThrusterMobile factory
// GLOBAL: LEGORACERS2 0x543518
cObjectFactory* g_unk0x543518;

// cBergAIObject factory
// GLOBAL: LEGORACERS2 0x543560
cObjectFactory* g_unk0x543560;

// cBonusAIObject factory
// GLOBAL: LEGORACERS2 0x543578
cObjectFactory* g_unk0x543578;

// cCarAIObject factory
// GLOBAL: LEGORACERS2 0x543590
cObjectFactory* g_unk0x543590;

// cMechAIObject factory
// GLOBAL: LEGORACERS2 0x5435a8
cObjectFactory* g_unk0x5435a8;

// cCinematicCamera factory
// GLOBAL: LEGORACERS2 0x5435bc
cObjectFactory* g_unk0x5435bc;

// cCinematicTarget factory
// GLOBAL: LEGORACERS2 0x5435c0
cObjectFactory* g_unk0x5435c0;

// cClouds factory
// GLOBAL: LEGORACERS2 0x546fb8
cObjectFactory* g_unk0x546fb8;

// cWorldRain factory
// GLOBAL: LEGORACERS2 0x546fc4
cObjectFactory* g_unk0x546fc4;

// cWorldSnow factory
// GLOBAL: LEGORACERS2 0x54714c
cObjectFactory* g_unk0x54714c;

// cSunFlare factory
// GLOBAL: LEGORACERS2 0x547248
cObjectFactory* g_unk0x547248;

// cBoulderSpitter factory
// GLOBAL: LEGORACERS2 0x547358
cObjectFactory* g_unk0x547358;

// cFireWork factory
// GLOBAL: LEGORACERS2 0x5475d0
cObjectFactory* g_unk0x5475d0;

// cGeyser factory
// GLOBAL: LEGORACERS2 0x5477e0
cObjectFactory* g_unk0x5477e0;

// cLaser factory
// GLOBAL: LEGORACERS2 0x5478ec
cObjectFactory* g_unk0x5478ec;

// cShootingStars factory
// GLOBAL: LEGORACERS2 0x5478f8
cObjectFactory* g_unk0x5478f8;

// cScriptTrigger factory
// GLOBAL: LEGORACERS2 0x54868c
cObjectFactory* g_unk0x54868c;

// cLegoStomperMech factory
// GLOBAL: LEGORACERS2 0x5490ec
cObjectFactory* g_unk0x5490ec;

// cBonusPickup factory
// GLOBAL: LEGORACERS2 0x549334
cObjectFactory* g_unk0x549334;

// GLOBAL: LEGORACERS2 0x549a74
cObjectFactory* g_unk0x549a74;

// GLOBAL: LEGORACERS2 0x549a78
cObjectFactory* g_unk0x549a78;

// GLOBAL: LEGORACERS2 0x549dfc
cUnk0x549dfc* g_unk0x549dfc;

// GLOBAL: LEGORACERS2 0x54a330
cUnk0x54a330* g_unk0x54a330;

// GLOBAL: LEGORACERS2 0x54a3dc
cObjectFactory* g_unk0x54a3dc;

// GLOBAL: LEGORACERS2 0x54a3e0
cObjectFactory* g_unk0x54a3e0;

// GLOBAL: LEGORACERS2 0x54a430
cObjectFactory* g_unk0x54a430;

// GLOBAL: LEGORACERS2 0x54a620
cObjectFactory* g_unk0x54a620;

// GLOBAL: LEGORACERS2 0x54aa94
cObjectFactory* g_unk0x54aa94;

// GLOBAL: LEGORACERS2 0x54aaa0
cObjectFactory* g_unk0x54aaa0;

// GLOBAL: LEGORACERS2 0x54ab28
cObjectFactory* g_unk0x54ab28;

// GLOBAL: LEGORACERS2 0x54aca4
cObjectFactory* g_unk0x54aca4;

// GLOBAL: LEGORACERS2 0x54acb8
cObjectFactory* g_unk0x54acb8;

// GLOBAL: LEGORACERS2 0x54accc
cObjectFactory* g_unk0x54accc;

// GLOBAL: LEGORACERS2 0x54af24
cObjectFactory* g_unk0x54af24;

// GLOBAL: LEGORACERS2 0x54af40
cObjectFactory* g_unk0x54af40;

// GLOBAL: LEGORACERS2 0x54aff4
cObjectFactory* g_unk0x54aff4;

// GLOBAL: LEGORACERS2 0x54b940
cObjectFactory* g_unk0x54b940;

// GLOBAL: LEGORACERS2 0x54b974
cObjectFactory* g_unk0x54b974;

// GLOBAL: LEGORACERS2 0x54b9ac
cObjectFactory* g_unk0x54b9ac;

// GLOBAL: LEGORACERS2 0x54b9cc
cObjectFactory* g_unk0x54b9cc;

// GLOBAL: LEGORACERS2 0x54b9d8
cObjectFactory* g_unk0x54b9d8;

// GLOBAL: LEGORACERS2 0x54b9dc
cObjectFactory* g_unk0x54b9dc;

// GLOBAL: LEGORACERS2 0x54b9e0
cObjectFactory* g_unk0x54b9e0;

// GLOBAL: LEGORACERS2 0x54b9e4
cObjectFactory* g_unk0x54b9e4;

// GLOBAL: LEGORACERS2 0x54ba5c
cObjectFactory* g_unk0x54ba5c;

// GLOBAL: LEGORACERS2 0x54ba8c
cObjectFactory* g_unk0x54ba8c;

// GLOBAL: LEGORACERS2 0x553888
char g_unk0x553888[0x80];

// GLOBAL: LEGORACERS2 0x5543f8
cUnk0x5543f8 g_unk0x5543f8;

// GLOBAL: LEGORACERS2 0x5790d0
float g_unk0x5790d0;

// GLOBAL: LEGORACERS2 0x579140
unsigned int g_unk0x579140;

// GLOBAL: LEGORACERS2 0x58b140
cUnk0x58b140 g_unk0x58b140;

// GLOBAL: LEGORACERS2 0x653114
HRESULT g_unk0x653114;

// GLOBAL: LEGORACERS2 0x679b6c
int g_unk0x679b6c;

// GLOBAL: LEGORACERS2 0x679b70
cLocalisation* g_unk0x679b70;

// GLOBAL: LEGORACERS2 0x679b74
cUnk0x679b74* g_unk0x679b74;

// GLOBAL: LEGORACERS2 0x679e30
sUnk0x679e30* g_unk0x679e30;

// GLOBAL: LEGORACERS2 0x679e34
cUnk0x535fa0* g_unk0x679e34;

// GLOBAL: LEGORACERS2 0x679e38
cUnk0x679e38* g_unk0x679e38;

// GLOBAL: LEGORACERS2 0x679ef0
sUnk0x679ef0* g_unk0x679ef0;

// GLOBAL: LEGORACERS2 0x679f88
cUnk0x679f88 g_unk0x679f88;

// GLOBAL: LEGORACERS2 0x679fe0
int g_unk0x679fe0;

// GLOBAL: LEGORACERS2 0x67a4a8
HINSTANCE g_unk0x67a4a8;

// STUB: LEGORACERS2 0x401410
cTypeId::cTypeId(int p_category)
{
	m_id = p_category << 8;
}

// STUB: LEGORACERS2 0x4047a0
int cUnk0x535fa0::FUN_004047a0(sUnk0x4f4eb0* p_object)
{
	return 0;
}

// STUB: LEGORACERS2 0x409190
sVec2::sVec2()
{
}

// STUB: LEGORACERS2 0x40b840
cUnk0x40b840::cUnk0x40b840()
{
	m_unk0x00 = 0;
}

// STUB: LEGORACERS2 0x431ef0
float sVec3::FUN_00431ef0(const sVec3& p_other) const
{
	return 0;
}

// STUB: LEGORACERS2 0x43dcd0
int FUN_0043dcd0()
{
	return 0;
}

// STUB: LEGORACERS2 0x479030
void cUnk0x5543f8::FUN_00479030()
{
}

// STUB: LEGORACERS2 0x493550
int cLR2App::VTable0x38(HWND p_hwnd, UINT p_msg, WPARAM p_wParam, LPARAM p_lParam)
{
	return 0;
}

// STUB: LEGORACERS2 0x49b5a0
void cLR2App::SetDisplayMode(const sDisplayMode* p_mode, int p_save)
{
}

// STUB: LEGORACERS2 0x49b5d0
void cLR2App::VTable0x00()
{
}

// STUB: LEGORACERS2 0x49b780
void cLR2App::VTable0x04()
{
}

// DirectShow base classes (strmbase) called by ctlutil.cpp / wxlist.cpp / mtype.cpp.
// combase.cpp
CBaseObject::CBaseObject(const TCHAR* pName) {}

// STUB: LEGORACERS2 0x4a03f0
CBaseObject::~CBaseObject() {}

CUnknown::CUnknown(const TCHAR* pName, LPUNKNOWN pUnk) : CBaseObject(pName), m_pUnknown(pUnk) {}

STDMETHODIMP CUnknown::NonDelegatingQueryInterface(REFIID riid, void** ppv)
{
	return 0;
}

// STUB: LEGORACERS2 0x4a04d0
STDMETHODIMP_(ULONG) CUnknown::NonDelegatingAddRef()
{
	return 0;
}

// STUB: LEGORACERS2 0x4a04f0
STDMETHODIMP_(ULONG) CUnknown::NonDelegatingRelease()
{
	return 0;
}

// STUB: LEGORACERS2 0x4a0530
STDAPI GetInterface(LPUNKNOWN pUnk, void** ppv)
{
	return 0;
}

// ctlutil.cpp
// STUB: LEGORACERS2 0x4a0c50
CBaseDispatch::~CBaseDispatch() {}

// STUB: LEGORACERS2 0x4a0de0
CMediaPosition::CMediaPosition(const TCHAR* name, LPUNKNOWN pUnk) : CUnknown(name, pUnk) {}

// STUB: LEGORACERS2 0x4a0e10
STDMETHODIMP CMediaPosition::NonDelegatingQueryInterface(REFIID riid, void** ppv)
{
	return 0;
}

// STUB: LEGORACERS2 0x4a0e60
STDMETHODIMP CMediaPosition::GetTypeInfoCount(UINT* pctinfo)
{
	return 0;
}

// STUB: LEGORACERS2 0x4a0e80
STDMETHODIMP CMediaPosition::GetTypeInfo(UINT itinfo, LCID lcid, ITypeInfo** pptinfo)
{
	return 0;
}

// STUB: LEGORACERS2 0x4a0eb0
STDMETHODIMP CMediaPosition::GetIDsOfNames(REFIID riid, OLECHAR** rgszNames, UINT cNames, LCID lcid, DISPID* rgdispid)
{
	return 0;
}

// STUB: LEGORACERS2 0x4a0ee0
STDMETHODIMP CMediaPosition::Invoke(
	DISPID dispidMember,
	REFIID riid,
	LCID lcid,
	WORD wFlags,
	DISPPARAMS* pdispparams,
	VARIANT* pvarResult,
	EXCEPINFO* pexcepinfo,
	UINT* puArgErr
)
{
	return 0;
}

// STUB: LEGORACERS2 0x4a0f60
CPosPassThru::CPosPassThru(const TCHAR* pName, LPUNKNOWN pUnk, HRESULT* phr, IPin* pPin)
	: CMediaPosition(pName, pUnk), m_pPin(pPin)
{
}

// STUB: LEGORACERS2 0x4a6020
void FUN_004a6020(float p_gravity)
{
}

// STUB: LEGORACERS2 0x4a6190
void FUN_004a6190()
{
}

// STUB: LEGORACERS2 0x4a6bb0
void cUnk0x54::FUN_004a6bb0(cUnk0x54* p_other, int p_flag)
{
}

// STUB: LEGORACERS2 0x4a6c30
void cUnk0x54::FUN_004a6c30(int p_flag)
{
}

// STUB: LEGORACERS2 0x4a80c0
int cModel::FUN_004a80c0(cFile* p_file, int p_tag, unsigned int p_size)
{
	return 0;
}

// STUB: LEGORACERS2 0x4a8140
void cModel::FUN_004a8140(const char* p_name, cFile* p_file, int p_unique, int p_unk)
{
}

// STUB: LEGORACERS2 0x4a9020
void cModel::FUN_004a9020()
{
}

// STUB: LEGORACERS2 0x4a9630
void cModel::FUN_004a9630(int p_a, int p_b, int p_c)
{
}

// STUB: LEGORACERS2 0x4a9750
void sModelResources::FUN_004a9750()
{
}

// STUB: LEGORACERS2 0x4a9770
void sModelResources::FUN_004a9770()
{
}

// STUB: LEGORACERS2 0x4a9880
void cUnk0x48::FUN_004a9880()
{
}

// STUB: LEGORACERS2 0x4a9d20
sVec3* cUnk0x48View::FUN_004a9d20()
{
	return 0;
}

// STUB: LEGORACERS2 0x4a9d90
void cUnk0x48::FUN_004a9d90(int)
{
}

// STUB: LEGORACERS2 0x4a9ff0
void cUnk0x48::FUN_004a9ff0(int)
{
}

// STUB: LEGORACERS2 0x4aa360
void cUnk0x48::FUN_004aa360(int)
{
}

// STUB: LEGORACERS2 0x4aa410
void cObject::FUN_004aa410(char* p_a, float* p_b, float* p_c, int p_d)
{
}

// STUB: LEGORACERS2 0x4aa530
void cObject::FUN_004aa530()
{
}

// STUB: LEGORACERS2 0x4aa8e0
void cObjectList::FUN_004aa8e0(float p_dt)
{
}

// STUB: LEGORACERS2 0x4ae010
void cDisplay::ResetTextureStages()
{
}

// STUB: LEGORACERS2 0x4aebb0
void cDisplay::FUN_004aebb0()
{
}

// STUB: LEGORACERS2 0x4aed00
int FUN_004aed00(LPDIRECTINPUTDEVICE8 p_device, HRESULT p_result, const char* p_what)
{
	return 0;
}

// STUB: LEGORACERS2 0x4aed30
int cInputManager::VTable0x04()
{
	return 0;
}

// STUB: LEGORACERS2 0x4b08a0
cSoundSample* cSoundManager::FUN_004b08a0(const char* p_file)
{
	return 0;
}

// STUB: LEGORACERS2 0x4b0a20
cSoundSample::cSoundSample()
{
}

// STUB: LEGORACERS2 0x4b0a40
void cSoundSample::FUN_004b0a40()
{
}

// STUB: LEGORACERS2 0x4b0a80
cSoundSample::~cSoundSample()
{
}

// STUB: LEGORACERS2 0x4b0a90
void cSoundSample::FUN_004b0a90()
{
}

// STUB: LEGORACERS2 0x4b0d80
void cSoundManager::FUN_004b0d80()
{
}

// STUB: LEGORACERS2 0x4b0df0
void cSoundManager::FUN_004b0df0(const sVec3* p_pos, sVec3* p_out)
{
}

// STUB: LEGORACERS2 0x4b0fa0
cSoundUnk0x34::cSoundUnk0x34()
{
}

// STUB: LEGORACERS2 0x4b0fc0
void cSoundUnk0x34::FUN_004b0fc0()
{
}

// STUB: LEGORACERS2 0x4b1000
cSoundUnk0x34::~cSoundUnk0x34()
{
}

// STUB: LEGORACERS2 0x4b78c0
int cLocalisation::FUN_004b78c0(int p_index, wchar_t** p_string)
{
	return 0;
}

// STUB: LEGORACERS2 0x4b7c70
void cUnk0x54a330::FUN_004b7c70(int)
{
}

// STUB: LEGORACERS2 0x4b8520
void cUnk0x54a330::FUN_004b8520(unsigned int* p_sec, unsigned int* p_usec, void* p_unk)
{
}

// STUB: LEGORACERS2 0x4b8570
unsigned int cUnk0x54a330RandomView::FUN_004b8570()
{
	return 0;
}

// STUB: LEGORACERS2 0x4b95e0
void FUN_004b95e0()
{
}

// STUB: LEGORACERS2 0x4ba370
float sUnk0x679ef0::FUN_004ba370(const sVec3* p_pos)
{
	return 0;
}

// STUB: LEGORACERS2 0x4bb850
void cUnk0x679f88::FUN_004bb850()
{
}

// Slot 7 of cGeneralStatic's cObject vtable; shared with several other object classes.
// STUB: LEGORACERS2 0x4bcef0
void cGeneralStatic::FUN_004a2fe0()
{
}

// STUB: LEGORACERS2 0x4bd900
void cRenderGroupCacheC::VTable0x04()
{
}

// STUB: LEGORACERS2 0x4bda20
void cUnk0x549dfcRenderGroupView::FUN_004bda20(sRenderGroupEntry* p_entry)
{
}

// STUB: LEGORACERS2 0x4bdf00
int cUnk0x549dfcView::FUN_004bdf00(sVec3* p_pos)
{
	return 0;
}

// STUB: LEGORACERS2 0x4bdf30
int cUnk0x549dfcView::FUN_004bdf30(float p_dist)
{
	return 0;
}

// STUB: LEGORACERS2 0x4bf6e0
void cDisplay::FUN_004bf6e0()
{
}

// STUB: LEGORACERS2 0x4c06d0
sUnk0x4c06d0* cUnk0x549dfcView::FUN_004c06d0(int p_id)
{
	return 0;
}

// STUB: LEGORACERS2 0x4d8460
void cUnk0x4d7eb0::FUN_004d8460(sVec3* p_a, sVec3* p_b, float p_c)
{
}

// GLOBAL: LEGORACERS2 0x55449c
sUnk0x55449c* g_unk0x55449c = 0;

// STUB: LEGORACERS2 0x473f80
void cEffectSpawner::FUN_00473f80(sVec3* p_pos, float p_scale)
{
}

// STUB: LEGORACERS2 0x473fb0
void cEffectSpawner::FUN_00473fb0(sVec3* p_pos, float p_a, float p_b, int p_c, sColour4 p_colour, float p_d)
{
}

// STUB: LEGORACERS2 0x4c0b70
int cUnk0x549dfc::FUN_004c0b70(const char* p_name, int p_a, int p_b, int p_c, int p_d)
{
	return 0;
}

// STUB: LEGORACERS2 0x4c0ee0
void cUnk0x549dfc::FUN_004c0ee0(int p_handle, int p_flag)
{
}

// STUB: LEGORACERS2 0x4c0910
void cUnk0x549dfc::FUN_004c0910()
{
}

// STUB: LEGORACERS2 0x4c14f0
void cUnk0x549dfcView::FUN_004c14f0(int p_flag)
{
}

// STUB: LEGORACERS2 0x4c3540
cUnk0x4c3540::cUnk0x4c3540(int p_a, sFileName* p_name, int p_b, int p_c, int p_d)
{
}

// STUB: LEGORACERS2 0x4c3db0
int sFont::FUN_004c3db0(int p_char, sOverlaySpriteDesc* p_quad, float* p_width)
{
	return 0;
}

// STUB: LEGORACERS2 0x4c3e30
void sFont::FUN_004c3e30(const wchar_t* p_text, int* p_length, float* p_width)
{
}

// STUB: LEGORACERS2 0x4c4fc0
int cUnk0x679b74::FUN_004c4fc0(int p_glyph, cOverlayText* p_text, sOverlaySpriteDesc* p_quad, float* p_width)
{
	return 0;
}

// STUB: LEGORACERS2 0x4c5090
float cUnk0x679b74::FUN_004c5090(int p_glyph, sFont* p_font)
{
	return 0;
}

// STUB: LEGORACERS2 0x4c50b0
int cUnk0x679b74::FUN_004c50b0(const wchar_t* p_text, int* p_length)
{
	return 0;
}

// STUB: LEGORACERS2 0x4c5100
const wchar_t* cUnk0x679b74::FUN_004c5100(int p_glyph)
{
	return 0;
}

// STUB: LEGORACERS2 0x4c5110
int cUnk0x679b74::FUN_004c5110(const wchar_t* p_text, int* p_length, wchar_t** p_out)
{
	return 0;
}

// STUB: LEGORACERS2 0x4c6e80
void cModel::FUN_004c6e80(cFile* p_file, int p_tag, unsigned int p_size)
{
}

// STUB: LEGORACERS2 0x4d78b0
cUnk0x4d7bc0::cUnk0x4d7bc0(cUnk0x505300* p_box)
{
}

// STUB: LEGORACERS2 0x4d7910
void cUnk0x4fa8f0::FUN_004d7910(cUnk0x505300* p_box)
{
}

// STUB: LEGORACERS2 0x4d7bc0
cUnk0x4d7bc0::~cUnk0x4d7bc0()
{
}

// STUB: LEGORACERS2 0x4d7be0
cUnk0x4d7bc0::cUnk0x4d7bc0(int p_source)
{
}

// STUB: LEGORACERS2 0x4d7eb0
cUnk0x4d7eb0::cUnk0x4d7eb0(int p_model, cUnk0x54* p_owner)
{
}

// STUB: LEGORACERS2 0x4d7fa0
cUnk0x4d7eb0::~cUnk0x4d7eb0()
{
}

// STUB: LEGORACERS2 0x4d7ff0
void cUnk0x4d7eb0::FUN_004d7ff0(int p_a, int p_b, int* p_c)
{
}

// STUB: LEGORACERS2 0x4d8110
void cUnk0x4d7eb0::FUN_004d8110()
{
}

// STUB: LEGORACERS2 0x4d8150
void cUnk0x4d7eb0::FUN_004d8150()
{
}

// STUB: LEGORACERS2 0x4d8300
void cUnk0x4d7eb0::FUN_004d8300(int p_a, int p_b, int p_c)
{
}

// STUB: LEGORACERS2 0x4d9160
void cDisplay::FUN_004d9160(cTexture* p_texture)
{
}

// STUB: LEGORACERS2 0x4da020
void cTexture::FUN_004da020()
{
}

// STUB: LEGORACERS2 0x4db9c0
void cDisplay::FUN_004db9c0()
{
}

// STUB: LEGORACERS2 0x4dc000
int cDisplay::FUN_004dc000()
{
	return 0;
}

// STUB: LEGORACERS2 0x4dc590
void cDisplay::FUN_004dc590(int p_value)
{
}

// STUB: LEGORACERS2 0x4dd240
void cUnk0x245e8::FUN_004dd240(int p_value)
{
}

// STUB: LEGORACERS2 0x4e1c80
int cMaterialList::FUN_004e1c80(int p_type)
{
	return 0;
}

// STUB: LEGORACERS2 0x4e67c0
void cObjectList::FUN_004e67c0(float p_time)
{
}

// STUB: LEGORACERS2 0x4e7f10
cUnk0x4e7f10::cUnk0x4e7f10(cModel* p_model, cFile* p_file)
{
}

// STUB: LEGORACERS2 0x4e8030
cUnk0x4e7f10::~cUnk0x4e7f10()
{
}

// STUB: LEGORACERS2 0x4ec2c0
void cDisplay::FUN_004ec2c0(int p_value)
{
}

// STUB: LEGORACERS2 0x4ee6d0
HWND FUN_004ee6d0()
{
	return 0;
}

// STUB: LEGORACERS2 0x4ee900
void cSoundManager::FUN_004ee900()
{
}

// STUB: LEGORACERS2 0x4eec30
void cSoundManager::FUN_004eec30()
{
}

// STUB: LEGORACERS2 0x4ef930
cSoundDriver0x4ef930::cSoundDriver0x4ef930(HWND p_hwnd)
{
}

// STUB: LEGORACERS2 0x4f04e0
cSoundDriver0x4f04e0::cSoundDriver0x4f04e0(HWND p_hwnd)
{
}

// STUB: LEGORACERS2 0x4f0aa0
cSoundDriver0x4f0aa0::cSoundDriver0x4f0aa0(HWND p_hwnd)
{
}

// STUB: LEGORACERS2 0x4f11a0
cObject* FUN_004f11a0(sName24 p_name)
{
	return 0;
}

// STUB: LEGORACERS2 0x4f11c0
int FUN_004f11c0(cObject* p_object)
{
	return 0;
}

// STUB: LEGORACERS2 0x4f11e0
void FUN_004f11e0(cObject* p_object, sVec3* p_pos)
{
}

// STUB: LEGORACERS2 0x4f12e0
float FUN_004f12e0()
{
	return 0;
}

// STUB: LEGORACERS2 0x4f1900
void cUnk0x249f4::FUN_004f1900(int p_flag)
{
}

// STUB: LEGORACERS2 0x4fa8f0
int cUnk0x4fa8f0::FUN_004fa8f0(cUnk0x4fa8f0* p_base)
{
	return 0;
}

// STUB: LEGORACERS2 0x4fab00
void cUnk0x4d7bc0::FUN_004fab00(cUnk0x4fa8f0* p_buffer, int* p_offset, int p_size)
{
}

// STUB: LEGORACERS2 0x4fb550
cUnk0x4fb610::cUnk0x4fb610(const sVec3* p_a, const sVec3* p_b)
{
}

// STUB: LEGORACERS2 0x4fb610
cUnk0x4fb610::cUnk0x4fb610(const sVec3* p_centre, float p_radius)
{
}

// STUB: LEGORACERS2 0x4fb680
cUnk0x4fb610::~cUnk0x4fb610()
{
}

// STUB: LEGORACERS2 0x505300
cUnk0x505300::cUnk0x505300()
{
}

// STUB: LEGORACERS2 0x506e60
void cUnk0x505300::FUN_00506e60(int p_a, int p_b, int p_c, int p_d)
{
}

// STUB: LEGORACERS2 0x5073a0
cUnk0x5073a0::cUnk0x5073a0(int p_count)
{
}

// STUB: LEGORACERS2 0x5075a0
cUnk0x537528::cUnk0x537528(cUnk0x5073a0* p_pool, int p_compare)
{
}

// STUB: LEGORACERS2 0x5075e0
int cUnk0x537528::FUN_005075e0(void* p_item)
{
	return 0;
}

// STUB: LEGORACERS2 0x507670
void cUnk0x537528::VTable0x04()
{
}

// STUB: LEGORACERS2 0x507720
void cUnk0x537528::FUN_00507720(void* p_item)
{
}

// STUB: LEGORACERS2 0x507770
int cUnk0x537528::FUN_00507770(int p_node)
{
	return 0;
}

// STUB: LEGORACERS2 0x507780
int* cUnk0x537528::FUN_00507780(void* p_item)
{
	return 0;
}

// STUB: LEGORACERS2 0x507ca0
void cUnk0x507ca0::FUN_00507ca0(int p_a)
{
}

// STUB: LEGORACERS2 0x507d10
cUnk0x507d10::cUnk0x507d10(int p_count, cUnk0x5073a0* p_pool, cUnk0x537084* p_list)
{
}

// STUB: LEGORACERS2 0x507d60
void cUnk0x507d10::FUN_00507d60()
{
}

// STUB: LEGORACERS2 0x507e10
int cUnk0x507d10::FUN_00507e10(cUnk0x4fb610* p_volume, int p_a)
{
	return 0;
}

// STUB: LEGORACERS2 0x507e60
int cUnk0x507d10::FUN_00507e60(cUnk0x4fb610* p_volume, sVec3* p_start, sVec3* p_dir, sUnk0x4f53e0* p_result)
{
	return 0;
}

// STUB: LEGORACERS2 0x508330
void cUnk0x507d10::FUN_00508330(cUnk0x4fb610* p_item)
{
}

// STUB: LEGORACERS2 0x5083e0
void cUnk0x507ca0::FUN_005083e0(cUnk0x4fb610* p_item)
{
}

// STUB: LEGORACERS2 0x508690
cUnk0x508690::cUnk0x508690(int p_a, sVec3* p_b, float p_c, int p_d, cUnk0x5073a0* p_pool)
{
}

// STUB: LEGORACERS2 0x508740
void cUnk0x508690::FUN_00508740(cUnk0x4fb610* p_item)
{
}

// STUB: LEGORACERS2 0x508840
void cUnk0x508690::FUN_00508840(cUnk0x4fb610* p_item)
{
}

// STUB: LEGORACERS2 0x508890
void cUnk0x508690::FUN_00508890(cUnk0x4fb610* p_item)
{
}

// STUB: LEGORACERS2 0x5088b0
void cUnk0x508690::FUN_005088b0(cUnk0x507d10* p_other)
{
}

// STUB: LEGORACERS2 0x5088f0
int cUnk0x508690::FUN_005088f0(cUnk0x4fb610* p_volume, sVec3* p_start, sVec3* p_dir, sUnk0x4f53e0* p_result)
{
	return 0;
}

// Placeholder virtual functions (unannotated, see above).

int cUnk0x54::VTable0x00(int)
{
	return 0;
}
void cUnk0x54::VTable0x04() {}
void cUnk0x54::VTable0x08() {}
void cUnk0x54::VTable0x0c() {}
void cUnk0x54::VTable0x10() {}
void cUnk0x54::VTable0x14() {}
void cUnk0x54::VTable0x18() {}
void cUnk0x54::VTable0x1c() {}
void cUnk0x54::VTable0x20() {}
void cUnk0x54::VTable0x24() {}
void cUnk0x54::VTable0x28() {}
void cUnk0x54::VTable0x2c() {}
void cUnk0x54::VTable0x30() {}
void cUnk0x54::VTable0x34() {}
void cUnk0x54::VTable0x38() {}
void cUnk0x54::VTable0x3c() {}
void cUnk0x54::VTable0x40() {}

// cLR2App slots whose functions (0x479030, 0x486a70) are shared with other classes.
void cLR2App::VTable0x44() {}
void cLR2App::VTable0x48() {}
int cLR2App::VTable0x7c()
{
	return 1;
}


void cUnk0x507ca0::VTable0x00() {}
void cUnk0x507ca0::VTable0x04(int p_a) {}

cSoundDriver::~cSoundDriver() {}
void cSoundDriver::VTable0x04() {}
void cSoundDriver::VTable0x08() {}
void cSoundDriver::VTable0x0c() {}
void cSoundDriver::VTable0x10(int* p_data) {}
LPDIRECTSOUNDBUFFER cSoundDriver::VTable0x14(int p_data)
{
	return 0;
}
void cSoundDriver::VTable0x18(void* p_voice) {}
void cSoundDriver::VTable0x1c() {}
void cSoundDriver::VTable0x20() {}
void cSoundDriver::VTable0x24(LPDIRECTSOUNDBUFFER p_buffer, int p_loop) {}
void cSoundDriver::VTable0x28(LPDIRECTSOUNDBUFFER p_buffer) {}
int cSoundDriver::VTable0x2c(LPDIRECTSOUNDBUFFER p_buffer)
{
	return 0;
}
void cSoundDriver::VTable0x30(LPDIRECTSOUNDBUFFER p_buffer, int p_frequency) {}
void cSoundDriver::VTable0x34(LPDIRECTSOUNDBUFFER p_buffer) {}
void cSoundDriver::VTable0x38(void* p_voice) {}

void cObject::VTable0x08() {}
void cObject::VTable0x0c() {}
int cObject::VTable0x14()
{
	return 0;
}
int cObject::VTable0x18(float p_time)
{
	return 0;
}


// ---------------------------------------------------------------------------
// Weapon units (stealth.cpp, slizerdisk.cpp)
// ---------------------------------------------------------------------------

// GLOBAL: LEGORACERS2 0x52f2d0
extern const float g_unk0x52f2d0;
const float g_unk0x52f2d0 = 1.0f;
// GLOBAL: LEGORACERS2 0x52f2d4
extern const float g_unk0x52f2d4;
const float g_unk0x52f2d4 = -1.0f;
// GLOBAL: LEGORACERS2 0x52f2f0
extern const float g_unk0x52f2f0;
const float g_unk0x52f2f0 = 0.0f;
// GLOBAL: LEGORACERS2 0x52f3e4
extern const float g_unk0x52f3e4;
const float g_unk0x52f3e4 = 10.0f;
// GLOBAL: LEGORACERS2 0x52f3f8
extern const float g_unk0x52f3f8;
const float g_unk0x52f3f8 = 0.8f;
// GLOBAL: LEGORACERS2 0x52f408
extern const float g_unk0x52f408;
const float g_unk0x52f408 = 0.5f;
// GLOBAL: LEGORACERS2 0x52f440
extern const float g_unk0x52f440;
const float g_unk0x52f440 = 3.0f;
// GLOBAL: LEGORACERS2 0x52f49c
extern const float g_unk0x52f49c;
const float g_unk0x52f49c = 0.25f;
// GLOBAL: LEGORACERS2 0x52f7a4
extern const float g_unk0x52f7a4;
const float g_unk0x52f7a4 = -0.25f;
// GLOBAL: LEGORACERS2 0x52f89c
extern const float g_unk0x52f89c;
const float g_unk0x52f89c = 255.0f;
// GLOBAL: LEGORACERS2 0x52fb14
extern const float g_unk0x52fb14;
const float g_unk0x52fb14 = -0.5f;
// GLOBAL: LEGORACERS2 0x53156c
extern const float g_unk0x53156c;
const float g_unk0x53156c = 30.0f;
// GLOBAL: LEGORACERS2 0x5790d4
float g_unk0x5790d4;
// GLOBAL: LEGORACERS2 0x5544a4
cUnk0x5544a4* g_unk0x5544a4 = 0;
// GLOBAL: LEGORACERS2 0x577030
sName24 g_unk0x577030;
// GLOBAL: LEGORACERS2 0x577048
sName24 g_unk0x577048;

cMobileBody::cMobileBody(cObject* p_owner, sPlacementDesc* p_desc)
{
}
void cMobileBody::FUN_0042f210() {}
void cMobileBody::FUN_0042f230() {}
int cMobileBody::FUN_00403920()
{
	return 1;
}
void cMobileBody::FUN_004a6460() {}
void cMobileBody::FUN_00403930(int) {}
sVec3* cMobileBody::FUN_0042f2b0()
{
	return 0;
}
sQuat* cMobileBody::FUN_0042f2d0()
{
	return 0;
}
void cMobileBody::FUN_0042f2f0() {}
void cMobileBody::FUN_0042f310(sVec3* p_pos) {}
void cMobileBody::FUN_0042f350() {}
void cMobileBody::FUN_00496120() {}
void cMobileBody::FUN_00433480() {}
void cMobileBody::FUN_00433490() {}
int cMobileBody::FUN_00403900(int)
{
	return 0;
}
void cMobileBody::FUN_00403930b(int) {}
void cMobileBody::FUN_004038e0(int, int) {}
void cMobileBody::FUN_0042f190() {}
void cMobileBody::FUN_0042f1d0() {}
void cMobileBody::FUN_0042f240() {}

// STUB: LEGORACERS2 0x4bce10
cGeneralMobile::cGeneralMobile(cTypeId p_type, sGeneralMobileDesc* p_desc)
	: cObject(p_type, p_desc, 0), cMobileBody(this, &p_desc->m_placement)
{
}

// STUB: LEGORACERS2 0x4bcea0
cGeneralMobile::~cGeneralMobile()
{
}

// STUB: LEGORACERS2 0x4bced0
void cGeneralMobile::FUN_004a2f10()
{
}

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
void cGeneralMobile::VTable0x4c(int)
{
}

// Same address as cGeneralStatic::FUN_004a2fe0 (0x4bcef0); not annotated twice.
void cGeneralMobile::FUN_004a2fe0()
{
}

// STUB: LEGORACERS2 0x481470
int cWeapon::VTable0x18(float p_time)
{
	return 0;
}
// STUB: LEGORACERS2 0x481410
void cWeapon::FUN_004a2f10()
{
}
// STUB: LEGORACERS2 0x451be0
void cWeapon::FUN_004a2fe0()
{
}
// STUB: LEGORACERS2 0x4813c0
cWeapon::cWeapon(sGeneralMobileDesc* p_desc) : cGeneralMobile(11, p_desc)
{
	m_unk0x184 = 0;
}
int cWeapon::VTable0x50()
{
	return 0;
}
float cWeapon::VTable0x54()
{
	return 0;
}
// STUB: LEGORACERS2 0x4814b0
void cWeapon::VTable0x58(int)
{
}
void cWeapon::VTable0x5c() {}
// STUB: LEGORACERS2 0x481500
// STUB: LEGORACERS2 0x481500
void cWeapon::VTable0x60() {}
int cWeapon::VTable0x64(float)
{
	return 0;
}

// STUB: LEGORACERS2 0x490130
cStealthVictim* cUnk0x5544a4::FUN_00490130(int p_a)
{
	return 0;
}

// STUB: LEGORACERS2 0x481570
void cStealthVictim::FUN_00481570(cWeaponOwner* p_owner)
{
}

// STUB: LEGORACERS2 0x481540
int cStealthVictim::FUN_00481540()
{
	return 0;
}

sSlizerVecPair::sSlizerVecPair()
{
}

// STUB: LEGORACERS2 0x44a4f0
cWeaponOwner::sUnk0x44a4f0* cWeaponOwner::FUN_0044a4f0(int p_a)
{
	return 0;
}

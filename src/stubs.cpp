// Placeholder definitions for functions that decompiled code calls but that are not decompiled
// yet. The // STUB: addresses let reccmp resolve call targets; the bodies are dummies. Remove a
// stub (and move its declaration out of stubs.h) when the real function is decompiled.
//
// Virtual functions of placeholder classes are left unannotated: they are only reached through
// vtables, and many of the original slots point at shared trivial functions (0x4038d0 ...).

#include "aiinput.h"
#include "aisupervisor.h"
#include "carai.h"
#include "app.h"
#include "checkpoint.h"
#include "collisionupdate.h"
#include "controller.h"
#include "display.h"
#include "enginefactoryrefs.h"
#include "collision.h"
#include "factoryrefs.h"
#include "file.h"
#include "flare.h"
#include "foyerhotspot.h"
#include "generalstatic.h"
#include "hullmodel.h"
#include "camera.h"
#include "carbuilderbrick.h"
#include "uniquebricks.h"
#include "screenshot.h"
#include "inputtail.h"
#include "localisation.h"
#include "minifigfactory.h"
#include "modelinstance.h"
#include "model.h"
#include "objectfactory.h"
#include "objectlist.h"
#include "overlay.h"
#include "profile.h"
#include "random.h"
#include "rendergroupcache.h"
#include "renderstate.h"
#include "soundmanager.h"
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

// LIBRARY: LEGORACERS2 0x51a19b
// _atol

// LIBRARY: LEGORACERS2 0x51ab6e
// _malloc

// LIBRARY: LEGORACERS2 0x51aca8
// _free

// LIBRARY: LEGORACERS2 0x51adc0
// _strstr

// LIBRARY: LEGORACERS2 0x524e20
// __itoa

// LIBRARY: LEGORACERS2 0x524eb0
// __strcmpi

// LIBRARY: LEGORACERS2 0x524f80
// __strnicmp

// LIBRARY: LEGORACERS2 0x52e00a
// __strlwr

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

// GLOBAL: LEGORACERS2 0x549e80
cControllerInputManager* g_unk0x549e80;

// GLOBAL: LEGORACERS2 0x549fbc
cControllerSync* g_unk0x549fbc;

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

// GLOBAL: LEGORACERS2 0x55447c
cUnk0x55447c* g_unk0x55447c;

// GLOBAL: LEGORACERS2 0x554494
cUnk0x554494* g_unk0x554494;

// GLOBAL: LEGORACERS2 0x55449c
cUnk0x55449c* g_unk0x55449c;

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
cContactBuffer* g_unk0x679e30;

// GLOBAL: LEGORACERS2 0x679e34
cUnk0x535fa0* g_unk0x679e34;

// GLOBAL: LEGORACERS2 0x6ff034
sVec3* g_unk0x6ff034;

// GLOBAL: LEGORACERS2 0x6ff038
sVec3* g_unk0x6ff038;

// GLOBAL: LEGORACERS2 0x6ff03c
cUnk0x4d7eb0* g_unk0x6ff03c;

// GLOBAL: LEGORACERS2 0x6ff040
cUnk0x4d7eb0* g_unk0x6ff040;

// GLOBAL: LEGORACERS2 0x679e38
cUnk0x679e38* g_unk0x679e38;

// GLOBAL: LEGORACERS2 0x679fe0
int g_unk0x679fe0;

// Frame time (camera.cpp). Provisional.
// GLOBAL: LEGORACERS2 0x5790d4
float g_unk0x5790d4;

// Direct3D device (screenshot.cpp); inside the display object at 0x58b140. Provisional.
// GLOBAL: LEGORACERS2 0x58b8f0
IDirect3DDevice8* g_unk0x58b8f0;

// GLOBAL: LEGORACERS2 0x67bafc
cUnk0x67bafc* g_unk0x67bafc;

// STUB: LEGORACERS2 0x401410
cTypeId::cTypeId(int p_category)
{
	m_id = p_category << 8;
}

// STUB: LEGORACERS2 0x4037b0
void cCarBuilderBrick::FUN_004037b0(int p_a, int p_b, cModel* p_model)
{
}

// STUB: LEGORACERS2 0x4037e0
cModel* cCarBuilderBrick::FUN_004037e0()
{
	return 0;
}

// STUB: LEGORACERS2 0x4037f0
void cCarBuilderBrick::FUN_004037f0(const sVec3* p_delta)
{
}

// STUB: LEGORACERS2 0x403850
void cCarBuilderBrick::FUN_00403850(const sVec3* p_pos)
{
}

// STUB: LEGORACERS2 0x4047a0
int cUnk0x535fa0::FUN_004047a0(sUnk0x4f4eb0* p_object)
{
	return 0;
}

// STUB: LEGORACERS2 0x404a40
void cUniqueBricks::FUN_00404a40(int p_a)
{
}

// STUB: LEGORACERS2 0x404e00
void cUniqueBricks::FUN_00404e00()
{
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

// STUB: LEGORACERS2 0x434150
float cUnk0x679f88::FUN_00434150()
{
	return 0;
}

// STUB: LEGORACERS2 0x43a410
void cUnk0x55447c::FUN_0043a410(cFoyerHotSpot* p_spot)
{
}

// STUB: LEGORACERS2 0x43a420
void cUnk0x55447c::FUN_0043a420(cFoyerHotSpot* p_spot)
{
}

// STUB: LEGORACERS2 0x43d230
void sVec3Sub::FUN_0043d230(const sVec3& p_other)
{
}

// STUB: LEGORACERS2 0x43dcd0
int FUN_0043dcd0()
{
	return 0;
}

// STUB: LEGORACERS2 0x43f200
void sVec3Ext::FUN_0043f200(const sVec3& p_other)
{
}

// STUB: LEGORACERS2 0x44db00
int cUnk0x554494::FUN_0044db00(const char* p_name, int* p_result)
{
	return 0;
}

// STUB: LEGORACERS2 0x44dcf0
int cUnk0x554494::FUN_0044dcf0(const char* p_name, int* p_result)
{
	return 0;
}

// STUB: LEGORACERS2 0x44dec0
int cUnk0x554494::FUN_0044dec0(const char* p_name)
{
	return 0;
}

// STUB: LEGORACERS2 0x44e420
sMiniFigDesc::sMiniFigDesc(int p_a, int p_b, int p_c, int p_d, int p_e, const sName24& p_name)
{
}

// STUB: LEGORACERS2 0x44f450
cMiniFig::cMiniFig(sMiniFigDesc* p_desc) : cObject(10, (sObjectDesc*) p_desc, 0)
{
}

// STUB: LEGORACERS2 0x477170
int cUnk0x477170::FUN_00477170(sFlareDesc* p_desc)
{
	return 0;
}

// STUB: LEGORACERS2 0x477350
void cUnk0x477170::FUN_00477350(int p_handle)
{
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

// STUB: LEGORACERS2 0x4a6070
cMobileBody::cMobileBody(cObject* p_owner, sUnk0x535398Desc* p_desc)
{
}

// STUB: LEGORACERS2 0x4a6190
void FUN_004a6190()
{
}

// STUB: LEGORACERS2 0x4a61d0
void cMobileBody::FUN_004a61d0(cObject* p_owner)
{
}

// STUB: LEGORACERS2 0x4a6620
int cMobileBody::FUN_004a6620()
{
	return 0;
}

// STUB: LEGORACERS2 0x4a67b0
int cMobileBody::FUN_004a67b0()
{
	return 0;
}

// STUB: LEGORACERS2 0x4a6a60
void cUnk0x54::FUN_004a6a60()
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

// STUB: LEGORACERS2 0x4a6e00
sVec3* cMobileBody::FUN_004a6e00()
{
	return 0;
}

// STUB: LEGORACERS2 0x4a6ec0
void cUnk0x54::FUN_004a6ec0(sVec3* p_out)
{
}

// STUB: LEGORACERS2 0x4a6ff0
sMatrix33* cMobileBody::FUN_004a6ff0()
{
	return 0;
}

// STUB: LEGORACERS2 0x4a7040
sQuat* cMobileBody::FUN_004a7040()
{
	return 0;
}

// STUB: LEGORACERS2 0x4a70c0
void cMobileBody::FUN_004a70c0(const sVec3* p_pos)
{
}

// STUB: LEGORACERS2 0x4a7130
void cMobileBody::FUN_004a7130(const sQuat* p_rot)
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

// STUB: LEGORACERS2 0x4b8f40
void cUnk0x54a330::FUN_004b8f40(int p_paused)
{
}

// STUB: LEGORACERS2 0x4b95e0
void FUN_004b95e0()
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

// STUB: LEGORACERS2 0x4c0910
void cUnk0x549dfc::FUN_004c0910()
{
}

// STUB: LEGORACERS2 0x4c0ee0
void cUnk0x549dfcView::FUN_004c0ee0(int p_id, int p_flag)
{
}

// STUB: LEGORACERS2 0x4c1050
void cUnk0x549dfcView::FUN_004c1050(int p_id)
{
}

// STUB: LEGORACERS2 0x4c14f0
void cUnk0x549dfcView::FUN_004c14f0(int p_flag)
{
}

// STUB: LEGORACERS2 0x4c1930
int cLapTimer::FUN_004c1930()
{
	return 0;
}

// STUB: LEGORACERS2 0x4c1a10
cLapTimerManager::cLapTimerManager(const sObjectDescHeader& p_desc) : cObject(9, 0, 0)
{
}

// STUB: LEGORACERS2 0x4c1be0
cLapTimer* cLapTimerManager::FUN_004c1be0(int p_laps, int p_a)
{
	return 0;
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

// STUB: LEGORACERS2 0x4c4140
void sUnk0x4faef0Owner::FUN_004c4140(int p_a)
{
}

// STUB: LEGORACERS2 0x4c41a0
void sUnk0x4faef0Owner::FUN_004c41a0(int p_a)
{
}

// STUB: LEGORACERS2 0x4c4cb0
void sUnk0x4faef0Owner::FUN_004c4cb0(cUnk0x4faef0* p_hull, void* p_a, int p_b)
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

// STUB: LEGORACERS2 0x4c5bb0
void cModel::FUN_004c5bb0(int p_a, int p_b)
{
}

// STUB: LEGORACERS2 0x4c6c90
void cModel::FUN_004c6c90()
{
}

// STUB: LEGORACERS2 0x4c6d60
void cUnk0x38::FUN_004c6d60(cUnk0x38* p_other)
{
}

// STUB: LEGORACERS2 0x4c6e80
void cModel::FUN_004c6e80(cFile* p_file, int p_tag, unsigned int p_size)
{
}

// STUB: LEGORACERS2 0x4d3a60
void cUnk0x67bafc::FUN_004d3a60(cCamera* p_camera)
{
}

// STUB: LEGORACERS2 0x4d40a0
void cUnk0x4d40a0::FUN_004d40a0(sVec3* p_pos, float p_a, unsigned char* p_b)
{
}

// STUB: LEGORACERS2 0x4d6160
int sUnk0x4faef0Owner::FUN_004d6160(float* p_a, float* p_end, float* p_t, float* p_out1, float* p_out2)
{
	return 0;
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

// STUB: LEGORACERS2 0x4e89e0
void FUN_004e89e0(sVec3* p_from, sVec3* p_dir, float p_head, float p_length)
{
}

// STUB: LEGORACERS2 0x4e8b40
void FUN_004e8b40(sColour* p_colour)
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

// STUB: LEGORACERS2 0x4f13e0
cUnk0x249f4::cUnk0x249f4(const char* p_file, int p_loop, LPDIRECTSOUND p_dsound)
{
}

// STUB: LEGORACERS2 0x4f1470
cUnk0x249f4::~cUnk0x249f4()
{
}

// STUB: LEGORACERS2 0x4f1860
void cUnk0x249f4::FUN_004f1860(int p_a, int p_b)
{
}

// STUB: LEGORACERS2 0x4f1900
void cUnk0x249f4::FUN_004f1900(int p_flag)
{
}

// STUB: LEGORACERS2 0x4f19b0
void cUnk0x249f4::FUN_004f19b0()
{
}

// STUB: LEGORACERS2 0x4f1d10
void cUnk0x249f4::FUN_004f1d10(const char* p_file)
{
}

// STUB: LEGORACERS2 0x4f1d40
void cUnk0x249f4::FUN_004f1d40(float p_volume)
{
}

// STUB: LEGORACERS2 0x4f2110
cUnk0x4f2110::cUnk0x4f2110(int p_a, LPDIRECTSOUND p_dsound, int p_b, int p_c)
{
}

// STUB: LEGORACERS2 0x4f2250
cUnk0x4f2110::~cUnk0x4f2110()
{
}

// STUB: LEGORACERS2 0x4f2450
void cUnk0x4f2110::FUN_004f2450(int p_a, int p_b)
{
}

// STUB: LEGORACERS2 0x4f24e0
void cUnk0x4f2110::FUN_004f24e0()
{
}

// STUB: LEGORACERS2 0x4f2560
void cUnk0x4f2110::FUN_004f2560(int p_a)
{
}

// STUB: LEGORACERS2 0x4f2590
int cUnk0x4f2110::FUN_004f2590()
{
	return 0;
}

// STUB: LEGORACERS2 0x4f50e0
cUnk0x4f50e0::cUnk0x4f50e0()
{
}

// STUB: LEGORACERS2 0x4f8da0
void FUN_004f8da0(
	float p_x0,
	float p_z0,
	float p_x1,
	float p_z1,
	float p_originX,
	float p_originZ,
	float p_sizeX,
	float p_sizeZ,
	int p_cellsX,
	int p_cellsZ,
	int (*p_callback)(int, int)
)
{
}

// STUB: LEGORACERS2 0x4f90e0
int FUN_004f90e0(int p_n)
{
	return 0;
}

// STUB: LEGORACERS2 0x4f9100
cUnk0x4f9100::cUnk0x4f9100()
{
}

// STUB: LEGORACERS2 0x4f9110
cUnk0x4f9100::cUnk0x4f9100(int p_source)
{
}

// STUB: LEGORACERS2 0x4f9150
void cUnk0x4f9100::FUN_004f9150()
{
}

// STUB: LEGORACERS2 0x4f91f0
sVec3* cUnk0x4f9100::FUN_004f91f0(sVec3* p_out)
{
	return p_out;
}

// STUB: LEGORACERS2 0x4f9340
sVec3* cUnk0x4f9100::FUN_004f9340(sVec3* p_out)
{
	return p_out;
}

// STUB: LEGORACERS2 0x4f9490
void cUnk0x4f9100::FUN_004f9490(int p_a, int p_b, int p_c, int p_d)
{
}

// STUB: LEGORACERS2 0x4f9640
cUnk0x4f9100::~cUnk0x4f9100()
{
}

// STUB: LEGORACERS2 0x4f96a0
int cUnk0x4f9100::FUN_004f96a0(cUnk0x4f9100* p_other)
{
	return 0;
}

// STUB: LEGORACERS2 0x4fa210
int cUnk0x4f9100::FUN_004fa210(sVec3* p_start, sVec3* p_dir, sUnk0x4d81b0* p_out)
{
	return 0;
}

// STUB: LEGORACERS2 0x4fa2b0
int cUnk0x4f9100::FUN_004fa2b0(cUnk0x505300* p_box, sContact* p_out)
{
	return 0;
}

// STUB: LEGORACERS2 0x4fb680
sCollisionEntry::~sCollisionEntry()
{
}

// STUB: LEGORACERS2 0x503340
float FUN_00503340(float p_volume)
{
	return 0;
}

// STUB: LEGORACERS2 0x503390
void FUN_00503390(void* p_dst, const void* p_src, unsigned int p_size)
{
}

// STUB: LEGORACERS2 0x5033c0
void FUN_005033c0(void* p_dst, unsigned int p_size)
{
}

// STUB: LEGORACERS2 0x505300
cUnk0x505300::cUnk0x505300()
{
}

// STUB: LEGORACERS2 0x5069e0
void sUnk0x5069e0Obj::FUN_005069e0(sUnk0x4faea0Arg* p_out)
{
}

// STUB: LEGORACERS2 0x506e60
void cUnk0x505300::FUN_00506e60(int p_a, int p_b, int p_c, int p_d)
{
}

// STUB: LEGORACERS2 0x508ee0
void cUnk0x4fa9a0::FUN_00508ee0()
{
}

// STUB: LEGORACERS2 0x50b4a0
int sHullTriangle::FUN_0050b4a0(float* p_sphere, float p_dist, int p_arg)
{
	return 0;
}

// STUB: LEGORACERS2 0x50bfd0
int sHullTriangle::FUN_0050bfd0(void* p_a, void* p_b, void* p_c)
{
	return 0;
}

// STUB: LEGORACERS2 0x50c410
int sHullTriangle::FUN_0050c410(void* p_a, int p_arg)
{
	return 0;
}

// Placeholder virtual functions (unannotated, see above).

void cUnk0x54::VTable0x0c() {}
void cUnk0x54::VTable0x20(const sVec3* p_pos) {}
void cUnk0x54::VTable0x24() {}

// cLR2App slots whose functions (0x479030, 0x486a70) are shared with other classes.
void cLR2App::VTable0x44() {}
void cLR2App::VTable0x48() {}
int cLR2App::VTable0x7c()
{
	return 1;
}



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

// 0x479030 (the shared bare ret, annotated on cUnk0x5543f8 above).
void cControllerRecord::FUN_00479030() {}

// Slot 7 of cGeneralStatic's cObject vtable. The original linker folded it with the identical
// cGeneralMobile::FUN_004a2fe0 (0x4bcef0, generalmobile.cpp), so it is not annotated here.
void cGeneralStatic::FUN_004a2fe0()
{
	cObject::FUN_004a2fe0();
	m_unk0x48->FUN_004a9b40();
}

// The 0x479030 copy (empty, shared): not annotated twice.
cUnk0x67a090::~cUnk0x67a090()
{
}

// cMobileBody's virtual functions that are not inline (placeholders, unannotated).
int cMobileBody::VTable0x00(int p_a)
{
	return 0;
}
int cMobileBody::VTable0x04()
{
	return 0;
}
int cMobileBody::VTable0x08()
{
	return 0;
}
void cMobileBody::VTable0x0c(int p_a, int p_b, int p_c) {}
void cMobileBody::VTable0x10(int p_a) {}
int cMobileBody::VTable0x28()
{
	return 0;
}
int cMobileBody::VTable0x20()
{
	return 0;
}
int cMobileBody::VTable0x24()
{
	return 0;
}
int cMobileBody::VTable0x34(int p_a)
{
	return 0;
}
void cMobileBody::VTable0x38(int p_a) {}
void cMobileBody::VTable0x3c(int p_a, int p_b) {}
void cMobileBody::VTable0x44(sVec3* p_pos, sQuat* p_rot) {}
void cMobileBody::VTable0x4c() {}

// 0x409190 (the shared empty constructor) is annotated as sVec2::sVec2.
sVec3C::sVec3C() {}

// 0x479030 again (shared bare ret).
sRacerProgress::~sRacerProgress() {}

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


// STUB: LEGORACERS2 0x427470
sAIInput::sAIInput() {}

// Globals of the AI units (0x4483b0 and 0x455ae0).
// GLOBAL: LEGORACERS2 0x554450
int g_unk0x554450;

// GLOBAL: LEGORACERS2 0x554474
sAIMode* g_unk0x554474;

// GLOBAL: LEGORACERS2 0x5544a4
cAIEvents* g_unk0x5544a4;

// GLOBAL: LEGORACERS2 0x53e3c0
sAIGame* g_unk0x53e3c0;

// GLOBAL: LEGORACERS2 0x554484
cAIHud* g_unk0x554484;

// GLOBAL: LEGORACERS2 0x5544b4
cAIOverlay* g_unk0x5544b4;

// GLOBAL: LEGORACERS2 0x56ec44
float g_unk0x56ec44;

// GLOBAL: LEGORACERS2 0x56ec48
float g_unk0x56ec48;

// GLOBAL: LEGORACERS2 0x56ec4c
cAIObject* g_unk0x56ec4c;

// GLOBAL: LEGORACERS2 0x576f50
sName24 g_unk0x576f50;

// GLOBAL: LEGORACERS2 0x576f68
sName24 g_unk0x576f68;

// GLOBAL: LEGORACERS2 0x576f80
sName24 g_unk0x576f80;

// GLOBAL: LEGORACERS2 0x576f98
sName24 g_unk0x576f98;

// GLOBAL: LEGORACERS2 0x576fc8
sName24 g_unk0x576fc8;

// GLOBAL: LEGORACERS2 0x576fe0
sName24 g_unk0x576fe0;

// GLOBAL: LEGORACERS2 0x576ff8
sName24 g_unk0x576ff8;

// GLOBAL: LEGORACERS2 0x577010
sName24 g_unk0x577010;

// GLOBAL: LEGORACERS2 0x577030
sName24 g_unk0x577030;

// GLOBAL: LEGORACERS2 0x577048
sName24 g_unk0x577048;

// GLOBAL: LEGORACERS2 0x577060
sName24 g_unk0x577060;

// GLOBAL: LEGORACERS2 0x577078
sName24 g_unk0x577078;

// STUB: LEGORACERS2 0x490130
cAIEntity* cAIEvents::FUN_00490130(void* p_key)
{
	return 0;
}

// STUB: LEGORACERS2 0x4b6930
void cCarAIPaths::FUN_004b6930(sCarAITrack** p_track, int* p_index, sVec3* p_pos) {}

// STUB: LEGORACERS2 0x409fe0
void cAIRegistry::FUN_00409fe0(cObject* p_object) {}

// STUB: LEGORACERS2 0x45e9b0
void cAIRegistry::FUN_0045e9b0(cUnk0x48* p_model, int p_fade) {}

// STUB: LEGORACERS2 0x489970
void cAIManager::FUN_00489970(void* p_a, int p_flag) {}

// STUB: LEGORACERS2 0x4b61f0
cAIEntity* cAIManager::FUN_004b61f0(void* p_key)
{
	return 0;
}

// STUB: LEGORACERS2 0x4b61b0
void cAIManager::FUN_004b61b0(void* p_a, void* p_b) {}

// STUB: LEGORACERS2 0x411260
void cAIHud::FUN_00411260(void* p_data) {}

// STUB: LEGORACERS2 0x4113e0
void cAIHud::FUN_004113e0(void* p_data) {}

// STUB: LEGORACERS2 0x410e70
int cAIHudSub::FUN_00410e70(int p_a)
{
	return 0;
}

// Globals of the AI supervisor and car AI units (L47).
// GLOBAL: LEGORACERS2 0x554470
sAIView* g_unk0x554470;

// GLOBAL: LEGORACERS2 0x554478
sAIMode* g_unk0x554478;

// GLOBAL: LEGORACERS2 0x5544b0
sAIModeHolder* g_unk0x5544b0;

// GLOBAL: LEGORACERS2 0x5544b8
cAIWorld* g_unk0x5544b8;

// GLOBAL: LEGORACERS2 0x5544bc
cAIZone* g_unk0x5544bc;

// GLOBAL: LEGORACERS2 0x554498
cAIGlobal* g_unk0x554498;

// GLOBAL: LEGORACERS2 0x572f94
int g_unk0x572f94;

// GLOBAL: LEGORACERS2 0x5544dc
cObject* g_unk0x5544dc[11];

// GLOBAL: LEGORACERS2 0x554508
sObjectDesc* g_unk0x554508[8];

// STUB: LEGORACERS2 0x4b67f0
void cCarAIPaths::FUN_004b67f0(sCarAITrack** p_track, int* p_index, sVec3* p_pos, int p_dir, sVec3* p_out, int p_flag, sVec3 p_ref) {}

// STUB: LEGORACERS2 0x4b6230
void cCarAIPaths::FUN_004b6230(sCarAITrack** p_track, int* p_index, sVec3* p_pos, sVec3* p_dir, int p_a, int p_b, int p_c) {}

// STUB: LEGORACERS2 0x4b6a60
int cCarAIPaths::FUN_004b6a60(sCarAITrack* p_a, int p_ia, sCarAITrack* p_b, int p_ib, int p_dir, int p_flag)
{
	return 0;
}

// STUB: LEGORACERS2 0x4b6fa0
void cCarAIObject::FUN_004b6fa0() {}

// STUB: LEGORACERS2 0x4b7250
float cCarAIObject::FUN_004b7250(sVec3* p_pos, float p_radius)
{
	return 2.0f;
}

// STUB: LEGORACERS2 0x4b73d0
int cCarAIObject::FUN_004b73d0(sVec3* p_a, sVec3* p_b, sVec3* p_c)
{
	return 0;
}

// STUB: LEGORACERS2 0x444960
void cCarAICar::FUN_00444960() {}

// STUB: LEGORACERS2 0x43dc40
int cAIZone::FUN_0043dc40(const sVec3* p_pos)
{
	return 0;
}

// STUB: LEGORACERS2 0x4b55c0
int cAIWorld::FUN_004b55c0(sVec3* p_pos)
{
	return 0;
}

// STUB: LEGORACERS2 0x4b60d0
cObject* cAIManager::FUN_004b60d0(void* p_key, sName24 p_name, int p_flag)
{
	return 0;
}

// STUB: LEGORACERS2 0x409fc0
void cAIRegistry::FUN_00409fc0(cObject* p_object) {}

// STUB: LEGORACERS2 0x4b92b0
void sAIAnalog::FUN_004b92b0(const sAIInput* p_state) {}

// STUB: LEGORACERS2 0x44cb80
void cAITilt::FUN_0044cb80() {}

// STUB: LEGORACERS2 0x44cb90
void cAITilt::FUN_0044cb90() {}

// STUB: LEGORACERS2 0x44cbe0
void cAITilt::FUN_0044cbe0() {}

// STUB: LEGORACERS2 0x405cf0
void cAIGlobal::FUN_00405cf0(int p_a, int p_b, void* p_c, int p_d) {}

// STUB: LEGORACERS2 0x4c04e0
void sAIShieldName::FUN_004c04e0(const char* p_name) {}

// STUB: LEGORACERS2 0x4c0770
int cAIRenderer::FUN_004c0770(sAIShieldDesc* p_desc, int p_flag)
{
	return 0;
}

// STUB: LEGORACERS2 0x4c0b70
int cAIRenderer::FUN_004c0b70(const char* p_path, int p_a, int p_b, int p_c, int p_d)
{
	return 0;
}

// STUB: LEGORACERS2 0x45c210
int cAIPlayerStates::FUN_0045c210(int p_index)
{
	return 0;
}

// STUB: LEGORACERS2 0x45ba20
cAIPlayerStates* FUN_0045ba20()
{
	return 0;
}

// STUB: LEGORACERS2 0x4472c0
cAIObject0x4472c0::cAIObject0x4472c0(sObjectDesc* p_desc) : cAIObject(p_desc) {}

// STUB: LEGORACERS2 0x445ef0
cAIObject0x445ef0::cAIObject0x445ef0(sObjectDesc* p_desc) : cAIObject(p_desc) {}

// STUB: LEGORACERS2 0x43e0e0
cAIObject0x43e0e0::cAIObject0x43e0e0(sObjectDesc* p_desc) : cAIObject(p_desc) {}

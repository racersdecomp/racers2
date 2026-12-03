// One compilation unit (0x4e7060 - 0x4e719f): the maths.h 2 pi initialiser (0x4e7060/0x4e7070,
// compiler-generated, pi at 0x536cb4) and FUN_004e7080.
#include "speedconv.h"
#include "enginefactoryrefs.h"

#include "maths.h"

#include "factoryrefs.h"
#include "particlepool.h"

// Calls slot 2 (return 0) of 25 engine object factories, like FUN_0049a490 does for the game's
// factories; probably there to make the linker keep the factories and their units.
// Called from cObjectList::InitialiseAllObjects.
// FUNCTION: LEGORACERS2 0x4e7080
void FUN_004e7080()
{
	// 0x479030 is a bare ret shared by several classes; declared on cGameManager only so far.
	((cGameManager*) &g_unk0x67a318)->FUN_00479030();
	g_unk0x54af24->GetVersionNum();
	g_unk0x54accc->GetVersionNum();
	g_unk0x54ab28->GetVersionNum();
	g_unk0x54acb8->GetVersionNum();
	g_unk0x54ba8c->GetVersionNum();
	g_unk0x54aca4->GetVersionNum();
	g_unk0x54b940->GetVersionNum();
	g_unk0x54aaa0->GetVersionNum();
	g_unk0x54ba5c->GetVersionNum();
	g_unk0x54af40->GetVersionNum();
	g_unk0x54b9d8->GetVersionNum();
	g_unk0x54b9e0->GetVersionNum();
	g_unk0x54b9dc->GetVersionNum();
	g_unk0x54b9e4->GetVersionNum();
	g_unk0x54b9cc->GetVersionNum();
	g_unk0x54a430->GetVersionNum();
	g_unk0x549a74->GetVersionNum();
	g_unk0x549a78->GetVersionNum();
	g_unk0x54aff4->GetVersionNum();
	g_unk0x54a620->GetVersionNum();
	g_unk0x54a3e0->GetVersionNum();
	g_unk0x54a3dc->GetVersionNum();
	g_unk0x54aa94->GetVersionNum();
	g_unk0x54b9ac->GetVersionNum();
	g_unk0x54b974->GetVersionNum();
}

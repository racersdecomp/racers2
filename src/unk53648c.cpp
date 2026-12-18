#include "speedconv.h"
#include "unk53648c.h"

#include "maths.h"

// 0x4c1cb0 / 0x4c1cc0: maths.h initialiser thunk (not annotated).

// FUNCTION: LEGORACERS2 0x4c1cd0
cPS2NVRInterface::cPS2NVRInterface()
{
}

// 0x4c1ce0: scalar deleting destructor, shared by both vtables (compiler-generated).

// 0x4c1d00: in-class inline slot VTable0x08 (unk53648c.h): an inline-kind COMDAT never ICF-folds with its identical
// extern twin 0x4ac0e0 (cDisplay::InitialisePlatformSpecificGeometry), which the original keeps apart (D39).

// FUNCTION: LEGORACERS2 0x4c1d10
int cPS2NVRInterface::GetNVRStatusInfo(int, int, int, int)
{
	return 0;
}

// FUNCTION: LEGORACERS2 0x4c1d20 FOLDED
void cPS2NVRInterface::SeekNVRFile(int, int, int)
{
}

// Identical to VTable0x1c; the linker folded them into 0x4c1d20.
// FUNCTION: LEGORACERS2 0x4c1d20 FOLDED
void cPS2NVRInterface::ReadNVRFile(int, int, int)
{
}

// Identical to VTable0x1c; the linker folded them into 0x4c1d20.
// FUNCTION: LEGORACERS2 0x4c1d20 FOLDED
void cPS2NVRInterface::WriteNVRFile(int, int, int)
{
}

// FUNCTION: LEGORACERS2 0x4c1d30
cNVRInterface* cNVRInterface::GetNVRSystem()
{
	static cPS2NVRInterface NVRInterface;
	return &NVRInterface;
}

// 0x4c1d70: atexit destructor of NVRInterface (compiler-generated).

// SYNTHETIC: LEGORACERS2 0x4c1ce0
// cNVRInterface::`scalar deleting destructor'

// Out of line: the vtable slots point at the extern copies of these bodies, not the inline ones.
// FUNCTION: LEGORACERS2 0x4ef550 FOLDED
void cPS2NVRInterface::OnBootCheck(int) {}
// FUNCTION: LEGORACERS2 0x489970 FOLDED
void cPS2NVRInterface::InterrorgateNVRDevice(int, int) {}
// FUNCTION: LEGORACERS2 0x4ef550 FOLDED
void cPS2NVRInterface::OpenNVRFile(int) {}
// FUNCTION: LEGORACERS2 0x4ef550 FOLDED
void cPS2NVRInterface::FormatNVRDevice(int) {}
// FUNCTION: LEGORACERS2 0x4ef550 FOLDED
void cPS2NVRInterface::CloseNVRFile(int) {}
// FUNCTION: LEGORACERS2 0x479030 FOLDED
void cPS2NVRInterface::ResourceSync() {}

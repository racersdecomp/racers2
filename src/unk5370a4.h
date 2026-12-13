#ifndef UNK5370A4_H
#define UNK5370A4_H


class cRenderSkin;

// A tiny polymorphic base and one subclass, only instantiated as a function-local static in
// 0x4f5d60. Names are placeholders: nothing identifies what the objects are for.
// VTABLE: LEGORACERS2 0x5370a4
class cUnk0x5370a4 {
public:
	virtual ~cUnk0x5370a4() {}
	// FUNCTION: LEGORACERS2 0x403900 FOLDED
	virtual int SkeletalPreRender(cRenderSkin*) { return 0; } // 0x403900
};

// VTABLE: LEGORACERS2 0x53709c
class cPS2PlatformSpecificAccelerator : public cUnk0x5370a4 {
public:
	// Declared in-class (the PS2 map has it multidef): the original emits ??_G (0x4f5da0) before the atexit
	// function of the local static in GetPlatformSpecificAccelerator (0x4f5dc0); the implicit one comes after it.
	~cPS2PlatformSpecificAccelerator() {}

	virtual int SkeletalPreRender(cRenderSkin* p_skin); // 0x4f5dd0: skin the vertices and copy them into the meshes
};

cUnk0x5370a4* GetPlatformSpecificAccelerator();

#endif // UNK5370A4_H

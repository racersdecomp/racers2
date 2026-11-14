#ifndef SPLINELINKER_H
#define SPLINELINKER_H

#include "generalstatic.h"
#include "splineskeleton.h"

// Object description of a cSplineLinker (0x84 bytes); like cSplineSkeleton's, two names overlay
// the placement at 0x34 and 0x4c.
struct sSplineLinkerDesc : public sObjectDesc {
	int m_unk0x60;     // 0x60
	int m_unk0x64;     // 0x64
	int m_unk0x68;     // 0x68
	float m_unk0x6c;   // 0x6c
	float m_unk0x70;   // 0x70
	float m_unk0x74;   // 0x74
	float m_unk0x78;   // 0x78
	float m_unk0x7c;   // 0x7c
	int m_unk0x80;     // 0x80
};

// Links an object to a spline, like cSplineSkeleton but the moved object is a static object.
// The name cSplineLinker is from the factory string.
// SIZE 0xc0
// VTABLE: LEGORACERS2 0x536ac0
class cSplineLinker : public cObject {
public:
	cSplineLinker(sSplineLinkerDesc* p_desc); // 0x4d6b00, out of line

	void FUN_004a2f10();           // 0x4d6c00
	int VTable0x14() { return 1; }
	int VTable0x18(float p_time);  // 0x4d6e30

	void FUN_004d7260(int p_a);
	void FUN_004d7270(cSplineObject* p_spline, cGeneralStatic* p_target, int p_flag, int p_a);
	void FUN_004d7300();

	sName24 m_name;               // 0x58
	sName24 m_targetName;         // 0x70
	cSplineObject* m_spline;      // 0x88
	cGeneralStatic* m_target;     // 0x8c
	float m_length;               // 0x90
	int m_unk0x94;                // 0x94
	float m_unk0x98;              // 0x98
	unsigned int m_unk0x9c;       // 0x9c flags: 4, 2, 8, 0x10 from the description, 0x80 = finished
	float m_unk0xa0;              // 0xa0
	float m_unk0xa4;              // 0xa4
	float m_unk0xa8;              // 0xa8
	float m_unk0xac;              // 0xac
	float m_unk0xb0;              // 0xb0
	float m_unk0xb4;              // 0xb4
	float m_unk0xb8;              // 0xb8
	float m_unk0xbc;              // 0xbc
};

void __stdcall FUN_004d6e60(cSplineObject* p_spline, cGeneralStatic* p_target, float p_time);

// VTABLE: LEGORACERS2 0x536b10
class cSplineLinkerFactory : public cObjectFactory {
public:
	cSplineLinkerFactory(const char* p_name) : cObjectFactory(p_name) {}

	cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc);
	int VTable0x0c(int p_a, int p_b, int p_c, int p_d);
};

#endif // SPLINELINKER_H

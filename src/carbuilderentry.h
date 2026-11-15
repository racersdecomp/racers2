#ifndef CARBUILDERENTRY_H
#define CARBUILDERENTRY_H

#include "maths.h"

// 0x28 bytes: a type and three vectors (built by the big initialiser 0x466470).
// SIZE 0x28
struct sCarBuilderEntry {
	sCarBuilderEntry();
	sCarBuilderEntry(int p_type, const sVec3& p_a, const sVec3& p_b, const sVec3& p_c);

	int m_type;   // 0x00
	sVec3 m_a;    // 0x04
	sVec3 m_b;    // 0x10
	sVec3 m_c;    // 0x1c
};

extern sCarBuilderEntry g_unk0x570e08[41]; // wheel placement per chassis (0x466470)

#endif // CARBUILDERENTRY_H

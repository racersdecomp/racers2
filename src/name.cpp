// One compilation unit (0x4a2110 - 0x4a2180). It opens with the compiler-generated dynamic
// initialiser of maths.h's DOUBLE_PI (0x4a2110 jmp -> 0x4a2120: this unit's copy at 0x578884 =
// pi + pi, with this unit's pi at 0x53522c), so the unit includes maths.h first. The unit at
// 0x4a2190 (filewrap.cpp) and the one at 0x4a2db0 open the same way.
#include "maths.h"
#include "name.h"

#include <string.h>

// FUNCTION: LEGORACERS2 0x4a2130
String24::String24(const char* p_name)
{
	memset(m_name, 0, sizeof(m_name));
	strcpy(m_name, p_name);
}

// FUNCTION: LEGORACERS2 0x4a2170 FOLDED
String24::String24()
{
	memset(m_name, 0, sizeof(m_name));
}

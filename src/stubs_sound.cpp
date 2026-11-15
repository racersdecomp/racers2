// Placeholders the sound cluster needs for code (and globals) owned by other clusters.
#include "profile.h"
#include "specialglyphs.h"

// Font (other cluster); signatures from g25.
// STUB: LEGORACERS2 0x4c3540
cUnk0x4c3540::cUnk0x4c3540(int p_a, const char* p_file, const char* p_charset, int p_c, int p_d)
{
}

// STUB: LEGORACERS2 0x4c3ed0
cUnk0x4c3540::cUnk0x4c3540(int p_a, cUnk0x4c3540* p_parent)
{
}

// Localisation used by the glyph table (0x55446c).
// GLOBAL: LEGORACERS2 0x55446c
cLocalisation* g_unk0x55446c;

// Profile / settings object behind 0x53e3bc as far as the glyph table needs it (typed differently
// by other clusters: unify at the final merge).
// GLOBAL: LEGORACERS2 0x53e3bc
sUnk0x53e3bcNames* g_unk0x53e3bc;

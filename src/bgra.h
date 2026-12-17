#ifndef BGRA_H
#define BGRA_H

// A colour in memory order blue, green, red, alpha (PS2 cBGRA, size 4). The user-declared constructor makes VC6
// return it through a hidden pointer (cRenderer::ConvertHSVToBGR's first stack argument). No user copy constructor:
// by-value cBGRA arguments are pushed as a dword (0x4780b0 -> cGeyserObject::GetParticles, PS2 by value) and
// copies into inline setters stay in a register (dust puffs, flares, waterfall). One type for the particle colour
// (the former particlepool.h sColorBGRA, geyser.h sGeyserColor, starfx.h sStarColor ... twins).
#include "rgba.h"
#include "maths.h" // FloatToInt

class cBGRA {
public:
	cBGRA() {}
	// Channels given red first, stored in member (memory) order blue, green, red, alpha (start lights 0x40f0e0,
	// explosion debris 0x472900, the waterfall zero colour; PS2 ThunderBall::ActivateWeapon stores its two colour
	// members in this order too). int parameters so that literal arguments pick this overload, not the one below.
	cBGRA(int p_r, int p_g, int p_b, int p_a)
		: m_blue(p_b), m_green(p_g), m_red(p_r), m_alpha(p_a)
	{
	}
	// Channels computed as unsigned values, stored in argument order red, green, blue, alpha (the skid mark colour,
	// 0x44c340; PS2 AddSkidding stores its temporaries this way too). PS2 keeps no out-of-line copy, so the
	// parameter type is inferred from the arguments.
	cBGRA(unsigned int p_r, unsigned int p_g, unsigned int p_b, unsigned int p_a)
	{
		m_red = p_r;
		m_green = p_g;
		m_blue = p_b;
		m_alpha = p_a;
	}
	// From a packed 0xAARRGGBB value: one dword store (the shockwave sparks' 0xffff8000, 0x48ae20; the PS2 caller
	// also stores the packed word into the temporary).
	cBGRA(unsigned int p_packed) { *(unsigned int*) this = p_packed; }
	// From a packed int 0xAARRGGBB, channel by channel. An int literal picks this one (explosion 0xffff00, the
	// waterfall's SetColour(0)) and an unsigned literal (0xffff8000) the dword form above. Inline, but rarely
	// inlined: an implicit conversion in an argument list with other arguments already pushed calls it out of line
	// (explosion Initiate, bonus pickup). Its one out-of-line copy follows its first caller,
	// cExplosionManager::Initiate. The original's D3D vertex ctors (display 0x4df260 / 0x4e00d0) also call it out
	// of line, ours inline it (their nested budgets, ~330 / ~125 IL, exceed its ~70): open (notes/workers/exc1.md).
	// FUNCTION: LEGORACERS2 0x474280
	cBGRA(int p_packed)
		: m_blue(p_packed & 0xff), m_green((p_packed >> 8) & 0xff), m_red((p_packed >> 16) & 0xff),
		  m_alpha((unsigned int) p_packed >> 24)
	{
	}

	// From four bytes red, green, blue, alpha (the laser description colour, 0x478110; was laser.h sLaserColor).
	cBGRA(const unsigned char* p_rgba)
	{
		m_red = p_rgba[0];
		m_green = p_rgba[1];
		m_blue = p_rgba[2];
		m_alpha = p_rgba[3];
	}

	// From a cRGBA, out of line (0x4403d0, legobrick.cpp; the collision spark colour of 0x4403f0). The three collision
	// callbacks pass the surface's cRGBA straight to the by-value cBGRA parameter: the IMPLICIT conversion builds it
	// in place in the argument slot (reserve a dword, mov ecx, esp, call). An explicit cBGRA(x) temporary is built in
	// a local and copied instead (op175: 52-57%). PS2 has no distinct colour type there (cBGRA::operator*= and
	// MakeDustParticle(const Vector&, const cBGRA&, ...) in all three callbacks; op176).
	cBGRA(const cRGBA& p_colour);

	// From a cRGBA (sea / waterfall / steam point description colour).
	void FUN_inline_SetRGBA(const cRGBA& p_rgba)
	{
		m_red = p_rgba.m_r;
		m_green = p_rgba.m_g;
		m_blue = p_rgba.m_b;
		m_alpha = p_rgba.m_a;
	}

	// Scales all four channels by p_scale (0..1), taken as a byte fraction clamped to 0..255 (PS2 operator*=(float)).
	cBGRA& operator*=(float p_scale)
	{
		unsigned int scale = FloatToInt(p_scale * 255.0f);
		if (scale & 0x80000000) {
			scale = 0;
		}
		else if (scale > 0xff) {
			scale = 0xff;
		}
		m_red = (m_red * scale) >> 8;
		m_green = (m_green * scale) >> 8;
		m_blue = (m_blue * scale) >> 8;
		m_alpha = (m_alpha * scale) >> 8;
		return *this;
	}

	// Scales all four channels by p_scale / 256 (a fixed-point or precomputed byte scale).
	void FUN_inline_Scale(unsigned int p_scale)
	{
		m_red = (m_red * p_scale) >> 8;
		m_green = (m_green * p_scale) >> 8;
		m_blue = (m_blue * p_scale) >> 8;
		m_alpha = (m_alpha * p_scale) >> 8;
	}

	unsigned char m_blue;
	unsigned char m_green;
	unsigned char m_red;
	unsigned char m_alpha;
};

#endif // BGRA_H

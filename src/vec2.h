#ifndef VEC2_H
#define VEC2_H

// 2D vector. The default constructor is out of line (0x409190, not in this unit): arrays of
// sVec2 are built with the compiler's vector constructor iterator (0x401020).
// SIZE 0x08
struct sVec2 {
	// The shared empty constructor: emitted (and folded with every other empty constructor) where
	// the vector constructor iterator needs its address; inlined, i.e. no code, everywhere else.
	// FUNCTION: LEGORACERS2 0x409190 FOLDED
	sVec2() {}
	sVec2(float p_x, float p_y) : m_x(p_x), m_y(p_y) {}
	// Both components in place (no temporary): texture corners (0x40b6f0, the 0x47e3e0 node texture) and the
	// whole-texture uv pairs; the original stores the constants straight into the member.
	void Set(float p_x, float p_y)
	{
		m_x = p_x;
		m_y = p_y;
	}

	sVec2& operator+=(const sVec2& p_other)
	{
		m_x += p_other.m_x;
		m_y += p_other.m_y;
		return *this;
	}
	sVec2& operator-=(const sVec2& p_other)
	{
		m_x -= p_other.m_x;
		m_y -= p_other.m_y;
		return *this;
	}
	sVec2& operator*=(const sVec2& p_scale)
	{
		m_x *= p_scale.m_x;
		m_y *= p_scale.m_y;
		return *this;
	}
	sVec2& operator*=(float p_s)
	{
		m_x *= p_s;
		m_y *= p_s;
		return *this;
	}

	float m_x; // 0x00
	float m_y; // 0x04
};

#endif // VEC2_H

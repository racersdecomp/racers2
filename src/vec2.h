#ifndef VEC2_H
#define VEC2_H

// 2D point or vector (PS2 sPoint: float x, y). The default constructor is out of line (0x409190, not in this unit): arrays of
// sPoint are built with the compiler's vector constructor iterator (0x401020).
// SIZE 0x08
struct sPoint {
	// The shared empty constructor: emitted (and folded with every other empty constructor) where
	// the vector constructor iterator needs its address; inlined, i.e. no code, everywhere else.
	// FUNCTION: LEGORACERS2 0x409190 FOLDED
	sPoint() {}
	sPoint(float p_x, float p_y) : m_X(p_x), m_Y(p_y) {}
	// Both components in place (no temporary): texture corners (0x40b6f0, the 0x47e3e0 node texture) and the
	// whole-texture uv pairs; the original stores the constants straight into the member.
	void Set(float p_x, float p_y)
	{
		m_X = p_x;
		m_Y = p_y;
	}

	sPoint& operator+=(const sPoint& p_other)
	{
		m_X += p_other.m_X;
		m_Y += p_other.m_Y;
		return *this;
	}
	sPoint& operator-=(const sPoint& p_other)
	{
		m_X -= p_other.m_X;
		m_Y -= p_other.m_Y;
		return *this;
	}
	sPoint& operator*=(const sPoint& p_scale)
	{
		m_X *= p_scale.m_X;
		m_Y *= p_scale.m_Y;
		return *this;
	}
	sPoint& operator*=(float p_s)
	{
		m_X *= p_s;
		m_Y *= p_s;
		return *this;
	}

	float m_X; // 0x00
	float m_Y; // 0x04
};

#endif // VEC2_H

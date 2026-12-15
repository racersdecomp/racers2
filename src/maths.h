#ifndef MATHS_H
#define MATHS_H

#include <math.h>

// Engine vector / matrix / quaternion maths (0x4a4c60 - 0x4a5e10). The game does not use D3DX.

// Every unit that includes this header gets its own copy of these: the pi constant is emitted in
// each unit's .rdata (0x535360 here, 0x535370 in the unit at 0x4a5e60) and the 2 pi value has a
// dynamic initialiser in each unit (0x4a4c70 here, 0x4a5e70 in the next unit). reccmp pairs each unit's copy
// through tools/staticpairs.py (kind 'hdr'), so units need no names of their own (hl2).
#ifdef LR2_UNIT_PI
// match-only: used only by the five units that name their 2 pi copy for its .bss place (rule D10); their
// LR2_UNIT_TWOPI static needs pi before this header.
#define g_pi LR2_UNIT_PI
#else
const float g_pi = 3.1415927f;
#endif
#ifdef LR2_UNIT_TWOPI
// The including unit defined its own, named 2 pi (after its LR2_UNIT_PI) before this header: one copy.
#define DOUBLE_PI LR2_UNIT_TWOPI
#else
const float DOUBLE_PI = g_pi * 2.0f;
#endif

struct Matrix;
struct MatDiag;
struct sPackedQuat;

// SIZE 0x0c
class Vector {
public:
	// PS2 multidef Vector::Vector() (empty inline). Arrays of Vector are built with the vector constructor
	// iterator (0x401020); the out-of-line copy is the shared empty constructor.
	// FUNCTION: LEGORACERS2 0x409190 FOLDED
	Vector() {}
	// PS2 multidef Vector::Vector(float,float,float). Called out of line from 74 places (copy at 0x404100,
	// emitted after CreateALegoBrick).
	// FUNCTION: LEGORACERS2 0x404100
	Vector(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
	// The one inline dot product (DOT-NESTED-SHARE, dotvis1/dotland1). Its out-of-line copy is emitted after its
	// first caller in hud.cpp; it is called where its nested share (GetLength -> GetLengthSquared -> Dot) or the
	// caller's remaining budget falls below its size.
	// FUNCTION: LEGORACERS2 0x431ef0
	float Dot(const Vector& p_other) const
	{
		return (p_other.m_x * m_x) + (p_other.m_y * m_y) + (p_other.m_z * m_z);
	}
	float Normalise();                                             // normalise, returns the old length
	float FUN_004af2b0() const;                                       // length, in the sound manager unit // PS2? cPS2SoundEffect::StopSound
	void LinearInterpolation(const Vector& p_a, const Vector& p_b, float p_t); // this = a * t + b * (1 - t)
	Vector& operator*=(const Matrix& p_m);                        // this = m * this
	Vector& TransposedMatMul(const Matrix& p_m);                        // this = transpose(m) * this
	Vector& FUN_004f88c0(float p_scale, const Vector* p_other); // this += p_scale * *p_other (gridtrace.cpp)

	// Inline helpers. Their exact shapes are what reproduces the original's FPU code (an inlined
	// call keeps its by-value float parameters on the FPU stack, and the cross product stores z
	// before x and y).
	// Definition order *=, +=, -=: the out-of-line copies are flushed after reverb.cpp's 0x43cf40 in header
	// definition order (layout_rules C2), and the original has *= 0x43d1d0, += 0x43d200, -= 0x43d230 (vecin1).
	// FUNCTION: LEGORACERS2 0x43d1d0
	Vector& operator*=(float p_s)
	{
		m_x *= p_s;
		m_y *= p_s;
		m_z *= p_s;
		return *this;
	}
	// FUNCTION: LEGORACERS2 0x43d200
	Vector& operator+=(const Vector& p_other)
	{
		m_x += p_other.m_x;
		m_y += p_other.m_y;
		m_z += p_other.m_z;
		return *this;
	}
	// FUNCTION: LEGORACERS2 0x43d230
	Vector& operator-=(const Vector& p_other)
	{
		m_x -= p_other.m_x;
		m_y -= p_other.m_y;
		m_z -= p_other.m_z;
		return *this;
	}
	Vector& operator/=(const float& p_d) { return *this *= 1.0f / p_d; }
	// The difference by value (op65, plan S1). Not PS2-attested (expanded everywhere, so MW emitted no copy). The
	// result is built member-wise in a local and returned, so an expanded site keeps the three differences on the
	// FPU unrounded: this is the suspension's arithmetic (rtgate-verified, op64 WheelDelta, byte-identical) and
	// watercourse's central difference (0x501580). The copy-then-subtract spelling (`Vector r = *this; r -= p;`)
	// and the Vector(x, y, z) spelling were measured and lose those sites (notes/workers/op65.md).
	Vector operator-(const Vector& p_other) const
	{
		Vector r;
		r.m_x = m_x - p_other.m_x;
		r.m_y = m_y - p_other.m_y;
		r.m_z = m_z - p_other.m_z;
		return r;
	}
	// this += p_v * p_s (the add-scaled triple; was a file-local twin in nine units, vec2; op65: also animtrack's
	// float-array accumulate and bloodhound's p += d + d, which is AddScaled(d, 2.0f) byte for byte).
	void AddScaled(const Vector& p_v, float p_s)
	{
		m_x = p_s * p_v.m_x + m_x;
		m_y = p_s * p_v.m_y + m_y;
		m_z = p_s * p_v.m_z + m_z;
	}
	// this = p_v * p_s (scaled copy; was MbScaled / LinkScale / SkelScale, vec2). UNSURE-NAME
	void SetScaled(const Vector& p_v, float p_s)
	{
		m_x = p_s * p_v.m_x;
		m_y = p_s * p_v.m_y;
		m_z = p_s * p_v.m_z;
	}
	// |this - p_v|^2 (was GateDistSq / SdDistSq, vec2). UNSURE-NAME
	float DistanceSquared(const Vector& p_v) const
	{
		Vector d = *this;
		d -= p_v;
		return d.GetLengthSquared();
	}
	// Componentwise minimum / maximum (op92, UNSURE-NAME; PS2 silent: MW expanded every site). Inline, not plain: the
	// original 0x4a9880 expands Min and calls 0x43f200 for Max (budget refusal inside the expanded CalculateCircular,
	// c2replay --inltrace), and ICF never folds an inline copy with an extern twin (D39), so 0x43f1c0 / 0x43f200 are
	// the out-of-line copies of these, first refused in legobrick 0x43eb90 (inside cBoundingBox::GetExtents inside the inline
	// cCarBrickManager::InitialiseBody, op93).
	// FUNCTION: LEGORACERS2 0x43f1c0
	void Min(const Vector& p_other)
	{
		if (m_x > p_other.m_x) {
			m_x = p_other.m_x;
		}
		if (m_y > p_other.m_y) {
			m_y = p_other.m_y;
		}
		if (m_z > p_other.m_z) {
			m_z = p_other.m_z;
		}
	}
	// FUNCTION: LEGORACERS2 0x43f200
	void Max(const Vector& p_other)
	{
		if (m_x < p_other.m_x) {
			m_x = p_other.m_x;
		}
		if (m_y < p_other.m_y) {
			m_y = p_other.m_y;
		}
		if (m_z < p_other.m_z) {
			m_z = p_other.m_z;
		}
	}
	// UNSURE-NAME
	void Set(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
	// PS2 Vector::GetLengthSquared() const (inline). The sum is unparenthesised: VC6 /O2 groups the chain
	// differently per call site, which the old order-pinned twins (Zyx/Xyz/Xzy) stood in for.
	float GetLengthSquared() const { return Dot(*this); }
	// PS2 Vector::GetLength() const (inline). Through the CRT's inline float sqrtf and GetLengthSquared: the
	// by-value float parameter is what keeps y and z on the FPU as copies popped after the fsqrt (rule X18;
	// the old double-parameter length twins stood in for it). The term grouping is still the caller's.
	float GetLength() const { return sqrtf(GetLengthSquared()); }
	// this = a x b, returning *this (op65: its out-of-line copy is 0x4d5be0, emitted in occlusion.cpp after
	// IsPolygonBackFacing and called by contactresponse / hulltriangle: `mov eax, ecx`, x and y computed first,
	// stored y, z, x; was sVec3Cross::FUN_004d5be0 in three files). UNSURE-NAME
	// FUNCTION: LEGORACERS2 0x4d5be0
	Vector& Cross(const Vector& p_a, const Vector& p_b)
	{
		float x = (p_a.m_y * p_b.m_z) - (p_a.m_z * p_b.m_y);
		float y = (p_a.m_z * p_b.m_x) - (p_a.m_x * p_b.m_z);
		m_z = (p_a.m_x * p_b.m_y) - (p_a.m_y * p_b.m_x);
		m_x = x;
		m_y = y;
		return *this;
	}

	float m_x; // 0x00
	float m_y; // 0x04
	float m_z; // 0x08
	void PlaneProjection(Vector& p_a, Vector& p_b, Vector& p_c, int p_axis); // PS2, unreferenced (no PC code) (hdr28)
};

// match-only (hdv1): a by-value return builds a stack temporary and copies it, where Vector(x, y, z) constructs in place.
// Replacing all 144 uses by Vector(..) lost 0x4d7eb0 (100 -> 59: the original copies a zeroed stack temp into the
// member) and 3 more; the original habit behind the temp is still open (a helper returning a Vector by value).
// UNSURE-NAME (op65: was FUN_inline_Vec3)
inline Vector MakeVector(float p_x, float p_y, float p_z)
{
	Vector v;
	v.m_x = p_x;
	v.m_y = p_y;
	v.m_z = p_z;
	return v;
}

// The vector part is an Vector: LinearInterpolatation calls Vector::LinearInterpolation on this and on its
// arguments, and operator*= copies the xyz parts as a unit.
// SIZE 0x10
struct Quaternion : public Vector {
	// PS2 multidef: Quaternion(const Vector&, float) (Explosion Manager.cpp). The default ctor is
	// forced by it (hdr17: ~100 default-constructed Quaternions). The ctor is the author form (base copy, then w).
	Quaternion() {}
	// FUNCTION: LEGORACERS2 0x404120
	Quaternion(const Vector& p_v, float p_w) : Vector(p_v), m_w(p_w) {}
	// Component-wise sum (inline; cMobilePhysics::StandardUpdatePhysics adds its two rotation increments with it).
	// UNSURE-NAME (not operator+=: that would hide Vector::operator+= for Quaternion receivers)
	Quaternion& Add(const Quaternion& p_other)
	{
		m_x = p_other.m_x + m_x;
		m_y = p_other.m_y + m_y;
		m_z = p_other.m_z + m_z;
		m_w = p_other.m_w + m_w;
		return *this;
	}
	float Normalise();                                                   // normalise, returns the old length
	Quaternion& operator=(const sPackedQuat& p_packed);                       // unpack
	Quaternion& operator*=(const Quaternion& p_other);                              // multiply
	Quaternion& operator=(const Matrix& p_m);                    // from rotation matrix
	void LinearInterpolatation(const Quaternion& p_a, const Quaternion& p_b, float p_t);       // normalised lerp
	void CreateLineOfSightOri(const Vector& p_from, const Vector& p_to, const Vector& p_up, int p_flag);
	void CreateDirectionOri(const Vector& p_dir, Vector& p_up, int p_flag);
	void CreateReorientationQuat(const Vector& p_a, const Vector& p_b);                  // rotation from a to b

	// op63: were file-local in mobilebody.cpp. Scale scales all four parts (Vector's *= only x, y, z); SetConjugate
	// writes the conjugate of p_in (0x4a7130 passes *this: the two references are not known to be one object, so
	// the copy of w onto itself stays, as in the original). UNSURE-NAME
	void Scale(float p_s)
	{
		m_x *= p_s;
		m_y *= p_s;
		m_z *= p_s;
		m_w *= p_s;
	}
	Quaternion& SetConjugate(const Quaternion& p_in)
	{
		m_x = -p_in.m_x;
		m_y = -p_in.m_y;
		m_z = -p_in.m_z;
		m_w = p_in.m_w;
		return *this;
	}

	float m_w; // 0x0c
};

// Quaternion packed into 32 bits: x, y, z as signed 10-bit fractions of 511, sign of w.
// SIZE 0x04
struct sPackedQuat {
	sPackedQuat& operator=(const Quaternion& p_quat); // pack

	int m_x : 10;
	int m_y : 10;
	int m_z : 10;
	int m_negW : 2;
};

// Row-major 3x3 matrix; vectors are columns (v' = M v, see Vector::operator*=).
// SIZE 0x24
struct Matrix {
	Matrix& operator=(const Quaternion& p_rot);                            // from quaternion
	Matrix& GetMatMul(const Matrix& p_a, const Matrix& p_b);  // this = a * b
	Matrix& GetMatMulTransposedFirst(const Matrix& p_a, const Matrix& p_b);  // this = transpose(a) * b
	Matrix& RotAnglesToMatrix(const Vector& p_angles);                         // from Euler angles (x, y, z)
	Matrix& Transpose(const Matrix& p_m);                          // this = transpose(m)
	Matrix& CreateSkewSymTransSquared(const Vector& p_v);                              // -[v]x^2 (point inertia)
	Matrix& operator+=(const Matrix& p_m);                          // this += m // PS2? Matrix::operator +=
	Matrix& Invert(Matrix& p_m);                          // this = inverse(m)
	float Determinant();                                             // determinant
	void CreateReorientationMatrix(const Vector& p_a, const Vector& p_b);                  // rotation from a to b
	Matrix& TransposedDiagMatMul(const MatDiag& p_d, const Matrix& p_m);    // diag(d) * transpose(m) (PS2 signature)

	// UNSURE-NAME (Get / SetColumn / SetElement / GetColumn: op65, were FUN_inline_)
	float Get(int p_index) const { return (&m_m[0][0])[p_index]; }

	void SetColumn(int p_col, float p_x, float p_y, float p_z)
	{
		m_m[0][p_col] = p_x;
		m_m[1][p_col] = p_y;
		m_m[2][p_col] = p_z;
	}
	// One element from a by-value float (rep1: the column copy from a Vector goes element by element through the
	// FPU, fld/fstp per element, in lightning's original; the by-value float overload above loads all three first).
	void SetElement(int p_row, int p_col, float p_v) { m_m[p_row][p_col] = p_v; }
	void SetColumn(int p_col, const Vector& p_v)
	{
		SetElement(0, p_col, p_v.m_x);
		SetElement(1, p_col, p_v.m_y);
		SetElement(2, p_col, p_v.m_z);
	}
	Vector GetColumn(int p_col) const { return Vector(m_m[0][p_col], m_m[1][p_col], m_m[2][p_col]); }

	float m_m[3][3]; // 0x00
	Matrix& CreateSkewSymmetric(const Vector& p_v); // PS2, unreferenced (no PC code) (hdr28)
};

// A diagonal 3x3 matrix (PS2 MatDiag, Matrix's sibling: ps2_types.md MatDiag size 0xc). Used by the
// mobile physics descriptions and Matrix::TransposedDiagMatMul; the constructor is inline.
// SIZE 0xc
struct MatDiag {
	MatDiag() {}
	MatDiag(float p_x, float p_y, float p_z)
	{
		m_diag[0] = p_x;
		m_diag[1] = p_y;
		m_diag[2] = p_z;
	}

	// UNSURE-NAME (op65: cMobilePhysics scales its body-frame inverse inertia with it; PS2 stores the three
	// copied elements, then the three scaled ones, as Vector *= does)
	MatDiag& operator*=(float p_s)
	{
		m_diag[0] *= p_s;
		m_diag[1] *= p_s;
		m_diag[2] *= p_s;
		return *this;
	}

	float m_diag[3]; // 0x00 PS2 Diag
};

void RotVectorAroundAnAxis(Vector& p_v, const Vector& p_axis, float p_angle, unsigned int p_normalise);
int Power2(int p_n);
int Power2Shift(int p_n);
void InitSineTable(float* p_table, int p_count);

// The shared 256-entry sine table (bss 0x578cc0, directly after this unit's DOUBLE_PI at 0x578cbc)
// and its ready flag (0x5790c0, directly after the table). Several units fill it lazily inline:
// `if (!g_sineTableReady) { InitSineTable(g_sineTable, 256); g_sineTableReady = 1; }` and then read
// g_sineTable[i] (i = a byte). Defined in maths.cpp.
extern float g_sineTable[256];
extern int g_sineTableReady;

// One table entry, filling the table on first use (inline; open in shockwave, watercourse, lightning,
// displayrender, goldenbrick and waterfall).
inline float SineLookup(int p_index)
{
	if (!g_sineTableReady) {
		InitSineTable(g_sineTable, 0x100);
		g_sineTableReady = 1;
	}
	return g_sineTable[p_index];
}

// A float's absolute value: the sign bit masked off an unsigned copy of the bits (fabs compiles to the fabs
// instruction, the original masks a stored copy). The one shared copy for every unit (hst2 retired 16 file-local
// twins); model.h's FUN_inline_Abs masks in place and compiles differently. No PS2 name (MW emits fabs.s).
// Componentwise minimum / maximum into p_a (PS2 free header inlines, multidef in scShape.cpp; op64: were
// occlusion.cpp's FUN_inline_Min3 / Max3).
inline void GetMinVector(Vector& p_a, const Vector& p_b)
{
	if (p_a.m_x > p_b.m_x) {
		p_a.m_x = p_b.m_x;
	}
	if (p_a.m_y > p_b.m_y) {
		p_a.m_y = p_b.m_y;
	}
	if (p_a.m_z > p_b.m_z) {
		p_a.m_z = p_b.m_z;
	}
}
inline void GetMaxVector(Vector& p_a, const Vector& p_b)
{
	if (p_a.m_x < p_b.m_x) {
		p_a.m_x = p_b.m_x;
	}
	if (p_a.m_y < p_b.m_y) {
		p_a.m_y = p_b.m_y;
	}
	if (p_a.m_z < p_b.m_z) {
		p_a.m_z = p_b.m_z;
	}
}

// UNSURE-NAME (op65: was FUN_inline_AbsBits)
inline float AbsBits(float p_x)
{
	unsigned int bits = *(unsigned int*) &p_x & 0x7fffffff;
	return *(float*) &bits;
}

// Converts with the FPU's current rounding mode (hand-written fistp, which is why the callers
// have an ebp frame). PS2: FloatToInt(float), a multidef header inline (emitted in Snow.cpp, 11 callers
// in 8 files); the one shared copy for every unit (hst1 retired 11 file-local twins).
// PS2 SquareRoot(float): a free header inline (instantiated in Lego Wheel.cpp, Lego Racer.cpp ...).
inline float SquareRoot(float p_f)
{
	return sqrtf(p_f);
}

inline int FloatToInt(float p_f)
{
	int i;
	__asm fld p_f
	__asm fistp i
	return i;
}

#endif // MATHS_H

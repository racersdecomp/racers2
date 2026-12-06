// dxc1 lab: cross forms that compute z, x, y but number the result pieces with z after y (X87-DOT-AFTER-CROSS)
struct V { float x, y, z; };
struct VD : public V {
	VD() {}
	VD(float p_x, float p_y, float p_z) { x = p_x; y = p_y; z = p_z; }
	float Dot(const V& o) const { return (z * o.z + y * o.y) + x * o.x; }
};
static inline VD C0(const V& a, const V& b) { VD r; r.z = a.x * b.y - a.y * b.x; r.x = a.y * b.z - a.z * b.y; r.y = a.z * b.x - a.x * b.z; return r; }
static inline VD C1(const V& a, const V& b) { return VD(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static inline VD C2(const V& a, const V& b) { float z = a.x * b.y - a.y * b.x; float x = a.y * b.z - a.z * b.y; float y = a.z * b.x - a.x * b.z; VD r; r.x = x; r.y = y; r.z = z; return r; }
static inline VD C3(const V& a, const V& b) { float z = a.x * b.y - a.y * b.x; float x = a.y * b.z - a.z * b.y; float y = a.z * b.x - a.x * b.z; return VD(x, y, z); }
static inline VD C4(const V& a, const V& b) { VD r; r.x = 0; r.y = 0; r.z = 0; r.z = a.x * b.y - a.y * b.x; r.x = a.y * b.z - a.z * b.y; r.y = a.z * b.x - a.x * b.z; return r; }
static inline VD C5(const V& a, const V& b) { VD r(0, 0, 0); r.z = a.x * b.y - a.y * b.x; r.x = a.y * b.z - a.z * b.y; r.y = a.z * b.x - a.x * b.z; return r; }
float f_0(V* u, V* a, V* n, float e) { return C0(*u, *a).Dot(*n) + e; }
float f_1(V* u, V* a, V* n, float e) { return C1(*u, *a).Dot(*n) + e; }
float f_2(V* u, V* a, V* n, float e) { return C2(*u, *a).Dot(*n) + e; }
float f_3(V* u, V* a, V* n, float e) { return C3(*u, *a).Dot(*n) + e; }
float f_4(V* u, V* a, V* n, float e) { return C4(*u, *a).Dot(*n) + e; }
float f_5(V* u, V* a, V* n, float e) { return C5(*u, *a).Dot(*n) + e; }

// idx1 lab: the 0x5066f0 cross product in several spellings. Original pattern:
//   lea ecx,[i+i*2]; fld [p+ecx*4+0x10]; fmul [n]; fld [p+ecx*4+0xc]; lea eax,[p+ecx*4+0xc]; ...; cy/cz via [eax+k]
// usage: python tools/ilab/ilab.py tools/ilab/t45_idxcross.cpp ; listing build/ilab/t45_idxcross.asm
struct V { float x, y, z; };
struct Box { V c; V m_axis[3]; V h; };
float g_out[3];
// X0: current obb.cpp spelling (named ea + eay)
void X0(Box* p, int i, V* n) {
	V* ea = &p->m_axis[i];
	float eay = ea->y;
	g_out[0] = eay * n->x - ea->x * n->y;
	g_out[1] = n->y * ea->z - ea->y * n->z;
	g_out[2] = ea->x * n->z - ea->z * n->x;
}
// X1: every read spelled p->m_axis[i].f
void X1(Box* p, int i, V* n) {
	g_out[0] = p->m_axis[i].y * n->x - p->m_axis[i].x * n->y;
	g_out[1] = n->y * p->m_axis[i].z - p->m_axis[i].y * n->z;
	g_out[2] = p->m_axis[i].x * n->z - p->m_axis[i].z * n->x;
}
// X2: base pointer local, element spelled at each use
void X2(Box* p, int i, V* n) {
	V* axes = p->m_axis;
	g_out[0] = axes[i].y * n->x - axes[i].x * n->y;
	g_out[1] = n->y * axes[i].z - axes[i].y * n->z;
	g_out[2] = axes[i].x * n->z - axes[i].z * n->x;
}
// X3: cx spelled out, then a named pointer for cy / cz
void X3(Box* p, int i, V* n) {
	g_out[0] = p->m_axis[i].y * n->x - p->m_axis[i].x * n->y;
	V* ea = &p->m_axis[i];
	g_out[1] = n->y * ea->z - ea->y * n->z;
	g_out[2] = ea->x * n->z - ea->z * n->x;
}
// X4: named ea without eay
void X4(Box* p, int i, V* n) {
	V* ea = &p->m_axis[i];
	g_out[0] = ea->y * n->x - ea->x * n->y;
	g_out[1] = n->y * ea->z - ea->y * n->z;
	g_out[2] = ea->x * n->z - ea->z * n->x;
}
// X5: inline cross helper on a const V& argument
static inline void CrossTo(float* o, const V& a, const V* b) {
	o[0] = a.y * b->x - a.x * b->y;
	o[1] = b->y * a.z - a.y * b->z;
	o[2] = a.x * b->z - a.z * b->x;
}
void X5(Box* p, int i, V* n) { CrossTo(g_out, p->m_axis[i], n); }
// X6: index local i3 = i * 3 into a float view
void X6(Box* p, int i, V* n) {
	float* a = &p->m_axis[0].x;
	g_out[0] = a[i * 3 + 1] * n->x - a[i * 3] * n->y;
	g_out[1] = n->y * a[i * 3 + 2] - a[i * 3 + 1] * n->z;
	g_out[2] = a[i * 3] * n->z - a[i * 3 + 2] * n->x;
}
// X7: base pointer local + named element
void X7(Box* p, int i, V* n) {
	V* axes = p->m_axis;
	V& ea = axes[i];
	g_out[0] = ea.y * n->x - ea.x * n->y;
	g_out[1] = n->y * ea.z - ea.y * n->z;
	g_out[2] = ea.x * n->z - ea.z * n->x;
}

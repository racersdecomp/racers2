// csx2 lab: 0x5066f0 - `&p->m_axis[i]` with m_axis (Vector[3]) at +0xc: ours folds 0xc into the index
// (`lea r,[i+i*2+3]; [p+r*4+4]`), the original keeps it as a displacement (`lea r,[i+i*2]; [p+r*4+0x10]`).
struct V { float x, y, z; };
struct M3 { V r[3]; };
struct BoxA { V c; V m_axis[3]; V h; };
struct BoxB { V c; M3 m_m; V h; };
struct BoxC { float c[3]; float m_ax[3][3]; V h; };
float A1(BoxA* p, int i, float* n) { V* e = &p->m_axis[i]; return e->y * n[0] - e->x * n[1] + e->z; }
float A2(BoxB* p, int i, float* n) { V* e = &p->m_m.r[i]; return e->y * n[0] - e->x * n[1] + e->z; }
float A3(BoxC* p, int i, float* n) { float* e = p->m_ax[i]; return e[1] * n[0] - e[0] * n[1] + e[2]; }
float A4(BoxA* p, int i, float* n) { V* e = p->m_axis + i; return e->y * n[0] - e->x * n[1] + e->z; }
float A5(BoxA* p, int i, float* n) { return p->m_axis[i].y * n[0] - p->m_axis[i].x * n[1] + p->m_axis[i].z; }
inline V Cross(const V& a, const V& b) { V r; r.x = a.y * b.x - a.x * b.y; r.y = b.y * a.z - a.y * b.z; r.z = a.x * b.z - a.z * b.x; return r; }
inline void CrossOut(V& r, const V& a, const V& b) { r.x = a.y * b.x - a.x * b.y; r.y = b.y * a.z - a.y * b.z; r.z = a.x * b.z - a.z * b.x; }
inline float Dot(const V& a, const V& b) { return a.z * b.x + (a.y * b.y + a.x * b.z); }
float A6(BoxA* p, int i, V* n) { V c = Cross(p->m_axis[i], *n); return c.x + c.y * c.z; }
float A7(BoxA* p, int i, V* n) { V c; CrossOut(c, p->m_axis[i], *n); return c.x + c.y * c.z; }
float A8(BoxA* p, int i, V* n) { return Dot(*n, p->m_axis[i]); }
float A9(BoxA* p, int i, V* n) { const V& e = p->m_axis[i]; return e.y * n->x - e.x * n->y + e.z; }
float A10(BoxA* p, int i, float* n) { float* e = &p->m_axis[0].x + i * 3; return e[1] * n[0] - e[0] * n[1] + e[2]; }
float A11(BoxC* p, int i, float* n) { float* e = &p->m_ax[0][0] + i * 3; return e[1] * n[0] - e[0] * n[1] + e[2]; }
float A12(BoxA* p, int i, float* n) { int j = i * 3; float* e = (float*) p->m_axis + j; return e[1] * n[0] - e[0] * n[1] + e[2]; }

// idx1 lab: IDX-FOLD (0x5066f0). Original: `lea r,[i+i*2]; fld [p+r*4+0x10]` (member offset 0xc kept as a
// displacement); ours folds it: `lea r,[i+i*2+3]; fld [p+r*4+4]`.
// usage: python tools/ilab/ilab.py tools/ilab/t44_idxfold2.cpp ; grep the listing build/ilab/t44_idxfold2.asm
struct V { float x, y, z; };
struct M3 {
	V r[3];
	V& operator[](int i) { return r[i]; }
	V* Row(int i) { return &r[i]; }
};
struct Mf { float m[3][3]; };
struct BoxA { V c; V m_axis[3]; V h; };
struct BoxM { V c; M3 m_m; V h; };
struct BoxF { V c; Mf m_m; V h; };
struct BoxP { V c; V* m_axis; V h; };

// baseline (folds)
float B0(BoxA* p, int i, V* n) { V* e = &p->m_axis[i]; return e->y * n->x - e->x * n->y; }
// index types
float U1(BoxA* p, unsigned i, V* n) { V* e = &p->m_axis[i]; return e->y * n->x - e->x * n->y; }
float S1(BoxA* p, short i, V* n) { V* e = &p->m_axis[i]; return e->y * n->x - e->x * n->y; }
float C1(BoxA* p, char i, V* n) { V* e = &p->m_axis[i]; return e->y * n->x - e->x * n->y; }
float UC1(BoxA* p, unsigned char i, V* n) { V* e = &p->m_axis[i]; return e->y * n->x - e->x * n->y; }
// pointer member
float P1(BoxP* p, int i, V* n) { V* e = &p->m_axis[i]; return e->y * n->x - e->x * n->y; }
// accessor on the matrix member
float M1(BoxM* p, int i, V* n) { V& e = p->m_m[i]; return e.y * n->x - e.x * n->y; }
float M2(BoxM* p, int i, V* n) { V* e = p->m_m.Row(i); return e->y * n->x - e->x * n->y; }
// float matrix, float view
float F1(BoxF* p, int i, V* n) { float* e = p->m_m.m[i]; return e[1] * n->x - e[0] * n->y; }
// base pointer local
float L1(BoxA* p, int i, V* n) { V* axes = p->m_axis; V* e = &axes[i]; return e->y * n->x - e->x * n->y; }
float L2(BoxA* p, int i, V* n) { V* axes = p->m_axis; return axes[i].y * n->x - axes[i].x * n->y; }
// index from division (as in the original)
float D1(BoxA* p, int k, V* n) { int i = k / 3; V* e = &p->m_axis[i]; return e->y * n->x - e->x * n->y; }
// byte offset spelled out
float O1(BoxA* p, int i, V* n) { V* e = (V*) ((char*) p + 0xc + i * 12); return e->y * n->x - e->x * n->y; }
float O2(BoxA* p, int i, V* n) { V* e = (V*) ((char*) p->m_axis + i * sizeof(V)); return e->y * n->x - e->x * n->y; }
// volatile-free: index held in a two-use named local
float T2(BoxA* p, int i, V* n, int* out) { int j = i * 3; *out = j; float* e = &p->m_axis[0].x + j; return e[1] * n->x - e[0] * n->y; }
// member function (this-relative), as in Intersect
struct BoxT {
	V c; V m_axis[3]; V h;
	float Th(int i, V* n);
	float Tp(BoxT* q, int i, V* n);
};
float BoxT::Th(int i, V* n) { V* e = &m_axis[i]; return e->y * n->x - e->x * n->y; }
float BoxT::Tp(BoxT* q, int i, V* n) { V* e = &q->m_axis[i]; return e->y * n->x - e->x * n->y; }

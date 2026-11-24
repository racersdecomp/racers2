// Probe pairs for `python tools/schedalias.py --selftest` (deep5-a). Each pair pN_a / pN_b is the same code with one
// source change that moves a may-alias edge (notes/vc6_scheduling.md 7.2); the selftest maps _b's alias relation onto
// _a's scheduler log, rebuilds the memory edges and must predict _b's real issue order. Not part of the game; never
// linked.
struct sOwnerP { char m_pad[440]; int m_w, m_h; };
struct sV2P { float m_x, m_y; sV2P(float a, float b) : m_x(a), m_y(b) {} };
struct sV2Q { float m_x, m_y; void Set(float s) { m_x = s; m_y = s; } };
extern const float g_kP;
static const float s_kP = 1.3f;
extern int g_nP;

struct cProbeA {
	int m_pad0;
	sOwnerP* m_owner;
	float m_aspect;
	int m_detail;
	int m_mode;
	sV2Q m_v;
	int m_n, m_m;
	int m_f;
	sV2P m_w;
	float m_a, m_b;
	int m_k;
	sV2Q* V() { return &m_v; }

	void p1_a();
	void p1_b();
	void p2_a(float s);
	void p2_b(float s);
	void p3_a(float s);
	void p3_b(float s);
	void p4_a();
	void p4_b();
	void p5_a(float s);
	void p5_b(float s);
};

// p1: a named const global in an x87 op aliases the later member stores; a literal does not (0x46b4d0)
void cProbeA::p1_a() { m_aspect = ((float) m_owner->m_w / (float) m_owner->m_h) * g_kP; m_detail = 1; m_mode = 1; }
void cProbeA::p1_b() { m_aspect = ((float) m_owner->m_w / (float) m_owner->m_h) * 1.3f; m_detail = 1; m_mode = 1; }

// p2: plain member path vs an inline helper returning the sub-object pointer (7.2 rows 2 / 3)
void cProbeA::p2_a(float s) { m_v.m_x = s; m_v.m_y = s; m_n = m_m + 1; }
void cProbeA::p2_b(float s) { V()->m_x = s; V()->m_y = s; m_n = m_m + 1; }

// p3: member stores vs the same stores in an inline member function of the sub-object (Q1, vc6_scheduling 7.5 lever 3)
void cProbeA::p3_a(float s) { m_f = 0; m_v.m_x = s; m_v.m_y = s; m_n = m_m + 1; }
void cProbeA::p3_b(float s) { m_f = 0; m_v.Set(s); m_n = m_m + 1; }

// p4: extern const vs file-static const: both named symbols (expected: the same relation)
void cProbeA::p4_a() { m_aspect = ((float) m_owner->m_w / (float) m_owner->m_h) * g_kP; m_detail = 1; m_mode = 1; }
void cProbeA::p4_b() { m_aspect = ((float) m_owner->m_w / (float) m_owner->m_h) * s_kP; m_detail = 1; m_mode = 1; }

// p5: a call between a store and a may-alias load (the barrier clears c2's memory lists: no edge across it); the
// pair differs by the helper pointer as in p2
extern void FUN_probeCallP();
void cProbeA::p5_a(float s) { m_v.m_x = s; FUN_probeCallP(); m_v.m_y = s; m_n = m_m + 1; }
void cProbeA::p5_b(float s) { V()->m_x = s; FUN_probeCallP(); V()->m_y = s; m_n = m_m + 1; }

// t70 (xr26): does a second inline setter instance through a memory-loaded pointer make an
// address-taken local (out-of-line element ctor) escape (flags 02 -> 06)?  Compare escape logs:
// python ../_ilout/xr26/escw2.py tools/ilab/t70_escape.cpp f_
struct E { E(); int a, b; };
struct L { E e[2]; unsigned char cnt; L() : cnt(0) {} };
struct M { int pad; short mat; L layers; void Set(int x) { mat = (short) x; } int Get() { return mat; } };
struct H { M* m; int nm; int flag; };
void Draw(M*);
void f_two(H* h) {              // yes form: two inline Set instances
    M* m = h->m; L saved; int old; int nm = h->nm;
    if (nm != -1) { old = m->Get(); m->Set(nm); }
    if (h->flag) { saved = m->layers; m->layers.cnt = 1; }
    Draw(m);
    if (h->flag) m->layers = saved;
    if (nm != -1) m->Set(old);
}
void f_one(H* h) {              // no form: the restore writes the field directly
    M* m = h->m; L saved; int old; int nm = h->nm;
    if (nm != -1) { old = m->Get(); m->Set(nm); }
    if (h->flag) { saved = m->layers; m->layers.cnt = 1; }
    Draw(m);
    if (h->flag) m->layers = saved;
    if (nm != -1) m->mat = (short) old;
}
void f_none(H* h) {             // control: no inline setter at all
    M* m = h->m; L saved; int old; int nm = h->nm;
    if (nm != -1) { old = m->mat; m->mat = (short) nm; }
    if (h->flag) { saved = m->layers; m->layers.cnt = 1; }
    Draw(m);
    if (h->flag) m->layers = saved;
    if (nm != -1) m->mat = (short) old;
}

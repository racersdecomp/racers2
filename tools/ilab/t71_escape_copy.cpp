// t71 (xr26): which c2-created pointer makes `saved` escape in t70: the aggregate copy (inline operator=)?
// python ../_ilout/xr26/escw2.py tools/ilab/t71_escape_copy.cpp f_  then  an.py LOG N per function
struct E { E(); int a, b; };
struct L { E e[2]; unsigned char cnt; L() : cnt(0) {} };
struct M { int pad; short mat; L layers; };
struct H { M* m; int flag; };
void Draw(M*);
void f_both(H* h) {             // save and restore via operator=  (expect 06)
    M* m = h->m; L saved;
    if (h->flag) { saved = m->layers; m->layers.cnt = 1; }
    Draw(m);
    if (h->flag) m->layers = saved;
}
void f_save(H* h) {             // only the save uses operator=; restore memberwise
    M* m = h->m; L saved;
    if (h->flag) { saved = m->layers; m->layers.cnt = 1; }
    Draw(m);
    if (h->flag) { m->layers.e[0].a = saved.e[0].a; m->layers.cnt = saved.cnt; }
}
void f_rest(H* h) {             // only the restore uses operator=
    M* m = h->m; L saved;
    if (h->flag) { saved.e[0].a = m->layers.e[0].a; saved.cnt = m->layers.cnt; m->layers.cnt = 1; }
    Draw(m);
    if (h->flag) m->layers = saved;
}
void f_mw(H* h) {               // no operator= at all
    M* m = h->m; L saved;
    if (h->flag) { saved.e[0].a = m->layers.e[0].a; saved.cnt = m->layers.cnt; m->layers.cnt = 1; }
    Draw(m);
    if (h->flag) { m->layers.e[0].a = saved.e[0].a; m->layers.cnt = saved.cnt; }
}

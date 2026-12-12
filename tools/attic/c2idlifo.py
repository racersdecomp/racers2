"""lifocheck.py LOG... - verify on a `c2forcepop ids` log that every REUSE takes the most recently FREEd record
(LIFO free list DAT_107ae038) and that NEW only happens when the stack is empty."""
import sys
for p in sys.argv[1:]:
    st, ok, bad, newok, newbad = [], 0, 0, 0, 0
    for l in open(p):
        t = l.split()
        if not t:
            continue
        if t[0] == 'FREE':
            st.append(int(t[2], 16))
        elif t[0] == 'REUSE':
            i = int(t[2], 16)
            if st and st[-1] == i:
                ok += 1
                st.pop()
            else:
                bad += 1
                if i in st:
                    st.remove(i)
        elif t[0] == 'NEW':
            if st:
                newbad += 1
            else:
                newok += 1
    print('%s: REUSE lifo-ok %d bad %d; NEW with empty list %d, non-empty %d' % (p, ok, bad, newok, newbad))

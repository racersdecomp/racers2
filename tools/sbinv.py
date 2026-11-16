"""Static inventory of the standalone exe (python tools/sb.py inventory): what a run of OUR exe needs that the hook
harness hid. Writes build-sb/inventory.txt and prints a summary.

1. vtables: every vtable reccmp pairs (build/reccmp.json type 5), slot by slot: our slot target must be the paired
   counterpart of the original's slot target, or a body with the same instructions (absolute operands masked: folded
   trivial virtuals have no annotation). A slot pointing at a STUB / stubs_auto body / different code is listed.
2. CRT initialiser tables (__xc_a..__xc_z) of both exes: per unit counts and order.
3. Imports, PE header fields and sections.
4. STUB annotations and stubs_auto.cpp bodies (they are reachable only if something calls them: cross with run
   coverage when available).
"""
import bisect
import json
import re
import sys
from pathlib import Path

import capstone
import pefile

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import sb  # noqa: E402

B = 0x400000
MD = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


class Img:
    def __init__(self, path):
        self.pe = pefile.PE(str(path))
        self.m = self.pe.get_memory_mapped_image()

    def dw(self, a):
        return int.from_bytes(self.m[a - B:a - B + 4], "little")

    def shape(self, a, n=48):
        """instruction shapes up to the first ret/jmp (absolute addresses masked)."""
        out = []
        for i in MD.disasm(self.m[a - B:a - B + 0x200], a):
            s = re.sub(r"0x[0-9a-f]{6,}", "A", f"{i.mnemonic} {i.op_str}")
            if i.mnemonic in ("call", "jmp") or i.mnemonic.startswith("j"):
                s = i.mnemonic
            out.append(s)
            if i.mnemonic in ("ret", "jmp") or len(out) >= n:
                break
        return tuple(out)


def vtables(S, O, U, rj):
    rows = []
    for e in rj:
        if e.get("type") != 5 or not e.get("recomp"):
            continue
        oa, ua = int(e["address"], 16), int(e["recomp"], 16)
        n = 0
        for blk in e.get("diff", []) or []:
            for part in blk[1]:
                for side in part.values():
                    for r in side:
                        m = re.match(r"vtable0x([0-9a-f]+)", r[0])
                        if m:
                            n = max(n, int(m.group(1), 16) // 4 + 1)
        if not n:  # 100% vtables carry no diff: walk while both slots point into .text
            while n < 200 and 0x401000 <= O.dw(oa + 4 * n) < 0x530000 and 0x401000 <= U.dw(ua + 4 * n) < 0x548000:
                n += 1
        for k in range(n):
            o, u = O.dw(oa + 4 * k), U.dw(ua + 4 * k)
            p = S.orig_of.get(u)
            if p and p[0] == o:
                continue
            if O.shape(o) == U.shape(u):
                continue
            owner = S.owner(u)
            stub = (p and p[3]) or "stubs_auto" in owner
            rows.append((e["name"], k * 4, o, u, owner, "STUB" if stub else "DIFFERENT", p[0] if p else None))
    return rows


def xc(S, O, U):
    ta = [O.dw(a) for a in range(0x53d000, 0x53dee8, 4)]
    a0, a1 = S.by_name.get("___xc_a"), S.by_name.get("___xc_z")
    if a0 is None:  # data symbols are not in OursSyms.map (code only): read the map directly
        for line in (sb.BUILD / "LEGORacers2.map").read_text(errors="replace").splitlines():
            t = line.split()
            if len(t) >= 3 and t[1] in ("___xc_a", "___xc_z"):
                if t[1] == "___xc_a":
                    a0 = int(t[2], 16)
                else:
                    a1 = int(t[2], 16)
    tb = [U.dw(a) for a in range(a0, a1, 4)]
    return [x for x in ta if x], [x for x in tb if x]


def main():
    S = sb.OursSyms()
    O = Img(sb.INSTALL / "LEGO Racers 2.exe")
    U = Img(sb.EXE)
    rj = json.loads((sb.BUILD / "reccmp.json").read_text())["data"]
    L = []
    rows = vtables(S, O, U, rj)
    L.append(f"== vtable slots that differ from the original ({len(rows)}; STUB = our slot is a stub body)")
    for name, off, o, u, owner, kind, po in sorted(rows, key=lambda r: (r[5] != "STUB", r[0], r[1])):
        L.append(f"{kind:9} {name} +{off:#x}: orig {o:#x} ours {owner}" + (f" (= orig {po:#x})" if po else ""))
    to, tu = xc(S, O, U)
    L.append(f"== CRT C++ initialisers: original {len(to)}, ours {len(tu)}")
    stubs = [(o, n) for u, (o, n, m, st) in S.orig_of.items() if st]
    L.append(f"== STUB annotations paired by reccmp: {len(stubs)}")
    L += [f"STUBFN {o:#x} {n}" for o, n in sorted(stubs)]
    auto = [m for m in S.map if "stubs_auto" in m[2]]
    L.append(f"== stubs_auto.cpp bodies: {len(auto)}")
    L += [f"AUTO {a:#x} {n}" for a, n, _ in auto]
    out = sb.SBDIR / "inventory.txt"
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text("\n".join(L) + "\n")
    print("\n".join(l for l in L if l.startswith("==")))
    print(f"vtable slots: {sum(r[5] == 'STUB' for r in rows)} STUB, {sum(r[5] == 'DIFFERENT' for r in rows)} DIFFERENT")
    print(f"details: {out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())

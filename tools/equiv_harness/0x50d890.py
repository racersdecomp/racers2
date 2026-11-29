# equiv harness for 0x50d890 FUN_0050d890(const Vector* p_points, int p_count, float p_t, Vector* p_out)
# (fp2, 2026-11-28). Random stack words give p_count in the millions (pow loop never ends: ARTEFACT-garbage),
# so this builds a real control polygon: p_count 1..6 points of moderate floats, p_t in [0, 1], p_out in the arena.
# Usage: python tools/equiv.py 0x50d890   (used automatically: tools/equiv_harness/0x<addr>.py)
import struct

ARENA = 0x3F000000
PTS = ARENA + 0x100   # inside the arena equiv maps (ARENA_PAGES pages)
OUT = ARENA + 0x40


def f32(x):
    return struct.unpack("<I", struct.pack("<f", x))[0]


def build(orig_addr, rnd):
    n = rnd.randint(1, 6)
    pts = b"".join(struct.pack("<fff", *[rnd.uniform(-100.0, 100.0) for _ in range(3)]) for _ in range(n))
    t = rnd.random()
    if rnd.random() < 0.1:
        t = rnd.choice([0.0, 1.0, 0.5])
    out = struct.pack("<fff", *[rnd.uniform(-5.0, 5.0) for _ in range(3)])
    return {"blob": {PTS: pts, OUT: out}, "args": [PTS, n, f32(t), OUT]}

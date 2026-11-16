"""MSVC6 (c2.dll 12.00.8966) back-end constants, verified on OUR scratch copy.

These are documentation constants, re-checked against our C2.DLL with tools/c2log/c2dis.py. The
addresses, node-field offsets and the priority-formula shape were first published by the Black &
White decomp project (github.com/nadavbh12/bw1-decomp, docs/msvc6_scheduler.md, docs/msvc6_inliner.md);
credited there and in notes/vc6_codegen_levers.md. The inliner budget numbers and the register
colouring rules were measured on our cl.exe (notes/scratch_keep/sched2/*.py).

tools/c2log/c2dis.py disassembles any range of the toolchain's C2.DLL read-only, and lists xrefs to
a VA. It never writes the DLL; code generation is never perturbed. A live logger that patches a
scratch copy of c2.dll and dumps the scheduler's per-node decisions was specified but NOT built this
round (notes/workers/sched2.md explains); the facts below came from static reading plus black-box
probing, which was enough for the stuck cases.
"""

IMAGE_BASE = 0x10700000

# Hook / function addresses (function starts in our copy, verified)
SCHED_ENTRY = 0x107374aa   # once per function
WINDOW_BUILDER = 0x10737a43  # 81-node window; limit at cmp esi,0x50 / jg 0x10737a55
PRIORITY = 0x1073a684       # heights, out-degrees, priorities (0x1073a786..0x1073a841)
LIST_SCHED = 0x1073af90     # list scheduler
NODE_ISSUE = 0x1073b069     # one node issued ([edi] = node)
CYCLE_START = 0x1073b176
READY_INSERT = 0x1073b0ad   # keep ready list sorted by priority then IL order
INSTR_EMIT = 0x1078cefb
PROC_LISTING = 0x10774809   # writes "<name> PROC NEAR" in /FAs listings
SHIFT_HELPER = 0x1073af80   # <<w if w>=0 else >>-w
WEIGHT_ROWS = 0x107a0d98    # per-model priority weight rows, 8 x int16
WEIGHT_ROW_PTR = 0x10799204  # pointer to the current model's weight row
COLOUR_TABLE = 0x107a09e8   # {1,2,3,7,8,4,6} = eax,ecx,edx,esi,edi,ebx,ebp
OPNAME_TABLE = 0x107a5a90   # opcode -> name string

# .bss globals used by the scheduler
G_CURRENT_CYCLE = 0x1079f238
G_WINDOW_END = 0x1079f264
G_READY_HEAD = 0x1079f278
G_CURRENT_WINDOW = 0x1079f268

# Node layout (bytes from node start); w = 16-bit
NODE = {
    "next": 0x00, "succ_edges": 0x0c, "ready_link_a": 0x10, "ready_link_b": 0x14,
    "instruction": 0x1c, "pending_preds_w": 0x20, "out_degree_w": 0x22,
    "priority": 0x28, "ready_key": 0x2c, "earliest_cycle": 0x30, "height_w": 0x34,
    "il_seq_w": 0x36, "flags39": 0x39, "flags3a": 0x3a,
}
# flags39: bit6 critical (cmp-before-branch chain), bit7 top. flags3a: bit0 memory operand, bit1 store.
EDGE = {"next": 0x00, "target_node": 0x0c, "latency_w": 0x14}
INSTR = {"opcode": 0x04}  # opcode indexes OPNAME_TABLE

WINDOW_NODE_LIMIT = 81

# Inliner (read from c2.dll by inl1 and measured on our cl.exe; notes/vc6_inlining.md)
INLINER_DRIVER = 0x107180fd    # budget = clamp(2 * size, 1000, 35000); running total := caller size
INLINER_EXPAND = 0x107181a8    # recursive expander (body, depth, budget, flag); nested budget = budget / sites left
INLINER_COLLECT = 0x10718a2a   # candidate call sites in IL order + their count
INLINER_GROWTH_CHECK = 0x10794a84  # /Os only: reject bodies larger than (args + 2) * vol tuples
G_INLINE_RUNNING_TOTAL = 0x1079f234  # caller size + inlined sizes; > 35000 stops all inlining
SYM_SIZE_W = 0x6d              # callee/caller size (front-end units, int16), read from the IL file
SYM_NPARAMS_W = 0x6b
SYM_FLAGS = 0x73               # 0x2000 __forceinline, 0x80 inline-declared, 0x10 being expanded
INLINE_FREE_IL = 40
INLINE_BUDGET_FLOOR = 1000
INLINE_BUDGET_CAP = 35000
INLINE_TOTAL_CAP = 35000
INLINE_DEFAULT_DEPTH = 8

# Register colouring (measured): callee-saved order and the ranking rule.
CALLEE_SAVED_ORDER = ["esi", "edi", "ebx", "ebp"]  # then spill
# rank key = weighted reference count; weight = 1 per read/write/compare, x~6-8 per enclosing loop
# level; address-taken -> memory. Tie-break: earliest first-store (definition) order wins.

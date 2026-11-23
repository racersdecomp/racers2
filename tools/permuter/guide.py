"""Diff-driven search guidance.

classify(res)  -> {category: count} from reccmp's instruction diff of a candidate (res = compare result)
distance(res)  -> operand-level distance (0 = identical): a finer score than reccmp's match ratio, used
                  only as a tie-breaker on the flat stretches of the ratio
boost(cats, name) -> weight multiplier for a pass given the categories seen in its parent's diff

Categories
  reg    same instructions, only register names / register order inside an address differ
  imm    same instruction, immediate or displacement differs
  sched  an instruction appears moved (deleted at one place, inserted at another)
  stack  extra/missing load or store of a stack slot ([ebp-x]/[esp+x]) or push/pop
  type   movsx/movzx/cwde/cdq/and-mask/shift/fild/fistp/sar style differences (widths, signedness, fp conversions)
  flow   jump / label / compare-and-branch differences
  call   call instruction added/removed/different
  shape  anything else (different instruction mix)
"""
import re

REG = r"\b(?:e?[abcd]x|e?[sd]i|e?[sb]p|[abcd][lh]|st\(\d\)|xmm\d)\b"
REG_RE = re.compile(REG)
TYPE_OPS = {"movsx", "movzx", "cwde", "cdq", "cbw", "sar", "shr", "shl", "sal", "fild", "fistp", "fist", "fld", "fstp",
            "fst", "fcomp", "fcom", "fnstsw", "sahf", "test", "setne", "sete", "setl", "setg", "setle", "setge", "neg",
            "sbb", "adc", "not"}
FLOW_OPS = {"jmp", "je", "jne", "jl", "jg", "jle", "jge", "jb", "ja", "jbe", "jae", "js", "jns", "jz", "jnz", "loop",
            "jecxz", "jp", "jnp", "cmp"}

CATS = {
    "reg": {"stmt_move", "stmt_move_far", "ctor_init_split", "temp_sink_move", "ternary_form", "commute", "commute_any", "sink_decl", "reassoc", "reorder_decls", "move_decl", "split_merge_decl", "reorder_stmts", "reuse_local",
            "fresh_local", "index_form", "elem_ptr", "incdec", "hoist_multi", "unhoist", "hoist_temp", "inline_temp",
            "arm_dup", "arm_merge", "loop_inv_local", "loop_inv_call", "lm_merge_locals", "lm_hoist_decl", "lm_call_temp"},
    "imm": {"cast_variant", "add_cast", "local_type", "fp_suffix", "index_form", "elem_ptr"},
    "sched": {"stmt_move", "stmt_move_far", "ctor_init_split", "float_temp", "temp_sink_move", "reorder_stmts", "sink_decl", "hoist_multi", "hoist_temp", "unhoist", "inline_temp", "ref_temp", "move_decl",
              "reorder_decls", "split_merge_decl", "fresh_local", "reuse_local", "fp_split_assign", "fp_merge_assign", "fp_split_any", "lm_store_perm", "fp_name_call", "fp_inline_call", "fp_name_expr", "fp_name_call_any"},
    "stack": {"hoist_multi", "hoist_temp", "unhoist", "inline_temp", "ref_temp", "reuse_local", "fresh_local",
              "split_merge_decl", "elem_ptr", "inline_helper", "fold_helper", "loop_inv_local", "lm_merge_locals", "lm_dup_expr"},
    "type": {"local_type", "add_cast", "cast_variant", "cmp_sign", "fp_suffix", "fp_cast", "fp_local_type"},
    "flow": {"unwalk", "ternary_form", "swap_if_else", "flip_compare", "cond_style", "loop_form", "and_chain", "ternary", "early_return",
             "switch_order", "cmp_sign", "ptr_walk", "elem_ptr", "compound_assign", "arm_dup", "arm_merge", "lm_single_exit", "lm_switch_break"},
    "call": {"inline_helper", "fold_helper", "hoist_temp", "hoist_multi", "unhoist", "inline_temp"},
    "shape": {"unwalk", "ternary_form", "float_temp", "fp_commute_same", "inline_helper", "fold_helper", "ptr_walk", "elem_ptr", "loop_form", "compound_assign", "ref_temp",
              "ternary", "early_return", "and_chain", "reassoc", "fp_split_assign", "fp_merge_assign", "loop_inv_local", "lm_step_perm", "lm_double"},
}


def norm(text):
    return text.split(" \t(")[0].strip()


def split_inst(text):
    t = norm(text)
    parts = t.split(None, 1)
    return (parts[0] if parts else ""), (parts[1] if len(parts) > 1 else "")


def regs_only(a, b):
    """operand strings equal after replacing register names (and sorting the terms of an address)"""
    if a == b:
        return True
    na = REG_RE.sub("R", a)
    nb = REG_RE.sub("R", b)
    if na == nb:
        return True
    sa = sorted(re.split(r"[ ,+\[\]*]+", a))
    sb = sorted(re.split(r"[ ,+\[\]*]+", b))
    return sa == sb or sorted(REG_RE.sub("R", x) for x in sa) == sorted(REG_RE.sub("R", x) for x in sb)


def is_stack(op):
    return "[ebp" in op or "[esp" in op


def pair_cost(a, b):
    ma, oa = split_inst(a)
    mb, ob = split_inst(b)
    if ma != mb:
        return 1.0, "type" if (ma in TYPE_OPS or mb in TYPE_OPS) else ("flow" if (ma in FLOW_OPS or mb in FLOW_OPS) else "shape")
    if oa == ob:
        return 0.0, None
    if regs_only(oa, ob):
        return 0.25, "reg"
    return 0.6, "imm"


def classify_and_distance(res):
    d = res.diff
    cats = {}
    dist = 0.0

    def bump(c, n=1):
        cats[c] = cats.get(c, 0) + n
    ins, dele = [], []
    for tag, i1, i2, j1, j2 in d.codes:
        if tag == "equal":
            continue
        o = [norm(x[1]) for x in d.orig_inst[i1:i2]]
        r = [norm(x[1]) for x in d.recomp_inst[j1:j2]]
        if tag == "replace":
            if len(o) == len(r):
                for a, b in zip(o, r):
                    c, k = pair_cost(a, b)
                    dist += c
                    if k:
                        bump(k)
            else:
                dist += max(len(o), len(r))
                dele.extend(o)
                ins.extend(r)
        elif tag == "insert":
            ins.extend(r)
        elif tag == "delete":
            dele.extend(o)
    pool = list(dele)
    for x in ins:
        if x in pool:
            pool.remove(x)
            bump("sched")
            dist += 0.5
        else:
            dist += 1.0
            bump(kind_of(x))
    for x in pool:
        dist += 0.5
        bump(kind_of(x))
    return cats, dist


def kind_of(text):
    m, o = split_inst(text)
    if m == "call":
        return "call"
    if m in FLOW_OPS:
        return "flow"
    if m in TYPE_OPS:
        return "type"
    if (m in ("mov", "push", "pop", "lea") and is_stack(o)) or m in ("push", "pop"):
        return "stack"
    return "shape"


def ninst(res):
    return max(1, len(res.diff.orig_inst))


def boost(cats, name):
    """weight multiplier of pass `name` given the categories of the parent's diff"""
    if not cats:
        return 1.0
    total = sum(cats.values())
    m = 1.0
    for c, n in cats.items():
        if name in CATS.get(c, ()):
            m += 4.0 * n / total
    return m

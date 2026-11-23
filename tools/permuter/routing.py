"""Diff-class routing: which passes a function gets, by the class of its reccmp diff (classify.py, sched1).

class      what the diff is                                   passes boosted (x4 weight; the rest stay available)
reorder    same instructions, other order                      stmt_move stmt_move_far reorder_stmts sink_decl move_decl reorder_decls
                                                               split_merge_decl temp_sink_move unhoist ctor_init_split
                                                               (+ float_temp when the moved instructions are x87)
regswap    + registers renamed                                 reorder_decls move_decl sink_decl split_merge_decl unhoist
                                                               temp_sink_move hoist_multi hoist_temp ternary_form stmt_move
                                                               reuse_local fresh_local
stackslot  + [esp+n] differs                                   reorder_decls move_decl unhoist hoist_multi hoist_temp
                                                               ref_temp temp_sink_move ternary_form fresh_local reuse_local
addrorder  + order of terms in [] (lea / loop set-up)          unwalk ptr_walk elem_ptr index_form loop_form reassoc commute
fpcommute  + x87 operand roles swapped                         symbol-numbering passes first (perm5, passes4.py: decl_perm decl_hoist decl_sink
                                                               drop_dead_local param_swap param_fresh struct_scope_split/merge scope_block; with --unsafe also
                                                               decl_perm_mem struct_scope_any), then float_temp fp_commute_same (--fp on) hoist_multi commute
shape      different instructions                              ternary_form unwalk temp_sink_move unhoist hoist_temp loop_form
                                                               and_chain early_return ternary compound_assign
symbol     naming artefacts only                               (nothing: not a body problem)
A constructor (function name == class name) additionally gets ctor_init_split + stmt_move stmt_move_far + reorder_stmts.
fp passes (--fp) are switched on for fpcommute and for any function whose diff moves x87 instructions.
"""
import json
import os

ROUTE = {
    "reorder": "stmt_move stmt_move_far reorder_stmts sink_decl move_decl reorder_decls split_merge_decl temp_sink_move unhoist",
    "regswap": "decl_perm decl_hoist decl_sink reorder_decls move_decl sink_decl split_merge_decl unhoist temp_sink_move hoist_multi hoist_temp ternary_form "
               "stmt_move reuse_local fresh_local arm_dup arm_merge loop_inv_local lm_merge_locals lm_hoist_decl lm_call_temp",
    "stackslot": "reorder_decls move_decl unhoist hoist_multi hoist_temp ref_temp temp_sink_move ternary_form fresh_local reuse_local loop_inv_local lm_merge_locals lm_call_temp lm_dup_expr",
    "addrorder": "unwalk ptr_walk elem_ptr index_form loop_form reassoc commute arm_dup arm_merge loop_inv_local loop_inv_call lm_step_perm lm_store_perm",
    "fpcommute": "decl_perm decl_hoist decl_sink drop_dead_local param_swap param_fresh struct_scope_split struct_scope_merge scope_block "
                 "decl_perm_mem struct_scope_any float_temp fp_commute_same hoist_multi commute fp_split_assign fp_merge_assign fp_split_any fp_name_call fp_inline_call fp_name_expr fp_name_call_any",
    "shape": "ternary_form unwalk temp_sink_move unhoist hoist_temp loop_form and_chain early_return ternary compound_assign fp_name_call fp_inline_call fp_name_expr fp_split_assign fp_merge_assign arm_dup arm_merge lm_single_exit lm_switch_break lm_double",
    "symbol": "",
}
CTOR = "ctor_init_split stmt_move stmt_move_far reorder_stmts"


def load_classes(path):
    """{addr: (class, kinds dict)} from classify.py's --out tsv"""
    out = {}
    if not path or not os.path.exists(path):
        return out
    for line in open(path):
        f = line.rstrip("\n").split("\t")
        if len(f) < 9:
            continue
        try:
            kinds = json.loads(f[8])
        except ValueError:
            kinds = {}
        out[int(f[0], 16)] = (f[2], kinds)
    return out


def plan(cls, kinds, is_ctor):
    """-> (set of boosted pass names, want_fp)"""
    names = set(ROUTE.get(cls, "").split())
    if cls == "reorder" and kinds.get("fp"):
        names |= {"float_temp"}
    if is_ctor:
        names |= set(CTOR.split())
    want_fp = cls == "fpcommute" or bool(kinds.get("fp"))
    if want_fp:
        names |= {"float_temp", "fp_commute_same"}
    return names, want_fp

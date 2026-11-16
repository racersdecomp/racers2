#!/usr/bin/env python
"""Lint for the clean-room specification set (docs/spec/): fails on material a clean-side reader must not see.

  python tools/speclint.py [--derived] [files or directories ...]     (default: docs/spec)

Checks (each hit prints file:line: [check] text; exit 1 if any):
  addr     hex numbers that look like addresses of the original executable: 0x400000-0x6fffff written with six
           digits (0x4a2a30) or eight digits with leading zeros (0x004a2a30). Code is 0x40xxxx-0x51xxxx, data
           and the BSS run on to 0x6fxxxx. Data-file constants have other widths and are not affected.
  ident    decompiler / decompilation placeholder identifiers: FUN_, LAB_, DAT_, PTR_, thunk_, m_unk, g_unk,
           VTable0x, cUnk0x, sUnk0x, vftable, and `// FUNCTION:`-style annotations.
  fence    code fences tagged as C, C++ or assembly, and untagged fences whose body looks like C (statements
           ending in ';', '->', braces on their own line).
  words    code-oriented vocabulary (see WORDS): register names, decompiler and matching-tool names, source-tree
           paths, "vtable", "this->", "decompiled" (outside README.md / CONTRIBUTING.md, which describe the
           provenance), "byte-exact" and similar.
  link     links that leave the spec set: to docs/internal, src/, tools/, hook/, notes/, or any relative path
           that climbs out of docs/spec/.
  quote    a quoted string of 60 characters or more (game text must be described, not quoted).
  tag      a content page (not README / CONTRIBUTING / questions) without any OBSERVED / DERIVED / COMMUNITY /
           UNKNOWN tag.
A line may be exempted from one check with an HTML comment naming it and a reason:
  <!-- speclint: allow addr - <reason> -->   (exemptions are listed in the output; use them sparingly)

--derived lists every line tagged DERIVED (for the register in docs/spec/questions.md).
"""
import argparse
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SPEC = os.path.join(ROOT, 'docs', 'spec')
META = {'README.md', 'CONTRIBUTING.md'}           # may talk about the decompilation (provenance, rules)
NO_TAG_NEEDED = META | {'questions.md'}

ADDR = re.compile(r'\b0x(?:00)?([4-6][0-9a-fA-F]{5})\b')
IDENT = re.compile(r'\b(?:FUN_[0-9a-fA-F]|LAB_[0-9a-fA-F]|DAT_[0-9a-fA-F]|PTR_[A-Za-z0-9]|thunk_|m_unk|g_unk|'
                   r'VTable0x|cUnk0x|sUnk0x|vftable)|//\s*(?:FUNCTION|GLOBAL|VTABLE|STUB|LIBRARY|STRING):')
FENCE_OPEN = re.compile(r'^\s*(```+|~~~+)\s*([A-Za-z0-9+#_-]*)')
CODE_LANGS = {'c', 'cpp', 'c++', 'cc', 'cxx', 'h', 'hpp', 'asm', 'nasm', 'masm', 'x86', 'x86asm', 'gas', 'objdump'}
CLIKE = re.compile(r';\s*$|->|^\s*[{}]\s*$|\b(?:if|while|for|switch|return)\s*\(')
# (pattern, description); case-insensitive, whole words where it matters
WORDS = [
    (r'\b(?:eax|ebx|ecx|edx|esi|edi|esp|ebp|eip)\b', 'x86 register name'),
    (r'\b(?:mov|lea|jmp|jnz|jz|cmp|fld|fstp|fistp|push|pop)\s+(?:e[a-d]x|e[sd]i|e[sb]p|\[|dword|byte|word)', 'instruction'),
    (r'\bghidra\b|\breccmp\b|\bida\s?pro\b|\bcapstone\b|\bobjdiff\b', 'reverse-engineering tool'),
    (r'\bv-?tables?\b|\bvirtual (?:method|function|slot)s?\b|\bthis->', 'C++ implementation vocabulary'),
    (r'\bdecompil\w*', 'reference to the decompilation (tag the statement DERIVED instead)'),
    (r'\bbyte[- ](?:exact|identical|match\w*)\b|\bmatching (?:build|source|decomp\w*)\b', 'matching-project vocabulary'),
    (r'\bsrc/|\btools/|\bhook/|\bnotes/|\bdocs/internal\b|\.cpp\b|\.h\b(?!\w)', 'path into the source tree'),
    (r'\b(?:function|routine|method) at\b|\bcalls? (?:the )?(?:function|method)\b', 'reference to a specific function'),
    (r'\bsName24\b|\bsObjectDesc\b|\bsLayerManagerDesc\b|\bcObject\b|\bcFileCat\b|\bcGameManager\b|\bcMemManager\b|'
     r'\bcDisplay\b|\bcTimer\b|\bcGameFlow\b', 'identifier invented by the decompilation'),
]
WORDS = [(re.compile(p, re.I), d) for p, d in WORDS]
LINK = re.compile(r'\]\(([^)\s]+)\)')
QUOTE = re.compile(r'"([^"\n]{60,})"|“([^”\n]{60,})”')
TAG = re.compile(r'\b(?:OBSERVED|DERIVED|COMMUNITY|UNKNOWN)\b')
ALLOW = re.compile(r'<!--\s*speclint:\s*allow\s+(\w+)\s*-\s*([^>]+?)\s*-->')


def spec_files(paths):
    out = []
    for p in paths:
        if os.path.isdir(p):
            for d, _, fs in os.walk(p):
                out += [os.path.join(d, f) for f in sorted(fs) if f.endswith('.md')]
        elif p.endswith('.md'):
            out.append(p)
    return sorted(out)


def lint(path):
    hits, allowed = [], []
    name = os.path.basename(path)
    rel = os.path.relpath(path, ROOT).replace('\\', '/')
    text = open(path, encoding='utf-8', errors='replace').read()
    lines = text.splitlines()
    fence, fence_lang, fence_start, body = None, '', 0, []

    def hit(n, check, msg, line):
        m = ALLOW.search(line)
        if m and m.group(1) == check:
            allowed.append('%s:%d: [%s] allowed: %s' % (rel, n, check, m.group(2)))
        else:
            hits.append('%s:%d: [%s] %s' % (rel, n, check, msg))

    for n, line in enumerate(lines, 1):
        fm = FENCE_OPEN.match(line)
        if fm:
            if fence is None:
                fence, fence_lang, fence_start, body = fm.group(1), fm.group(2).lower(), n, []
                if fence_lang in CODE_LANGS:
                    hit(n, 'fence', 'code fence tagged %r' % fence_lang, line)
                continue
            if line.strip().startswith(fence[0] * 3):
                if not fence_lang and sum(1 for b in body if CLIKE.search(b)) >= 2:
                    hit(fence_start, 'fence', 'untagged code fence that looks like C', lines[fence_start - 1])
                fence = None
                continue
        if fence is not None:
            body.append(line)
        for m in ADDR.finditer(line):
            hit(n, 'addr', 'address-like hex number %s' % m.group(0), line)
        for m in IDENT.finditer(line):
            hit(n, 'ident', 'placeholder identifier %r' % m.group(0), line)
        for rx, desc in WORDS:
            m = rx.search(line)
            if not m:
                continue
            if name in META and desc.startswith(('reference to the decompilation', 'path into')):
                continue
            hit(n, 'words', '%s: %r' % (desc, m.group(0)), line)
        for m in LINK.finditer(line):
            target = m.group(1)
            if re.match(r'[a-z]+:', target) or target.startswith('#'):
                continue                       # external URL or same-page anchor
            dest = os.path.normpath(os.path.join(os.path.dirname(path), target.split('#')[0]))
            if not (dest + os.sep).startswith(SPEC + os.sep) and dest != SPEC:
                hit(n, 'link', 'link leaves docs/spec/: %s' % target, line)
        for m in QUOTE.finditer(line):
            hit(n, 'quote', 'long quoted string (%d chars): describe instead of quoting' % len(m.group(1) or m.group(2)), line)
    if fence is not None:
        hits.append('%s:%d: [fence] unterminated code fence' % (rel, fence_start))
    if name not in NO_TAG_NEEDED and not TAG.search(text):
        hits.append('%s:1: [tag] no OBSERVED / DERIVED / COMMUNITY / UNKNOWN tag on the page' % rel)
    return hits, allowed


def derived(path):
    rel = os.path.relpath(path, ROOT).replace('\\', '/')
    out = []
    for n, line in enumerate(open(path, encoding='utf-8', errors='replace').read().splitlines(), 1):
        if re.search(r'\bDERIVED\b|\|\s*D\s*\|', line):
            out.append('%s:%d: %s' % (rel, n, line.strip()))
    return out


def main():
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    ap = argparse.ArgumentParser(description='lint docs/spec/ for clean-room safety')
    ap.add_argument('paths', nargs='*', default=[SPEC])
    ap.add_argument('--derived', action='store_true', help='list the lines tagged DERIVED instead of linting')
    args = ap.parse_args()
    files = spec_files(args.paths)
    if args.derived:
        for f in files:
            for ln in derived(f):
                print(ln)
        return 0
    allhits, allallowed = [], []
    for f in files:
        h, a = lint(f)
        allhits += h
        allallowed += a
    for ln in allallowed:
        print(ln)
    for ln in allhits:
        print(ln)
    print('speclint: %d file(s), %d problem(s), %d exemption(s)' % (len(files), len(allhits), len(allallowed)))
    return 1 if allhits else 0


if __name__ == '__main__':
    sys.exit(main())

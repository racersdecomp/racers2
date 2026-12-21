#!/usr/bin/env python
"""iltools_selftest.py - run the quick self-tests of the compiler-research tool family (deep1 tools promoted at
90ea1eee) and print PASS / FAIL / SKIP per tool; exit 1 when any FAILs.

  python tools/iltools_selftest.py [--only ildiff,pickwhy,...] [--full] [--timeout SEC] [--list]

A tool that outlives --timeout is killed (its direct child only: on Windows a compiler it started may keep running
until it ends on its own).
PASS = the tool re-derived its known result; FAIL = it ran and the result differed (or it crashed); SKIP = a
prerequisite is missing (no build / no original exe / the tool has no --selftest). Tools are run one after the
other (each takes CPU slots itself), each as `python tools/<tool>.py --selftest` (`--selftest-full` with --full
where the tool has one). Tools this file does not own are only checked for a `--selftest` flag in their SOURCE (never
invoked to find out: some take their first argument as a unit name).

Also a small library for the tools' own self-tests (imported lazily by them):
  work_dir(group)            build/work-<group> (LR2_WORK overrides), created
  run_dir(here, name)        a fresh per-run directory HERE/selftest/<name>-<pid> (remove with done_dir on success)
  pin(commit, unit, dest)    src/<unit> as of commit~1 (pre) and commit (post), from git, written as
                             dest/pre/<unit> and dest/post/<unit>; SystemExit if the two are equal or git fails
  need_build()               None, or the reason the full build is missing (SKIP)
Pinned sources compile against the headers of their OWN commit (pin() extracts src/**/*.h next to the unit, and quoted
includes search the including file's directory first), so later header drift cannot break them.
"""
import argparse
import os
import re
import shutil
import subprocess
import sys
import time
import lr2paths

TOOLDIR = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(TOOLDIR)

# the fixing commits (non-merge) whose pre / post sides the self-tests rebuild from git
PIN_SLOT_PICK = 'b7d6c1d2'      # 0x4d8950 0x445a80 0x50bea0 0x46d3c0
PIN_LOCAL = '5f107520'          # 0x4d3a60 0x485160 0x471f40 0x41ba30 0x4716e0 0x467ba0 0x47fa00
PIN_DISPLAY_DTORS = ('ca65e449', '2e8a5dc7')  # g_display member dtors (b279, 2 commits): 0x4ab9e0 99.57 -> 94.22


def work_dir(group):
    d = os.environ.get('LR2_WORK') or os.path.join(ROOT, 'build', 'work-' + group)
    os.makedirs(d, exist_ok=True)
    return d


def run_dir(here, name):
    d = os.path.join(here, 'selftest', '%s-%d' % (name, os.getpid()))
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    return d


def done_dir(d):
    shutil.rmtree(d, ignore_errors=True)


def git_show(rev, path):
    r = subprocess.run(['git', 'show', '%s:%s' % (rev, path)], cwd=ROOT, capture_output=True)
    if r.returncode:
        raise SystemExit('selftest: git show %s:%s failed: %s' % (rev, path, r.stderr.decode(errors='replace')[:200]))
    return r.stdout


def _headers(rev, d):
    """extract src/**/*.h as of rev into d (quoted includes search the including file's directory first, so the pinned
    unit compiles against the headers of ITS OWN commit and later header drift cannot break it)."""
    import io
    import tarfile
    r = subprocess.run(['git', 'archive', '--format=tar', rev, 'src'], cwd=ROOT, capture_output=True)
    if r.returncode:
        raise SystemExit('selftest: git archive %s failed: %s' % (rev, r.stderr.decode(errors='replace')[:200]))
    with tarfile.open(fileobj=io.BytesIO(r.stdout)) as t:
        for m in t.getmembers():
            if m.isfile() and m.name.lower().endswith(('.h', '.inc')):
                m.name = m.name[len('src/'):]
                t.extract(m, d)


def pin(commit, unit, dest, near=None):
    """-> (pre_path, post_path). near (e.g. '0x4d8950'): require that the function's text differs between the sides."""
    pre, post = git_show(*lr2paths.src_rev(commit + '~1', unit).split(':', 1)), git_show(*lr2paths.src_rev(commit, unit).split(':', 1))
    if pre == post:
        raise SystemExit('selftest: %s does not change src/%s (pin is wrong)' % (commit, unit))
    if near:
        import re
        pat = re.compile(rb'FUNCTION:\s*LEGORACERS2\s+' + near.encode() + rb'\b', re.I)

        def body(t):
            m = pat.search(t)
            if not m:
                raise SystemExit('selftest: %s not annotated in src/%s at %s' % (near, unit, commit))
            q = t.find(b'// FUNCTION:', m.end())
            return t[m.start():q if q >= 0 else len(t)]
        if body(pre) == body(post):
            raise SystemExit('selftest: %s does not change %s in src/%s (pin is wrong)' % (commit, near, unit))
    out = []
    for side, data in (('pre', pre), ('post', post)):
        d = os.path.join(dest, side)
        os.makedirs(d, exist_ok=True)
        _headers(commit + ('~1' if side == 'pre' else ''), d)
        p = os.path.join(d, unit)
        open(p, 'wb').write(data)
        out.append(p)
    return tuple(out)


def side_headers(src):
    """{name: text} of the headers lying beside a source file outside src/ (a pin()-ned fixture): a tool that compiles a
    copy of that source elsewhere must take them along. {} for no file / a file in src/ itself."""
    if not src:
        return {}
    d = os.path.dirname(os.path.abspath(src))
    if os.path.normcase(d) == os.path.normcase(os.path.join(ROOT, 'src')):
        return {}
    return {n: open(os.path.join(d, n), 'rb').read().decode('latin-1')
            for n in os.listdir(d) if n.lower().endswith(('.h', '.inc'))}


# The landed fixes the SCORING self-tests re-discover, undone on TODAY's unit: (old, new) replacements inside the
# function. Scoring a source from an old commit does not work (the scorer pairs symbols by the current build's names, so
# renames read as n/a or lost percent); undoing the fix on the current text keeps names and headers right. A later edit
# of these lines makes unfix() fail loudly: update the entry, or drop the row if the construct is gone.
UNFIX = {
    0x4d8950: ('displaytexture.cpp', [
        ('\tint stepX;\n\tint stepY;\n\tunsigned int y;\n', ''),
        ('\t\t\tstepX = ', '\t\t\tint stepX = '), ('\t\t\tstepY = ', '\t\t\tint stepY = '),
        ('\t\t\ty = 0;\n', '\t\t\tunsigned int y = 0;\n')]),
    0x445a80: ('legocar.cpp', [('count = p_model->m_pModel->m_numGroups;', 'count = base->m_numGroups;')]),
    0x46d3c0: ('worldrain.cpp', [(
        '\t\tcReverbAreaManager* areas = gTheGameManager.m_pReverbAreaManager;\n\t\tcCamera* owner = m_owner;\n'
        '\t\tm_outside = areas->IsOutsideAllAreas(owner);\n',
        '\t\tm_outside = gTheGameManager.m_pReverbAreaManager->IsOutsideAllAreas(m_owner);\n')]),
    0x50bea0: ('hulltriangle.cpp', [
        ('j++, v++) {', 'j++) {'), ('if (*v == p_v0 || *v == p_v1) {', 'if (v[j] == p_v0 || v[j] == p_v1) {')]),
    0x485160: ('corkscrew.cpp', [
        ('\t}\n\telse {\n\t\t// One ternary', '\t\tm_sounds[3]->StartSound();\n\t\treturn;\n\t}\n\t{\n\t\t// One ternary')]),
    0x4d3a60: ('occlusion.cpp', [
        ('cell->m_half.m_y < pos.m_y) {\n\t\t\tCreateViewingFrustumInformation(p_camera);\n\t\t\treturn 0;\n\t\t}\n',
         'cell->m_half.m_y >= pos.m_y) {\n'),
        ('\t\treturn 1;\n\t}\n\tCreateViewingFrustumInformation(p_camera);',
         '\t\treturn 1;\n\t\t}\n\t}\n\tCreateViewingFrustumInformation(p_camera);')]),
    0x4b1fa0: ('netsession.cpp', [
        ('\t\tcase tNetAddrParamString:\n\t\t\tstrcpy(text, p_values[i]);\n\t\t\tbreak;\n'
         '\t\tcase tNetAddrParamNumber:\n\t\t\tatol(p_values[i]);\n\t\t\tbreak;\n',
         '\t\tcase tNetAddrParamNumber:\n\t\t\tatol(p_values[i]);\n\t\t\tbreak;\n'
         '\t\tcase tNetAddrParamString:\n\t\t\tstrcpy(text, p_values[i]);\n\t\t\tbreak;\n'),
        ('\t\t\tvalue = atol(p_values[i]);\n\t\t\tif (value >= m_numDevices) {',
         '\t\t\tif (atol(p_values[i]) >= m_numDevices) {')]),
    0x48c540: ('slizerdisk.cpp', [
        ('m_targetVel.m_x = bodyPos.m_x * (push = m_speed);',
         'push = m_speed;\n\t\t\tm_targetVel.m_x = bodyPos.m_x * push;')]),
    0x501230: ('watercourse.cpp', [
        ('\tcRenderer* renderer = gpRenderer;\n\trenderer->m_caches[0]->Add(',
         '\tgpRenderer->m_caches[0]->Add(')]),
}


def unfix(addr, dest, unit=None):
    """write src/<unit> with the landed fix at addr undone (UNFIX) to dest/<unit> -> that path"""
    u, reps = UNFIX[addr]
    assert unit in (None, u), (unit, u)
    t = open(lr2paths.srcfile(u), 'rb').read().decode('latin-1').replace('\r\n', '\n')
    m = re.search(r'FUNCTION:\s*LEGORACERS2\s+0x0*%x\b' % addr, t, re.I)
    if not m:
        raise SystemExit('selftest: 0x%x is not annotated in src/%s' % (addr, u))
    end = t.find('// FUNCTION:', m.end())
    end = len(t) if end < 0 else end
    body = t[m.start():end]
    for old, new in reps:
        if old not in body:
            raise SystemExit('selftest: fixture stale: %r is no longer in 0x%x (src/%s); update UNFIX in '
                             'tools/iltools_selftest.py' % (old, addr, u))
        body = body.replace(old, new)
    os.makedirs(dest, exist_ok=True)
    p = os.path.join(dest, u)
    open(p, 'wb').write((t[:m.start()] + body + t[end:]).encode('latin-1'))
    return p


def need_build():
    sys.path.insert(0, TOOLDIR)
    try:
        import builddir
        b = builddir.default()
    except Exception as e:  # pylint: disable=broad-except
        return 'no build dir (%s)' % e
    for f in ('LEGORacers2.exe', 'reccmp.json'):
        if not os.path.exists(os.path.join(b, f)):
            return 'no %s in %s (run tools/cmp.sh)' % (f, b)
    return None


def need_orig_exe():
    sh = os.environ.get('LR2_SHARED') or os.path.join(os.path.dirname(os.path.dirname(ROOT)), 'lr2')
    p = os.path.join(sh, 'iso', 'install', 'LEGO Racers 2.exe')
    return None if os.path.exists(p) else 'original exe missing (%s)' % p


# (tool, owned here, needs) ; needs: 'build' (reccmp.json / exe), 'orig' (original exe)
TOOLS = [
    ('ildiff', True, ()),
    ('ilmeasure', True, ()),
    ('ilcorpus', True, ()),
    ('localwhy_sim', True, ()),
    ('localwhy', True, ('orig',)),
    ('pickwhy', True, ('orig',)),
    ('tiescan', True, ()),
    ('slotlib', True, ('orig', 'build')),
    ('slotmember', True, ('orig',)),
    ('slotwhy', True, ('orig', 'build')),
    ('slotcensus', True, ('orig', 'build')),
    ('titrate', True, ()),
    ('ildec', True, ('build',)),
    # owned by other agents: run only when their source has a --selftest flag
    ('ilgens', False, ()),
    ('ilsolve', False, ()),
    ('ilinv', False, ()),
    ('nbsweep', False, ()),
    ('scopesweep', False, ()),
]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--only', default='', help='comma list of tool names')
    ap.add_argument('--full', action='store_true', help='run --selftest-full where the tool has it')
    ap.add_argument('--timeout', type=float, default=900, help='per tool, seconds (default 900)')
    ap.add_argument('--list', action='store_true', help='list the tools and exit')
    ap.add_argument('-v', action='store_true', help='print each tool\'s output')
    a = ap.parse_args()
    only = set(x.strip() for x in a.only.split(',') if x.strip())
    if a.list:
        for t, own, needs in TOOLS:
            print('%-12s %s needs %s' % (t, 'owned' if own else 'other', ','.join(needs) or '-'))
        return 0
    res = []
    for t, own, needs in TOOLS:
        if only and t not in only:
            continue
        p = os.path.join(TOOLDIR, t + '.py')
        if not os.path.exists(p):
            res.append((t, 'SKIP', 0, 'tools/%s.py missing' % t))
            continue
        srctxt = open(p, encoding='utf-8', errors='replace').read()
        if '--selftest' not in srctxt:
            res.append((t, 'SKIP', 0, 'no --selftest in its source'))
            continue
        why = None
        for n in needs:
            why = why or (need_build() if n == 'build' else need_orig_exe())
        if why:
            res.append((t, 'SKIP', 0, why))
            continue
        flag = '--selftest-full' if (a.full and '--selftest-full' in srctxt) else '--selftest'
        if t == 'ilsolve' and not a.full:       # its --selftest is every row: tens of minutes of searches
            flag = '--selftest-quick'
        t0 = time.time()
        try:
            r = subprocess.run([sys.executable, p, flag], cwd=ROOT, capture_output=True, text=True,
                               timeout=a.timeout, errors='replace')
            out = (r.stdout or '') + (r.stderr or '')
            code = r.returncode
        except subprocess.TimeoutExpired as e:
            out, code = 'TIMEOUT after %.0f s' % a.timeout, -1
        dt = time.time() - t0
        last = [l for l in out.splitlines() if l.strip()]
        st_lines = [l for l in last if l.startswith('SELFTEST')]
        tail = (st_lines or last or [''])[-1][:110]
        if code == 0:
            st = 'PASS'
        elif code == 3:     # convention: a tool's self-test exits 3 when a prerequisite is missing
            st = 'SKIP'
        else:
            st = 'FAIL'
        res.append((t, st, dt, tail))
        if a.v or st == 'FAIL':
            print('----- %s %s (exit %s)' % (t, flag, code))
            print('\n'.join(last[-40:]))
        sys.stdout.flush()
    print('%-12s %-5s %7s  %s' % ('tool', 'state', 'seconds', 'last line'))
    for t, st, dt, tail in res:
        print('%-12s %-5s %7.1f  %s' % (t, st, dt, tail))
    nf = sum(1 for r in res if r[1] == 'FAIL')
    print('iltools_selftest: %d PASS, %d FAIL, %d SKIP' % (sum(1 for r in res if r[1] == 'PASS'), nf,
                                                          sum(1 for r in res if r[1] == 'SKIP')))
    return 1 if nf else 0


if __name__ == '__main__':
    sys.exit(main())

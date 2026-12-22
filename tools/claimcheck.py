#!/usr/bin/env python3
"""The README's claim, checked against a build's reccmp report: every function and vtable at 100%, none missing.

  python tools/claimcheck.py [BUILD_DIR]     (default: build-exe, where tools/build.py builds)

The same test tools/ship.py applies (ship.claim_fails). Exit status 1 on failure or when there is no report.
"""
import json
import os
import sys

import expected_drops
import ship

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def main():
    report = os.path.join(ROOT, sys.argv[1] if len(sys.argv) > 1 else 'build-exe', 'reccmp.json')
    if not os.path.isfile(report):
        print('claim check FAILED: no reccmp report %s' % report)
        return 1
    with open(report, encoding='utf-8') as f:
        doc = json.load(f)
    with open(os.path.join(ROOT, 'README.md'), encoding='utf-8') as f:
        fails = ship.claim_fails(doc, f.read(), expected_drops.waived(ROOT))
    for x in fails:
        print('  - ' + x)
    n = sum(1 for x in doc['data'] if x.get('type') == 1)
    print('claim check FAILED' if fails else 'claim check OK: %d functions, all at 100%%' % n)
    return 1 if fails else 0


if __name__ == '__main__':
    sys.exit(main())

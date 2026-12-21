#!/usr/bin/env python3
"""Write reccmp-user.yml (git-ignored): tells reccmp where the original exe is.

usage: python tools/make_reccmp_user.py [PATH_TO_LEGO_Racers_2.exe] [--force]
Default path: $LR2_GAME_EXE, else iso/install/LEGO Racers 2.exe under the checkout (or the main checkout, LR2_SHARED).
tools/cmp.sh runs this itself when reccmp-user.yml is missing.
"""
import os
import sys

root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
shared = os.environ.get('LR2_SHARED') or root
args = [x for x in sys.argv[1:] if not x.startswith('--')]
exe = args[0] if args else os.environ.get('LR2_GAME_EXE') or os.path.join(shared, 'iso', 'install', 'LEGO Racers 2.exe')
out = os.path.join(shared, 'reccmp-user.yml')
if os.path.exists(out) and '--force' not in sys.argv:
    print('reccmp-user.yml exists (%s); use --force to rewrite' % out)
    sys.exit(0)
exe = os.path.abspath(exe).replace('\\', '/')
if not os.path.isfile(exe):
    sys.exit('original exe not found: %s\nusage: python tools/make_reccmp_user.py "<path>/LEGO Racers 2.exe"' % exe)
with open(out, 'w', encoding='utf-8', newline='\n') as f:
    f.write('targets:\n  LEGORACERS2:\n    path: %s\n' % exe)
print('wrote', out)

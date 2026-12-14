"""inlinecheck.py - moved to tools/attic/inlinecheck.py (plan_1214 2.4, sco36, 2026-12-14).

No uses; its notes lead to the attic copy. This shim keeps the old command working for one week.
"""
import os
import runpy
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, 'attic'))
runpy.run_path(os.path.join(HERE, 'attic', 'inlinecheck.py'), run_name='__main__')

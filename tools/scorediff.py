"""scorediff.py - moved to tools/attic/scorediff.py (plan_1214 2.4, sco36, 2026-12-14).

The job is `python tools/cmpjson.py --by-address BASE NEW`. This shim keeps the old command working for one week.
"""
import os
import runpy
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, 'attic'))
runpy.run_path(os.path.join(HERE, 'attic', 'scorediff.py'), run_name='__main__')

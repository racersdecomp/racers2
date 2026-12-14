"""rcdiff.py - moved to tools/attic/rcdiff.py (plan_1214 2.4, sco36, 2026-12-14).

The job is `python tools/cmpjson.py --summary BASE NEW`. This shim keeps the old command working for one week.
"""
import os
import runpy
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, 'attic'))
runpy.run_path(os.path.join(HERE, 'attic', 'rcdiff.py'), run_name='__main__')

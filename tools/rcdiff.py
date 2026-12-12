"""diff two reccmp.json: python rcdiff.py BASE NEW [--top N]  -> counts and largest drops / gains.

Thin wrapper: the implementation is now `tools/cmpjson.py --summary` (same output)."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from cmpjson import main  # noqa: E402

if __name__ == '__main__':
    sys.exit(main(['--summary'] + sys.argv[1:]))

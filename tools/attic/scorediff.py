#!/usr/bin/env python
"""scorediff.py BASE.json NEW.json - compare reccmp scores by address only (names may differ: renames).

Thin wrapper: the implementation is now `tools/cmpjson.py --by-address` (same output)."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from cmpjson import main  # noqa: E402

if __name__ == '__main__':
    sys.exit(main(['--by-address'] + sys.argv[1:]))

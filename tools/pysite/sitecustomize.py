"""Loaded by every python started with tools/pysite on PYTHONPATH (tools/env.sh does that).
Hooks reccmp.compare.core on import so tools/staticpairs.py runs after Compare.run() and tools/immrelocs.py
wraps the function comparison. Costs nothing for processes that never import reccmp. Any failure here is swallowed: reccmp then behaves as stock."""
import importlib.machinery
import os
import sys


class _Finder:
    def find_spec(self, name, path=None, target=None):
        if name != 'reccmp.compare.core':
            return None
        try:
            sys.meta_path.remove(self)
            spec = importlib.machinery.PathFinder.find_spec(name, path)
        finally:
            if self not in sys.meta_path:
                sys.meta_path.insert(0, self)
        if spec is None or spec.loader is None:
            return None
        loader = spec.loader
        orig_exec = loader.exec_module

        def exec_module(module):
            orig_exec(module)
            tools = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
            if tools not in sys.path:
                sys.path.append(tools)
            for name in ('staticpairs', 'immrelocs'):
                try:
                    importlib.import_module(name).install(module)
                except Exception as ex:
                    sys.stderr.write('%s: not installed (%s: %s)\n' % (name, type(ex).__name__, ex))

        loader.exec_module = exec_module
        return spec


sys.meta_path.insert(0, _Finder())

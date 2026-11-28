# Infrastructure for many concurrent workers

> **Internal page** (decompilation material): not for clean-side readers. See [internal/README.md](../README.md).

This project was worked on by many automated workers at once (see [../history.md](../history.md)),
each in its own git worktree, building and testing on one shared 22-thread machine. The tools below
let many workers change the tree at the same time while every change stays checked. They are
ordinary engineering, but some of the measurements may save another project time.

## Machine-wide slot pools

`tools/slots.py` is a cross-process semaphore: a directory of holder and waiter files, with a
`mkdir` lock to make check-and-take atomic. It has these properties:

- **Named pools.** Separate pools exist for builds, verification, the permuter and game launches.
- **One CPU budget across all pools.** Requests belong to priority classes. From highest to lowest:
  verify > build > game launch > equivalence test > permuter.
- **Stale takeover.** A holder is taken over when its process is dead or its heartbeat has stopped.
- **Stall watchdog.** An early version deadlocked: two waiters each deferred to the other. The
  watchdog grants the oldest waiter that fits once nothing has been granted for two minutes, and
  it is covered by a self-test.

**Measured ceiling** on this machine (Core Ultra 9 185H, 22 threads, 32 GB):

| concurrent sequential builds | time per build |
|---|---|
| 1 | about 3 minutes |
| up to 6 | under 2.1× that |
| 8 | 5.5× that |

So the default is 8 compile units, at most 4 per build.

## Parallel build and object cache

These are described in [../toolchain/building.md](../toolchain/building.md). Both were proven not
to change object code: identical reccmp results on every entry and identical section hashes.

- **Parallel build.** VC6 has no `/MP` and NMake runs one job at a time, so the tool runs NMake once
  per object. A clean build drops from about 3 minutes to under one.
- **Object cache.** A fresh worktree whose sources are already in the cache builds in under a minute.
  Objects are restored as read-only hard links, so a worktree's build directory costs about 7 MB of
  disk instead of about 75 MB. Copy-mode and link-mode builds gave identical reccmp results and
  identical exes, apart from the link time stamps.

## Merge queue and regression gates

1. **Submit.** A worker ends by submitting its branch: `tools/queue.sh submit <branch>`.
2. **Land.** One runner lands queued branches in order. For each it does a fast-forward or clean
   merge into `integration`, the static checks, a full build, and a regression check against the
   previous head. An entry fails if there is a conflict, if a static check fails, or if any function
   drops from 100%. A failure leaves `integration` untouched and the branch is logged as FAILED.
3. **Ship.** When the queue drains, `tools/ship.py` does a clean rebuild in a separate worktree and
   compares it with the last shipped state. It refuses if any non-library function dropped from 100%
   or if the tree tracks non-code files (executables, game data, images). Only then does it publish.
4. **Generated stubs.** A merge conflict in the generated stub file alone is resolved
   automatically, because the build regenerates the file.

Over the project's history the ledger records every ship with its count of exact matches and zero
regressions.

## Lessons

- **Sharing `%TEMP%`.** NMake instances that share a temporary directory fail intermittently
  ("cannot create inline file"); give every build its own.
- **Absolute paths in objects.** `/Z7` objects embed absolute paths. Compiling with paths relative
  to the build directory makes the objects relocatable and cacheable.
- **Line endings.** A generated file checked out with CRLF line endings looked stale to its
  generator, and triggered a full regeneration in every new worktree.

## Exit-handler thunks count as exact matches (2026-11-21, user decision)

The one-byte `ret` thunks that the original registers with the exit-handler list for statics with empty
destructors are paired by `tools/staticpairs.py` and stay typed LABEL in reccmp, so the per-function
regression gate (which reads reccmp.json only) is unaffected. Each paired thunk whose bytes equal ours is
also written to `staticpairs_thunks.txt` (`hexaddr size`) next to the build's reccmp.json. `tools/ship.py`
copies it to `notes/reccmp_thunks.txt`, and `progress_common.current_scores()` adds score 1.0 for every
listed address that is a game function of the same size. Treemap, ship counts and headline numbers
therefore count them as exact; an unpaired or differing thunk stays "nosource". History rows computed
from old reccmp JSONs do not include them. Measured on the first build: 198 of 203 paired thunks are
identical; exact game functions 4430 -> 4628 of 5506 (80.46% -> 84.05%).

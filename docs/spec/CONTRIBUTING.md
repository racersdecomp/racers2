# Writing for the specification set

Pages in `docs/spec/` must be safe for a clean-side implementer to read: someone who has never seen
the decompilation and must not. Material about the decompilation itself belongs in
`docs/internal/`. If a page you are writing needs both, write two pages.

## Rules

1. **Behaviour, not implementation.** Describe inputs, outputs, invariants, limits and the
   mathematics. Do not describe how a particular function of the original is organised: no
   source code, no pseudo-code that follows its control flow, no "it first calls X, then loops
   over Y".
2. **Exact algorithms as specifications.** Where compatibility needs an exact algorithm (a
   decompression scheme, a checksum, a random-number recurrence, a layout), give it the way a
   standards document would: field tables, formulas, numbered steps over the *data*. Write it from
   scratch in your own structure.
3. **No addresses.** No virtual addresses or file offsets *in the executable*. Offsets inside the
   game's data files are fine; they are the format.
4. **No decompiled identifiers.** No placeholder names built from addresses or offsets (the kind
   a decompiler or a decompilation project generates), and no names the decompilation invented
   for functions, classes or structures. Use plain descriptive words. **Class names that appear as strings in the game's own data files
   or object registrations are observable facts** and may be used; mark them as such the first
   time on a page.
5. **No text from game files.** Describe what a file or message says; never quote it. Short
   identifiers that act as interface names (a file name, a registry value name, a command-line
   switch, a four-character tag, a class-name key) are allowed.
6. **Constants yes, bulk tables no.** Single constants and small tables of values with their
   meaning are facts. Do not paste large data tables lifted from the executable or the data files;
   describe their structure and how to read them from one's own copy.
7. **Tag everything.** OBSERVED, DERIVED, COMMUNITY (with the source) or UNKNOWN, per statement,
   per table row, or as an explicit section default (see [README.md](README.md)).
8. **Prefer OBSERVED.** For each DERIVED statement, ask whether it can be stated as something a
   tester could see, and write the *verify* note that says how. If you then perform the check, re-tag
   it OBSERVED and say what was checked.
9. **Link only inside the set.** No links to `docs/internal/`, the source tree, the tools or the
   notes. Public external documents are fine.
10. **No recordings.** Traces, screenshots and other recordings of the original are made by each
    user from their own copy and never committed. Pages describe their format, not their content.

## Checklist before committing

- [ ] `python tools/speclint.py` passes (it runs as part of `tools/precheck.sh` when `docs/spec/`
      changes).
- [ ] No address, placeholder name or invented function/class name; no code fence with C, C++ or
      assembly.
- [ ] Every statement, row or section has a tag; every DERIVED statement has a *verify* note or
      the words "no black-box check known".
- [ ] Nothing quoted from the game's files beyond interface identifiers.
- [ ] No large tables lifted from the executable or the data.
- [ ] Links stay inside `docs/spec/` (or go to public external documents).
- [ ] New DERIVED statements added to the register at the end of [questions.md](questions.md).
- [ ] If the change answers a question, the answer is in [questions.md](questions.md) *and* on the
      relevant page.

## What the lint does not catch

`tools/speclint.py` catches addresses, placeholder identifiers, code fences, links out of the set,
and a list of code-oriented words. It cannot tell whether prose quietly follows a function's
structure, or whether a "small table" is really a large one in pieces. That needs a reader: when
reviewing, read each step list and ask whether it describes data and observable effects or the
original's control flow.

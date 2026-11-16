# LEGO Racers 2 decompilation: documentation

Documentation for the matching decompilation of **LEGO Racers 2** (PC, Attention to Detail, 2001).
It is split into two sets that must be kept apart.

> **Reading rule.** A clean-side implementer (someone writing a new engine without having seen
> this project's code) may read **[`spec/`](spec/README.md) and nothing else** in this repository:
> not `internal/`, not the source tree, the tools, the notes or the history.

| set | for | contents |
|---|---|---|
| [**spec/**](spec/README.md) | anyone, including clean-side implementers | what the game and its data *do*: file formats, run-time behaviour, external interfaces, test oracles. No code, addresses or decompiled names; every statement tagged OBSERVED / DERIVED / COMMUNITY / UNKNOWN |
| [**internal/**](internal/README.md) | people working on the decompilation | how the original is written and how the decompilation is done: compiler identification and codegen guide, verification tooling, engine internals by address, developer-style study, history |

Writers: the rules for each set are in [spec/CONTRIBUTING.md](spec/CONTRIBUTING.md) and at the top of
[internal/README.md](internal/README.md). `tools/speclint.py` checks the spec set and runs in
`tools/precheck.sh` whenever `docs/spec/` changes.

No game code or data is reproduced in either set. LEGO is a trademark of the LEGO Group; this
project is not affiliated with or endorsed by the LEGO Group or Attention to Detail.

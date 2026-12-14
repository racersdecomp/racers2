"""Difference CLASS of an equiv.py DIFFERENT description (eq2, 2026-11-21).

equiv.py describes the first differing trial with values that depend on the random state of that trial (arena
addresses, argument values, call ordinals). tools/equiv_known.txt used to match that exact text, so a hand-judged
ARTEFACT went stale whenever another trial happened to fail first. A known artefact is now keyed on
(address, class): the class keeps what identifies the mechanism and drops the per-trial values:

  call-arg <callee> arg N      call-ecx <callee>          call-target <orig callee>/<ours callee>
  call-orig-only <callee>      call-ours-only <callee>    call-order    call-slot <callee>
  write-global <addr>          write-arena[/<n>B]         write-wild[/<n>B]   (n = byte-sized stores)
  return <reg>                 end <orig kind>/<ours kind>
  esp <orig>/<ours>            x87-depth <orig>/<ours>    bitflip <xor>   callee-saved <reg> <side>
Indirect callees ("call*" / "[slot N]") are named by their vtable slot, never by the random target value.
A description that fits none of these is its own class (the text with every hex value masked).

No unicorn import: precheck.py uses this module too.
"""
import re

_HEX = re.compile(r"0x[0-9a-fA-F]+")


def _callee(tok):
    """'0x4cd3e0 cName::F' -> '0x4cd3e0'; '0x25303f1a [slot 0x4c]' -> '*[slot 0x4c]'."""
    tok = tok.strip()
    if tok.startswith("ours:"):     # our function with no original counterpart: its address moves, its name does not
        parts = tok.split()
        return "ours:" + (parts[1] if len(parts) > 1 else "X")
    m = re.search(r"\[slot (0x[0-9a-fA-F]+)\]", tok)
    if m:
        return "*[slot " + m.group(1) + "]"
    m = _HEX.match(tok)
    if m:
        v = int(m.group(0), 16)
        # values outside both images are indirect targets read from random memory
        return m.group(0) if 0x400000 <= v < 0x800000 else "*"
    return _HEX.sub("X", tok.split()[0]) if tok else "?"


def _size(desc):
    m = re.search(r"\((\d+) bytes?\)", desc)
    return "/" + m.group(1) + "B" if m else ""


def diff_class(desc):
    d = (desc or "").strip()
    d = re.sub(r"^\(NaN met\) |^\(53-bit only; equal at 24-bit precision\) ", "", d)
    m = re.match(r"stores differ by the same bit flip (0x[0-9a-fA-F]+)", d)
    if m:
        return "bitflip " + m.group(1)
    if d.startswith("call events in a different order"):
        return "call-order"
    m = re.match(r"call #\d+: (orig|ours) only: \S+ (.*?)(?: args\(.*)?$", d)
    if m:
        return f"call-{m.group(1)}-only {_callee(m.group(2))}"
    m = re.match(r"call #\d+: orig (\S+) (.*?) / ours (\S+) (.*)$", d)
    if m:
        ko, kr = m.group(1).rstrip("*"), m.group(3).rstrip("*")
        kinds = "" if ko == kr else f" {ko}/{kr}"
        return f"call-target {_callee(m.group(2))}/{_callee(m.group(4))}{kinds}"
    m = re.match(r"call #\d+ (.*?) vtable slot:", d)
    if m:
        return "call-slot " + _callee(m.group(1))
    m = re.match(r"call #\d+ (.*?) (arg \d+|ecx)(?:: local struct \+(0x[0-9a-fA-F]+))?:", d)
    if m:
        what = m.group(2)
        cls = ("call-ecx " if what == "ecx" else "call-arg ") + _callee(m.group(1))
        if what != "ecx":
            cls += " " + what
        if m.group(3):
            cls += " +" + m.group(3)
        return cls
    m = re.match(r"write global (0x[0-9a-fA-F]+)", d)
    if m:
        return "write-global " + m.group(1)
    if d.startswith("write arena "):
        return "write-arena" + _size(d)
    if re.match(r"write 0x[0-9a-fA-F]+", d):
        return "write-wild" + _size(d)
    m = re.match(r"return (\S+?):", d)
    if m:
        return "return " + m.group(1)
    m = re.match(r"end: orig (\S+) .*?/ ours (\S+)", d)
    if m:
        return f"end {m.group(1)}/{m.group(2)}"
    m = re.match(r"esp after return: orig (\S+) / ours (\S+)", d)
    if m:
        return f"esp {m.group(1)}/{m.group(2)}"
    m = re.match(r"x87 stack depth at return: orig (\d+) / ours (\d+)", d)
    if m:
        return f"x87-depth {m.group(1)}/{m.group(2)}"
    m = re.match(r"callee-saved (\S+) not preserved by (\S+)", d)
    if m:
        return f"callee-saved {m.group(1)} {m.group(2)}"
    return "text " + _HEX.sub("X", re.sub(r"[-+]?\d+\.\d+(e[-+]\d+)?", "F", d))[:80]


def no_result_exempt(path):
    """addresses with a `class=no-result` line in equiv_known.txt: equiv.py does not finish on them, so the gates do not
    run it there (the line records why). Any other address with no result fails the gate (sco29)."""
    return {a for a, classes in load_known(path).items() if 'no-result' in classes}


def parse_known_line(line):
    """'<addr> [class=<cls>;] <description>' -> (addr, class). Old lines (no class=) get the class of their text.
    The class token runs to ';' so a class with spaces (call-arg 0x4cd3e0 arg 0) fits."""
    line = line.rstrip("\r\n")
    if not line.strip() or line.startswith("#"):
        return None
    a, _, rest = line.partition(" ")
    m = re.match(r"class=([^;]*);\s*(.*)$", rest)
    if m:
        return a.lower(), m.group(1).strip()
    return a.lower(), diff_class(rest)


def load_known(path):
    """address -> set of known artefact classes (several lines per address allowed)."""
    out = {}
    try:
        f = open(path, encoding="utf-8", errors="replace")
    except OSError:
        return out
    with f:
        for line in f:
            p = parse_known_line(line)
            if p:
                out.setdefault(p[0], set()).add(p[1])
    return out


if __name__ == "__main__":
    import sys
    for a in sys.argv[1:]:
        print(diff_class(a))

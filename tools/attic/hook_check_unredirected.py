import pefile, struct, bisect, re, sys
from collections import Counter
"""Independent cross-check of tools/hook_gen.py: every absolute reference from game-source code in
lr2hook.dll to its .data section that the table does NOT redirect. Literals (??_C@, __real@) are
expected; anything else is a hole.  usage: python tools/hook_check_unredirected.py [build-hook]"""
b=(sys.argv[1] if len(sys.argv)>1 else "build-hook").rstrip("/")+"/"
pe=pefile.PE(b+"lr2hook.dll"); base=pe.OPTIONAL_HEADER.ImageBase; mem=pe.get_memory_mapped_image()
R={int(l.split()[1],16) for l in open(b+"lr2hook.tbl") if l.startswith("R ")}
secs={s.Name.rstrip(b"\0").decode():(base+s.VirtualAddress,base+s.VirtualAddress+s.Misc_VirtualSize) for s in pe.sections}
pat=re.compile(r"^\s*([0-9a-f]{4}):([0-9a-f]{8})\s+(\S+)\s+([0-9a-f]{8})\s+(f\s+)?(i\s+)?(\S.*)?$")
syms=sorted((int(m.group(4),16),m.group(3),(m.group(7) or "").strip(),bool(m.group(5))) for m in map(pat.match,open(b+"lr2hook.map",errors="replace")) if m and m.group(1)!="0000")
fn=[s for s in syms if s[3]]; fa=[s[0] for s in fn]; sa=[s[0] for s in syms]
c=Counter()
for blk in pe.DIRECTORY_ENTRY_BASERELOC:
  for e in blk.entries:
    if e.type!=3 or e.rva in R: continue
    sa_=base+e.rva
    if not secs[".text"][0]<=sa_<secs[".text"][1]: continue
    v=struct.unpack_from("<I",mem,e.rva)[0]
    if not secs[".data"][0]<=v<secs[".data"][1]: continue
    f=fn[bisect.bisect_right(fa,sa_)-1]
    if not f[2].endswith(".cpp.obj") or f[2].startswith("hookmain") or f[1].startswith("_$E"): continue
    o=syms[bisect.bisect_right(sa,v)-1]
    c[(o[1] if o[0]==v else "near "+o[1], o[2], f[1][:50])]+=1
for k,n in sorted(c.items(), key=lambda x:x[0][1]): print(n,k)

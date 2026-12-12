#!/bin/bash
# Two instances of the original game + our hooks on this machine: one hosts a DirectPlay8 (TCP/IP) network game, the
# other joins it, starts a race and drives it (worker net1; notes: notes/workers/net1.md). The PC build never
# initialises DirectPlay or reaches the multiplayer menu; lr2hook's LR2HOOK_NETMENU=<ms> does it in memory and
# LR2HOOK_NETROLE=host|join drives the rest from game memory (hook/hookmain.cpp NetMenuFrame / NetDrive). Real-time
# clock (no --fixed-step: DirectPlay is real time).
#   tools/netpair.sh [extra rt.sh run args...]     (source tools/env.sh first; host 170 s, joiner 150 s)
# Prints the two result files; read hits with: tools/rt.sh show <run dir> --unit network.cpp,netsession.cpp,gamenet.cpp,...
set -e
export LR2HOOK_NETMENU=4000
PRE="6:DOWN/D,7:ENTER/D,10:DOWN/D,11:ENTER/D"
OUT=${TMPDIR:-/tmp}/netpair.$$; mkdir -p "$OUT"
LR2HOOK_NETLEAVE=${NP_LEAVE:-30000} LR2HOOK_NETROLE=host LR2HOOK_NETNAME=HOST tools/rt.sh run --all --fast --keyclock active --timeout ${NP_HOST_T:-170} --keys "$PRE" "$@" > "$OUT/host.out" 2>&1 &
HP=$!
sleep 8
LR2HOOK_NETLEAVE=${NP_LEAVE:-30000} LR2HOOK_NETROLE=join LR2HOOK_NETNAME=JOIN tools/rt.sh run --all --fast --keyclock active --timeout ${NP_JOIN_T:-150} --keys "$PRE,15:DOWN/D" "$@" > "$OUT/join.out" 2>&1 || true
wait $HP || true
echo "host:   $(grep -m1 '^outcome' $OUT/host.out)"; grep -m1 '^result:' $OUT/host.out
echo "joiner: $(grep -m1 '^outcome' $OUT/join.out)"; grep -m1 '^result:' $OUT/join.out

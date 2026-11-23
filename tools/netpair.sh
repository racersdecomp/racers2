#!/bin/bash
# Two instances of the original game + our hooks on this machine: one hosts a DirectPlay8 (TCP/IP) network game, the
# other joins it (worker net1; notes: notes/workers/net1.md). The PC build never initialises DirectPlay or reaches the
# multiplayer menu; lr2hook's LR2HOOK_NETMENU=<ms> does it in memory (hook/hookmain.cpp NetMenuFrame). Real-time clock
# (no --fixed-step: DirectPlay is real time); keys count active frames, so both instances stay in step.
#   tools/netpair.sh [extra rt.sh run args...]     (source tools/env.sh first; ~2.5 min; host 140 s, joiner 110 s)
# Prints the two result files (run dirs); read hits with: tools/rt.sh show <dir> --unit network.cpp,netsession.cpp,gamenet.cpp,...
set -e
export LR2HOOK_NETMENU=4000
H="6:DOWN/D,7:ENTER/D,10:DOWN/D,11:ENTER/D"; for t in $(seq 15 3 135); do H="$H,$t:ENTER/D"; done
# joiner: 2 PLAYER > NETWORK > JOIN, ENTER through name/racer/car/confirm, YES at 52 s, then the session list
# (sessions appear a few seconds after it opens): UP from EXIT to the first session at 64 s, ENTER to join.
J="6:DOWN/D,7:ENTER/D,10:DOWN/D,11:ENTER/D,15:DOWN/D"; for t in $(seq 16 3 43); do J="$J,$t:ENTER/D"; done
J="$J,52:ENTER/D,64:UP/D,67:ENTER/D,70:ENTER/D,73:ENTER/D,76:ENTER/D"
OUT=${TMPDIR:-/tmp}/netpair.$$; mkdir -p "$OUT"
tools/rt.sh run --all --fast --keyclock active --timeout 140 --keys "$H" "$@" > "$OUT/host.out" 2>&1 &
HP=$!
sleep 25   # the host must be in its lobby (~50 s of its key time) before the joiner opens the session list
tools/rt.sh run --all --fast --keyclock active --timeout 110 --keys "$J" "$@" > "$OUT/join.out" 2>&1 || true
wait $HP || true
echo "host:   $(grep -m1 '^outcome' $OUT/host.out)"; grep -m1 '^result:' $OUT/host.out
echo "joiner: $(grep -m1 '^outcome' $OUT/join.out)"; grep -m1 '^result:' $OUT/join.out

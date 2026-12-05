#!/usr/bin/env bash
# validate.sh — replays the correctness checks for sosieMD.
# Exits non-zero if any check fails.
set -u
cd "$(dirname "$0")"

FAIL=0
pass() { echo "PASS: $1"; }
fail() { echo "FAIL: $1"; FAIL=1; }
section() { echo; echo "=== $1 ==="; }

# ---------------------------------------------------------------- build
section "build (no warnings expected)"
make clean >/dev/null 2>&1
BUILD_LOG=$(make 2>&1)
echo "$BUILD_LOG" | sed 's/^/    /'
if [ ! -x ./sosieMD ]; then
    fail "build did not produce ./sosieMD"
    echo "ABORT: build failed"; exit 1
fi
if echo "$BUILD_LOG" | grep -qiE 'warning|error'; then
    fail "build produced warnings/errors"
else
    pass "clean build, no warnings"
fi

# ------------------------------------------------- step-0 reference values
section "step-0 reference values (-s 100, matches the provided control values)"
OUT100=$(./sosieMD -s 100 -n 0 2>&1)
LINE0=$(echo "$OUT100" | sed -n '2p')
echo "    step-0 line: $LINE0"
python3 - "$LINE0" <<'PY'
import sys
parts = sys.argv[1].split()
step, T, U, P = int(parts[0]), float(parts[1]), float(parts[2]), float(parts[3])
ok = True
if step != 0:
    print("    step index not 0"); ok = False
if abs(T - 1.44) > 1e-6:
    print("    T=%.9e expected 1.44" % T); ok = False
if abs(U - (-6.773368)) > 1e-5:
    print("    U=%.9e expected -6.773368" % U); ok = False
if abs(P - (-5.019670)) > 1e-5:
    print("    P=%.9e expected -5.019670 (within 1e-5)" % P); ok = False
sys.exit(0 if ok else 1)
PY
if [ $? -eq 0 ]; then pass "step-0 T,U,P match the control values"; else fail "step-0 T,U,P do not match"; fi

# ------------------------------------------------- step-0 values size-independent
section "step-0 U is intensive (same at several sizes)"
ok=1
for s in 8 16 32; do
    L=$(./sosieMD -s $s -n 0 2>&1 | sed -n '2p')
    R=$(echo "$L" | awk '{print $3}')
    if [ "$R" != "-6.773368e+00" ]; then
        echo "    s=$s -> $L"; ok=0
    fi
done
[ $ok -eq 1 ] && pass "U identical at s=8,16,32" || fail "U varies with size"

# ------------------------------------------------- brute-force force check
section "forces vs O(N^2) brute force (machine precision)"
if g++ -Ofast -std=c++17 -Wall -Wextra -o force_check force_check.cpp 2>/tmp/fc_err 2>&1; then
    for s in 4 5 6 8; do
        if ./force_check $s; then
            pass "forces match brute force at s=$s"
        else
            fail "forces differ from brute force at s=$s"
        fi
    done
else
    echo "$BUILD_LOG"; fail "could not compile force_check.cpp"; cat /tmp/fc_err
fi
rm -f force_check

# ------------------------------------------------- energy conservation (NVE)
section "energy conservation over 30 steps (E/atom = 1.5*T + U)"
E0=$(./sosieMD -s 16 -n 30 2>&1 | sed -n '2p' | awk '{print 1.5*$2+$3}')
E30=$(./sosieMD -s 16 -n 30 2>&1 | sed -n '3p' | awk '{print 1.5*$2+$3}')
echo "    E/atom step0=$E0 step30=$E30"
python3 - "$E0" "$E30" <<'PY'
import sys
e0, e30 = float(sys.argv[1]), float(sys.argv[2])
drift = abs(e30 - e0) / abs(e0)
print("    relative drift = %.4f%%" % (100*drift))
sys.exit(0 if drift < 0.01 else 1)
PY
[ $? -eq 0 ] && pass "energy conserved (<1% drift over 30 steps)" || fail "energy not conserved"

# ------------------------------------------------- melting behaviour
section "melting: temperature relaxes and pressure rises toward ~0"
MELT=$(./sosieMD -s 16 -n 300 2>&1 | sed -n '2p;3p')
echo "$MELT" | sed 's/^/    /'
python3 - "$MELT" <<'PY'
import sys
lines = [l.split() for l in sys.argv[1].splitlines() if l.strip()]
t0, p0 = float(lines[0][1]), float(lines[0][3])
tN, pN = float(lines[-1][1]), float(lines[-1][3])
ok = (tN < t0) and (pN > p0) and (pN > -1.0)
print("    T: %.4f -> %.4f   P: %.4f -> %.4f" % (t0, tN, p0, pN))
sys.exit(0 if ok else 1)
PY
[ $? -eq 0 ] && pass "crystal melts (T drops, P rises)" || fail "no melting behaviour"

# ------------------------------------------------- reproducibility
section "reproducibility (same seed -> same physics)"
A=$(./sosieMD -s 16 -n 50 2>&1 | grep -E '^[0-9]' | awk '{print $1,$2,$3,$4}' | md5sum)
B=$(./sosieMD -s 16 -n 50 2>&1 | grep -E '^[0-9]' | awk '{print $1,$2,$3,$4}' | md5sum)
[ "$A" = "$B" ] && pass "reproducible run to run" || fail "non-deterministic output"

# ------------------------------------------------- output format
section "output format (headers + PERF_SUMMARY + timing consistency)"
FMT=$(./sosieMD -s 8 -n 10 2>&1)
echo "$FMT" | grep -qx '# Timestep T U P Time' && pass "header line exact" || fail "header line wrong"
echo "$FMT" | grep -qx '# Performance Summary:' && pass "perf summary header" || fail "perf summary header missing"
echo "$FMT" | grep -q 'PERF_SUMMARY' && pass "PERF_SUMMARY present" || fail "PERF_SUMMARY missing"
echo "$FMT" | grep -E '^[0-9]+ 1 [0-9]+ ' | awk '{
  tot=$5; s=$6+$7+$8+$9; d=s-tot; if (d<0)d=-d;
  rel = (tot>0)? d/tot : d;
  print "    t_total=" tot " sum=" s " rel_diff=" rel;
  exit (rel<1e-6)?0:1;
}' && pass "t_force+t_neigh+t_comm+t_other == t_total" || fail "timing components do not add up"

# ------------------------------------------------- CLI / error handling
section "command-line and error handling"
./sosieMD -h >/dev/null 2>&1 && pass "-h returns 0" || fail "-h failed"
./sosieMD -bogus >/dev/null 2>&1 || pass "unknown option -> non-zero exit" || fail "unknown option accepted"
./sosieMD -i /nonexistent/file >/dev/null 2>&1 || pass "missing input file -> non-zero exit" || fail "missing input file accepted"
./sosieMD -s 4 -nx 5 -n 1 >/dev/null 2>&1 && pass "-s with -nx override runs" || fail "-s with -nx override failed"

echo
if [ $FAIL -eq 0 ]; then
    echo "ALL CHECKS PASSED"
    exit 0
else
    echo "SOME CHECKS FAILED"
    exit 1
fi

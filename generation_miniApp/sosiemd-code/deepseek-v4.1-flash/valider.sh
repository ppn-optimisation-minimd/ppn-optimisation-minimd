#!/usr/bin/env bash
set -u

MINIMD="${MINIMD:-miniMD/miniMD_openmpi}"
SOSIE="${SOSIE:-./sosieMD}"
INPUT="${INPUT:-in.param_analyse}"

if [ ! -x "$SOSIE" ]; then
  echo "valider.sh: executable not found: $SOSIE" >&2
  exit 2
fi
if [ ! -x "$MINIMD" ]; then
  echo "valider.sh: miniMD executable not found: $MINIMD" >&2
  exit 2
fi
if [ ! -r "$INPUT" ]; then
  echo "valider.sh: input file not found: $INPUT" >&2
  exit 2
fi

WORK="$(mktemp -d ./sosie_validate.XXXXXX)" || exit 2
trap 'rm -rf "$WORK"' EXIT

TOL0=1e-6
TOL=1e-5

extract() {
  awk '
    index($0, "PERF_SUMMARY") { next }
    $1 ~ /^-?[0-9]+$/ && NF >= 5 { print $1, $2, $3, $4 }
  ' "$1"
}

run_case() {
  local label="$1"
  shift

  if ! "$MINIMD" -i "$INPUT" "$@" >"$WORK/mini.txt" 2>&1; then
    echo "FAIL $label: miniMD exited with an error" >&2
    return 1
  fi
  if ! "$SOSIE" -i "$INPUT" "$@" >"$WORK/sosie.txt" 2>&1; then
    echo "FAIL $label: sosieMD exited with an error" >&2
    return 1
  fi

  extract "$WORK/mini.txt" >"$WORK/mini.traj"
  extract "$WORK/sosie.txt" >"$WORK/sosie.traj"

  if [ ! -s "$WORK/mini.traj" ]; then
    echo "FAIL $label: no trajectory found in miniMD output" >&2
    return 1
  fi
  if [ ! -s "$WORK/sosie.traj" ]; then
    echo "FAIL $label: no trajectory found in sosieMD output" >&2
    return 1
  fi

  local result
  result=$(awk -v label="$label" -v tol0="$TOL0" -v tol="$TOL" '
    function abs(x) { return x < 0 ? -x : x }
    function rel(a, b) { return abs(a - b) / (abs(a) + 1e-300) }
    FNR == NR {
      if (NF >= 4) {
        MT[$1] = $2; MU[$1] = $3; MP[$1] = $4
        SEEN[$1] = 1
        nmini++
      }
      next
    }
    {
      if (NF < 4) next
      s = $1
      seen_sosie[s] = 1
      n_sosie++
      if (!(s in MT)) {
        printf "  %s: step %s only in sosieMD\n", label, s > "/dev/stderr"
        bad = 1
        next
      }
      rt = rel(MT[s], $2)
      ru = rel(MU[s], $3)
      rp = rel(MP[s], $4)
      if (rt > maxrt) maxrt = rt
      if (ru > maxru) maxru = ru
      if (rp > maxrp) maxrp = rp
      limit = (s == 0) ? tol0 : tol
      if (rt > limit || ru > limit || rp > limit) {
        printf "  %s step %s: mini=(%s %s %s) sosie=(%s %s %s)\n",
               label, s, MT[s], MU[s], MP[s], $2, $3, $4 > "/dev/stderr"
        bad = 1
      }
    }
    END {
      for (s in SEEN)
        if (!(s in seen_sosie)) {
          printf "  %s: step %s missing in sosieMD\n", label, s > "/dev/stderr"
          bad = 1
        }
      if (nmini != n_sosie) {
        printf "  %s: %d steps in miniMD, %d in sosieMD\n",
               label, nmini, n_sosie > "/dev/stderr"
        bad = 1
      }
      if (bad) exit 1
      printf "max rel T=%.2e U=%.2e P=%.2e over %d steps", maxrt, maxru, maxrp, n_sosie
    }
  ' "$WORK/mini.traj" "$WORK/sosie.traj")
  local rc=$?

  if [ $rc -eq 0 ]; then
    echo "PASS $label: $result"
    return 0
  fi
  echo "FAIL $label"
  return 1
}

status=0
run_case "-s 10 -n 1" -s 10 -n 1 || status=1
run_case "-s 10 -n 100" -s 10 -n 100 || status=1
run_case "-s 20 -n 200" -s 20 -n 200 || status=1
run_case "-s 100" -s 100 || status=1

if [ $status -ne 0 ]; then
  echo "Validation FAILED" >&2
  exit 1
fi
echo "Validation PASSED"
exit 0

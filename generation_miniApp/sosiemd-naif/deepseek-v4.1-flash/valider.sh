#!/usr/bin/env bash
set -u

BIN="./sosieMD"
FAILURES=0

if [[ ! -x "$BIN" ]]; then
    echo "FAIL: $BIN is missing; run make first" >&2
    exit 1
fi

relative_ok() {
    awk -v aT="$1" -v aU="$2" -v aP="$3" \
        -v eT="$4" -v eU="$5" -v eP="$6" '
        function rel(a, e) {
            d = a - e
            if (d < 0) d = -d
            x = e
            if (x < 0) x = -x
            if (x < 1e-300) x = 1
            return d / x
        }
        BEGIN {
            ok = rel(aT, eT) <= 1e-5 && rel(aU, eU) <= 1e-5 && rel(aP, eP) <= 1e-5
            exit ok ? 0 : 1
        }'
}

check_case() {
    local label="$1"
    local step="$2"
    local expected_t="$3"
    local expected_u="$4"
    local expected_p="$5"
    local exact="$6"
    shift 6

    local output
    if ! output=$("$BIN" "$@" 2>&1); then
        echo "FAIL $label: execution failed"
        printf '%s\n' "$output"
        FAILURES=$((FAILURES + 1))
        return
    fi

    local row
    row=$(awk -v s="$step" '$1 == s { print $2, $3, $4; exit }' <<< "$output")
    if [[ -z "$row" ]]; then
        echo "FAIL $label: no output for step $step"
        FAILURES=$((FAILURES + 1))
        return
    fi

    local actual_t actual_u actual_p
    read -r actual_t actual_u actual_p <<< "$row"

    if [[ "$exact" == "yes" ]]; then
        if [[ "$actual_t $actual_u $actual_p" == "$expected_t $expected_u $expected_p" ]]; then
            echo "PASS $label"
        else
            echo "FAIL $label: expected $expected_t $expected_u $expected_p, got $actual_t $actual_u $actual_p"
            FAILURES=$((FAILURES + 1))
        fi
    else
        if relative_ok "$actual_t" "$actual_u" "$actual_p" \
            "$expected_t" "$expected_u" "$expected_p"; then
            echo "PASS $label"
        else
            echo "FAIL $label: expected $expected_t $expected_u $expected_p, got $actual_t $actual_u $actual_p"
            FAILURES=$((FAILURES + 1))
        fi
    fi
}

check_case "-s 10 -n 1, step 0" 0 \
    1.440000e+00 -6.773368e+00 -5.019973e+00 yes -s 10 -n 1
check_case "-s 10 -n 1, step 1" 1 \
    1.438102e+00 -6.770515e+00 -5.001541e+00 no -s 10 -n 1
check_case "-s 10 -n 100, step 100" 100 \
    7.208599e-01 -5.701261e+00 5.236926e-01 no -s 10 -n 100
check_case "-s 20 -n 200, step 100" 100 \
    7.522746e-01 -5.750134e+00 2.187181e-01 no -s 20 -n 200
check_case "-s 20 -n 200, step 200" 200 \
    7.571498e-01 -5.758905e+00 1.900173e-01 no -s 20 -n 200
check_case "-s 100, step 0" 0 \
    1.440000e+00 -6.773368e+00 -5.019670e+00 yes -s 100
check_case "-s 100, step 20" 20 \
    6.431060e-01 -5.584275e+00 8.210238e-01 no -s 100

if [[ $FAILURES -ne 0 ]]; then
    echo "$FAILURES validation case(s) failed"
    exit 1
fi

echo "All validation cases passed"

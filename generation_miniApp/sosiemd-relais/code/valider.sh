#!/bin/bash
# Rejoue le tableau de validation. Code de retour non nul si une valeur est fausse.
#
# Pas 0 : les valeurs affichées doivent être identiques.
# Ensuite : écart relatif inférieur à 1e-5.

export LC_ALL=C
cd "$(dirname "$0")" || exit 1
make sosieMD >/dev/null || { echo "ECHEC : la compilation a échoué"; exit 1; }

output=$(mktemp) && memory=$(mktemp) || exit 1
trap 'rm -f "$output" "$memory"' EXIT
failures=0
fail() { echo "ECHEC : $*"; failures=$((failures + 1)); }

# Lance ./sosieMD avec les options données et affiche ses durées.
run() {
    local status
    echo
    echo "== ./sosieMD $*"
    if [ -x /usr/bin/time ]; then
        /usr/bin/time -f %M -o "$memory" ./sosieMD "$@" >"$output"
        status=$?
    else
        ./sosieMD "$@" >"$output"
        status=$?
        echo "non mesurée" >"$memory"
    fi
    [ $status -eq 0 ] || fail "code de retour $status"
    awk '/PERF_SUMMARY/ { printf "   t_total %s  t_force %s  t_neigh %s\n", $5, $6, $7; found = 1 }
         END { exit !found }' "$output" || fail "bilan absent"
    echo "   mémoire maximale (ko) : $(tail -n 1 "$memory")"
    printf "   %4s %2s %16s %16s %10s\n" pas "" attendu obtenu "écart"
}

# expect pas T U P : compare avec la dernière sortie.
expect() {
    awk -v step="$1" -v expected="$2 $3 $4" '
        $1 == step && NF == 5 && !found {
            found = 1
            split(expected, e, " "); split("T U P", name, " ")
            for (k = 1; k <= 3; k++) {
                gap = ($(k + 1) - e[k]) / e[k]
                gap = gap < 0 ? -gap : gap + 0
                ok = step == 0 ? $(k + 1) "" == e[k] "" : gap < 1e-5
                if (!ok) bad = 1
                printf "   %4d %2s %16s %16s %10.1e %s\n", step, name[k], e[k], $(k + 1), gap, ok ? "ok" : "FAUX"
            }
        }
        END { exit !found || bad }' "$output" || fail "pas $1"
}

run -s 10 -n 1
expect 0   1.440000e+00 -6.773368e+00 -5.019973e+00
expect 1   1.438102e+00 -6.770515e+00 -5.001541e+00

run -s 10 -n 100
expect 100 7.208599e-01 -5.701261e+00 5.236926e-01

run -s 20 -n 200
expect 100 7.522746e-01 -5.750134e+00 2.187181e-01
expect 200 7.571498e-01 -5.758905e+00 1.900173e-01

run -s 100
expect 0   1.440000e+00 -6.773368e+00 -5.019670e+00
expect 20  6.431060e-01 -5.584275e+00 8.210238e-01

echo
[ $failures -eq 0 ] && echo "VALIDATION REUSSIE" || { echo "VALIDATION EN ECHEC ($failures)"; exit 1; }

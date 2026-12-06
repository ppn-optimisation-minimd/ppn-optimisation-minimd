#!/usr/bin/env bash
# Contrôles automatiques de sosieMD.
# Sort avec un code non nul si au moins un contrôle échoue.

set -u
cd "$(dirname "$0")"

fail=0
ok()   { echo "OK   : $1"; }
ko()   { echo "ECHEC: $1"; fail=1; }

cleanup() {
    rm -f build.err run1.tmp run2.tmp energy.out in.energy.tmp in.aux.tmp
    rm -f force_check
}
trap cleanup EXIT

echo "== Compilation =="
make clean >/dev/null 2>&1
if make >/dev/null 2>build.err; then
    if [ -s build.err ]; then
        ko "compilation avec avertissements"
        cat build.err
    else
        ok "compilation sans avertissement"
    fi
else
    ko "compilation"
    cat build.err
    exit 1
fi

echo "== Contrôle du pas 0 ( -s 100 ) =="
CONTROL_OUT=$(./sosieMD -s 100 -n 0)
CONTROL_RC=$?
EXPECTED="0 1.440000e+00 -6.773368e+00 -5.019670e+00  0.000"

if [ "$CONTROL_RC" -eq 0 ]; then
    ok "exécution -s 100 -n 0"
else
    ko "exécution -s 100 -n 0 (code $CONTROL_RC)"
fi

if printf '%s\n' "$CONTROL_OUT" | grep -Fxq '# Timestep T U P Time'; then
    ok "en-tête thermo exact"
else
    ko "en-tête thermo"
fi

if printf '%s\n' "$CONTROL_OUT" | grep -Fxq "$EXPECTED"; then
    ok "T, U et P au pas 0 identiques aux valeurs de contrôle"
else
    ko "valeurs au pas 0"
    printf '%s\n' "$CONTROL_OUT" | awk 'NF == 5 {print; exit}'
fi

NATOMS=$(printf '%s\n' "$CONTROL_OUT" | awk '/PERF_SUMMARY/ {print $4; exit}')
if [ "$NATOMS" = "4000000" ]; then
    ok "natoms = 4000000 pour -s 100"
else
    ko "natoms pour -s 100 (obtenu: ${NATOMS:-absent})"
fi

if printf '%s\n' "$CONTROL_OUT" | grep -Fxq '# Performance Summary:'; then
    ok "en-tête Performance Summary"
else
    ko "en-tête Performance Summary"
fi

if printf '%s\n' "$CONTROL_OUT" | grep -Fq \
    '# MPI_proc OMP_threads nsteps natoms t_total t_force t_neigh t_comm t_other performance perf/thread grep_string t_extra'; then
    ok "en-tête des colonnes de performance"
else
    ko "en-tête des colonnes de performance"
fi

if printf '%s\n' "$CONTROL_OUT" | awk '/PERF_SUMMARY/ {if (NF == 13) exit 0; else exit 1}'; then
    ok "13 colonnes dans la ligne de performance"
else
    ko "nombre de colonnes de performance"
fi

echo "== Contrôle indépendant des forces =="
if g++ -std=c++17 -O2 -Wall -Wextra force_check.cpp simulation.o \
        -o force_check 2>build.err; then
    if ./force_check; then
        ok "forces, énergie et viriel identiques au calcul direct O(N^2)"
    else
        ko "comparaison forces liste de voisins / O(N^2)"
    fi
else
    ko "compilation de force_check.cpp"
    cat build.err
fi

echo "== Surcharges de la ligne de commande =="
check_natoms() {
    expected=$1
    shift
    line=$(./sosieMD "$@" | tail -n 1)
    actual=$(printf '%s\n' "$line" | awk '{print $4}')
    if [ "$actual" = "$expected" ]; then
        ok "natoms=$expected pour $*"
    else
        ko "natoms pour $* (attendu $expected, obtenu ${actual:-absent})"
    fi
}

check_natoms 500 -s 5 -n 0
check_natoms 500 -nx 5 -n 0
check_natoms 320 -s 4 -nx 5 -n 0
check_natoms 240 -nx 5 -ny 4 -nz 3 -n 0

echo "== Dernier pas et A = 0 =="
STEPS=$(./sosieMD -s 5 -n 3 | awk 'NF == 5 {print $1}' | tr '\n' ' ')
if [ "$STEPS" = "0 3 " ]; then
    ok "pas 0 et dernier pas affichés"
else
    ko "pas affichés (obtenu: $STEPS)"
fi

sed 's/^100.*/0/' in.param_analyse > in.aux.tmp
STEPS0=$(./sosieMD -i in.aux.tmp -s 5 -n 3 | awk 'NF == 5 {print $1}' | tr '\n' ' ')
if [ "$STEPS0" = "0 3 " ]; then
    ok "A=0 : pas 0 et dernier pas seulement"
else
    ko "A=0 (pas obtenus: $STEPS0)"
fi

echo "== Déterminisme =="
./sosieMD -s 6 -n 20 | awk 'NF == 5 {print $1, $2, $3, $4}' > run1.tmp
./sosieMD -s 6 -n 20 | awk 'NF == 5 {print $1, $2, $3, $4}' > run2.tmp
if cmp -s run1.tmp run2.tmp; then
    ok "deux exécutions donnent les mêmes T, U, P"
else
    ko "reproductibilité des trajectoires"
fi

echo "== Conservation de l'énergie (petit cas, dt=0.001) =="
cat > in.energy.tmp <<'EOF'
Lennard-Jones energy check

lj
none
lj
1.0 1.0
6 6 6
100
0.001
0.1
0.8442
1
2.5 0.30
10
EOF

if ./sosieMD -i in.energy.tmp -s 6 > energy.out; then
    if awk '
        NF == 5 {
            N = 864
            E = $3 * N + 1.5 * (N - 1) * $2
            if (n == 0) E0 = E
            last = E
            n++
        }
        END {
            if (n < 2) exit 1
            drift = last - E0
            rel = (drift < 0 ? -drift : drift) / (E0 < 0 ? -E0 : E0)
            printf("     dérive relative de l energie = %.3e\n", rel)
            exit (rel < 1.0e-3 ? 0 : 1)
        }' energy.out; then
        ok "énergie totale conservée à mieux que 1e-3 en relatif"
    else
        ko "conservation de l'énergie"
    fi
else
    ko "exécution du cas de contrôle d'énergie"
fi

echo "== Erreurs et aide =="
if ./sosieMD -z >/dev/null 2>&1; then
    ko "option inconnue acceptée"
else
    ok "option inconnue rejetée"
fi

if ./sosieMD -i fichier_inexistant >/dev/null 2>&1; then
    ko "fichier illisible accepté"
else
    ok "fichier illisible rejeté"
fi

if ./sosieMD -s 2 -n 0 >/dev/null 2>&1; then
    ko "boîte trop petite acceptée"
else
    ok "boîte trop petite rejetée"
fi

if ./sosieMD -h | grep -q '^Usage:'; then
    ok "option -h"
else
    ko "option -h"
fi

echo
if [ "$fail" -eq 0 ]; then
    echo "Tous les contrôles sont passés."
else
    echo "Au moins un contrôle a échoué."
fi
exit "$fail"

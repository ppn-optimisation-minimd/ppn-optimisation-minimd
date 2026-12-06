#!/usr/bin/env bash
# valider.sh — rejoue les contrôles de sosieMD ; code de retour non nul si l'un échoue.
# Usage : ./valider.sh [--rapide]      (--rapide : saute le cas -s 100, ~15 s)
set -u
export LC_ALL=C
cd "$(dirname "$0")" || exit 2

QUICK=0
[ "${1:-}" = "--rapide" ] && QUICK=1
TMP=$(mktemp -d "${TMPDIR:-/tmp}/valider.XXXXXX") || exit 2
trap 'rm -rf "$TMP"' EXIT

FAILS=0
pass() { printf 'OK     %s\n' "$1"; }
fail() { printf 'ECHEC  %s\n' "$1"; FAILS=$((FAILS + 1)); }
check() {  # check "description" commande... : OK si la commande réussit
  local what=$1; shift
  if "$@"; then pass "$what"; else fail "$what"; fi
}
section() { printf '\n== %s\n' "$1"; }
# Évalue une condition numérique awk, ex. : num "$a < 1e-3"
num() { awk "BEGIN { exit !($1) }"; }

# Fichier d'entrée complet : make_input fichier dt K peau A [r_c densité T epsilon sigma]
make_input() {
  cat > "$1" <<EOF
Fichier genere par valider.sh

lj             units
none           data file
lj             force style
${9:-1.0} ${10:-1.0}        epsilon sigma
32 32 32       size of problem
20             timesteps
$2             timestep size
${8:-1.44}     initial temperature
${7:-0.8442}   density
$3             reneighboring every this many steps
${6:-2.5} $4   force cutoff and neighbor skin
$5             thermo every this many steps
EOF
}

# Extraits de la sortie d'un run
thermo_steps() { awk '/^[0-9]/ && NF == 5 { printf "%s ", $1 }' "$1" | sed 's/ $//'; }
thermo_line() { awk -v s="$2" '/^[0-9]/ && NF == 5 && $1 == s' "$1"; }
perf_line() { grep -v '^#' "$1" | grep PERF_SUMMARY; }
diag() { grep "$2" "$1"; }  # ligne de diagnostic libre

# ---------------------------------------------------------------------------------------
section "Compilation"
make clean > /dev/null 2>&1
if make sosieMD check_forces > "$TMP/build.log" 2>&1; then
  pass "make sosieMD check_forces"
else
  fail "make sosieMD check_forces"; cat "$TMP/build.log"; exit 1
fi
check "aucun avertissement avec -Wall -Wextra" eval "! grep -qi warning '$TMP/build.log'"

# ---------------------------------------------------------------------------------------
section "Ligne de commande"
./sosieMD -h > "$TMP/h.out" 2>&1
check "-h : aide, code 0" eval "[ $? -eq 0 ] && grep -q Usage '$TMP/h.out'"
expect_error() {  # expect_error "description" args... : code non nul et message sur stderr
  local what=$1; shift
  ./sosieMD "$@" > /dev/null 2> "$TMP/err.txt"
  local rc=$?
  check "$what (code $rc : $(head -c 70 "$TMP/err.txt"))" eval "[ $rc -ne 0 ] && [ -s '$TMP/err.txt' ]"
}
expect_error "option inconnue" -x
expect_error "fichier absent" -i "$TMP/absent"
expect_error "valeur manquante" -n
expect_error "valeur non entière" -n 1O
expect_error "taille nulle" -s 0
sed 's/^lj             units/real           units/' in.param_analyse > "$TMP/units"
expect_error "unités autres que lj" -i "$TMP/units"
sed 's/^none   /data.lj/' in.param_analyse > "$TMP/data"
expect_error "fichier de données autre que none" -i "$TMP/data"
sed 's/^0.005 /0.0O5 /' in.param_analyse > "$TMP/dt"
expect_error "nombre illisible dans le fichier" -i "$TMP/dt"
head -9 in.param_analyse > "$TMP/short"
expect_error "fichier tronqué" -i "$TMP/short"

natoms() { ./sosieMD -n 0 "$@" > "$TMP/n.out" 2>&1 && perf_line "$TMP/n.out" | awk '{ print $4 }'; }
check "-nx 3 seul : 3x3x3 (108 atomes)" [ "$(natoms -nx 3)" = 108 ]
check "-s 5 -ny 7 : 5x7x5 (700 atomes)" [ "$(natoms -s 5 -ny 7)" = 700 ]
check "-nx 4 -ny 6 : nz du fichier, 4x6x32 (3072 atomes)" [ "$(natoms -nx 4 -ny 6)" = 3072 ]
check "-ny 6 seul : 32x6x32 (24576 atomes)" [ "$(natoms -ny 6)" = 24576 ]
check "-nz 2 -s 4 -nx 3 : 3x4x2 (96 atomes)" [ "$(natoms -nz 2 -s 4 -nx 3)" = 96 ]

# ---------------------------------------------------------------------------------------
section "Format de sortie"
./sosieMD -s 4 > "$TMP/def.out" 2> "$TMP/def.err"
check "run par défaut : code 0, stderr vide" eval "[ $? -eq 0 ] && [ ! -s '$TMP/def.err' ]"
check "en-tête « # Timestep T U P Time »" grep -qx '# Timestep T U P Time' "$TMP/def.out"
check "affichages aux pas 0 et 20 (A=100, 20 pas)" [ "$(thermo_steps "$TMP/def.out")" = "0 20" ]
make_input "$TMP/a10" 0.005 20 0.3 10
./sosieMD -i "$TMP/a10" -s 4 -n 25 > "$TMP/a10.out"
check "A=10, 25 pas : pas 0 10 20 25" [ "$(thermo_steps "$TMP/a10.out")" = "0 10 20 25" ]
make_input "$TMP/a0" 0.005 20 0.3 0
./sosieMD -i "$TMP/a0" -s 4 -n 25 > "$TMP/a0.out"
check "A=0, 25 pas : pas 0 et 25" [ "$(thermo_steps "$TMP/a0.out")" = "0 25" ]
./sosieMD -s 4 -n 0 > "$TMP/n0.out"
check "-n 0 : seulement le pas 0" [ "$(thermo_steps "$TMP/n0.out")" = "0" ]
E='-?[0-9]\.[0-9]{6}e[-+][0-9]{2}'
check "lignes au format \"%i %e %e %e %6.3lf\"" \
  eval "[ \$(grep -cE '^[0-9]+ $E $E $E +[0-9]+\.[0-9]{3}\$' '$TMP/a10.out') -eq 4 ]"
check "temps du pas 0 : \"  0.000\"" eval "thermo_line '$TMP/a10.out' 0 | grep -q ' [ ]0\.000\$'"
check "en-têtes du bilan" eval "grep -qx '# Performance Summary:' '$TMP/a10.out' && grep -qx '# MPI_proc OMP_threads nsteps natoms t_total t_force t_neigh t_comm t_other performance perf/thread grep_string t_extra' '$TMP/a10.out'"
check "le bilan est la dernière ligne" eval "tail -1 '$TMP/a10.out' | grep -q PERF_SUMMARY"

./sosieMD -s 10 -n 100 > "$TMP/perf.out"
read -r p_mpi p_omp p_n p_N p_tot p_f p_ne p_c p_o p_perf p_pt p_g p_x <<< "$(perf_line "$TMP/perf.out")"
check "bilan : 1 1 100 4000 ... PERF_SUMMARY 0" \
  eval "[ '$p_mpi $p_omp $p_n $p_N $p_g' = '1 1 100 4000 PERF_SUMMARY' ] && num '$p_x == 0 && $p_c == 0'"
check "bilan : t_force + t_neigh + t_comm + t_other = t_total" num "($p_f + $p_ne + $p_c + $p_o - $p_tot)^2 < (3e-6)^2"
check "bilan : performance = perf/thread = natoms nsteps / t_total" \
  num "($p_perf - $p_N * $p_n / $p_tot)^2 < ($p_perf * (1e-4 + 2e-6 / $p_tot))^2 && $p_perf == $p_pt"

# ---------------------------------------------------------------------------------------
section "Contrôles des forces (tests/check_forces.cpp)"
./check_forces > "$TMP/cf.out" 2>&1
cf=$?
grep -E '^(--|OK|ECHEC)' "$TMP/cf.out" | sed 's/^/   /'
check "check_forces : tous les contrôles" [ $cf -eq 0 ]

# ---------------------------------------------------------------------------------------
section "Pas 0 contre une somme directe indépendante sur le réseau CFC (awk)"
# lattice_ref densité r_c T epsilon sigma taille : T U P attendus (P avec 3N-3 degrés de liberté)
lattice_ref() {
  awk -v rho="$1" -v rc="$2" -v T="$3" -v eps="$4" -v sig="$5" -v s="$6" 'BEGIN {
    a = (4 / rho) ^ (1 / 3); m = int(rc / a) + 2
    split("0 .5 .5 0", bx, " "); split("0 .5 0 .5", by, " "); split("0 0 .5 .5", bz, " ")
    for (i = -m; i <= m; i++) for (j = -m; j <= m; j++) for (k = -m; k <= m; k++) for (b = 1; b <= 4; b++) {
      x = (i + bx[b]) * a; y = (j + by[b]) * a; z = (k + bz[b]) * a; r2 = x*x + y*y + z*z
      if (r2 == 0 || r2 >= rc * rc) continue
      s6 = (sig * sig / r2) ^ 3
      U += 2 * eps * s6 * (s6 - 1)     # 4 eps (...) / 2 : chaque paire est partagée
      W += 12 * eps * s6 * (2 * s6 - 1)  # r.F / 2
    }
    N = 4 * s ^ 3; V = N / rho
    printf "%.12e %.12e %.12e\n", T, U, (T * (3 * N - 3) + W * N) / (3 * V)
  }'
}
lattice_case() {  # lattice_case densité r_c T epsilon sigma taille
  make_input "$TMP/lat" 0.005 20 0.3 100 "$2" "$1" "$3" "$4" "$5"
  ./sosieMD -i "$TMP/lat" -s "$6" -n 0 > "$TMP/lat.out"
  local got ref
  got=$(thermo_line "$TMP/lat.out" 0 | awk '{ print $2, $3, $4 }')
  ref=$(lattice_ref "$@")
  check "densité $1, r_c $2, T $3, eps $4, sigma $5, -s $6 : $got" \
    awk -v g="$got" -v r="$ref" 'BEGIN { split(g, x, " "); split(r, y, " ")
      for (c = 1; c <= 3; c++) { d = x[c] - y[c]; if (d * d > (1e-6 * y[c]) ^ 2 + 1e-24) exit 1 } }'
}
lattice_case 0.8442 2.5 1.44 1.0 1.0 5
lattice_case 0.6 3.0 1.44 1.0 1.0 6
lattice_case 1.1 2.2 0.5 1.0 1.0 5
lattice_case 0.7 2.9 1.0 1.5 1.1 6

# ---------------------------------------------------------------------------------------
section "Reproductibilité"
./sosieMD -s 6 -n 300 > "$TMP/r1.out"; ./sosieMD -s 6 -n 300 > "$TMP/r2.out"
check "deux exécutions : mêmes T, U, P à tous les affichages" \
  eval "diff <(awk '/^[0-9]/ && NF == 5 { print \$1, \$2, \$3, \$4 }' '$TMP/r1.out') \
             <(awk '/^[0-9]/ && NF == 5 { print \$1, \$2, \$3, \$4 }' '$TMP/r2.out') > /dev/null"

# ---------------------------------------------------------------------------------------
section "Listes de voisins en dynamique (2048 atomes, 200 pas)"
# Trois réglages exacts (aucune paire manquée possible) doivent donner la même trajectoire,
# aux arrondis près (ordre des sommes différent).
same_thermo() {  # same_thermo a.out b.out tolérance_relative
  paste <(awk '/^[0-9]/ && NF == 5 { print $2, $3, $4 }' "$1") <(awk '/^[0-9]/ && NF == 5 { print $2, $3, $4 }' "$2") |
    awk -v tol="$3" '{ for (c = 1; c <= 3; c++) { d = ($c - $(c + 3)) / $(c + 3); if (d * d > tol * tol) bad = 1 } n++ }
                     END { exit (bad || n == 0) }'
}
make_input "$TMP/k1" 0.005 1 0.3 20;  ./sosieMD -i "$TMP/k1" -s 8 -n 200 > "$TMP/k1.out"
make_input "$TMP/k0" 0.005 1 0.0 20;  ./sosieMD -i "$TMP/k0" -s 8 -n 200 > "$TMP/k0.out"
make_input "$TMP/k10" 0.005 10 1.0 20; ./sosieMD -i "$TMP/k10" -s 8 -n 200 > "$TMP/k10.out"
make_input "$TMP/k20" 0.005 20 0.3 20; ./sosieMD -i "$TMP/k20" -s 8 -n 200 > "$TMP/k20.out"
check "K=1 peau 0.3 = K=1 peau 0 (écart relatif < 1e-6)" same_thermo "$TMP/k1.out" "$TMP/k0.out" 1e-6
check "K=1 peau 0.3 = K=10 peau 1.0 (écart relatif < 1e-6)" same_thermo "$TMP/k1.out" "$TMP/k10.out" 1e-6
check "K=20 peau 0.3 (banc d'essai) proche du calcul exact (écart relatif < 1e-3)" \
  same_thermo "$TMP/k1.out" "$TMP/k20.out" 1e-3

# ---------------------------------------------------------------------------------------
section "Conservation de l'énergie (énergie par atome, potentiel décalé en r_c)"
max_drift() { diag "$1" "^# Energie" | awk '{ print $NF }'; }
end_drift() { diag "$1" "^# Energie" | awk '{ d = $(NF - 3) - $(NF - 5); print (d < 0 ? -d : d) }'; }
# Même durée (t = 2) et mêmes instants d'échantillonnage (tous les 0.1) pour deux dt.
make_input "$TMP/dt1" 0.004 1 0.3 25; ./sosieMD -i "$TMP/dt1" -s 8 -n 500 > "$TMP/dt1.out"
make_input "$TMP/dt2" 0.002 1 0.3 50; ./sosieMD -i "$TMP/dt2" -s 8 -n 1000 > "$TMP/dt2.out"
e1=$(max_drift "$TMP/dt1.out"); e2=$(max_drift "$TMP/dt2.out")
check "erreur en dt² : dt 0.004 -> $e1, dt 0.002 -> $e2, rapport $(awk "BEGIN { printf \"%.2f\", $e1 / $e2 }") dans [3, 5.5]" \
  num "$e1 / $e2 >= 3 && $e1 / $e2 <= 5.5"
make_input "$TMP/long" 0.005 1 0.3 100; ./sosieMD -i "$TMP/long" -s 8 -n 4000 > "$TMP/long.out"
check "4000 pas, dt 0.005, listes exactes : écart max $(max_drift "$TMP/long.out") < 3e-4" \
  num "$(max_drift "$TMP/long.out") < 3e-4"
check "4000 pas, dt 0.005, listes exactes : dérive finale $(end_drift "$TMP/long.out") < 1e-4" \
  num "$(end_drift "$TMP/long.out") < 1e-4"
./sosieMD -s 8 -n 4000 > "$TMP/bench.out"
check "4000 pas, paramètres du banc d'essai (K=20, peau 0.3) : dérive finale $(end_drift "$TMP/bench.out") < 2e-3" \
  num "$(end_drift "$TMP/bench.out") < 2e-3"
check "quantité de mouvement totale nulle (< 1e-12 par atome)" \
  eval "diag '$TMP/long.out' '^# Quantite' | awk '{ for (c = NF - 2; c <= NF; c++) if (\$c * \$c > 1e-24) exit 1 }'"

# ---------------------------------------------------------------------------------------
section "Fusion du cristal (2048 atomes, 2000 pas)"
./sosieMD -s 8 -n 2000 > "$TMP/melt.out"
read -r _ mT mU mP _ <<< "$(thermo_line "$TMP/melt.out" 2000)"
order=$(diag "$TMP/melt.out" "^# Parametre" | awk '{ print $NF }')
check "paramètre d'ordre CFC : 1 -> $order (< 0.1 : plus d'ordre cristallin)" num "$order < 0.1"
check "T finale $mT dans [0.6, 0.8] (énergie cinétique partagée avec le potentiel)" num "$mT >= 0.6 && $mT <= 0.8"
check "P finale $mP > 0 et U finale $mU dans [-6, -5.4] (liquide)" num "$mP > 0 && $mU >= -6 && $mU <= -5.4"

# ---------------------------------------------------------------------------------------
section "Cas de référence -s 100 (4 000 000 atomes, 20 pas)"
if [ $QUICK -eq 1 ]; then
  echo "   (sauté : --rapide)"
else
  ./sosieMD -s 100 > "$TMP/s100.out"
  grep -E '^[0-9]|VmHWM|PERF' "$TMP/s100.out" | grep -v '^# MPI' | sed 's/^/   /'
  check "pas 0 identique aux valeurs de contrôle" \
    eval "thermo_line '$TMP/s100.out' 0 | grep -qx '0 1.440000e+00 -6.773368e+00 -5.019670e+00  0.000'"
  t_total=$(perf_line "$TMP/s100.out" | awk '{ print $5 }')
  mem=$(diag "$TMP/s100.out" VmHWM | awk '{ print $(NF - 1) }')
  check "t_total $t_total s < 600 s" num "$t_total < 600"
  check "mémoire maximale $mem Mio < 8192 Mio" num "$mem < 8192"
fi

printf '\n%s : %d échec(s)\n' "$([ $FAILS -eq 0 ] && echo OK || echo ECHEC)" "$FAILS"
[ $FAILS -eq 0 ]

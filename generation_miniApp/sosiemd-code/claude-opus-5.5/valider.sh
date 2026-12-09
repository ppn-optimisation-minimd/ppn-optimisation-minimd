#!/usr/bin/env bash
# Compare sosieMD à miniMD : au pas 0, T, U et P doivent être identiques (tels qu'affichés) ;
# ensuite, l'écart relatif doit rester inférieur à TOL à chaque pas affiché.
# Sort avec un code non nul si un cas échoue.
#
# Usage : ./valider.sh                         cas de l'énoncé
#         ./valider.sh "-s 5 -n 50" "-s 3"     autres cas (options passées aux deux programmes)
# Variables : MINIMD  exécutable de miniMD (défaut : miniMD/miniMD_openmpi)
#             ENTREE  fichier d'entrée     (défaut : in.param_analyse)
#             TOL     écart relatif admis  (défaut : 1e-5)
set -u -o pipefail
ici=$(cd "$(dirname "$0")" && pwd)
MINIMD=${MINIMD:-$ici/miniMD/miniMD_openmpi}
ENTREE=${ENTREE:-$ici/in.param_analyse}
TOL=${TOL:-1e-5}
[ -x "$MINIMD" ] || { echo "valider.sh : miniMD introuvable ou non exécutable : $MINIMD" >&2; exit 2; }
make -s -C "$ici" sosieMD || { echo "valider.sh : échec de la compilation" >&2; exit 2; }

if [ $# -gt 0 ]; then cas=("$@"); else cas=("-s 10 -n 1" "-s 10 -n 100" "-s 20 -n 200" "-s 100"); fi

# Lignes thermodynamiques « pas T U P Time » d'une sortie, réduites à « pas T U P ».
thermo() { "$@" | awk 'NF == 5 && $1 ~ /^[0-9]+$/ { print $1, $2, $3, $4 }'; }

echec=0
printf "%-14s %6s %-2s %14s %14s %10s\n" "cas" "pas" "" "miniMD" "sosieMD" "écart rel."
for c in "${cas[@]}"; do
  # shellcheck disable=SC2086  # $c contient plusieurs options
  ref=$(thermo "$MINIMD" -i "$ENTREE" $c) || { echo "$c : miniMD a échoué"; echec=1; continue; }
  # shellcheck disable=SC2086
  new=$(thermo "$ici/sosieMD" -i "$ENTREE" $c) || { echo "$c : sosieMD a échoué"; echec=1; continue; }
  if [ -z "$ref" ] || [ "$(wc -l <<< "$ref")" != "$(wc -l <<< "$new")" ]; then
    echo "$c : nombres de lignes affichées différents"; echec=1; continue
  fi
  paste -d' ' <(echo "$ref") <(echo "$new") | awk -v cas="$c" -v tol="$TOL" '
    function abs(x) { return x < 0 ? -x : x }
    BEGIN { name[2] = "T"; name[3] = "U"; name[4] = "P" }
    $1 != $5 { printf "%s : pas %s (miniMD) / %s (sosieMD)\n", cas, $1, $5; bad = 1; next }
    {
      for (k = 2; k <= 4; k++) {
        a = $k + 0; b = $(k + 4) + 0
        err = (a == 0) ? abs(b) : abs(b - a) / abs(a)
        ok = ($1 == 0) ? ($k "" == $(k + 4) "") : (err < tol)
        printf "%-14s %6d %-2s %14s %14s %10.2e %s\n", cas, $1, name[k], $k, $(k + 4), err, ok ? "" : "ÉCHEC"
        if (!ok) bad = 1
      }
    }
    END { exit bad }' || echec=1
done

if [ "$echec" = 0 ]; then echo "Validation réussie (pas 0 identique, puis écart relatif < $TOL)."; else echo "Validation ÉCHOUÉE."; fi
exit "$echec"

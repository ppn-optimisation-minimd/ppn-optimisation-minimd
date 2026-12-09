#!/usr/bin/env bash
#
# valider.sh — compare sosieMD à miniMD sur les cas de validation.
#
#   -s 10 -n 1 , -s 10 -n 100 , -s 20 -n 200 , -s 100
#
# Critères :
#   - pas 0 : T, U, P identiques à ceux affichés par miniMD
#   - autres pas affichés : écart relatif < 1e-5 sur T, U et P
#
# Le chemin de l'exécutable miniMD se change par la variable d'environnement
# MINIMD (défaut : miniMD/miniMD_openmpi).
#
# Le script sort avec un code non nul si un cas échoue.

set -u

MINIMD="${MINIMD:-miniMD/miniMD_openmpi}"
SOSIE="./sosieMD"
INFILE="in.param_analyse"
TOL="1e-5"

if [ ! -x "$MINIMD" ]; then
  echo "erreur : exécutable miniMD introuvable : $MINIMD" >&2
  echo "        (définir MINIMD=chemin si nécessaire)" >&2
  exit 1
fi
if [ ! -x "$SOSIE" ]; then
  echo "erreur : sosieMD introuvable (lancer make d'abord)" >&2
  exit 1
fi
if [ ! -r "$INFILE" ]; then
  echo "erreur : fichier d'entrée introuvable : $INFILE" >&2
  exit 1
fi

tmpref="$(mktemp)"
tmpcand="$(mktemp)"
trap 'rm -f "$tmpref" "$tmpcand"' EXIT

# compare <label> <args...>
# Lance les deux programmes, compare les lignes de données.
compare() {
  local label="$1"; shift
  "$MINIMD" -i "$INFILE" "$@" >"$tmpref" 2>/dev/null
  local rc_ref=$?
  "$SOSIE" -i "$INFILE" "$@" >"$tmpcand" 2>/dev/null
  local rc_cand=$?

  if [ "$rc_ref" -ne 0 ]; then
    echo "FAIL [$label] : miniMD a échoué (code $rc_ref)"
    return 1
  fi
  if [ "$rc_cand" -ne 0 ]; then
    echo "FAIL [$label] : sosieMD a échoué (code $rc_cand)"
    return 1
  fi

  awk -v tol="$TOL" -v label="$label" '
    # seules les lignes de données : 5 champs, 1er champ entier
    !(/^[0-9]+ / && NF == 5) { next }
    function abs(a) { return a < 0 ? -a : a }
    NR == FNR {
      # fichier de référence (miniMD)
      step = $1
      if (!(step in refT)) order[++nref] = step
      refT[step] = $2; refU[step] = $3; refP[step] = $4
      next
    }
    {
      # fichier candidat (sosieMD)
      step = $1
      if (step in seen) { print "  ligne en double pour l etape " step; bad = 1; next }
      seen[step] = 1
      nseen++
      if (!(step in refT)) { print "  étape " step " absente de miniMD"; bad = 1; next }
      if (step + 0 == 0) {
        # pas 0 : valeurs affichées identiques (comparaison de chaînes)
        if (($2 "") != (refT[step] "") || ($3 "") != (refU[step] "") || ($4 "") != (refP[step] "")) {
          printf "  étape 0 : écart  miniMD T=%s U=%s P=%s   sosieMD T=%s U=%s P=%s\n", \
                 refT[step], refU[step], refP[step], $2, $3, $4
          bad = 1
        }
      } else {
        check("T", refT[step], $2)
        check("U", refU[step], $3)
        check("P", refP[step], $4)
      }
    }
    function check(q, ref, cand,   d, rel) {
      d = abs(cand - ref)
      if (abs(ref) < 1e-300) {
        if (d > 0) { printf "  étape %s : %s nul dans miniMD, %s dans sosieMD\n", step, q, cand; bad = 1 }
        return
      }
      rel = d / abs(ref)
      if (rel >= tol) {
        printf "  étape %s : %s  miniMD=%s  sosieMD=%s  écart relatif=%.3g (>= %s)\n", \
               step, q, ref, cand, rel, tol
        bad = 1
      }
    }
    END {
      if (nseen != nref) {
        printf "  nombre de lignes affichées différent : miniMD=%d sosieMD=%d\n", nref, nseen
        bad = 1
      }
      for (i = 1; i <= nref; i++)
        if (!(order[i] in seen)) { print "  étape " order[i] " absente de sosieMD"; bad = 1 }
      if (bad) { print "FAIL [" label "]"; exit 1 }
      print "OK   [" label "] : " nref " ligne(s) affichée(s) conforme(s)"
    }
  ' "$tmpref" "$tmpcand"
}

overall=0
echo "== Validation sosieMD vs miniMD (fichier : $INFILE) =="
echo "== miniMD : $MINIMD =="
echo

compare "-s 10 -n 1"   -s 10 -n 1   || overall=1
compare "-s 10 -n 100" -s 10 -n 100 || overall=1
compare "-s 20 -n 200" -s 20 -n 200 || overall=1
compare "-s 100"       -s 100       || overall=1

echo
if [ "$overall" -ne 0 ]; then
  echo "RESULTAT : ÉCHEC — au moins un cas ne convient pas."
else
  echo "RESULTAT : SUCCESS — tous les cas de validation sont conformes."
fi
exit "$overall"

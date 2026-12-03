#!/usr/bin/env bash
# valider.sh — rejoue le tableau de validation de la spécification.
# Sert de témoin : code de sortie non nul si un seul contrôle échoue.
set -u
cd "$(dirname "$0")"

if [ ! -x ./sosieMD ]; then
    echo "sosieMD absent : compilation..."
    make sosieMD || { echo "ERREUR : échec de la compilation"; exit 1; }
fi

TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

FAIL=0
PASS=0

# run <nom> <args...> : exécute sosieMD, garde la sortie dans $TMP/<nom>.out
run() {
    local name="$1"; shift
    if ! ./sosieMD "$@" > "$TMP/$name.out" 2> "$TMP/$name.err"; then
        echo "  [ÉCHEC] $* : code de retour non nul"
        sed 's/^/    /' "$TMP/$name.err"
        FAIL=$((FAIL + 1))
        return 1
    fi
    return 0
}

# verify <fichier> <pas> <mode:exact|rel> <T> <U> <P>
verify() {
    local file="$1" step="$2" mode="$3" te="$4" ue="$5" pe="$6"
    local line
    line="$(awk -v s="$step" '$1==s {print; exit}' "$file")"
    if [ -z "$line" ]; then
        echo "  [ÉCHEC] pas $step introuvable dans $file"
        FAIL=$((FAIL + 1))
        return
    fi
    local t u p
    t="$(awk '{print $2}' <<<"$line")"
    u="$(awk '{print $3}' <<<"$line")"
    p="$(awk '{print $4}' <<<"$line")"

    if [ "$mode" = exact ]; then
        if [ "$t" = "$te" ] && [ "$u" = "$ue" ] && [ "$p" = "$pe" ]; then
            echo "  [ OK ] pas $step : $t $u $p (identique)"
            PASS=$((PASS + 1))
        else
            echo "  [ÉCHEC] pas $step : obtenu $t $u $p  attendu $te $ue $pe"
            FAIL=$((FAIL + 1))
        fi
    else
        local res
        res="$(python3 - "$t" "$u" "$p" "$te" "$ue" "$pe" <<'PY'
import sys
t, u, p, te, ue, pe = map(float, sys.argv[1:7])
def rel(a, b):
    return 0.0 if b == 0 and a == 0 else abs(a - b) / (abs(b) if b != 0 else 1.0)
m = max(rel(t, te), rel(u, ue), rel(p, pe))
print(("ok " if m < 1e-5 else "FAIL ") + "%.3e" % m)
PY
)"
        if [ "${res%% *}" = ok ]; then
            echo "  [ OK ] pas $step : $t $u $p  (écart rel max ${res#ok })"
            PASS=$((PASS + 1))
        else
            echo "  [ÉCHEC] pas $step : obtenu $t $u $p  attendu $te $ue $pe  (écart ${res#FAIL })"
            FAIL=$((FAIL + 1))
        fi
    fi
}

echo "== -s 10 -n 1 =="
run a1 -s 10 -n 1 && {
    verify "$TMP/a1.out" 0 exact  1.440000e+00 -6.773368e+00 -5.019973e+00
    verify "$TMP/a1.out" 1 rel    1.438102e+00 -6.770515e+00 -5.001541e+00
}

echo "== -s 10 -n 100 =="
run a2 -s 10 -n 100 && verify "$TMP/a2.out" 100 rel 7.208599e-01 -5.701261e+00 5.236926e-01

echo "== -s 20 -n 200 =="
run a3 -s 20 -n 200 && {
    verify "$TMP/a3.out" 100 rel 7.522746e-01 -5.750134e+00 2.187181e-01
    verify "$TMP/a3.out" 200 rel 7.571498e-01 -5.758905e+00 1.900173e-01
}

echo "== -s 100 (4 000 000 atomes, ~40 s) =="
run a4 -s 100 && {
    verify "$TMP/a4.out" 0 exact 1.440000e+00 -6.773368e+00 -5.019670e+00
    verify "$TMP/a4.out" 20 rel  6.431060e-01 -5.584275e+00 8.210238e-01
}

echo
echo "Résultat : $PASS OK, $FAIL échec(s)."
if [ "$FAIL" -ne 0 ]; then
    echo "VALIDATION ÉCHOUÉE"
    exit 1
fi
echo "VALIDATION RÉUSSIE"
exit 0

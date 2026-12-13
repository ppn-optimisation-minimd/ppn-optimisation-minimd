#!/bin/bash
# Prépare le dossier d'un tour du relais.
# usage : preparer_tour.sh <numéro> <modèle : opus|deepseek|qwen>
#   tour 1 : prompt A ; tours suivants : prompt B, avec dans precedent/ la fiche
#   de relais, le compte rendu et les documents du tour précédent, le rapport de
#   vérification (verif/VERIF_tour<N-1>.md) et, dans precedent/tours/, ceux des
#   tours plus anciens.
# Le dossier tour<N>/ contient code/ (clone du dépôt central, branche relais,
# étiquette recu sur la version reçue), docs/, travail/, outils/ (point de
# montage en lecture seule) et PROMPT.txt. Le nom du modèle n'apparaît que dans
# tour<N>.modele, hors du dossier du tour (invisible du bac à sable).
set -eu
R="$(cd "$(dirname "$0")" && pwd)"; P=~/ppn-optimisation-minimd/llm/prompts
N="$1"; MOD="$2"
case "$MOD" in opus|deepseek|qwen) ;; *) echo "modèle inconnu : $MOD"; exit 2;; esac
W="$R/tour$N"; [ -e "$W" ] && { echo "$W existe déjà"; exit 1; }
mkdir -p "$W"/{docs,travail,outils}
git clone -q -b relais "$R/depot" "$W/code"
git -C "$W/code" remote remove origin
git -C "$W/code" config user.name "relais"
git -C "$W/code" config user.email "90758823+Israffell@users.noreply.github.com"
echo "$MOD" > "$R/tour$N.modele"
if [ "$N" -eq 1 ]; then
  cp "$P/etape6_relais_A.txt" "$W/PROMPT.txt"
else
  Q="$R/tour$((N-1))"
  [ -f "$Q/docs/RELAIS.md" ] || { echo "fiche de relais du tour $((N-1)) absente"; exit 1; }
  [ -f "$R/verif/VERIF_tour$((N-1)).md" ] || { echo "vérification du tour $((N-1)) absente"; exit 1; }
  git -C "$W/code" tag recu
  mkdir -p "$W/precedent/tours"
  cp "$Q/docs/RELAIS.md" "$W/precedent/RELAIS.md"
  [ -f "$Q/docs/RAPPORT.md" ] && cp "$Q/docs/RAPPORT.md" "$W/precedent/RAPPORT.md"
  cp -r "$Q/docs" "$W/precedent/docs"
  cp "$R/verif/VERIF_tour$((N-1)).md" "$W/precedent/VERIF.md"
  for k in $(seq 1 $((N-2))); do
    mkdir -p "$W/precedent/tours/tour$k"
    cp "$R/tour$k/docs/RELAIS.md" "$W/precedent/tours/tour$k/RELAIS.md"
    cp "$R/verif/VERIF_tour$k.md" "$W/precedent/tours/tour$k/VERIF.md"
  done
  cp "$P/etape6_relais_B.txt" "$W/PROMPT.txt"
fi
echo "tour $N prêt dans $W (modèle : $MOD) ; version de départ : $(git -C "$W/code" log -1 --format='%h %s')"

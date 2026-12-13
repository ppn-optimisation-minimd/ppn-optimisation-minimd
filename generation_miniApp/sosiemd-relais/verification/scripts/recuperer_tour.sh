#!/bin/bash
# Rapatrie le code d'un tour terminé dans le dépôt central et pose l'étiquette tour<N>.
# usage : recuperer_tour.sh <numéro>
set -eu
R="$(cd "$(dirname "$0")" && pwd)"; N="$1"; W="$R/tour$N"
[ -z "$(git -C "$W/code" status --porcelain)" ] || { echo "code/ du tour $N n'est pas propre :"; git -C "$W/code" status --short; exit 1; }
git -C "$R/depot" fetch -q "$W/code" relais
git -C "$R/depot" merge -q --ff-only FETCH_HEAD
git -C "$R/depot" tag "tour$N"
echo "dépôt central : $(git -C "$R/depot" log -1 --format='%h %s') ; $(git -C "$R/depot" rev-list --count origine..tour$N) commit(s) depuis origine"

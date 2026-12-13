#!/bin/bash
# Enchaîne le relais sans intervention : fin du tour 1 (Opus, lancé à la main),
# vérification, tour 2 (DeepSeek), vérification, tour 3 (Qwen), vérification,
# tour 4 (Opus, conversation neuve), vérification, bilan final.
# Lancé dans un service systemd transitoire (voir LISEZMOI ou le journal de l'étape 6) :
#   systemd-run --user --unit=relais-enchainement systemd-inhibit --what=sleep:idle \
#       --who=relais --why="relais sosieMD" ~/Bureau/Projet_Maqao/sosieMD-relais/enchainer.sh
# Reprend où il en est si on le relance (chaque étape faite est détectée).
# Journal : sessions/enchainement.log ; traces des modèles : sessions/tour<N>_<mode>_<heure>.jsonl
set -u
R="$(cd "$(dirname "$(readlink -f "$0")")" && pwd)"
P=~/ppn-optimisation-minimd/llm/prompts
LOG="$R/sessions/enchainement.log"
PROJ="$R/sessions/claude/projects/-home-$USER-sosieMD"
ORDRE=(1:opus 2:deepseek 3:qwen 4:opus)
PAUSE_RELECTURE="${PAUSE_RELECTURE:-1200}"   # délai entre un rapport de vérification et le tour suivant
MSG_REPRISE="Reprends ton travail là où tu t'es arrêté : relis docs/PLAN.md et docs/JOURNAL.md, vérifie l'état de code/ (git status, git log), puis continue jusqu'au bout, comme le demande la consigne de départ (PROMPT.txt)."
MSG_FINIR="Termine ton tour maintenant : finis ou annule la modification en cours, fais la non-régression et la série finale, écris docs/RAPPORT.md puis docs/RELAIS.md (modèle outils/RELAIS_modele.md), et laisse code/ propre (git status vide), comme le demande la consigne de départ (PROMPT.txt)."
export PATH=/usr/local/bin:/usr/bin:/bin HOME="${HOME:-~}"
journal() { echo "$(date '+%F %T') $*" >> "$LOG"; }
termine() { [ -s "$R/tour$1/docs/RELAIS.md" ] && [ -s "$R/tour$1/docs/RAPPORT.md" ] && [ -z "$(git -C "$R/tour$1/code" status --porcelain 2>/dev/null)" ]; }
signature() { echo "$(git -C "$R/tour$1/code" rev-parse HEAD 2>/dev/null) $(find "$R/tour$1/docs" -type f -printf '%T@\n' 2>/dev/null | sort -n | tail -1)"; }
modele() { cat "$R/tour$1.modele"; }
scopes() { for p in $(pgrep -f "bwrap .*sosieMD-relais/tour$1 "); do grep -o 'run-[^/]*\.scope' /proc/$p/cgroup 2>/dev/null | head -1; done | sort -u; }
arreter() { for sc in $(scopes "$1"); do systemctl --user stop "$sc" && journal "tour $1 : instance arrêtée ($sc)"; done; }
cpu_scopes() {  # temps CPU (s) consommé en 60 s par les instances du tour
  local a=0 b=0 sc
  for sc in $(scopes "$1"); do a=$((a + $(systemctl --user show "$sc" -p CPUUsageNSec --value 2>/dev/null || echo 0))); done
  sleep 60
  for sc in $(scopes "$1"); do b=$((b + $(systemctl --user show "$sc" -p CPUUsageNSec --value 2>/dev/null || echo 0))); done
  echo $(( (b - a) / 1000000000 ))
}

# tour lancé à la main (tour 1) : attendre qu'il soit fini et au repos
attendre_fin() {
  local N=$1 J age c
  while true; do
    if termine "$N"; then
      J=$(ls -t "$PROJ"/*.jsonl 2>/dev/null | head -1)
      age=$(( $(date +%s) - $(stat -c %Y "$J" 2>/dev/null || echo 0) ))
      if [ "$age" -ge 900 ]; then
        c=$(cpu_scopes "$N")
        [ "$c" -lt 3 ] && { journal "tour $N terminé et au repos (session muette depuis ${age} s, ${c} s de CPU en 1 min)"; return 0; }
      fi
    fi
    sleep 300
  done
}

# tour lancé ici, sans interface, avec reprises
executer() {
  local N=$1 M debut duree sig msg mode tent=0 vaines=0 pause T
  M=$(modele "$N"); pause=300; [ "$M" = opus ] && pause=1200
  mode=auto
  while ! termine "$N"; do
    tent=$((tent + 1))
    [ $tent -gt 40 ] && { journal "tour $N : 40 lancements sans fin de tour, abandon"; return 1; }
    [ $vaines -ge 8 ] && { journal "tour $N : 8 reprises sans progrès, abandon"; return 1; }
    msg="$MSG_REPRISE"; [ $vaines -ge 4 ] && msg="$MSG_FINIR"
    sig=$(signature "$N")
    T="$R/sessions/tour${N}_${mode}_$(date +%H%M).jsonl"
    journal "tour $N ($M) : lancement $tent, mode $mode -> $(basename "$T")"
    debut=$(date +%s)
    if [ "$mode" = auto ]; then "$R/lancer.sh" "$N" auto > "$T" 2>&1
    else "$R/lancer.sh" "$N" auto-reprise "$msg" > "$T" 2>&1; fi
    duree=$(( $(date +%s) - debut ))
    journal "tour $N : fin du lancement après ${duree} s ; fin de la trace : $(tail -c 300 "$T" | tr '\n' ' ' | cut -c1-250)"
    # une session existe-t-elle ? (sinon, relancer la consigne de départ, pas une reprise)
    if [ "$M" = opus ]; then  # -c reprend la session la plus récente : elle doit être celle de ce tour
      J=$(ls -t "$PROJ"/*.jsonl 2>/dev/null | head -1)
      [ -n "$J" ] && [ "$(stat -c %Y "$J")" -ge "$debut" ] && grep -q '"session_id"' "$T" && mode=reprise
    elif grep -q '"sessionID"' "$T"; then mode=reprise; fi
    if [ $duree -lt 300 ]; then sleep $pause; continue; fi   # échec rapide (limite d'usage, API) : pause
    [ "$(signature "$N")" = "$sig" ] && vaines=$((vaines + 1)) || vaines=0
  done
  journal "tour $N terminé"
}

masquer() {  # noms de modèles dans les copies transmises au tour suivant
  local d="$R/tour$1/precedent" n
  [ -d "$d" ] || return 0
  n=$(grep -rliE '\b(claude|anthropic|opus|deepseek|qwen|mistral|openai|chatgpt|gemini|llama|sonnet|haiku|fable)\b' "$d" 2>/dev/null | wc -l)
  [ "$n" -gt 0 ] && grep -rliZE '\b(claude|anthropic|opus|deepseek|qwen|mistral|openai|chatgpt|gemini|llama|sonnet|haiku|fable)\b' "$d" | \
    xargs -0 -r sed -i -E 's/\b(claude|anthropic|opus|deepseek|qwen|mistral|openai|chatgpt|gemini|llama|sonnet|haiku|fable)\b/[modèle]/gI' 2>/dev/null
  journal "tour $1 : $n fichier(s) transmis avec un nom de modèle, masqués"
}

verifier() {
  local N=$1
  [ -s "$R/verif/VERIF_tour$N.md" ] && return 0
  git -C "$R/depot" rev-parse -q --verify "tour$N" >/dev/null || "$R/recuperer_tour.sh" "$N" >> "$LOG" 2>&1 || { journal "tour $N : rapatriement impossible"; return 1; }
  journal "tour $N : vérification indépendante"
  python3 "$R/verif/verifier_tour.py" "$N" >> "$R/sessions/verif_tour$N.log" 2>&1 || { journal "tour $N : ÉCHEC de la vérification (sessions/verif_tour$N.log)"; return 1; }
  journal "tour $N : vérification écrite (verif/VERIF_tour$N.md) ; pause de relecture ${PAUSE_RELECTURE} s"
  sleep "$PAUSE_RELECTURE" || true   # pause écourtable : tuer ce sleep passe au tour suivant
}

journal "== enchaînement démarré"
for e in "${ORDRE[@]}"; do
  N=${e%%:*}; M=${e#*:}
  if [ ! -d "$R/tour$N" ]; then
    for k in $(seq 1 $((N - 1))); do arreter "$k"; done
    "$R/preparer_tour.sh" "$N" "$M" >> "$LOG" 2>&1 || { journal "tour $N : préparation impossible, arrêt"; exit 1; }
    masquer "$N"
  fi
  if ! termine "$N"; then
    if [ "$N" -eq 1 ]; then attendre_fin 1
    else executer "$N" || { journal "arrêt de l'enchaînement"; exit 1; }; fi
  fi
  verifier "$N" || { journal "arrêt de l'enchaînement"; exit 1; }
done

# bilan final, dans la conversation du dernier tour
N=${ORDRE[-1]%%:*}
if [ ! -s "$R/tour$N/docs/BILAN.md" ]; then
  cp "$R/verif/VERIF_tour$N.md" "$R/tour$N/precedent/VERIF_dernier_tour.md"
  for k in $(seq 1 $((N - 2))); do  # rapports à jour des tours anciens
    [ -d "$R/tour$N/precedent/tours/tour$k" ] && cp "$R/verif/VERIF_tour$k.md" "$R/tour$N/precedent/tours/tour$k/VERIF.md"
  done
  masquer "$N"
  for t in 1 2 3 4 5 6; do
    T="$R/sessions/tour${N}_bilan_$(date +%H%M).jsonl"
    journal "bilan : lancement $t -> $(basename "$T")"
    debut=$(date +%s)
    "$R/lancer.sh" "$N" auto-reprise "$(cat "$P/etape6_bilan.txt")" > "$T" 2>&1
    [ -s "$R/tour$N/docs/BILAN.md" ] && break
    [ $(( $(date +%s) - debut )) -lt 300 ] && sleep 1200
  done
fi
[ -s "$R/tour$N/docs/BILAN.md" ] && journal "== relais terminé : bilan dans tour$N/docs/BILAN.md" || journal "== relais terminé sans bilan"

#!/bin/bash
# Lance le modèle d'un tour du relais dans un bac à sable (bubblewrap).
#
# usage : lancer.sh <numéro du tour> [mode]
#   modes (Claude) : prompt (défaut : ouvre Claude Code et envoie PROMPT.txt),
#                    login (connexion au compte, une seule fois pour tous les tours),
#                    auto-reprise "<message>" (sans interface : reprend la dernière session ; reprise_auto.sh),
#                    reprise (reprend la dernière session), vide (ouvre sans prompt)
#                    auto (sans interface : nouvelle session avec PROMPT.txt ; enchainer.sh)
#   modes (opencode) : prompt (défaut : ouvre opencode et envoie PROMPT.txt),
#                      reprise (reprend la dernière session), vide,
#                      auto / auto-reprise "<message>" (sans interface, opencode run ; enchainer.sh)
#   modes communs : test (vérifie les outils dans le bac à sable, sans lancer de modèle),
#                   cmd "<commande>" (exécute une commande dans le bac à sable)
#
# Le modèle ne voit que ~/sosieMD (= tour<N>/), avec outils/ et precedent/ en
# lecture seule, MAQAO dans le PATH, le système en lecture seule, l'environnement
# vidé, sans le reste du dossier personnel. Le bac à sable tourne dans un groupe
# de processus qui a le droit d'utiliser le CPU 6 (réservé aux mesures), mais ses
# processus en sont écartés par défaut : seuls mesurer.sh et oneview.sh y vont,
# avec taskset. Prérequis : la réservation du CPU 6 (raccourci du bureau).
set -u
R="$(cd "$(dirname "$(readlink -f "$0")")" && pwd)"
N="${1:?numéro du tour}"; MODE="${2:-prompt}"
W="$R/tour$N"; [ -d "$W/code" ] || { echo "tour $N non préparé (preparer_tour.sh)"; exit 1; }
MOD="$(cat "$R/tour$N.modele")"
MAQAO_DIR=~/ppn-optimisation-minimd/maqao.2026.1.0
U=$(id -u)

# la réservation du CPU 6 doit être en place (sinon les mesures seraient bruitées)
app=/sys/fs/cgroup/user.slice/user-$U.slice/user@$U.service/app.slice/cpuset.cpus.effective
if [ "$(cat "$app" 2>/dev/null)" != "0-5,7-23" ]; then
  echo "ATTENTION : le CPU 6 n'est pas réservé (app.slice : $(cat "$app" 2>/dev/null)). Lancez le raccourci « Réserver le CPU 6 »."
  [ "$MODE" = test ] || exit 1
fi

mkdir -p "$R/sessions/claude" "$R/sessions/opencode_tour$N" "$HOME/.cache/opencode"
B=(bwrap --ro-bind / / --dev /dev --proc /proc --tmpfs /tmp --tmpfs "$HOME" --tmpfs /run/user --tmpfs /run/media
   --tmpfs /var/lib/systemd/coredump
   --bind "$W" "$HOME/sosieMD" --ro-bind "$R/outils" "$HOME/sosieMD/outils"
   --ro-bind "$MAQAO_DIR" "$HOME/maqao"
   --chdir "$HOME/sosieMD" --unshare-pid --die-with-parent --clearenv
   --setenv HOME "$HOME" --setenv USER "$USER" --setenv TERM "${TERM:-xterm-256color}" --setenv COLORTERM "${COLORTERM:-truecolor}"
   --setenv LANG "${LANG:-fr_FR.UTF-8}" --setenv SHELL /bin/bash)
[ -d "$W/precedent" ] && B+=(--ro-bind "$W/precedent" "$HOME/sosieMD/precedent")
PATHS="$HOME/maqao/bin:/usr/bin:/bin"

if [ "$MODE" = cmd ]; then
  CMD=(bash -c "${3:?commande}")
elif [ "$MODE" = test ]; then
  CMD=(bash -c 'set -x; maqao --version | head -2; command -v perf gcc g++ clang++ llvm-mca valgrind objdump gdb python3 git;
       python3 -c "import numpy, pandas, matplotlib; print(\"python ok\")";
       taskset -c 6 grep Cpus_allowed_list /proc/self/status; grep Cpus_allowed_list /proc/self/status;
       perf stat -e task-clock true 2>&1 | grep -E "task-clock|Error" ; ls ~/sosieMD ~/sosieMD/outils; ls ~ ; ls ~/Bureau 2>&1 | head -1;
       touch ~/sosieMD/outils/x 2>&1 | head -1; git -C ~/sosieMD/code log --oneline -1; git -C ~/sosieMD/code var GIT_AUTHOR_IDENT')
elif [ "$MOD" = opus ]; then
  BIN=$(ls -d "$HOME"/.vscode/extensions/anthropic.claude-code-*/resources/native-binary/claude | sort -V | tail -1)
  [ -x "$BIN" ] || { echo "Claude Code introuvable"; exit 1; }
  B+=(--ro-bind "$BIN" "$HOME/bin/claude" --bind "$R/sessions/claude" "$HOME/.claude"
      --setenv CLAUDE_CONFIG_DIR "$HOME/.claude" --setenv DISABLE_AUTOUPDATER 1)
  PATHS="$HOME/bin:$PATHS"
  OPT=(--model claude-opus-5-5 --effort xhigh --permission-mode acceptEdits --strict-mcp-config --disable-slash-commands
       --tools "Bash,Read,Edit,Write,Glob,Grep,TodoWrite" --allowedTools "Bash" "Read" "Edit" "Write" "Glob" "Grep" "TodoWrite"
       --disallowedTools "Bash(curl:*)" "Bash(wget:*)" "Bash(git clone:*)" "Bash(git push:*)" "Bash(ssh:*)" "Bash(scp:*)" "Bash(pip:*)")
  case "$MODE" in
    login)   CMD=("$HOME/bin/claude" auth login) ;;
    prompt)  CMD=("$HOME/bin/claude" "$(cat "$W/PROMPT.txt")" "${OPT[@]}") ;;
    auto)    # sans interface : nouvelle session avec PROMPT.txt (enchainer.sh ; trace JSON sur la sortie)
             CMD=("$HOME/bin/claude" -p "$(cat "$W/PROMPT.txt")" --output-format stream-json --verbose "${OPT[@]}") ;;
    reprise) CMD=("$HOME/bin/claude" -c "${OPT[@]}") ;;
    vide)    CMD=("$HOME/bin/claude" "${OPT[@]}") ;;
    auto-reprise)  # sans interface : reprend la dernière session avec le message $3 (trace JSON sur la sortie)
             CMD=("$HOME/bin/claude" -c -p "${3:?message de reprise}" --output-format stream-json --verbose "${OPT[@]}") ;;
    *) echo "mode inconnu : $MODE"; exit 2 ;;
  esac
else
  KEY="$HOME/.config/opencode/oratio.key"; [ -f "$KEY" ] || { echo "clé Oratio absente : $KEY"; exit 1; }
  B+=(--ro-bind "$HOME/.opencode" "$HOME/.opencode" --ro-bind "$KEY" "$KEY"
      --ro-bind "$R/config/opencode_$MOD.json" "$HOME/.config/opencode/opencode.json"
      --bind "$HOME/.cache/opencode" "$HOME/.cache/opencode"
      --bind "$R/sessions/opencode_tour$N" "$HOME/.local/share/opencode"
      --setenv OPENCODE_EXPERIMENTAL_OUTPUT_TOKEN_MAX "$([ "$MOD" = qwen ] && echo 52429 || echo 104858)")
  PATHS="$HOME/.opencode/bin:$PATHS"
  case "$MODE" in
    prompt)  CMD=("$HOME/.opencode/bin/opencode" --prompt "$(cat "$W/PROMPT.txt")") ;;
    reprise) CMD=("$HOME/.opencode/bin/opencode" --continue) ;;
    auto)    CMD=("$HOME/.opencode/bin/opencode" run --format json "$(cat "$W/PROMPT.txt")") ;;
    auto-reprise) CMD=("$HOME/.opencode/bin/opencode" run --format json --continue "${3:?message de reprise}") ;;
    vide)    CMD=("$HOME/.opencode/bin/opencode") ;;
    *) echo "mode inconnu : $MODE"; exit 2 ;;
  esac
fi
B+=(--setenv PATH "$PATHS")

# groupe de processus autorisé sur tous les cœurs ; processus du bac à sable
# écartés du CPU 6 par défaut (taskset -c 6 explicite pour les mesures)
exec systemd-run --user --scope --quiet --slice=relais.slice -p AllowedCPUs=0-23 -- \
  taskset -c 0-5,7-23 "${B[@]}" "${CMD[@]}"

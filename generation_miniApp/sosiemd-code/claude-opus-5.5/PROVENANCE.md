# Provenance

Ce dossier a été écrit par un LLM qui disposait du code de miniMD et d'un exécutable compilé.
Cette fiche a été ajoutée après coup ; elle ne fait pas partie de ce que le LLM a produit.

| | |
|---|---|
| Modèle | Claude Opus 5.5 (`claude-opus-5-5`) |
| Niveau de réflexion | `xhigh` |
| Outil | Claude Code 2.1.339, extension VSCode, conversation neuve, mémoire désactivée ; lecture hors de son dossier refusée, commandes dans le bac à sable de Claude Code, web et sous-agents refusés |
| Date | 8 décembre 2026 |
| Durée | 27 min (22 h 08 à 22 h 35), en même temps que les deux autres modèles |
| Messages | le [prompt](../PROMPT.txt), transmis dans une balise « contenu collé » ; aucune relance |
| Tokens | 140 k en sortie (réflexion comprise), 9,6 M lus en cache |
| Entrées du LLM | `PROMPT.txt`, `in.param_analyse` et `miniMD/` (voir le [README commun](../README.md)) |

## Ce que le LLM a écrit

`src/`, `Makefile`, `valider.sh`, `README.md`, `PLAN.md` et `essais/` (fichiers d'entrée de ses propres contrôles, et un faux miniMD pour vérifier que `valider.sh` détecte un écart), sans modification humaine.

## Déroulement

- Il a lu les fichiers de miniMD utiles au cas Lennard-Jones, lancé miniMD, puis écrit son code en le comparant à miniMD sur d'autres paramètres que ceux du prompt (`essais/`).
- Il a relevé de lui-même des défauts de miniMD et les écarts qu'il a choisis pour suivre le prompt (section « Écarts volontaires » de son `README.md`) : division par zéro avec A = 0, colonne `Time` fausse sur la dernière ligne, `-ny` ou `-nz` ignorés sans `-nx`, `-n 0` ignoré.
- Il a mesuré lui-même que les longues simulations s'écartent de miniMD vers 1 000 pas, et que sosieMD compilé autrement s'écarte de lui-même au même moment.

## Vérification

Voir le [README commun](../README.md). Dix cas identiques à miniMD à tous les chiffres affichés. Interface conforme. Seul point discutable : avec `-nx 4 -nz 6`, il donne à ny la valeur de nx, alors que le texte du prompt (« si -nx est donné seul ») laisse ny à la valeur du fichier. Le texte est ambigu sur ce cas.
La vérification a été faite avec le même modèle que l'auteur.

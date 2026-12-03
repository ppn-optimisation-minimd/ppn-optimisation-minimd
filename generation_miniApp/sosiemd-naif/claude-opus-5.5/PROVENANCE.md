# Provenance

Ce dossier a été écrit par un LLM, à partir d'une spécification et sans le code de miniMD.
Cette fiche a été ajoutée après coup ; elle ne fait pas partie de ce que le LLM a produit.

| | |
|---|---|
| Modèle | Claude Opus 5.5 (`claude-opus-5-5`) |
| Niveau de réflexion | `xhigh` |
| Outil | Claude Code 2.1.334, extension VSCode, conversation neuve, mémoire désactivée ; commandes dans le bac à sable de Claude Code, web et sous-agents refusés |
| Date | 2 décembre 2026 |
| Durée | 9 min 16 s (16 h 21 à 16 h 31) |
| Messages | le [prompt](../PROMPT.txt), aucune relance |
| Tokens | 54 k en sortie (réflexion comprise), 904 k lus en cache |
| Entrées du LLM | `PROMPT.txt` et `in.param_analyse` |

## Ce que le LLM a écrit

`src/`, `Makefile`, `valider.sh`, `README.md` et `PLAN.md`, sans modification humaine.

## Déroulement

De lui-même, il a écrit un programme de comparaison en O(N²), non conservé, pour contrôler son code sur d'autres paramètres.

## Vérification

Dix cas identiques à miniMD, voir le [README commun](../README.md). Options inconnues et fichiers illisibles refusés comme demandé. Aucun écart à la spécification relevé.
La vérification a été faite avec le même modèle que l'auteur.

## Différences de conditions avec les deux autres

- Outil différent (Claude Code au lieu d'opencode) et isolement un peu moins strict.
- Le nom du dépôt, qui contient « minimd », apparaissait dans la liste des dossiers interdits ; leur contenu n'était pas lisible. Les commandes de la session portent toutes sur son propre dossier et des fichiers temporaires.
- Le texte du prompt, identique, a été transmis dans une balise « contenu collé ».
- Des extensions du compte (skills, connecteurs) étaient visibles dans son contexte.

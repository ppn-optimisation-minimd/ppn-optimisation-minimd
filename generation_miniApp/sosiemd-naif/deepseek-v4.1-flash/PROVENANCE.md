# Provenance

Ce dossier a été écrit par un LLM, à partir d'une spécification et sans le code de miniMD.
Cette fiche a été ajoutée après coup ; elle ne fait pas partie de ce que le LLM a produit.

| | |
|---|---|
| Modèle | DeepSeek V4.1 Flash, servi par ROMEO (`modelsondemand/permanent/deepseek-ai/DeepSeek-V4.1-Flash`) |
| Niveau de réflexion | `high` |
| Limites | contexte 524 288 tokens, sortie 104 858 tokens |
| Outil | opencode 1.19.6, isolé (bubblewrap) : accès à son dossier et au système en lecture ; web, sous-agents et dossiers extérieurs refusés. Plafond de sortie relevé (`OPENCODE_EXPERIMENTAL_OUTPUT_TOKEN_MAX=104858`) |
| Date | 2 décembre 2026 |
| Durée | 12 min 28 s (15 h 35 à 15 h 48) |
| Messages | le [prompt](../PROMPT.txt), aucune relance |
| Tokens | 36,5 k en entrée hors cache, 1,12 M lus en cache, 16 k en sortie, 37 k de réflexion |
| Entrées du LLM | `PROMPT.txt` et `in.param_analyse` |

## Ce que le LLM a écrit

`src/`, `Makefile`, `valider.sh`, `README.md` et `PLAN.md`, sans modification humaine.

## Déroulement

Le code compile et donne des T, U, P justes dès la première compilation.

## Vérification

Dix cas identiques à miniMD, voir le [README commun](../README.md). Options inconnues et fichiers illisibles refusés comme demandé.

Écarts à la spécification, laissés tels quels pour garder le résultat brut :

- la colonne `Time` affiche le temps simulé au lieu du temps écoulé depuis le début de la boucle ;
- `-ny` ou `-nz` seul change les trois dimensions, alors que seul `-nx` devait le faire (comportement annoncé dans son `README.md`).

À savoir : `-std=c++17 -Wall -Wextra` est dans `CXXFLAGS` ; `make CXXFLAGS=...` les retire donc.

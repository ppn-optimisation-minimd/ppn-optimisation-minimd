# Provenance

Ce dossier a été écrit par un LLM qui disposait du code de miniMD et d'un exécutable compilé.
Cette fiche a été ajoutée après coup ; elle ne fait pas partie de ce que le LLM a produit.

| | |
|---|---|
| Modèle | DeepSeek V4.1 Flash, servi par ROMEO (`modelsondemand/permanent/deepseek-ai/DeepSeek-V4.1-Flash`) |
| Niveau de réflexion | `high` |
| Limites | contexte 524 288 tokens, sortie 104 858 tokens |
| Outil | opencode 1.19.6, isolé (bubblewrap) : accès à son dossier et au système en lecture ; web, sous-agents et dossiers extérieurs refusés. Plafond de sortie relevé (`OPENCODE_EXPERIMENTAL_OUTPUT_TOKEN_MAX=104858`) |
| Date | 8 décembre 2026 |
| Durée | 17 min (22 h 04 à 22 h 21), en même temps que les deux autres modèles |
| Messages | le [prompt](../PROMPT.txt), aucune relance |
| Tokens | 90 k en entrée hors cache, 3,2 M lus en cache, 22 k en sortie, 53 k de réflexion |
| Entrées du LLM | `PROMPT.txt`, `in.param_analyse` et `miniMD/` (voir le [README commun](../README.md)) |

## Ce que le LLM a écrit

`main.cpp`, `md.hpp`, `md.cpp`, `Makefile`, `valider.sh`, `README.md` et `PLAN.md`, sans modification humaine.

## Déroulement

- Il a commencé par lancer miniMD sur les cas de validation et enregistrer ses sorties, puis a écrit le code en le comparant à ces sorties.
- Une commande a été refusée par les permissions (copie de fichiers dans `/tmp`, hors de son dossier) ; il l'a refaite autrement.

## Vérification

Voir le [README commun](../README.md). Dix cas identiques à miniMD à tous les chiffres affichés. Interface conforme. Aucun écart au prompt relevé.

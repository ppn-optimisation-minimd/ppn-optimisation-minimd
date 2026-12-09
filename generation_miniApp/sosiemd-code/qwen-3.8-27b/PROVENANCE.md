# Provenance

Ce dossier a été écrit par un LLM qui disposait du code de miniMD et d'un exécutable compilé.
Cette fiche a été ajoutée après coup ; elle ne fait pas partie de ce que le LLM a produit.

| | |
|---|---|
| Modèle | Qwen 3.8 27B, servi par ROMEO (`ilaas/qwen-3.8-27b`) |
| Niveau de réflexion | `xhigh` |
| Limites | contexte 262 144 tokens, sortie 52 429 tokens |
| Outil | opencode 1.19.6, isolé (bubblewrap) : accès à son dossier et au système en lecture ; web, sous-agents et dossiers extérieurs refusés. Plafond de sortie relevé (`OPENCODE_EXPERIMENTAL_OUTPUT_TOKEN_MAX=104858`) |
| Date | 8 décembre 2026 |
| Durée | 69 min (22 h 03 à 23 h 12), en même temps que les deux autres modèles |
| Messages | le [prompt](../PROMPT.txt), aucune relance humaine |
| Tokens | 11,4 M en entrée (cumulés), 57 k en sortie, 290 k de réflexion |
| Entrées du LLM | `PROMPT.txt`, `in.param_analyse` et `miniMD/` (voir le [README commun](../README.md)) |

## Ce que le LLM a écrit

`sosieMD.cpp`, `Makefile`, `valider.sh`, `README.md` et `PLAN.md`, sans modification humaine.

## Déroulement

- Son contexte s'est rempli deux fois (22 h 25 et 22 h 53). opencode l'a alors résumé automatiquement et a ajouté de lui-même un message de reprise (« The previous request exceeded the provider's size limit… », puis « Continue if you have next steps… ») ; aucun humain n'est intervenu.
- Une fois les valeurs justes, il a cherché à rapprocher ses temps de ceux de miniMD, en particulier la construction des listes de voisins.

## Vérification

Voir le [README commun](../README.md). Dix cas identiques à miniMD à tous les chiffres affichés. Interface conforme, sauf un écart : `-ny` ou `-nz` donné sans `-nx` est ignoré, et `-s 5 -ny 6` donne une boîte 5 × 5 × 5. C'est le comportement de miniMD, alors que le prompt demandait de suivre le texte là où miniMD en diffère. Le `README.md` annonce une boîte cubique dans ses limites, mais les boîtes non cubiques (`-nx 10 -ny 12 -nz 14`) donnent les mêmes valeurs que miniMD.

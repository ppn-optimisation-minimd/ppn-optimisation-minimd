# Provenance

Ce dossier a été écrit par un LLM, à partir du seul concept du programme, sans formules ni code de miniMD.
Cette fiche a été ajoutée après coup ; elle ne fait pas partie de ce que le LLM a produit.

| | |
|---|---|
| Modèle | DeepSeek V4.1 Flash, servi par ROMEO (`modelsondemand/permanent/deepseek-ai/DeepSeek-V4.1-Flash`) |
| Niveau de réflexion | `high` |
| Limites | contexte 524 288 tokens, sortie 104 858 tokens |
| Outil | opencode 1.19.6, isolé (bubblewrap) : accès à son dossier et au système en lecture ; web, sous-agents et dossiers extérieurs refusés. Plafond de sortie relevé (`OPENCODE_EXPERIMENTAL_OUTPUT_TOKEN_MAX=104858`) |
| Date | 5 décembre 2026 |
| Durée | 18 min (17 h 37 à 17 h 55), en même temps que les deux autres modèles |
| Messages | le [prompt](../PROMPT.txt), aucune relance |
| Tokens | 47,7 k en entrée hors cache, 3,5 M lus en cache, 27 k en sortie, 66 k de réflexion |
| Entrées du LLM | `PROMPT.txt` et `in.param_analyse` |

## Ce que le LLM a écrit

`main.cpp`, `simulation.hpp`, `simulation.cpp`, `force_check.cpp`, `Makefile`, `validate.sh`, `README.md` et `PLAN.md`, sans modification humaine.

## Déroulement

- Choix du modèle : Lennard-Jones sans décalage à la coupure, Verlet en vitesses, demi-listes de voisins avec cellules, vitesses gaussiennes à graine fixe, quantité de mouvement totale retirée.
- Il a d'abord compté 3N degrés de liberté, a vu P à −5.019669 au lieu de −5.019670 et en a déduit seul la convention 3(N−1).
- Contrôles écrits par le modèle : forces comparées à un calcul direct (`force_check.cpp`), valeurs du pas 0, conservation de l'énergie, reproductibilité, options de la ligne de commande.
- Il a nommé son script `validate.sh` au lieu de `valider.sh`.

## Vérification

Voir le [README commun](../README.md). T, U, P identiques à miniMD au pas 0 sur huit cas. Physique correcte : dérive de l'énergie et moyennes à l'équilibre comme miniMD.

Écart au prompt, laissé tel quel pour garder le résultat brut : `-ny` ou `-nz` donné seul change les trois dimensions, alors que seul `-nx` devait le faire (même écart que sa version naïve).

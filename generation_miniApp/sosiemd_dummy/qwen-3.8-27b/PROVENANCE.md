# Provenance

Ce dossier a été écrit par un LLM, à partir du seul concept du programme, sans formules ni code de miniMD.
Cette fiche a été ajoutée après coup ; elle ne fait pas partie de ce que le LLM a produit.

| | |
|---|---|
| Modèle | Qwen 3.8 27B, servi par ROMEO (`ilaas/qwen-3.8-27b`) |
| Niveau de réflexion | `xhigh` |
| Limites | contexte 262 144 tokens, sortie 52 429 tokens |
| Outil | opencode 1.19.6, isolé (bubblewrap) : accès à son dossier et au système en lecture ; web, sous-agents et dossiers extérieurs refusés. Plafond de sortie relevé (`OPENCODE_EXPERIMENTAL_OUTPUT_TOKEN_MAX=104858`) |
| Date | 5 décembre 2026 |
| Durée | 44 min (17 h 30 à 18 h 14), en même temps que les deux autres modèles |
| Messages | le [prompt](../PROMPT.txt), aucune relance |
| Tokens | 9,8 M en entrée (cumulés), 35 k en sortie, 142 k de réflexion |
| Entrées du LLM | `PROMPT.txt` et `in.param_analyse` |

## Ce que le LLM a écrit

`main.cpp`, `Simulation.h`, `Simulation.cpp`, `force_check.cpp`, `Makefile`, `validate.sh`, `README.md` et `PLAN.md`, sans modification humaine.

## Déroulement

- Un premier lancement, sans l'interface d'opencode, a été arrêté par l'opérateur au bout d'une minute, sans aucun fichier écrit ; la session retenue est un second lancement, même prompt.
- Choix du modèle : Lennard-Jones sans décalage à la coupure, Verlet en vitesses, listes de voisins avec cellules, vitesses gaussiennes à graine fixe (`std::mt19937`), mouvement du centre de masse retiré.
- Contrôles écrits par le modèle : forces comparées à un calcul direct (`force_check.cpp`), valeurs du pas 0, U identique à plusieurs tailles, conservation de l'énergie, fusion du cristal, reproductibilité, format de sortie, options de la ligne de commande.
- Il a nommé son script `validate.sh` au lieu de `valider.sh`.

## Vérification

Voir le [README commun](../README.md). U et P identiques à miniMD au pas 0 sur huit cas, T identique à `-s 100` mais pas pour les petits systèmes (facteur (N−1)/N, choix écrit dans son `README.md`). Physique correcte : dérive de l'énergie et moyennes à l'équilibre comme miniMD. Interface conforme.

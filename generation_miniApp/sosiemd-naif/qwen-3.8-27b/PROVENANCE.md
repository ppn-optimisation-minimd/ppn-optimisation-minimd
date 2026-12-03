# Provenance

Ce dossier a été écrit par un LLM, à partir d'une spécification et sans le code de miniMD.
Cette fiche a été ajoutée après coup ; elle ne fait pas partie de ce que le LLM a produit.

| | |
|---|---|
| Modèle | Qwen 3.8 27B, servi par ROMEO (`ilaas/qwen-3.8-27b`) |
| Niveau de réflexion | `xhigh` |
| Limites | contexte 262 144 tokens, sortie 52 429 tokens |
| Outil | opencode 1.19.6, isolé (bubblewrap) : accès à son dossier et au système en lecture ; web, sous-agents et dossiers extérieurs refusés |
| Date | 2 décembre 2026 |
| Durée | environ 67 min : 12 h 32 à 12 h 57, pause, 14 h 18 à 15 h 01 |
| Messages | le [prompt](../PROMPT.txt), puis 2 « continue » après la pause ; aucune aide |
| Tokens | 8,0 M en entrée (cumulés), 42 k en sortie, 116 k de réflexion |
| Entrées du LLM | `PROMPT.txt` et `in.param_analyse` |

## Ce que le LLM a écrit

`main.cpp`, `md.h`, `md.cpp`, `Makefile`, `valider.sh`, `README.md` et `PLAN.md`, sans modification humaine.

## Déroulement

- Un premier essai n'a produit aucun fichier : opencode plafonne la sortie à 32 000 tokens par défaut, et la réponse a été coupée pendant la réflexion. Ce plafond a été relevé (`OPENCODE_EXPERIMENTAL_OUTPUT_TOKEN_MAX=104858`) pour les deux modèles d'opencode, prompt inchangé.
- Erreurs trouvées et corrigées par le modèle : tableaux de force non alloués, image périodique fausse, voisins en double dans les petites boîtes.
- Il a remplacé des tableaux séparés par une structure par atome (voir `PLAN.md`).

## Vérification

Dix cas identiques à miniMD, voir le [README commun](../README.md). Options inconnues et fichiers illisibles refusés comme demandé. Aucun écart à la spécification relevé.

À savoir : le `README.md` annonce C++17, mais le `Makefile` ne passe pas `-std=c++17` et utilise donc la norme par défaut du compilateur.

# sosieMD naïf

Trois versions de sosieMD écrites par trois LLM, pour l'étape 2 du projet.
À la différence de [sosiemd/](../sosiemd/), où le LLM disposait du code de miniMD, ceux-ci n'ont reçu qu'une **spécification écrite** : entrées, sorties, physique et valeurs attendues. Le prompt est le même pour les trois : [PROMPT.txt](PROMPT.txt).

| Dossier | Modèle | Lignes de C++ |
|---|---|---|
| [qwen-3.8-27b/](qwen-3.8-27b/) | Qwen 3.8 27B (ROMEO) | 674 |
| [deepseek-v4.1-flash/](deepseek-v4.1-flash/) | DeepSeek V4.1 Flash (ROMEO) | 898 |
| [claude-opus-5.5/](claude-opus-5.5/) | Claude Opus 5.5 | 737 |

Chaque dossier contient ce que le LLM a écrit, sans modification humaine, plus une fiche `PROVENANCE.md` ajoutée après coup. `in.param_analyse` leur était fourni : c'est le fichier d'entrée du groupe, sans miniMD dans le titre.

## Compiler et lancer

Dans chacun des dossiers :

```bash
make
./sosieMD -s 100      # cas du groupe : 4 millions d'atomes, 20 pas
./valider.sh          # rejoue le tableau de validation du prompt
```

Périmètre : Lennard-Jones, un processus, un thread. Ni MPI ni OpenMP, donc pas de `mpirun` nécessaire. EAM et les autres options de miniMD ne sont pas couverts.

## Conditions de génération

| | Qwen 3.8 27B | DeepSeek V4.1 Flash | Claude Opus 5.5 |
|---|---|---|---|
| Outil | opencode 1.19.6 | opencode 1.19.6 | Claude Code 2.1.334 |
| Niveau de réflexion | `xhigh` | `high` | `xhigh` |
| Date | 2 décembre 2026 | 2 décembre 2026 | 2 décembre 2026 |
| Durée de travail | environ 67 min | 12 min 28 s | 9 min 16 s |
| Essais | 2 (le premier coupé par un réglage d'opencode) | 1 | 1 |
| Relances | 2 « continue » après une pause | aucune | aucune |

Les niveaux de réflexion n'ont pas d'équivalence exacte d'un fournisseur à l'autre, et Claude Opus 5.5 n'a pas utilisé le même outil. Avec un seul essai réussi par modèle, ces chiffres ne suffisent pas à classer les modèles en général.

Le prompt ne nomme pas miniMD et son code n'était pas lisible pendant la génération. Un modèle peut toutefois l'avoir vu à l'entraînement.
Le prompt a été rédigé par Claude Opus 5.5.

## Vérification

Refaite séparément après la génération, sur une copie recompilée (aucun avertissement avec `-Wall -Wextra`). T, U, P sont identiques à ceux de miniMD à tous les chiffres affichés, pour les trois versions, sur dix cas :

| Cas | Dans le prompt |
|---|---|
| `-s 10 -n 1` | oui |
| `-s 10 -n 100` | oui |
| `-s 20 -n 200` | oui |
| `-s 100` (cas du groupe) | oui |
| `-s 4 -n 20` | non |
| `-nx 10 -ny 12 -nz 14 -n 100` | non |
| `-s 10 -n 50`, affichage tous les 10 pas | non |
| `-s 20 -n 250` | non |
| `-s 12 -n 100`, epsilon 0.5, sigma 1.1, T0 0.8, rho 0.7 | non |
| `-s 5 -n 200` | non |

Cette vérification a été faite avec Claude Opus 5.5, qui est aussi l'auteur d'une des trois versions : elle est à rejouer pour être indépendante.

Les performances ne figurent pas ici : leur mesure et leur comparaison (étapes 3 et 4) se font sans LLM.

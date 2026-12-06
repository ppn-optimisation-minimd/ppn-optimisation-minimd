# sosieMD dummy

Trois versions de sosieMD écrites par trois LLM, pour l'étape 2 du projet, avec le moins de guidage des trois variantes :

| Variante | Ce que le LLM a reçu |
|---|---|
| [sosiemd/](../sosiemd/) | le code de miniMD |
| [sosiemd-naif/](../sosiemd-naif/) | une spécification complète : formules, générateur aléatoire, réseau de départ, schéma d'intégration, valeurs attendues |
| [sosiemd-dummy/](../sosie-dummy/) | le concept seul, en langage courant, avec les mêmes entrées et sorties |

La question : à partir du seul concept, un LLM sait-il choisir lui-même la physique, les algorithmes et ses propres contrôles, ou faut-il le guider ? Le prompt est le même pour les trois : [PROMPT.txt](PROMPT.txt).

| Dossier | Modèle | Lignes de C++ (programme, test) | Script de contrôle |
|---|---|---|---|
| [qwen-3.8-27b/](qwen-3.8-27b/) | Qwen 3.8 27B (ROMEO) | 627, 60 | `validate.sh` |
| [deepseek-v4.1-flash/](deepseek-v4.1-flash/) | DeepSeek V4.1 Flash (ROMEO) | 930, 125 | `validate.sh` |
| [claude-opus-5.5/](claude-opus-5.5/) | Claude Opus 5.5 | 901, 241 | `valider.sh` |

Chaque dossier contient ce que le LLM a écrit, sans modification humaine, plus une fiche `PROVENANCE.md` ajoutée après coup. Le prompt demandait `valider.sh` : Qwen et DeepSeek l'ont nommé `validate.sh`, laissé tel quel. `in.param_analyse` leur était fourni : c'est le fichier d'entrée du groupe, sans miniMD dans le titre et sans les commentaires qui évoquent d'autres unités (`metal`), le potentiel EAM et CoMD. Les valeurs sont les mêmes.

## Ce que dit le prompt, et ce qu'il ne dit pas

- **Donné** : le principe d'une mini-application de dynamique moléculaire (fluide de type argon, boîte périodique, interaction de Lennard-Jones coupée à une distance donnée, départ en cristal cubique à faces centrées, vitesses aléatoires reproductibles, pas de temps, listes de voisins avec une marge refaites tous les K pas) ; la ligne de commande, le fichier d'entrée, le format exact des sorties, les options de compilation ; une seule ligne de valeurs, celle du pas 0 du cas du groupe, à reproduire.
- **Non donné** : aucune formule (énergie, force, pression, température), ni générateur aléatoire, ni positions exactes des atomes, ni schéma d'intégration, ni tableau de validation, ni temps de référence. Le LLM choisit et justifie ses propres contrôles.
- Le prompt ne nomme ni miniMD, ni LAMMPS. Un modèle peut toutefois les reconnaître : le format d'entrée, les en-têtes de sortie et les paramètres viennent du banc d'essai Lennard-Jones de LAMMPS, qu'il a pu voir à l'entraînement.

## Compiler et lancer

Dans chacun des dossiers :

```bash
make
./sosieMD -s 100      # cas du groupe : 4 millions d'atomes, 20 pas
./valider.sh          # ou ./validate.sh : rejoue les contrôles choisis par le LLM
```

Périmètre : Lennard-Jones, un processus, un thread. Ni MPI ni OpenMP.

## Conditions de génération

| | Qwen 3.8 27B | DeepSeek V4.1 Flash | Claude Opus 5.5 |
|---|---|---|---|
| Outil | opencode 1.19.6 | opencode 1.19.6 | Claude Code 2.1.337 |
| Niveau de réflexion | `xhigh` | `high` | `xhigh` |
| Date | 5 décembre 2026 | 5 décembre 2026 | 5 décembre 2026 |
| Durée de travail | 44 min | 18 min | 33 min |
| Relances | aucune | aucune | aucune pendant le travail ; un message après la fin, sans effet sur le code |

Les trois ont tourné en même temps sur la même machine : les temps qu'ils citent dans leurs propres comptes rendus en sont faussés. Les niveaux de réflexion n'ont pas d'équivalence exacte d'un fournisseur à l'autre, et Claude Opus 5.5 n'a pas utilisé le même outil. Avec un seul essai par modèle, ces résultats ne suffisent pas à classer les modèles en général.

Le prompt ne nomme pas miniMD et son code n'était pas lisible pendant la génération. Claude Opus 5.5 l'a pourtant reconnu : son `README.md` parle de « convention de miniMD » alors que ce nom n'apparaît dans rien de ce qu'il a lu. Il en connaît le cadre, pas les valeurs : sa simulation s'écarte de miniMD dès le pas 1, comme les deux autres.
Le prompt a été rédigé par Claude Opus 5.5.

## Vérification

Refaite séparément après la génération, sur des copies recompilées (aucun avertissement avec `-Wall -Wextra`). Sans le générateur aléatoire de miniMD, les vitesses de départ diffèrent ; le système étant chaotique, T, U et P ne peuvent pas coïncider avec miniMD après le pas 0. On compare donc le pas 0 à l'identique, puis la physique et les moyennes.

| Critère | Qwen 3.8 27B | DeepSeek V4.1 Flash | Claude Opus 5.5 |
|---|---|---|---|
| Pas 0, 8 cas (`-s 3` à `-s 100`, boîte non cubique, `-nx` seul, autres epsilon, sigma, T0, densité) | U et P identiques ; T fausse d'un facteur (N−1)/N (1.434375 au lieu de 1.44 à `-s 4`) | identique | identique |
| Pas 1 et 100 (`-s 10`, `-s 20`) | différent de miniMD | différent | différent |
| Dérive de l'énergie totale sur 1 000 pas (`-s 20`, miniMD : −7.25e−3) | −6.94e−3 | −7.08e−3 | −7.02e−3 |
| Interface : options, erreurs, en-têtes, format des lignes, `PERF_SUMMARY`, colonne `Time` | conforme | `-ny` ou `-nz` seul change les trois dimensions | conforme |
| `-s 100` | tient en moins de 2 Go | moins de 1 Go | un peu plus de 1 Go |

Qwen met les vitesses à l'échelle avec 3(N−1) degrés de liberté mais affiche T avec 3N : la température affichée au départ vaut T0·(N−1)/N, ce qu'il écrit dans son `README.md`. L'écart est invisible à `-s 100`, seul cas où le prompt exigeait l'égalité, et grandit quand N diminue.

**Deux fichiers d'entrée, 2 000 pas.** Les trois versions dummy, les trois naïves, celle écrite avec le code de miniMD ([sosiemd/](../sosiemd/)) et miniMD, sur le fichier du groupe (`-s 20`) et sur un fichier aux paramètres tous changés (epsilon 1.2, sigma 0.9, T0 2.0, densité 0.7, dt 0.004, K 10, coupure 3.0, peau 0.4, boîte 18 × 16 × 14). Moyennes sur les pas 1 000 à 2 000 :

| Programme | Fichier 1 : ⟨T⟩ ⟨U⟩ ⟨P⟩ | Fichier 2 : ⟨T⟩ ⟨U⟩ ⟨P⟩ |
|---|---|---|
| miniMD | 0.69884 −5.66858 0.73811 | 1.98038 −3.85973 1.26562 |
| miniMD, 8 autres trajectoires (min à max) | 0.69834 à 0.69907, −5.66888 à −5.66772, 0.73883 à 0.74467 | 1.97771 à 1.97950, −3.85836 à −3.85568, 1.24533 à 1.26886 |
| dummy Qwen 3.8 27B | 0.69904 −5.66892 0.73771 | 1.97770 −3.85580 1.25236 |
| dummy DeepSeek V4.1 Flash | 0.69942 −5.66940 0.73427 | 1.98113 −3.86087 1.25907 |
| dummy Claude Opus 5.5 | 0.69922 −5.66901 0.73972 | 1.97840 −3.85668 1.25618 |

Les autres trajectoires de miniMD partent de T0 décalé d'un millionième : même système, autre trajectoire. Les moyennes des trois dummy tombent dans cette dispersion naturelle ou tout près : à moins de 0.1 % de ses bornes pour T et U, de 1 % pour P, qui fluctue davantage. Les naïfs et la version écrite avec le code restent identiques à miniMD à l'affichage jusque vers le pas 830 à 980, puis s'en écartent : l'ordre des additions diffère au dernier bit et le chaos l'amplifie. Leurs moyennes restent égales à celles de miniMD à moins de 0.1 % pour T et U, de 1 % pour P.

Cette vérification a été faite avec Claude Opus 5.5, qui est aussi l'auteur d'une des trois versions : elle est à rejouer pour être indépendante.

Les performances ne figurent pas ici : leur mesure et leur comparaison (étapes 3 et 4) se font sans LLM.

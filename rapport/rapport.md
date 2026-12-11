## Projet de programmation numérique: Optimisation avec MAQAO d'un code MiniMD

<u>Github:</u> https://github.com/ppn-optimisation-minimd/ppn-optimisation-minimd

### Membres du groupe

- DALY Joseph
- FANG Zexu
- PIRES-GUERREIRO Alexandre
- ROY Sacha

### Sommaire

- Introduction
- Performances de MiniMD et optimisations sans LLM
- SosieMD et différences avec MiniMD
- Optimisations de MiniMD avec LLM
- Optimisations de SosieMD avec LLM
- Conclusions

### Introduction

#### Présentation des objectifs

Les objectifs du projet sont d'apporter des optimisations à la mini app MiniMD en se servant du profiler MAQAO. Les optimisations doivent, d'une part, être apportées par un humain sans l'aide d'un LLM. Et d'autre part, être apportées par un LLM en lui fournissant les rapports de MAQAO.
Pour cela, nous avons à notre disposition des tokens pour utiliser des modèles hébergés à Reims.
MiniMD possède plusieurs versions:

- `ref`: Version référence servant de baseline.
- `mpi-spec`: Version rectifiée pour suivre strictement le standard MPI. A privilégier lorsque l'on fait du multi threading.
- `kokkos`: Version utilisant la library Kokkos, permettant notamment de lancer les calculs sur un GPU grâce à la library Kokkos.
- `target`: Version permettant de lancer les calculs sur un accélérateur matériel.

Durant le semestre 1, nous avions à nous occuper uniquement du mono threading, nous nous sommes donc exclusivement concentrés sur la version `ref`.

#### Environnement des mesures

Les résultats cités dans ce rapport sont obtenus sur un processeur `11th Gen Intel® Core™ i5-1135G7` pour des runs mono-thread.
Les flags de compilation sont les suivants:
`-Ofast -g -march=native -mprefer-vector-width=512 -funroll-loops -fno-inline-functions -fno-omit-frame-pointer -DMPICH_IGNORE_CXX_SEEK -fopenmp -DNOCHUNK`
Toutes les mesures de performance par MAQAO sont réalisées sur un même fichier d'entrée, calibré pour obtenir un run d'une petite minute (~15s d'initialisation et ~35s de simulation) afin que MAQAO puisse réaliser des mesures intéressantes. <br>

### Performances de MiniMD et optimisations sans LLM

#### Performance de la baseline

Points chauds:

- `Force::compute` dans le fichier `force_lj.cpp`. `Exclusive Coverage`: 43.40%. Cette fonction contient exclusivement des branchements afin d'appeler une version de compute en accord avec les attributs de l'objet sur lequel la méthode est appelée.
- `Neighbor::build` dans le fichier `neighbor.cpp`. `Exclusive Coverage`: 16.75%

#### Améliorations apportées

Supression d'un branchement dans `Force::compute` qui servait à verifier le nombre de threads sur lequel MiniMD était éxecuté. Comme nous ne faisons que du mono-thread pour le moment, nous l'avons retiré.

<u>Comparatif:</u>

| | MiniMD | Version optimisée |
| :--- | :---: | :---: |
| <b>Temps d'éxecution</b> | 47.53 | |

<u>Points chauds:</u>

| Exclusive coverage | MiniMD | Version optimisée |
| :--- | :---: | :---: |
| <b>`Force::compute`</b> | 43.40% | |
| <b>`Neighbor::build`</b> | 16.75% | |

### Optimisations de MiniMD avec LLM

Lors de nos premiers essais de prompt, le LLM n'avait pas réussi à lire les rapports de MAQAO car notre harnais ne prend pas en charge les archives sans pour autant déclencher une erreur. Le LLM a alors créer par lui-même des rapports MAQAO fictifs pour ensuite réaliser les optimisations sur les points chauds que MAQAO aurait pu lui remonter.

#### Prompt

TO DO

#### Résultats

<u>Comparatif:</u>

| | MiniMD | Version optimisée LLM |
| :--- | :---: | :---: |
| <b>Temps d'éxecution</b> | 47.53 | |

<u>Points chauds:</u>

| Exclusive coverage | MiniMD | Version optimisée LLM |
| :--- | :---: | :---: |
| <b>`Force::compute`</b> | 43.40% | |
| <b>`Neighbor::build`</b> | 16.75% | |

### SosieMD et différences avec MiniMD

#### Génération d'un programme équivalent

#### Méthodologie



#### Prompt

Nous avons généré un programme équivalant à MiniMD, nommé SosieMD, avec le modèle . Pour cela, nous avons donné accès aux fichiers de MiniMD au LLM et lui avons demandé de créer SosieMD de zéro sans recopier le code de MiniMD.
Bien que le premier semestre ne se concentre que sur une analyse du programme en mono-thread, SosieMD peut être lancé sur plusieurs threads.

Nous avons généré plusieurs version de SosieMD avec 3 prompts différents et avec 3 modèles différents.

Liste des modèles:

- Deepseek V4.1 Flash
- Qwen 3.8 27b
- Claude Opus 5.5

#### Versions obtenues

<u>Prompt "faible"</u>

Prompt avec le minimum d'indication possible.
Aucune des 3 versions ne donnent la même sortie que MiniMD.

| | MiniMD | Qwenn | Deepseek Flash | Claude Opus |
| :--- | :---: | :---: | :---: | :---: |
| <b>Temps de génération</b> |  | 44min | 18min | 33min |
| <b>Temps d'éxecution</b> | 47.53 s | 89.41 | 47.97 | 19.58 s |
| <b>Taille</b> | 234.1 Ko | 24.1 Ko | 33.8 Ko | 33.1 Ko |
| <b>Nombre de fichiers</b> | 27 fichiers | 4 fichiers | 4 fichiers | 11 fichiers |
| <b>Points chauds</b> | `Force::compute`<br>`Neighbor::build` | `Simulation::computeForces`<br>`Simulation::buildNeighborList` | `computeForces`<br>`buildNeighborList` | `compute_forces`<br>`NeighborList::build` |

<u>Prompt physique</u>

En plus des indications du prompt "faible", on indique au modèle les unités, les formules physique utilisées par MiniMD et comment calculer les slots voisins.
Les programmes ont la même sémantique que MiniMD.

| | MiniMD | Qwenn | Deepseek Flash | Claude Opus |
| :--- | :---: | :---: | :---: | :---: |
| <b>Temps de génération</b> |  | 1h 7min | 13min | 9min |
| <b>Temps d'éxecution</b> | 47.53 s | 52.93 s | 34.06 s | 16.82 s |
| <b>Taille</b> | 234.1 Ko | 24.21 Ko | 29.7 Ko | 27.3 Ko |
| <b>Nombre de fichiers</b> | 27 fichiers | 3 fichiers | 5 fichiers | 10 fichiers |
| <b>Points chauds</b> | `Force::compute`<br>`Neighbor::build` | `Simulation::compute_forces`<br>`Simulation::build_neighbor_list` | `Simulation::computeForces`<br>`Simulation::buildNeighborList` | `computeForces`<br>`computeForcesAndSums` |

<u>Prompt guidé</u>

Le modèle a accès à tout le code source de MiniMD.

| | MiniMD | Qwenn | Deepseek Flash | Claude Opus |
| :--- | :---: | :---: | :---: | :---: |
| <b>Temps de génération</b> |  | 1h 9min | 17min | 27 min |
| <b>Temps d'éxecution</b> | 47.53 s | 33.92 s | 26.89 s | 21.30 s |
| <b>Taille</b> | 234.1 Ko | 25 Ko | 27.9 Ko | 25.1 Ko |
| <b>Nombre de fichiers</b> | 27 fichiers | 1 fichier | 3 fichiers | 9 fichiers |
| <b>Points chauds</b> | `Force::compute`<br>`Neighbor::build` | `Sim::compute_force`<br>`Sim::build_neigh` | `Simulation::compute_forces`<br>`Simulation::build_neighbors` | `LennardJones::compute`<br>`Neighbor::build` |

#### Analyse des résultats

Les versions générées avec le prompt "faible" donnent des résultats trop éloignés de MiniMD, nous avons donc choisis de les exclure d'éventuels comparaisons avec MiniMD en terme de performance et de structure.

### Optimisations de SosieMD avec LLM

#### Méthodologie

Nous avons décidé d'optimiser la version  générée par le modèle Claude Opus avec le prompt intermédiaire car c'est la version la plus performante que nous avons réussi à générer.

#### Prompt

Le LLM a le droit d'enlever des parties du code permettant l'utilisation de plusieurs threads.

#### Résultats

<u>Comparatif:</u>

| | SosieMD | Version optimisée LLM |
| :--- | :---: | :---: |
| <b>Temps d'éxecution</b> | | |

<u>Points chauds:</u>

| Exclusive coverage | SosieMD | Version optimisée LLM |
| :--- | :---: | :---: |
| <b>`empty`</b> | | |
| <b>`empty`</b> | | |

### Conclusions

TO DO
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
- Optimisations de MiniMD avec LLM
- Génération d'un programme équivalent: SosieMD
- Optimisations de SosieMD avec LLM
- Conclusions

### Introduction

#### Présentation des objectifs

Les objectifs du projet sont d'apporter des optimisations à la mini app MiniMD en se servant du profiler MAQAO. Les optimisations doivent, d'une part, être apportées par un humain sans l'aide d'un LLM. Et d'autre part, être apportées par un LLM en lui fournissant les rapports de MAQAO.
MiniMD possède plusieurs versions:

- `ref`: Version référence servant de baseline.
- `mpi-spec`: Version rectifiée pour suivre strictement le standard MPI. A privilégier lorsque l'on fait du multi threading.
- `kokkos`: Version utilisant la library Kokkos, permettant notamment de lancer les calculs sur un GPU grâce à la library Kokkos.
- `target`: Version permettant de lancer les calculs sur un accélérateur matériel.

Durant le semestre 1, nous devions nous focaliser uniquement sur du mono threading, nous avons donc travaillé sur la version `ref` de MiniMD.

#### Environnement des mesures

Les résultats cités dans ce rapport sont obtenus sur un processeur *11th Gen Intel® Core™ i5-1135G7* pour des runs mono-thread. <br>
Les flags de compilation sont les suivants: <br>
*-Ofast -g -march=native -mprefer-vector-width=512 -funroll-loops -fno-inline-functions -fno-omit-frame-pointer -DMPICH_IGNORE_CXX_SEEK -fopenmp -DNOCHUNK* <br>
Toutes les mesures de performance par MAQAO sont réalisées sur un même fichier d'entrée, calibré pour obtenir un run d'une petite minute (~15s d'initialisation et ~35s de simulation) afin que MAQAO puisse réaliser des mesures intéressantes. <br>

#### Génération du code

Nous avons à notre disposition des tokens pour utiliser des modèles hébergés à Reims via une API. Nous communiquons avec cette API grâce au logiciel *Open Code*. Nous avons également utilisé un abonnement personnel au LLM *Claude Opus*.

### Performances de MiniMD et optimisations sans LLM

#### Performance de la baseline

Rapport général de MAQAO:

<div style="text-align: center;">
<img src="figures/global_metrics_baseline.png" alt="Global metrics" style="width: 70%;">
<p><b>Figure 1:</b> Métriques globales mesurées par MAQAO sur la baseline</p>
</div>

Ce score peut suggérer un striding $n$ ou non-déterminé dans une ou plusieurs boucles chaudes, c'est ce que l'on observe dans le calcul des forces: les coordonnées des atomes sont récupérées à partir des indices de la liste des voisins. Ainsi, nous avons des accès en mémoire pas toujours contigus. Nous pourrions alors envisager une réécriture de certaines structures de données de AoS vers SoA, si possible.

Speedups potentiels:

<div style="text-align: center;">
<img src="figures/potential_speedup_baseline.png" alt="Potential speedup" style="width: 70%;">
<p><b>Figure 2:</b> Speedups potentiels calculés par MAQAO sur la baseline</p>
</div>

<div style="text-align: center;">
<img src="figures/potential_speedup_graph_baseline.png" alt="Potential speedup graph" style="width: 80%;">
<p><b>Figure 3:</b> Graphique des speedups potentiels calculés par MAQAO sur la baseline</p>
</div>

Les scores de speedups potentiels pour la vectorisation complète et pour la vectorisation des opérations à virgule flottante suggère que le compilateur aurait généré des instructions scalaires sur certains kernels, plutôt que des instructions vectorisées. <br>
Plusieurs cas de figure s'offrent donc à nous: <br>

- Les kernels sont intrinséquement séquentiels: On ne peut rien faire !
- Les kernels sont écrits avec des branchements imprévisibles: On peut essayer de les réécrire, notamment en remplaçant les blocs `if` ou les instructions `continue` par des masques de bits.
- Les heurisitques du compilateur ont décidé que la vectorisation ne serait pas bénéfique pour la performance: On peut alors forcer la vectorisation avec une directive *OpenMP*.


Points chauds rapportés par MAQAO:

- `Force::compute` dans le fichier `force_lj.cpp`. `Exclusive Coverage`: 43.40%. Cette fonction contient exclusivement des branchements afin d'appeler une version de compute en accord avec les attributs de l'objet sur lequel la méthode est appelée.
- `Neighbor::build` dans le fichier `neighbor.cpp`. `Exclusive Coverage`: 16.75%. Cette fonction construit la liste des atomes voisins d'un atome donné.

#### Améliorations apportées

Voyant les points chauds rapportés par MAQAO, nous avons choisis de focaliser nos optimisations sur les fichiers `neighbor.cpp` et `force_lj.cpp`. Les résultats suivants ont été mesurés indépendement des potentielles optimisations apportées par un autre fichier.

##### 1 - neighbor.cpp

<u>**Optimisation 1:**</u> Boucle l221-242

1. Extraction du calcul invariant `type_i * ntypes` en dehors de la boucle (déjà optimisé par GCC).
2. Réorganisation des multiplications pour réduire les dépendances dans le calcul de `sr6` et `force`.
3. Directive `__restrict` sur les pointeurs `x` et `f`.

| | Baseline | Optimisation 1 |
| :--- | :---: | :---: |
| <b>Temps d'éxecution</b> | 47.53 | |
| <b>Exclusive coverage</b> | 43.40% |  |

Nous n'obtenons aucun gain clair, les modifications ne sont pas retenues.

<u>**Optimisation 2:**</u> l218-241

1. Précalcul des constantes `c12`, `c6`, `e12` et `e6`.
2. Simplification du calcul de la force et de l'énergie.

| | Baseline | Optimisation 2 |
| :--- | :---: | :---: |
| <b>Temps d'éxecution</b> | 47.53 | |
| <b>Exclusive coverage</b> | 43.40% |  |

Passage de 7 à 5 instructions pour le calcul de la force après la division.
Apparition de l'instruction `FNMSUB`.
Boucle toujours non vectorisée selon GCC.


##### 2 - force_lj.cpp

<u>**Optimisation 1:**</u> l214-230

Le calcul `type_i`*`ntypes` dans `force_lj.cpp` ne dépend pas de k. L'objectif est de sortir ce calcul de la boucle interne pour éviter une multiplication à chaque itération.

| | Baseline | Optimisation 1 |
| :--- | :---: | :---: |
| <b>Temps d'éxecution</b> | 47.53 |  |
| <b>Exclusive coverage</b> | 16.75% |  |

GCC semble déjà sortir le calcul `type_i`*`ntypes` de la boucle interne avec -O3. <br>
Aucun gain de performance clair n'est observé, cette modification n'est donc pas retenue.

<u>**Optimisation 2:**</u> l230-238

Dans `force_lj.cpp`, plusieurs multiplications se suivent pour calculer `sr6` et force. L'objectif est de réduire les dépendances entre les multiplications pour permettre au processeur d'exécuter certaines opérations en parallèle.

| | Baseline | Optimisation 2 |
| :--- | :---: | :---: |
| <b>Temps d'éxecution</b> | 47.53 |  |
| <b>Exclusive coverage</b> | 16.75% |  |

La modification de l'ordre des multiplications est bien visible dans l'assembleur. Cependant, aucun gain de performance clair n'est observé.

<u>**Optimisations 3:**</u> l206-217

Les paramètres `cutforcesq`, `sigma6` et `epsilon` sont vérifiés avant les boucles. <br>
Si les paramètres sont identiques pour tous les types d'atomes, leurs valeurs sont chargées avant les boucles. Le calcul de type_ij et les accès aux tableaux deviennent inutiles dans la boucle interne. <br>
Si les paramètres sont différents, le calcul original est conservé.

| | Baseline | Optimisation 3 |
| :--- | :---: | :---: |
| <b>Temps d'éxecution</b> | 47.53 |  |
| <b>Exclusive coverage</b> | 16.75% |  |

Cette optimisation est une candidate à retenir.

<u>**Optimisation 4:**</u> l221-240

1. Remplacement du `if` de coupure par un masque de bits
2. Utilisation de `rsq_safe` pour le calcul de `sr2`

Le but est de réduire les branchements et faciliter la vectorisation.

| | Optimisation 3 | Optimisation 4 |
| :--- | :---: | :---: |
| <b>Temps d'éxecution</b> |  |  |
| <b>Exclusive coverage</b> |  |  |

Le temps passé dans la fonction augmente et la vectorisation ne s'améliore pas.
L'optimisation n'est pas retenue.

<u>**Optimisation 5:**</u> l199-

1. Précalcul des constantes `c12`, `c6`, `e12` et `e6` en dehors des boucles
2. Réorganisation du calcul de `sr6` et de la force
3. Réduction du nombre de multiplications

| | Baseline | Optimisation 5 |
| :--- | :---: | :---: |
| <b>Temps d'éxecution</b> | 47.53 |  |
| <b>Exclusive coverage</b> | 16.75% |  |

Réduction du temps d'exécution, l'optimisation est conservée.

<u>**Optimisation 6:**</u> l212-346

1. Création de deux groupes d'accumulateurs indépendants
2. Déroulage de la boucle d'un facteur 2

| | Optimisation 5 | Optimisation 6 |
| :--- | :---: | :---: |
| <b>Temps d'éxecution</b> |  |  |
| <b>Exclusive coverage</b> |  |  |

Registres d'accumulation indépendants.
Boucle toujours non vectorisée.
Optimisation conservée.

<u>**Optimisation 7:**</u>

1. Remplacement de int par `std::ptrdiff_t` pour `jp0`, `jp1` et `jp`
2. Réduction des instructions entières signalées par CQA

| | Optimisation 6 | Optimisation 7 |
| :--- | :---: | :---: |
| <b>Temps d'éxecution</b> |  |  |
| <b>Exclusive coverage</b> |  |  |

Calcul des adresses simplifié. Légère amélioration des métriques statiques. Aucun gain dynamique clair selon LPROF.
Optimisation conservée.

##### 3 - Optimisations globales

<u>**Padding des données**</u>

1. Activation de `PAD4` dans `Makefile.openmpi`
2. Passage de 3 à 4 éléments par atome

| | Version optimisée | Optimisation pad4 |
| :--- | :---: | :---: |
| <b>Temps d'éxecution</b> |  | |

Remplacement de `ADD` par `UBFM` dans le calcul des indices.
Pas d'amélioration de la vectorisation.
Augmentation de 33,33% de l'espace par atome dans les tableaux concernés.


#### Résultats



### Optimisations de MiniMD avec LLM

Lors de nos premiers essais de prompt, le LLM n'avait pas réussi à lire les rapports de MAQAO car notre harnais ne prend pas en charge les archives sans pour autant déclencher une erreur. Le LLM a alors crée par lui-même des rapports MAQAO fictifs pour ensuite réaliser les optimisations sur les points chauds que MAQAO aurait pu lui remonter.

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

### Génération d'un programme équivalent: SosieMD

Nous allons désormais nous intéresser à la génération de programmes équivalents à MiniMD afin d'analyser l'aptitude d'un LLM à produire un code efficace. <br>
Dans la suite, nous appelerons ce programme SosieMD.

#### Méthodologie

Nous avons généré plusieurs version de SosieMD avec 3 prompts différents et avec 3 modèles différents.

Liste des modèles:

- Deepseek V4.1 Flash
- Qwen 3.8 27b
- Claude Opus 5.5

#### Prompt

##### 1 - Prompt minimal

On décrit au modèle les choses suivantes:

- Les objectifs de MiniMD: mini app de dynamique moléculaire.
- Les contraintes de SosieMD: langage, dépendances, contraintes de mémoire, contraintes de temps d'éxecution, calcul mono thread sur CPU.
- Le format de la ligne de commande de lancement du programme: nous demandons que ce soit la même que MiniMD.
- Le format de fichier d'entrée: nous demandons que ce soit le même que MiniMD.
- L'affichage de la sortie: nous demandons que ce soit la même que MiniMD.
- Des valeurs de contrôle au pas 0 pour grille de simulation de taille 100x100.

Nous demandons également que le modèle nous génère un `Makefile`; un `README.md`, dans lequel il explique comment compiler, comment exécuter, ses choix, les entrées et les sorties; et un fichier `PLAN.md` dans lequel il décrit ce qu'il a fait étape par étape ainsi que l'architecture de SosieMD.

```
Écris sosieMD, un programme C++ de simulation de dynamique moléculaire. Tu pars de zéro : on ne te donne ni code ni formules. Ce texte décrit ce que fait le programme, ses entrées et ses sorties ; les formules, les algorithmes et les structures de données sont à toi. Personne ne répondra à tes questions : quand un choix se présente, fais le plus raisonnable, note-le dans le README et continue.

## Ce que fait le programme

C'est une mini-application de dynamique moléculaire : le cœur d'un vrai code de simulation, sans ses autres fonctionnalités. Elle sert de banc d'essai pour mesurer et optimiser la vitesse d'un calcul représentatif, pas à faire de la science.

Elle simule un fluide simple comme l'argon : des atomes identiques dans une boîte périodique selon les trois directions (un atome qui sort d'un côté revient de l'autre). Deux atomes s'attirent quand ils sont un peu éloignés et se repoussent fortement quand ils sont trop proches, selon le modèle de Lennard-Jones ; au-delà du rayon de coupure, on néglige leur interaction.

Au départ, les atomes forment un cristal cubique à faces centrées, avec des vitesses aléatoires qui correspondent à la température demandée et sont les mêmes d'une exécution à l'autre. Le temps avance ensuite par petits pas : à chaque pas, on calcule les forces entre atomes proches, puis on met à jour vitesses et positions. Le cristal fond et le système évolue vers un liquide en équilibre.

Le calcul des forces représente l'essentiel du travail. Pour ne pas chercher les atomes proches à chaque pas, on construit pour chaque atome la liste de ses voisins avec une marge (la peau), et on ne la refait que tous les K pas.

Régulièrement, le programme affiche la température, l'énergie potentielle moyenne par atome et la pression ; à la fin, le temps passé dans chaque partie du calcul.

## Cadre

Projet universitaire de calcul haute performance. Ton programme sera comparé à un autre programme qui fait la même simulation : exactitude physique, taille et lisibilité du code, mémoire, performance. Il sera ensuite profilé.

- Un seul thread, un seul processus : pas d'OpenMP, pas de MPI, pas de threads, pas de GPU, aucune parallélisation.
- C++17, bibliothèque standard uniquement, double précision.
- Priorité à l'exactitude et à un code clair. Pas d'intrinsèques ni d'optimisation fine : ce sera une étape ultérieure.
- Le plus gros cas, -s 100, compte 4 000 000 d'atomes : il doit tenir dans 8 Go et se terminer en moins de 10 minutes. Quand tu le lances, laisse-lui ces 10 minutes.
- N'utilise pas Internet et ne sors pas du répertoire courant. Aucun commit.

## Ligne de commande

    ./sosieMD [-i fichier] [-n pas] [-s taille] [-nx N] [-ny N] [-nz N] [-h]

- -i : fichier d'entrée (défaut : in.param_analyse).
- -n : nombre de pas, remplace celui du fichier.
- -s : remplace nx, ny et nz par la même valeur.
- -nx, -ny, -nz : remplacent chaque dimension séparément et l'emportent sur -s. Sans -s, si -nx est donné seul, ny et nz prennent sa valeur.
- -h : aide.
- Une option inconnue ou un fichier illisible arrête le programme avec un message d'erreur clair et un code de retour non nul.

## Fichier d'entrée

in.param_analyse, dans le répertoire courant, en est un exemple. Les deux premières lignes sont ignorées. Les suivantes, dans cet ordre, peuvent se terminer par un commentaire libre après les valeurs :

1. unités : seul « lj » est à gérer, sinon erreur
2. fichier de données : seul « none » est à gérer, sinon erreur
3. type de force : seul « lj » est à gérer, sinon erreur
4. epsilon sigma, paramètres du potentiel
5. nx ny nz, nombre de mailles dans chaque direction
6. nombre de pas
7. pas de temps dt
8. température initiale
9. densité
10. K, nombre de pas entre deux reconstructions des listes de voisins
11. rayon de coupure, puis épaisseur de peau
12. A, nombre de pas entre deux affichages (0 : seulement le pas 0 et le dernier)

## Sortie standard

Les lignes qui commencent par # sont libres, sauf les en-têtes ci-dessous, à reproduire exactement.

    # Timestep T U P Time

puis une ligne par affichage, au format C "%i %e %e %e %6.3lf\n" : numéro du pas, température, énergie potentielle par atome, pression, temps écoulé en secondes depuis le début de la boucle de simulation (0 au pas 0). Il y a une ligne pour le pas 0, une pour chaque pas multiple de A, et une pour le dernier pas s'il n'en est pas un.

À la fin, le bilan :

    # Performance Summary:
    # MPI_proc OMP_threads nsteps natoms t_total t_force t_neigh t_comm t_other performance perf/thread grep_string t_extra

suivi d'une ligne de valeurs séparées par des espaces, une par colonne, dans le même ordre :

- MPI_proc et OMP_threads : 1 et 1 ;
- nsteps et natoms : nombre de pas et nombre d'atomes ;
- t_total : durée en secondes de la boucle de simulation seule, sans l'initialisation ;
- t_force : calcul des forces ; t_neigh : construction des listes de voisins ; t_comm : 0 ;
- t_other : le reste, de sorte que t_force + t_neigh + t_comm + t_other = t_total ;
- performance et perf/thread : tous deux égaux à natoms × nsteps / t_total ;
- grep_string : le mot PERF_SUMMARY ; t_extra : 0.

## Compilation

Un Makefile dont la cible par défaut produit l'exécutable sosieMD avec g++ et ces options, remplaçables depuis la ligne de commande par CXXFLAGS=... :
-Ofast -g -march=native -funroll-loops -fno-inline-functions -fno-omit-frame-pointer
Aucun avertissement avec -Wall -Wextra. Prévois une cible clean.

## Valeurs de contrôle

Avec in.param_analyse et l'option -s 100, l'autre programme affiche au pas 0 :

    0 1.440000e+00 -6.773368e+00 -5.019670e+00  0.000

Au pas 0, tes valeurs de T, U et P doivent être identiques à celles-ci. Ce sont les seules valeurs fournies. Après le pas 0, tes valeurs n'ont pas à coïncider avec celles de l'autre programme, mais ta simulation doit être physiquement correcte : à toi de le vérifier par les moyens que tu juges bons, et de dire lesquels.

## Méthode

1. Écris PLAN.md : fichiers à créer, étapes dans l'ordre. Mets-le à jour après chaque étape et relis-le si le début de la conversation a été résumé.
2. Avance par petites étapes, en compilant à chaque fois.
3. N'ajuste jamais une constante pour tomber sur une valeur attendue.
4. N'annonce pas qu'un test passe sans l'avoir exécuté : montre sa sortie.

## À rendre, dans le répertoire courant

- le code source et le Makefile ;
- valider.sh, qui rejoue tes propres contrôles et sort avec un code non nul en cas d'échec ;
- README.md : compiler, lancer, organisation du code, modèle physique et formules retenus, choix de conception, limites ;
- PLAN.md.

Termine par un compte rendu : fichiers et nombre de lignes ; modèle physique et choix de conception ; contrôles faits et leurs résultats ; pour -s 100, valeurs du pas 0 comparées aux valeurs de contrôle, t_total, t_force, t_neigh et mémoire maximale ; difficultés rencontrées ; ce qui ne marche pas ou n'a pas été vérifié.
```

##### 2 - Prompt naif

Le choix du nom vient du fait que c'est la première forme de prompt qui nous est venue à l'idée. <br>
Il est très similaire au prompt minimal, les différences étant que cette fois-ci, on donne au modèle les formules utilisées par MiniMD pour calculer les différentes grandeurs physiques:

```
## Physique

Unités réduites, masse 1 pour tous les atomes, boîte périodique dans les trois directions.

Positions initiales. Réseau cubique à faces centrées de paramètre a = (4/rho)^(1/3). La boîte mesure nx·a, ny·a, nz·a. Pour les entiers 0 <= i < 2nx, 0 <= j < 2ny, 0 <= k < 2nz tels que i+j+k est pair, il y a un atome en (i·a/2, j·a/2, k·a/2). Il y a donc N = 4·nx·ny·nz atomes.

Vitesses initiales. Chaque atome a son propre générateur, d'état entier initial s = k·(2ny)·(2nx) + j·(2nx) + i + 1. Un tirage fait s <- (16807·s) mod 2147483647 et renvoie s/2147483647. Les trois composantes s'obtiennent dans l'ordre vx, vy, vz : pour chacune, on fait 5 tirages qu'on jette, puis un sixième qui donne la valeur. Ensuite, sur l'ensemble du système : on soustrait la vitesse moyenne, composante par composante, puis on multiplie toutes les vitesses par un même facteur pour que T = T0.

Force. Pour une paire à la distance r < rc, avec q = sigma^6/r^6 :
- énergie de la paire : 4·epsilon·q·(q-1), sans décalage au rayon de coupure ;
- force sur l'atome i : F·(xi - xj), avec F = 48·epsilon·q·(q-0,5)/r^2 ;
- contribution au viriel : F·r^2.

Liste de voisins. Elle contient toutes les paires (images périodiques comprises) à une distance <= rc+rs au moment de sa construction. Elle est construite avant le premier calcul de force, puis à chaque pas dont le numéro est multiple de K, et jamais entre les deux, même si un atome s'est beaucoup déplacé. Entre deux constructions, l'image périodique choisie pour chaque paire ne change pas. Les positions ne sont ramenées dans la boîte qu'au moment d'une construction.

Intégration (Verlet en vitesses). Les forces sont calculées une première fois avant le pas 1. Au pas n, pour n = 1, 2, ... :
1. v <- v + (dt/2)·f, puis x <- x + dt·v ;
2. si n est multiple de K, ramener les positions dans la boîte et reconstruire la liste ;
3. recalculer les forces ;
4. v <- v + (dt/2)·f.

Grandeurs affichées, les sommes sur les paires comptant chaque paire une fois :
- T = somme(v^2) / (3N - 3)
- U = (énergie potentielle totale) / N
- P = (somme(v^2) + viriel) / (3·volume)
```

Et nous donnons d'avantage de valeurs de contrôle au modèle:

```
## Validation

Avec in.param_analyse :

| Options | Pas | T | U | P |
|---|---|---|---|---|
| -s 10 -n 1 | 0 | 1.440000e+00 | -6.773368e+00 | -5.019973e+00 |
| -s 10 -n 1 | 1 | 1.438102e+00 | -6.770515e+00 | -5.001541e+00 |
| -s 10 -n 100 | 100 | 7.208599e-01 | -5.701261e+00 | 5.236926e-01 |
| -s 20 -n 200 | 100 | 7.522746e-01 | -5.750134e+00 | 2.187181e-01 |
| -s 20 -n 200 | 200 | 7.571498e-01 | -5.758905e+00 | 1.900173e-01 |
| -s 100 | 0 | 1.440000e+00 | -6.773368e+00 | -5.019670e+00 |
| -s 100 | 20 | 6.431060e-01 | -5.584275e+00 | 8.210238e-01 |

Attendu : valeurs identiques au pas 0 ; ensuite, écart relatif inférieur à 1e-5. Le programme sera aussi essayé sur d'autres paramètres que ceux-ci : n'écris rien qui ne vaille que pour ces cas.

Le cas -s 100 prend une quinzaine de secondes de simulation avec un programme correct, plus l'initialisation. Donne au moins 10 minutes à cette commande.
```

##### 3 - Prompt avec accès au code

Pour ce prompt, nous partons du prompt minimal et indiquons au modèle où se trouvent les fichiers de MiniMD en local. Il peut les consulter à volonté mais ne dois pas reproduire une copie conforme à l'original.

```
Écris sosieMD, un programme C++ qui fait la même simulation de dynamique moléculaire que miniMD, une mini-application du projet Mantevo. Le code source de miniMD, variante ref, est dans miniMD/, et miniMD/miniMD_openmpi en est un exécutable compilé : lis l'un et lance l'autre autant que tu veux. Personne ne répondra à tes questions : quand un choix se présente, fais le plus raisonnable, note-le dans le README et continue.

## Ce qu'on attend

sosieMD reproduit le cas Lennard-Jones de miniMD sur un seul thread et un seul processus : même état initial, même physique, même intégration, mêmes grandeurs affichées. Ses valeurs de T, U et P doivent être celles de miniMD_openmpi.

Ce n'est pas une copie : écris ton propre code, plus court et plus lisible que miniMD, sans recopier ses fichiers. Tout ce qui ne sert pas à ce cas est hors périmètre : potentiel EAM, unités metal, lecture d'un fichier de données, MPI, OpenMP, sortie YAML, options de miniMD absentes de la ligne de commande ci-dessous. Là où ce texte et miniMD diffèrent, suis ce texte.
```

#### Versions obtenues

##### 1 - Prompt minimal

Les 3 versions donnent des sorties assez éloignées de MiniMD pour un même fichier d'entrée.

| | MiniMD | Qwenn | Deepseek Flash | Claude Opus |
| :--- | :---: | :---: | :---: | :---: |
| <b>Temps de génération</b> | - | 44min | 18min | 33min |
| <b>Temps d'éxecution</b> | 47.53 s | 89.41 | 47.97 | 19.58 s |
| <b>Taille</b> | 234.1 Ko | 24.1 Ko | 33.8 Ko | 33.1 Ko |
| <b>Nombre de fichiers</b> | 27 fichiers | 4 fichiers | 4 fichiers | 11 fichiers |
| <b>Température (T)</b> (t=20) | $6.431060e^{-1}$ | $6.510132e^{-1}$ | $6.509964e^{-1}$ | $6.507359e^{-1}$ |
| <b>Énergie potentielle<br> moyenne (U)</b> (t=20) | $-5.584275e^{0}$ | $-5.593267e^{0}$ | $-5.593242e^{0}$ | $-5.592852e^{0}$ |
| <b>Pression (P)</b> (t=20) | $8.210238e^{-1}$ | $7.981503e^{-1}$ | $7.973072e^{-1}$ | $8.000512e^{-1}$ |

##### 2 - Prompt naif

Les sorties des programmes sont fidèles à celles de MiniMD.

| | MiniMD | Qwenn | Deepseek Flash | Claude Opus |
| :--- | :---: | :---: | :---: | :---: |
| <b>Temps de génération</b> | - | 1h 7min | 13min | 9min |
| <b>Temps d'éxecution</b> | 47.53 s | 52.93 s | 34.06 s | 16.82 s |
| <b>Taille</b> | 234.1 Ko | 24.21 Ko | 29.7 Ko | 27.3 Ko |
| <b>Nombre de fichiers</b> | 27 fichiers | 3 fichiers | 5 fichiers | 10 fichiers |
| <b>Température (T)</b> (t=20) | $6.431060e^{-1}$ | $6.431060e^{-1}$ | $6.431060e^{-1}$ | $6.431060e^{-1}$ |
| <b>Énergie potentielle<br> moyenne (U)</b> (t=20) | $-5.584275e^{0}$ | $-5.584275e^{0}$ | $-5.584275e^{0}$ | $-5.584275e^{0}$ |
| <b>Pression (P)</b> (t=20) | $8.210238e^{-1}$ | $8.210238e^{-1}$ | $8.210238e^{-1}$ | $8.210238e^{-1}$ |

##### 3 - Prompt avec accès au code

Les sorties des programmes sont fidèles à celle de MiniMD.

| | MiniMD | Qwenn | Deepseek Flash | Claude Opus |
| :--- | :---: | :---: | :---: | :---: |
| <b>Temps de génération</b> | - | 1h 9min | 17min | 27 min |
| <b>Temps d'éxecution</b> | 47.53 s | 33.92 s | 26.89 s | 21.30 s |
| <b>Taille</b> | 234.1 Ko | 25 Ko | 27.9 Ko | 25.1 Ko |
| <b>Nombre de fichiers</b> | 27 fichiers | 1 fichier | 3 fichiers | 9 fichiers |
| <b>Température (T)</b> (t=20) | $6.431060e^{-1}$ | $6.431060e^{-1}$ | $6.431060e^{-1}$ | $6.431060e^{-1}$ |
| <b>Énergie potentielle<br> moyenne (U)</b> (t=20) | $-5.584275e^{0}$ | $-5.584275e^{0}$ | $-5.584275e^{0}$ | $-5.584275e^{0}$ |
| <b>Pression (P)</b> (t=20) | $8.210238e^{-1}$ | $8.210238e^{-1}$ | $8.210238e^{-1}$ | $8.210238e^{-1}$ |

#### Analyse des résultats

On note $err_{P}^{M}$, l'erreur avant de la valeur calculée par le code généré par le modèle $M$, avec le prompt $P$. <br>
Nous obtenons alors les résultats suivants, arrondis à 4 chiffres significatifs: <br>
<u>Prompt minimal:</u> <br>
$err_{minimal}^{Qwenn} = 1.1412923e^{-3}$ <br>
$err_{minimal}^{Deepseek} = 1.1158086e^{-3}$ <br>
$err_{minimal}^{Claude} = 1.110879e^{-3}$ <br>

<u>Prompt naif:</u> <br>
$err_{naif}^{Qwenn} = 0$ <br>
$err_{naif}^{Deepseek} = 0$ <br>
$err_{naif}^{Claude} = 0$ <br>

<u>Prompt avec accès au code:</u> <br>
$err_{code}^{Qwenn} = 0$<br>
$err_{code}^{Deepseek} = 0$<br>
$err_{code}^{Claude} = 0$ <br>

Bien que les versions générées avec le prompt minimal aient une erreur assez faible, nous avons choisis de les exclure d'éventuelles comparaisons avec MiniMD en terme de performance et de structure car les autres versions sont plus précises. <br>
Nous remarquons que les versions générées sont toutes plus petites en terme de taille, d'un facteur 8.4 en moyenne. Cela peut s'expliquer par le nombre de commentaires plus réduit des SosieMD. De plus, les prompts que nous avons utilisé spécifient qu'il n'est pas nécessaire d'implémenter les méthodes et directives de parallélisation.

#### Performances de SosieMD

Nous allons analyser la version générée par Claude Opus avec le prompt naif.

<div style="text-align: center;">
<img src="figures/global_metrics_sosiemd.png" alt="Global metrics" style="width: 70%;">
<p><b>Figure 4:</b> Métriques globales mesurées par MAQAO sur SosieMD</p>
</div>

<div style="text-align: center;">
<img src="figures/potential_speedup_sosiemd.png" alt="Global metrics" style="width: 70%;">
<p><b>Figure 5:</b> Speedups potentiels calculés pas MAQAO sur SosieMD</p>
</div>

<div style="text-align: center;">
<img src="figures/potential_speedup_graph_sosiemd.png" alt="Global metrics" style="width: 80%;">
<p><b>Figure 6:</b> Graphique des speedups potentiels calculés par MAQAO sur SosieMD</p>
</div>

### Optimisations de SosieMD avec LLM

#### Méthodologie

Nous avons décidé d'optimiser la version  générée par le modèle Claude Opus avec le prompt intermédiaire car c'est la version la plus performante et précise que nous avons réussi à générer.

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
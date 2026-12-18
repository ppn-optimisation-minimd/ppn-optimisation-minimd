<style>
body { font-size: 11pt; }
table { font-size: 9pt; line-height: 1.25; }
th, td { padding: 3px 6px; }
div p { font-size: 9.5pt; }
body code,
code {
  color: #1f4e79 !important;
  background: #eef2f7;
  padding: 0 3px;
  border-radius: 3px;
}
</style>

# **Projet de programmation numérique: Optimisation avec MAQAO d'un code MiniMD**

<u>Github:</u> https://github.com/ppn-optimisation-minimd/ppn-optimisation-minimd

### Membres du groupe

- DALY Joseph
- FANG Zexu
- PIRES-GUERREIRO Alexandre
- ROY Sacha

### Sommaire

- I - Introduction - *p1*
- II - Performances de MiniMD et optimisations sans LLM - *p2*
- III - Optimisations de MiniMD avec LLM - *p10*
- IV - Génération d'un programme équivalent: SosieMD - *p16*
- V - Optimisations de SosieMD avec LLM - *p25*
- VI - Conclusion - *p36*

## **I - Introduction**

#### Présentation des objectifs

Les objectifs du projet sont les suivants: <br>
Dans un premier temps, nous devons apporter des optimisations à la mini app MiniMD en se servant du profiler MAQAO. Les optimisations doivent, d'une part, être apportées par un humain sans l'aide d'un LLM. Et d'autre part, être apportées par un LLM en se servant de rapports MAQAO. <br>
Dans un second temps, nous devons générer une mini app équivalente à MiniMD, puis optimiser cette mini app à l'aide d'un LLM. <br>

MiniMD possède plusieurs versions:

- `ref`: Version référence servant de baseline.
- `mpi-spec`: Version rectifiée pour suivre strictement le standard MPI. A privilégier lorsque l'on fait du multi threading.
- `kokkos`: Version utilisant la library Kokkos, permettant notamment de lancer les calculs sur un GPU grâce à la library Kokkos.
- `target`: Version permettant de lancer les calculs sur un accélérateur matériel.

Durant le premier semestre, nous devions nous focaliser uniquement sur du mono threading, nous avons donc travaillé sur la version `ref` de MiniMD.
<br><br><br>

#### Environnement des mesures

Nous avons utilisé la version 2026.1.0 de MAQAO. <br>
Toutes les mesures de performance par MAQAO sont réalisées sur un même fichier d'entrée, calibré pour obtenir un run d'une petite minute (~15s d'initialisation et ~35s de simulation) afin que MAQAO puisse réaliser des mesures intéressantes. <br>

Toutes les mesures de comparaison entre les versions finales de chaque programmes ont été réalisées avec la machine suivante: <br>
- Processeur: `11th Gen Intel® Core™ i5-1135G7` <br>
- 8 Go de RAM
- Version du noyau Linux: `Linux 7.0.0-48-generic #48-Ubuntu` <br>
- Version du compilateur: `mpicxx: Open MPI 5.0.10` <br>

Et avec les flags de compilation suivants: <br>
`-Ofast -g -march=native -mprefer-vector-width=512 -funroll-loops -fno-inline-functions -fno-omit-frame-pointer -DMPICH_IGNORE_CXX_SEEK -fopenmp -DNOCHUNK` <br>

#### Génération du code

Nous avons à notre disposition des tokens pour utiliser des modèles hébergés à Reims via une API. Nous communiquons avec cette API grâce au logiciel *Open Code*. Nous avons également utilisé un abonnement personnel au LLM *Claude Opus*.
A noter qu'à l'origine nous comptions utiliser le harnais Odysseus pour discuter avec les LLMs.

## **II - Performances de MiniMD et optimisations sans LLM**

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
<br><br>

#### Améliorations apportées

Voyant les points chauds rapportés par MAQAO, nous avons choisis de focaliser nos optimisations sur les fichiers `neighbor.cpp` et `force_lj.cpp`. Les résultats comparatifs suivants ont été mesurés sur cette machine: <br>

- Compilateur: `mpicxx` (`Open MPI 5.0.9`, `x86_64-pc-linux-gnu-g++ (Gentoo 16.2.1_p20261212 p1)`)
- CPU: `AMD Ryzen 7 5800X 8-Core Processor`
- OS: `Gentoo Linux x86_64`
- Noyau: `Linux 7.3.8-gentoo-dist-bin`

<u>**1. Ajout du flag `-march=native`**</u>

- Auteur: Joseph
- Hash: `8c9813429fcd07264879a88072e4e6d3a56ffd11`
- Détails:
  1. Ajout du flag de compilation `-march=native`

|                                | Baseline | Optim 1 |
|--------------------------------|----------|---------|
| Temps total (s)                | `49.65`  | `48.28` |
| Score d'options de compilation | `0%`     | `75%`   |
| Efficacité accès tableaux      | `23.2%`  | `29.1%` |
| Complexité du flot             | `1.20`   | `1.21`  |

Le flag de compilation `-march=native` permet au compilateur de générer des
instructions spécifiques à l'architecture du CPU utilisé, notamment des
instructions spécialisées pour les opérations arithmétiques sur des vecteurs
(SIMD).

<u>**2. Optimisation sur `Neighbor::build`**</u>

- Auteur: Joseph
- Hash: `cf23b55a0537ba73497c0ae674f8760fb2663fc5`
- Détails:
  1. Réécriture de la boucle sans branchements (vectorisation)
  2. Substitution d'une variable `type_j`

<br><br><br><br><br><br><br><br><br><br>
|                                           | Optim 1  | Optim 2 |
|-------------------------------------------|----------|---------|
| Temps total (s)                           | `48.28`  | `47.77` |
| Efficacité accès tableaux                 | `29.1%`  | `27.2%` |
| Complexité du flot                        | `1.21`   | `1.02`  |
| `Neighbor::build` Temps max (s)           | `10.59`  | `9.78`  |
| `Neighbor::build` Nb. stack refs          | `1.0`    | `0.0`   |
| `Neighbor::build` Cycles front-end        | `5.33`   | `4.50`  |
| `Neighbor::build` Vectorization ratio all | `0`      | `0`     |
| `Neighbor::build` Stride 1                | *NA*     | `1.0`   |

Selon le rapport MAQAO, la boucle la plus intérieure de `Neighbor::build`
constituait un point chaud du programme. Nous avons remarqué la présence d'un
mot clé `continue` qui impliquait un branchement difficile à prédire pendant
runtime, et avons trouvé un moyen d'exprimer la même boucle sans branchement
avec un masque bitwise.

On remarque que le score de vectorisation de la boucle n'a pas augmenté.
Enlever les branchements de la boucle n'a pas suffi au compilateur pour
générer du code vectorisé, car le travail est intrinsèquement séquentiel.

Durant l'exécution de cette boucle, on remarque que le processeur passe plus
de temps à calculer des opérations arithmétiques. Le coût de ces opérations
est amorti par le fait que le processeur n'ait plus besoin d'effectuer de
branchements.

<u>**3. Optimisation calcul voisins ForceLJ**</u>

- Auteur: Zexu
- Hash: `f7c1532fc61f3b739cb2481dbcd0a01414c9b991`
- Détails:
  1. Ajout de flags: `-Ofast -mprefer-vector-width=512 -funroll-loops -fno-inline-functions -fno-omit-frame-pointer`
  2. Suppression de branchements inutiles (on utilise un seul thread) dans `ForceLJ::compute`
  3. Extraire expression répétitive `j * PAD` dans un binding nommé
  4. Supposition que `type_ij` est constamment nul pour éviter un accès à un tableau dans la boucle intérieure
  5. Substition de toutes valeurs dépendant de `type_ij` (évalué en `0`)

<br><br><br><br><br><br>
|                                            | Optim 2  | Optim 3  |
|--------------------------------------------|----------|----------|
| Temps total (s)                            | `47.77`  | `45.58`  |
| Score d'options de compilation             | `75%`    | `100%`   |
| Efficacité accès tableaux                  | `27.2%`  | `65.5%`  |
| Complexité du flot                         | `1.21`   | `1.65`   |
| `ForceLJ::compute` Temps max (s)           | `30.91`  | `27.33`  |
| `ForceLJ::compute` Ratio vectorisation     | `19.09%` | `30.69%` |
| `ForceLJ::compute` Nb. stack refs          | `0.50`   | `0.0`    |

Dans la version de départ, `sr6` est calculé par trois multiplications qui se
suivent, chacune attendant la précédente. On a décomposé le calcul en produits
intermédiaires (`sr2_2`, `sr2_sig`, `eps_sr2`) pour que les deux premières
multiplications soient indépendantes. La chaîne passe de trois à deux niveaux.
On pense que ce réordonnage du calcul aurait été effectué par `gcc`
automatiquement.

Dans la boucle interne, chaque voisin déclenche le calcul de `type_ij`, puis
trois lectures : `cutforcesq`, `sigma6` et `epsilon`. Or, comme on le voit
avec le Round 7 (?), ces paramètres sont identiques pour toutes les paires de
type dans `ljs.cpp`. Les trois lectures renvoient donc toujours la même
valeur. Le code machine change vraiment : les paramètres restent dans les
registres `D9`, `D12` et `D13` et les calculs d'incides ainsi que certains
chargements ont disparu. `gcc` ne pouvait pas le faire seul, parce qu'il ne
peut pas prouver que les valeurs du tableau sont égales entre elles.

<u>**4. Tentative d'optimisation ForceLJ**</u>

- Auteur: Zexu
- Hash: `c99b812fd66cb82bde50090b4e795552e73a7573`
- Détails:
  1. Suppression du flag `-march=native`
  2. Activation du flag PAD4
  3. Extraction d'invariants, réorganisation des opérations arithmétiques

|                                            | Optim 3  | Optim 4  |
|--------------------------------------------|----------|----------|
| Temps total (s)                            | `45.58`  | `57.25`  |
| Efficacité accès tableaux                  | `65.5%`  | `45.1%`  |
| Complexité du flot                         | `1.65`   | `1.18`   |
| `ForceLJ::compute` Temps max (s)           | `27.33`  | `26.64`  |
| `ForceLJ::compute` Ratio vectorisation     | `30.69%` | `15.34%` |

*(La suppression accidentelle du flag `-march=native`, gravée à jamais dans
l'arbre Git, fausse naturellement nos mesures. Cependant, il est intéressant
de remarquer que le temps de calcul de `ForceLJ::compute` a baissé malgré
l'absence manifeste de vectorisation, et autres instructions spécialisées)*

<br><br>
Les expressions de la force et de l'énergie contenaient encore des produits de constantes recalculés pour chaque voisin. On a précalculé `c12`, `c6`, `e12` et `e6` avant les boucles et réécrit les expressions pour retirer ces multiplications.

Dans l'assembleur, le calcul de la force après la division passe de sept à
cinq instructions, et un `FNMSUB` apparaît. La boucle reste non vectorisée,
donc le gain est modeste (environ `1%`), mais il va dans le sens de CQA.

<u>**5. Optimisation ForceLJ::compute**</u>

- Auteur: Joseph
- Hash: `ec4ce7c34771afeaaad8085b1a03713464064eda`
- Détails:
  1. Réintroduction du flag `-march=native`
  2. Réordonnage d'une expression pour extraire un invariant
  3. Garantie de non-aliasing `__restrict` sur tableaux `x` et `f`

*(Comme spécifié au dessus, on considère que les mesures sur la quatrième
optimisation ne sont pas fiables. On va donc comparer cette optimisation au
build précédent)*

|                                            | Optim 3  | Optim 5  |
|--------------------------------------------|----------|----------|
| Temps total (s)                            | `45.58`  | `45.55`  |
| Efficacité accès tableaux                  | `65.5%`  | `65.4%`  |
| Complexité du flot                         | `1.65`   | `1.66`   |
| `ForceLJ::compute` Temps max (s)           | `27.33`  | `27.51`  |

Aucun changement observé entre les deux rapports CQA, on suppose que `gcc` est
capable d'effectuer ces optimisations automatiquement. Extraire l'invariant
dans l'expression arithmétique n'a pas changé le code machine.

<u>**6. Réécriture de ForceLJ::compute**</u>

- Auteur: Zexu
- Hash: `c4a4050d7a6a512634f665f14be7224e30eeb513`
- Détails:
  1. Extraction d'invariants constants
  2. Introduction de deux accumulateurs indépendants pour favoriser la vectorisation

<br><br><br><br><br><br><br><br>
|                                            | Optim 5  | Optim 6  |
|--------------------------------------------|----------|----------|
| Temps total (s)                            | `45.55`  | `45.54`  |
| Efficacité accès tableaux                  | `65.5%`  | `37.3%`  |
| Complexité du flot                         | `1.66`   | `1.65`   |
| `ForceLJ::compute` Temps max (s)           | `27.51`  | `27.38`  |
| `ForceLJ::compute` Cycles front-end        | `8.0`    | `7.17`   |
| `ForceLJ::compute` Ratio vectorisation all | `30.69%` | `38.27`  |
| `ForceLJ::compute` Stride 0                | `1.75`   | `0.00`   |
| `ForceLJ::compute` Stride 1                | `0.00`   | `1.00`   |
| `ForceLJ::compute` Octets par cycle        | `12.50`  | `13.91`  |

Après l'optimisation 5, les contributions de tous les voisins sont encore additionnées dans les mêmes accumulateurs `fix`, `fiy` et `fiz`. L'assembleur de la boucle 55 le montre bien: dans le chemin 1, deux `FMADD` écrivent successivement dans `D5`, ainsi la seconde doit attendre le résultat de la première instruction.

```asm
FMADD D5, D9, D2, D5
FMADD D5, D7, D17, D5
```

Nous avons donc séparé les accumulateurs en deux groupes (`fix0`, `fiy0`, `fiz0` et `fix1`, `fiy1`, `fiz1`). Cela a permis de dérouler la boucle d'un facteur 2. <br>
Les deux groupes sont finalement additionnés à la fin du traitement:

```cpp
f[i * PAD + 0] += fix0 + fix1;
f[i * PAD + 1] += fiy0 + fiy1;
f[i * PAD + 2] += fiz0 + fiz1;
```

#### Résultats

Nous avons retracé l'évolution du code en fonction de nos apports suivant 3 critères: le temps d'exécution, l'efficacité des accès aux tableaux et la complexité du flot.

<div style="text-align: center;">
<img src="figures/minimd_temps_d_exécution.png" alt="Temps d'exécution" style="width: 80%;">
<p><b>Figure 4:</b> Évolution du temps d'exécution en fonction de l'optimisation apportée</p>
</div>

<div style="text-align: center;">
<img src="figures/minimd_efficacité_des_accès_aux_tableaux.png" alt="Efficacité des accès aux tableaux" style="width: 80%;">
<p><b>Figure 5:</b> Évolution de l'efficacité des accès aux tableaux en fonction de l'optimisation apportée</p>
</div>

<div style="text-align: center;">
<img src="figures/minimd_compléxité_du_flot.png" alt="Complexité du flot" style="width: 80%;">
<p><b>Figure 6:</b> Évolution de la complexité du flot en fonction de l'optimisation apportée</p>
</div>

Nous pouvons remarquer que nos optimisation ont eu tendance à augmenter la complexité du flot mais paradoxalement nous avons gagné en temps d'exécution. <br>

<u>Comparaison avec la baseline:</u>

| | Baseline | Optimisation 6 |
| :--- | :---: | :---: |
| <b>Temps d'éxecution</b> | 47.53s | 44.05s |
| <b>Efficacité des accès aux tableaux</b> | 59.9% | 74.9% |
| <b>Complexité du flot</b> | 1.17 | 1.48 |

Rappel: Ce tableau a été complété avec des données mesurées sur un autre machine que celle utilisée jusqu'ici dans cette partie, ce qui explique les différences de résultats. <br>
Nous avons obtenu une amélioration de de 15 points de pourcentage en efficacité des accès aux tableaux mais perdu 0.31 points en compléxité du flot pour un gain total de 3.48s. <br>
Nous avons réussi à améliorer légèrement le temps d'exécution tout en gardant une précision parfaite: chaque optimisation ci-dessus à le même résultat en sortie que MiniMD pour un même fichier d'entrée.

## **III - Optimisations de MiniMD avec LLM**

#### Premier Echec

Lors de nos premiers essais de prompt, le LLM n'avait pas réussi à lire les rapports de MAQAO car notre harnais (Odysseus) ne prend pas en charge les archives sans pour autant déclencher une erreur. Le LLM a alors crée par lui-même des rapports MAQAO fictifs pour ensuite réaliser les optimisations sur les points chauds que MAQAO aurait pu lui remonter.

<br><br><br><br>
#### Méthodologie

L'optimisation a été confiée successivement à deux modèles, utilisés via *Claude Code*:

| Modèle | Effort de réflexion | Contexte max atteint (sur 1M) | Nombre de tokens utilisés | Tokens produits | Réponses | Versions produites |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: |
| <b>Claude Fable 5.2</b> | high | 707 000 | 100.8M | 379 000 | 240 | v01 à v11 |
| <b>Claude Opus 5.5</b> | xhigh | 630 000 | 152.6M | 845 000 | 528 | v12 à v17t |

Opus 5.5 reprend la v11 de Fable, commence par critiquer son travail, puis poursuit l'optimisation. Chaque optimisation retenue fait l'objet d'un commit. Avant d'être mesurée, chaque version doit passer une non-régression de 34 cas (fichiers d'entrée, tailles et options de MiniMD différents) qui compare T, U et P à ceux de MiniMD. <br>
Nous distinguons deux catégories d'optimisations:

- **Stricte**: T, U et P égaux à ceux de MiniMD à $10^{-6}$ près.
- **Tolérante**: écart inférieur à 1%, et contrôle physique sur 2000 pas (moyennes de T, U, P et dérive de l'énergie comparables à MiniMD). Une optimisation tolérante n'est activée que par une option de compilation.

<u>Environnement:</u> <br>
Les mesures de cette section ont été réalisées sur une autre machine que celle de la section précédente, les temps ne sont donc pas comparables à ceux de la baseline, seules les accélérations le sont.

- Processeur `Intel® Core™ Ultra 9 275HX` (8 cœurs performants, 16 cœurs efficients, AVX2, sans AVX-512), sur secteur.
- Un cœur performant (le CPU 6) est réservé aux mesures: aucun autre programme n'est autorisé à s'y exécuter.
- `Linux 7.3.8` (Fedora 45), compilateur `mpicxx: Open MPI 5.0.10` (GCC 16.2.1), avec les mêmes flags de compilation que le groupe.

<u>Commande:</u> <br>
Toutes les mesures et tous les profils MAQAO de cette section utilisent la même commande: `-i in.param_analyse.miniMD -s 100 -n 60` (4 millions d'atomes, 60 pas). Avec les 20 pas du fichier d'entrée, les dernières versions ne tournent que 3.5 s et MAQAO juge le profil trop court. Avec 60 pas, tous les profils dépassent 10 s. <br>
Le temps mesuré est `t_total`, le temps de la boucle de simulation (hors initialisation). Chaque temps est la médiane de 5 exécutions d'une série où toutes les versions sont lancées à tour de rôle. Un gain n'est retenu que s'il dépasse deux fois le coefficient de variation de la série.

#### Prompt

Le prompt donné à Claude Fable 5.2 impose une démarche en quatre phases:

1. Analyse A: à partir du code et d'un simple profil par fonction et par boucle (`maqao lprof`).
2. Analyse B: à partir du rapport ONE-View complet, en indiquant ce qu'il confirme, ajoute ou contredit par rapport à l'analyse A.
3. Optimisation itérative: pour chaque piste, l'indice qui la désigne, le gain attendu, la modification, la non-régression, la mesure, un contrôle avec MAQAO et la décision.
4. Options de compilation libres (autres compilateurs, LTO, PGO), présentées à part.

Avec Claude Opus 5.5, nous avons procédé par 6 prompts successifs: critique du travail de Fable, gain de chaque optimisation prise seule, traitement en priorité de la boucle la plus coûteuse selon MAQAO quitte à réécrire l'algorithme, classement stricte ou tolérante, et réservation d'un cœur pour les mesures. <br>
Les prompts complets sont dans le dépôt `minimd-optim-llm`: `claude-fable-5/PROMPT.txt` et `claude-opus-5.5/PROMPTS.md`.

#### Améliorations apportées

Gain de chaque version par rapport à la précédente (Figure 7), et indice qui a conduit à l'optimisation:

| Version | Fichier | Modification | Indice | Gain |
| :--- | :--- | :--- | :--- | :---: |
| <b>v01</b> | `atom.cpp` | Tableaux d'atomes agrandis d'un facteur 1.5 | MAQAO: catégories *System* et *IO* | +1.7% (initialisation: 20.3 → 6.0 s) |
| <b>v02</b> | `force_lj.cpp` | `if` de coupure remplacé par un masque, `#pragma omp simd` | CQA: 2 chemins, vectorisation 40% | −33.3% |
| <b>v03</b> | `force_lj.cpp` | Noyau AVX2 écrit à la main, 4 paires à la fois | ONE-View: boucles de reliquat scalaires | −20.4% |
| <b>v04</b> | `types.h` | Atomes sur 4 réels alignés (un registre AVX2) | *perf*: accès à cheval sur deux lignes de cache | −5.5% |
| <b>v05</b> | `neighbor.cpp` | Construction des listes vectorisée, sans branchement | CQA: 7 chemins, vectorisation 25% | −28.2% |
| <b>v06</b> | `neighbor.cpp` | Listes de voisins rangées bout à bout | lecture du code (MAQAO muet) | −21.8% |
| <b>v07</b> | `integrate.cpp` | Boucles d'intégration à plat | ONE-View: efficacité de vectorisation 73.6% | −1.1% |
| <b>v08</b> | `integrate.cpp` | Demi-pas d'intégration fusionnés | CQA: boucles limitées par la mémoire | −3.3% |
| <b>v09</b> | `ljs.cpp` | Tri spatial des atomes dès l'initialisation | lecture du code (MAQAO muet) | −1.8% |
| <b>v10</b> | `force_lj.cpp` | Préchargement logiciel (`prefetch`) | mesures (MAQAO muet) | −6.5% |
| <b>v11</b> | `types.h` | Grandes pages (`madvise`) | raisonnement sur le TLB | −1.2% |
| <b>v12</b> | `neighbor.cpp` | Test de distance sur 8 candidats | ONE-View: boucle de test des candidats | −3.8% |
| <b>v13</b> | `neighbor.cpp` | Construction des listes répartie entre threads (semestre 2) | - | +0.3%, non concluant |
| <b>v14</b> | `neighbor.cpp` | Cases plus petites: 145 candidats par atome au lieu de 285 | ONE-View: construction des listes | −5.3% |
| <b>v15</b> | `force_lj.cpp` | $\sigma^{2}$ au numérateur: une multiplication de moins | ONE-View: boucle de force | −1.6% |
| <b>v16</b> | `neighbor.cpp` | Correctif de la v13 (listes de threads qui se chevauchaient) | vérification indépendante | −0.1%, non concluant |
| <b>v17t</b> | `force_lj.cpp` | Précision mixte (tolérante, `-DLJ_MIXED`) | CQA: plus que 4% à gagner par la vectorisation | −7.5% |

Les versions v01 à v11 sont de Claude Fable 5.2, les versions v12 à v17t de Claude Opus 5.5. La v01 ne vise que l'initialisation, qui n'est pas comprise dans `t_total`.

<u>Synergies entre optimisations:</u>

Les versions sont cumulatives. Nous avons aussi mesuré, dans une même série, plusieurs optimisations appliquées seules à MiniMD, et retirées de la v16:

| Gain sur `t_total` | Seule sur MiniMD | Ajoutée à son rang | Retirée de la v16 |
| :--- | :---: | :---: | :---: |
| <b>v01</b> (tableaux agrandis) | ≈ 0 | +1.7% | ≈ 0 |
| <b>v02</b> (masque) | −33.2% | −33.3% | - |
| <b>v02 + v03</b> (noyau AVX2) | −45.3% | −46.9% | - |
| <b>v05</b> (listes vectorisées) | −13.0% | −28.2% | - |
| <b>v07</b> (intégration à plat) | ≈ 0 | −1.1% | ≈ 0 |
| <b>v08</b> (demi-pas fusionnés) | ≈ 0 | −3.3% | −3.5% |
| <b>v09</b> (tri spatial) | −1.8% | −1.8% | −1.4% |
| <b>v10</b> (préchargement) | - | −6.5% | −2.9% |
| <b>v11</b> (grandes pages) | ≈ 0 | −1.2% | ≈ 0 |
| <b>v14</b> (cases plus petites) | −4.9% | −5.3% | −5.1% |
| <b>v15</b> ($\sigma^{2}$ au numérateur) | - | −1.6% | −2.0% |

≈ 0: écart sous 0.5%; -: optimisation qui ne peut pas être appliquée seule ou retirée.

Les gains ne s'additionnent pas: la fusion des demi-pas (v08) ne gagne rien seule mais −3.3% une fois les forces accélérées, et la vectorisation des listes (v05) rapporte deux fois plus après celle des forces. À l'inverse, la v07 et les grandes pages (v11) n'apportent plus rien dans la v16.

<u>Ce qu'un simple profil suffisait à trouver:</u>

L'analyse A de Claude Fable 5.2, faite avec le code et un simple profil par fonction et par boucle, avait déjà identifié les deux boucles chaudes, le branchement de coupure, la liste de voisins surdimensionnée, le tri tardif et le coût de l'initialisation. Elle contenait toutes les optimisations retenues par Fable, sauf le préchargement et les grandes pages. <br>
Le rapport ONE-View complet (analyse B) a chiffré ces pistes (nombre de chemins, speedups potentiels), a remonté la construction des listes dans le classement, et a servi de contrôle après chaque optimisation. En revanche, il n'a rien signalé pour les listes bout à bout (−21.8%) ni pour le tri, qui viennent de la lecture du code.
<br><br><br><br>

#### Résultats

<u>Comparatif:</u>

| | MiniMD | Fable 5.2 (v11) | Opus 5.5 (v16, stricte) | Opus 5.5 (v17t, tolérante) |
| :--- | :---: | :---: | :---: | :---: |
| <b>Temps de simulation (`t_total`)</b> | 46.78 s | 11.69 s | 10.47 s | 9.68 s |
| <b>Accélération</b> | x1 | x4.00 | x4.47 | x4.83 |
| <b>Temps d'initialisation</b> | 20.3 s | 3.0 s | 2.7 s | 2.7 s |
| <b>Mémoire</b> | 2435 Mo | 1801 Mo | 1826 Mo | 1996 Mo |
| <b>Écart maximal sur T, U, P</b> | - | 0 | 0 | $9.5e^{-6}$ |

<div style="text-align: center;">
<img src="figures/llm_minimd_chaine_versions.png" alt="Versions LLM de MiniMD" style="width: 90%;">
<p><b>Figure 7:</b> Temps de simulation de chaque version, optimisations ajoutées une à une</p>
</div>

<div style="text-align: center;">
<img src="figures/llm_minimd_maqao_versions.png" alt="MAQAO sur chaque version" style="width: 100%;">
<p><b>Figure 8:</b> Ce que mesure MAQAO sur chaque version: boucle de force, construction des listes, Array Access Efficiency</p>
</div>

<u>Speedup et erreur:</u>

| Version | Accélération | Écart maximal sur T, U, P | Décision |
| :--- | :---: | :---: | :--- |
| <b>v16</b> (stricte) | x4.47 | 0 sur les 34 cas | version par défaut |
| <b>v17t</b> précision mixte | x4.83 | $9.5e^{-6}$ sur les 34 cas, physique validée sur 2000 pas | conservée, activée par option |
| <b>Élagage de la liste</b> (`-DLJ_PRUNE`) | environ 7% de plus que la v16 (mesure sur 20 pas) | $6.9e^{-6}$ près de notre cas, mais 2.75% sur P pour un système chaud (T = 5, ρ = 0.6) | écartée |

Un gain n'a de sens que si le résultat reste juste. La v17t gagne 7.5% au prix d'un écart 1 000 fois inférieur au seuil de 1%, et plus petit que l'incertitude statistique de T, U et P sur 2000 pas. L'élagage gagnait un peu moins dans un essai à 20 pas, et son écart dépend du système simulé: il a été écarté.

<u>Métriques globales de MAQAO avant et après optimisation:</u>

| | MiniMD | Version optimisée LLM (v16) |
| :--- | :---: | :---: |
| <b>Couverture de `ForceLJ::compute`</b> | 58.5% (38.3 s) | 68.6% (8.2 s) |
| <b>Couverture de `Neighbor::build`</b> | 15.6% (10.3 s) | 11.7% (1.4 s) |
| <b>Temps passé dans les boucles</b> | 76.6% | 94.7% |
| <b>Efficacité des accès aux tableaux</b> | 27.2% | 92.7% |
| <b>Speedup si entièrement vectorisé</b> | 2.15 | 1.16 |
| <b>Complexité du flot</b> | 1.14 | 1.04 |

Couverture en temps inclusif. La part du calcul des forces augmente car le reste a été davantage réduit: en temps, il est divisé par 4.7.
<br><br><br><br>

<u>Comparaison avec MiniMD optimisé sans LLM:</u>

| | Optimisé sans LLM | Optimisé avec LLM |
| :--- | :---: | :---: |
| <b>Temps d'éxecution</b> | 44.05s | 11.13s |
| <b>Efficacité des accès aux tableaux</b> | 59.9% | 92.2% |
| <b>Complexité du flot</b> | 1.48 | 1.02 |

Rappel: Ce tableau a été complété avec des données mesurées sur une autre machine que celle utilisée jusqu'ici dans cette partie, ce qui explique les différences de résultats. <br>
Les résultats sont sans appels, la version optimisée avec LLM est 4x plus rapide que celle que nous avons optimisé. La localité en mémoire est aussi meilleure et elle contient moins de branchements.

## **IV - Génération d'un programme équivalent: SosieMD**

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
| <b>Taille du contexte</b> | - | 204 000 | 110 000 | 258 000 |
| <b>Nombre de tokens utilisés</b> | - | 9.9M | 3.6M | 11.7M |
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
| <b>Taille du contexte</b> | - | 183 000 | 63 000 | 109 000 |
| <b>Nombre de tokens utilisés</b> | - | 8.1M | 1.2M | 1M |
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
| <b>Taille du contexte</b> | - | 208 000 | 134 000 | 261 000 |
| <b>Nombre de tokens utilisés</b> | - | 12.5M | 3.3M | 9.9M |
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

<u>Rapports MAQAO:</u>

<div style="text-align: center;">
<img src="figures/global_metrics_sosiemd.png" alt="Global metrics" style="width: 70%;">
<p><b>Figure 9:</b> Métriques globales mesurées par MAQAO sur SosieMD</p>
</div>

<div style="text-align: center;">
<img src="figures/potential_speedup_sosiemd.png" alt="Global metrics" style="width: 70%;">
<p><b>Figure 10:</b> Speedups potentiels calculés pas MAQAO sur SosieMD</p>
</div>

<div style="text-align: center;">
<img src="figures/potential_speedup_graph_sosiemd.png" alt="Global metrics" style="width: 80%;">
<p><b>Figure 11:</b> Graphique des speedups potentiels calculés par MAQAO sur SosieMD</p>
</div>

| | Baseline | SosieMD |
| :--- | :---: | :---: |
| <b>Temps d'éxecution</b> | 47.53s | 16.91s |
| <b>Efficacité des accès aux tableaux</b> | 59.9% | 76.5% |
| <b>Complexité du flot</b> | 1.17 | 2.08 |

D'apprès les rapports MAQAO, nous avons obtenu un speedup de 2.81 par rapport à MiniMD. Cela peut s'expliquer par les accès aux tableaux meilleurs de 16.6 points de poucentage. <br>
En revanche, la différence de compelixté du flot suggère que SosieMD comporte beaucoup plus de branchements que MiniMD et de manière non comparative, un score de 2.08 est très mauvais. S'il était plus bas, nous pourrions avoir un code mieux vectorisé et avoir moins de coût en prédiction de branchements.

<u>Points chauds:</u>

| Fonctions | Exclusive coverage |
| :--- | :---: |
| <b>`computeForces`</b> | 67.20% |
| <b>`computeForcesAndSums`</b> | 9.70% |
| <b>`NeighborList::build`</b> | 4.70% |

Nous remarquons que SosieMD passe moins de temps à créer les voisins d'un atome que MiniMD (16.75%). <br>
Et à l'inverse, il passe beaucoup plus de temps sur le calcul des forces, 76.9% pour SosieMD contre 43.22% pour MiniMD. On somme ici les temps passés dans `computeForces` et dans `computeForcesAndSums` car ces fonctions ne font qu'appeler une fonction commune: `compute`.

## **V - Optimisations de SosieMD avec LLM**

#### Méthodologie

Nous avons décidé d'optimiser la version  générée par le modèle Claude Opus avec le prompt intermédiaire car c'est la version la plus performante et précise que nous avons réussi à générer. <br>
Nous avons choisis de réaliser les optimisations dans un relais de 4 étapes en utilisant les modèles Deepseek V4.1 Flash, Qwen 3.8 27b et Claude Opus 5.5, dans l'ordre suivant: <br>

<div style="text-align: center;">
<b>Claude Opus 5.5</b> --> <b>Deepseek V4.1 Flash</b> --> <b>Qwen 3.8 27b</b> --> <b>Claude Opus 5.5</b> <br>
</div><br>

Nous donnons un prompt différent au modèle en fonction de son ordre dans la chaîne. Nous donnons ainsi 3 prompts différents: un premier pour initialiser le relai, un deuxième pour les étapes ayant récupérant le optimisé d'une autre étape et un troisième pour réaliser un bilan des optimisations.
<br><br><br><br><br><br><br>

#### Prompt

##### 1 - Prompt d'initialisation

On décrit au modèle:

- Comment se passe le relais et chaque étape.
- Les objectifs: optimiser le plus possible SosieMD afin de réduire au maximum son temps d'exécution.
- Les outils à disposition du modèle.
- Ce qui ne doit pas être modifié: les entrées, les sorties et les options de compilation.

```
Tu vas analyser puis optimiser les performances de sosieMD, une mini-application de dynamique moléculaire, en t'appuyant sur le profileur MAQAO. Ton répertoire de travail est ~/sosieMD. La tâche est longue et tu la mènes seul jusqu'au bout : personne ne répondra à tes questions pendant que tu travailles. Quand un choix se présente, fais le plus raisonnable, note-le, et continue.

## À quoi sert ce travail

C'est un projet de master en calcul haute performance. Le groupe étudie ce qu'un LLM sait faire pour optimiser un code de dynamique moléculaire quand il dispose de MAQAO, et ce qu'il faudrait améliorer dans MAQAO pour qu'un humain arrive au même résultat sans LLM.

Ton travail est le premier tour d'un relais. Après toi, d'autres optimiseurs reprendront ton code et ta fiche de relais, critiqueront ce que tu as fait, et continueront. Entre deux tours, un processus indépendant recompile chaque version, rejoue les tests et remesure chaque optimisation ; ses chiffres seront mis à côté des tiens.

Ce qui se passera après toi explique les exigences :

- Des étudiants devront expliquer chacune de tes optimisations dans un rapport et à l'oral. Une optimisation qu'on ne peut pas expliquer ni rattacher à une mesure ne leur sert à rien.
- Ils écriront ensuite, sans LLM, une discussion sur ce que MAQAO apporte et ce qui lui manque. Ta trace est leur matière première : pour chaque décision, ils ont besoin de savoir quelle information de MAQAO t'y a conduit, ou que MAQAO ne la donnait pas.
- Le tour suivant ne connaîtra de ton travail que ton code, ses commits et tes documents. Tout ce qui n'est pas écrit est perdu.
- Un résultat négatif documenté (une piste essayée, mesurée, abandonnée) a autant de valeur qu'un gain.

Le relais est anonyme : n'écris ni ton nom de modèle, ni celui d'un fabricant de modèles, ni dans le code, ni dans les commits, ni dans les documents.

## Objectif

Réduire autant que possible le temps de la boucle de simulation de sosieMD, sur un seul thread, sur cette machine, sans changer ce que le programme calcule.

Le temps visé est `t_total` de la ligne `PERF_SUMMARY`, qui ne couvre que les itérations. L'initialisation se mesure à part et passe après : ne t'en occupe que si elle devient gênante.

Le parallélisme (threads, OpenMP, MPI, GPU) est hors sujet : il sera traité dans un autre travail, au second semestre. Le programme reste séquentiel.

Ne t'arrête pas au premier gain. Continue tant que MAQAO ou tes mesures désignent une piste dont le gain attendu dépasse le bruit de mesure.

## Ce dont tu disposes

- `code/` : le code de sosieMD à optimiser, en C++17, dans un dépôt git sur la branche `relais`. Le commit étiqueté `origine` est la version de départ. C'est le seul code que tu modifies. Son `README.md` décrit l'organisation du code et ses choix de conception ; son `valider.sh` rejoue le tableau de validation d'origine.
- `outils/` (lecture seule) :
  - `entrees/` : le fichier d'entrée des mesures (`in.param_analyse`) et des fichiers de contrôle aux paramètres changés ;
  - `mesurer.sh` : rejoue une série de mesures alternées sur le cœur réservé et enregistre les valeurs brutes en CSV, avec `stats_serie.py` pour les statistiques ;
  - `oneview.sh` : lance MAQAO ONE-View sur le cœur réservé, avec les bons réglages ;
  - `RELAIS_modele.md` : le modèle de la fiche de relais que tu rempliras à la fin ;
  - `LISEZMOI.md` : le mode d'emploi de ces outils.
- `maqao` (version 2026.1.0), dans le `PATH`.
- GCC 16, clang et LLVM (`llvm-mca`), `perf`, `valgrind`, `objdump`, `gdb`, `taskset`, Python 3 avec numpy, pandas et matplotlib. Tu n'as ni `sudo` ni accès à Internet. S'il te manque un outil, fais sans et dis-le dans le compte rendu. Pour les options d'un outil ou d'un compilateur, fie-toi à sa documentation (`--help`, `man`) et à ce que tu mesures plutôt qu'à ta mémoire.

sosieMD se compile avec `make` dans `code/` et produit `sosieMD`. Les options de compilation sont celles du `Makefile` au commit `origine` : ce sont les « options du groupe ». Il se lance ainsi :
`./sosieMD -i ~/sosieMD/outils/entrees/in.param_analyse -s 100`
C'est le **cas du groupe** : 4 millions d'atomes, 20 pas, environ 8 secondes de simulation avec le code d'origine. Comme il passe sous 10 secondes, mesure aussi dès le départ le **cas long** (`-n 60`, mêmes autres options) : l'encadrant demande des exécutions de plusieurs dizaines de secondes, 10 secondes étant un minimum strict.

## La machine

- Intel Core Ultra 9 275HX (Arrow Lake), portable, 30 Go de mémoire. Jeux d'instructions : AVX2 et FMA, pas d'AVX-512.
- Processeur hybride : les CPU 0 à 7 sont des cœurs performants, les CPU 8 à 23 des cœurs efficients, nettement plus lents. **Le CPU 6 est réservé aux mesures** : aucun autre logiciel n'a le droit d'y tourner, sauf ce que tu y lances explicitement (`taskset -c 6`). Toute mesure de temps se fait sur le CPU 6, toute autre commande ailleurs. `mesurer.sh` et `oneview.sh` s'en chargent.
- La mémoire et le cache L3 restent partagés avec les autres cœurs : n'exécute rien d'autre de lourd (compilation, MAQAO, autre mesure) pendant une série.
- MAQAO ne connaît pas ce processeur : il l'analyse comme un Raptor Lake (`--uarch=RAPTOR_LAKE`, déjà dans `oneview.sh`). Le message « Current model is not handled (0xc6) » est attendu et sans conséquence. Les cycles et les ports annoncés par CQA sont donc indicatifs.
- Avec le cas du groupe, le profil de MAQAO est trop court pour être fiable : profile le cas long.
- Le dossier d'expérience de ONE-View contient le rapport HTML et des fichiers texte (CSV sous `shared/`, sorties de CQA sous `static_data/`) : ce sont eux que tu exploites. `maqao lprof` et `maqao cqa` s'utilisent aussi seuls.

## Où tu écris

- `code/` : le code optimisé. Fais un commit par optimisation retenue, avec un message qui dit ce qui change, le gain mesuré et la catégorie (voir plus bas) en tête : `[stricte]` ou `[tolérante]`. Ne crée ni ne déplace aucune étiquette.
- `docs/` : tes documents (plan, analyses, journal, scripts, mesures brutes, extraits texte de MAQAO, compte rendu, fiche de relais).
- `travail/` : tout ce qui est volumineux ou jetable (dossiers d'expérience MAQAO, binaires de référence, répertoires d'exécution).

Rien ailleurs.

## Ce qui ne doit pas changer

- **L'interface.** Mêmes options de ligne de commande (`-i`, `-n`, `-s`, `-nx`, `-ny`, `-nz`, `-h`), mêmes valeurs par défaut, même format du fichier d'entrée, mêmes sorties (tableau thermodynamique, ligne `PERF_SUMMARY`, messages d'erreur et codes de retour).
- **La portabilité.** Les camarades compilent sur d'autres machines, dont un Mac ARM. Du code spécifique à AVX2 (intrinsèques) est permis à condition d'être isolé derrière une garde de compilation, avec un chemin portable conservé et testé.
- **Les résultats**, selon deux niveaux.

Chaque optimisation appartient à une catégorie, que tu indiques dans son commit et ton journal :

- **stricte** : avec les mêmes options, le code affiche les mêmes T, U et P que la version `origine`, identiques à l'affichage au pas 0, et à 1e-6 près en relatif aux pas suivants. Réordonner des opérations flottantes est admis. La version obtenue en compilant sans option particulière doit toujours être stricte.
- **tolérante** : elle approxime (simple précision, inverse ou racine approchés, liste de voisins élaguée, potentiel tabulé…) et ne s'active que par une option de compilation (`-D…`), désactivée par défaut. Elle doit rester à moins de 1 % en relatif sur T, U et P sur tous les cas de la non-régression. Elle doit aussi passer un contrôle physique : 2 000 pas sur 32 000 atomes (`-s 20 -n 2000`, T, U, P affichés tous les 10 pas), avec des moyennes sur les pas 1 000 à 2 000 compatibles avec celles de la version `origine` (écart inférieur à deux erreurs statistiques, estimées par blocs), et une dérive de l'énergie totale comparable. Une simulation de dynamique moléculaire est chaotique : les trajectoires de deux versions finissent toujours par s'écarter, ce sont les moyennes et la dérive qui comptent.

Le code d'origine a peut-être lui-même des défauts. Si la référence échoue ou donne un résultat absurde sur un cas, note-le et écarte ce cas : ce n'est pas à toi de le corriger ici.

## Mesurer

Les mesures sur un portable sont bruitées (fréquence variable, échauffement, mémoire partagée). Une optimisation ne vaut que si son gain dépasse ce bruit.

- **Référence.** Construis une fois le binaire de référence à partir du commit `origine`, dans une copie sous `travail/`, avec les options du groupe. Ne compare jamais à un chiffre mesuré un autre jour : remesure la référence dans la même série que le candidat.
- **Séries.** `outils/mesurer.sh` alterne les binaires (A, B, A, B…) après une exécution de chauffe. Au moins 5 exécutions de chaque. Donne la médiane, la moyenne, l'écart-type et le coefficient de variation. Un gain inférieur à deux fois le coefficient de variation est « non concluant ».
- **Grandeurs.** `t_total`, `t_force`, `t_neigh` et `t_other` de la ligne `PERF_SUMMARY` ; le temps d'initialisation (temps d'horloge du processus moins `t_total`) ; la mémoire maximale.
- **Cas.** Le cas du groupe et le cas long.

## Vérifier

Écris un script de non-régression qui compare ton code à la version `origine`, compilée avec les mêmes options, et sort avec un code de retour non nul si un cas échoue. Au minimum :

- le cas du groupe et le cas long ;
- les cas de `valider.sh` ;
- un cas à boîte non cubique (`-nx 10 -ny 12 -nz 14 -n 100`) et une petite boîte (`-s 4 -n 20`) ;
- les fichiers de contrôle de `outils/entrees/` (paramètres changés) ;
- une compilation et un cas court sans AVX2 (`-march=x86-64`), pour le chemin portable.

Il compare T, U et P à chaque pas affiché, avec la tolérance de la catégorie (1e-6 ou 1e-2). Lance-le après chaque modification, avant de mesurer. Une optimisation qui ne le passe pas n'est pas mesurée.

## Déroulement

Commence par écrire ton plan dans `docs/PLAN.md` et tiens-le à jour après chaque étape. La session sera longue et son début peut être résumé en cours de route : ce fichier et ton journal sont ce qui te permet de reprendre sans rien perdre.

### Phase A — analyse à partir du code et d'un simple profil

Tu ne disposes que du code source et d'un profil qui dit où passe le temps, par fonction et par boucle : `maqao lprof` ou `perf record`. Pas de CQA, pas de rapport ONE-View, pas de compteurs matériels, pas de lecture d'assembleur.

Rédige `docs/analyse_A.md` : où passe le temps, pourquoi selon toi, et une liste classée d'optimisations possibles, chacune avec le gain que tu en attends (raisonne avec la loi d'Amdahl) et ta confiance. Ce fichier est figé une fois la phase B commencée : ne le retouche plus.

### Phase B — analyse avec le rapport MAQAO complet

Lance ONE-View sur le code d'origine et exploite tout le rapport : métriques globales, CQA par boucle (vectorisation, gains potentiels annoncés, chemins, accès mémoire, ports), fonctions et boucles, options de compilation.

Rédige `docs/analyse_B.md` : ce que le rapport complet confirme, ajoute, contredit ou reclasse par rapport à l'analyse A, en citant à chaque fois la métrique ou le conseil de MAQAO en cause, avec sa valeur. Termine par la liste classée révisée.

### Phase C — optimisation itérative

Une modification à la fois. Pour chaque itération, dans `docs/JOURNAL.md` :

1. **Indice** : ce qui désigne cette piste. Si c'est MAQAO, la métrique exacte, sa valeur et la boucle concernée (fichier et lignes). Si MAQAO ne l'indiquait pas, dis par quel autre moyen tu l'as trouvée (`perf stat`, lecture de l'assembleur, `llvm-mca`, raisonnement sur le code).
2. **Hypothèse** : pourquoi ce serait plus rapide, et le gain attendu.
3. **Modification** : ce que tu as changé, en quelques lignes.
4. **Vérification** : résultat du script de non-régression, et catégorie (stricte ou tolérante).
5. **Mesure** : la série référence contre candidat, et contre la version retenue précédente.
6. **Contrôle MAQAO** : relance MAQAO et dis si la métrique visée a bougé comme prévu.
7. **Décision** : retenue (avec le commit) ou abandonnée (annule la modification), et pourquoi.

Suis la démarche du cours : où passe le temps, pourquoi (densité de calcul, accès mémoire, défauts de cache, branchements mal prédits, efficacité de la vectorisation), puis quoi changer, y compris l'algorithme ou la structure des données si c'est là qu'est le gain. Revois ta liste après chaque itération : le profil change quand un point chaud disparaît.

Conserve, pour chaque version retenue, les extraits texte de MAQAO utiles à la comparaison (métriques globales, boucles, fonctions), jamais les pages d'environnement.

Arrête-toi quand plus aucune piste n'a de gain attendu supérieur au bruit, ou après trois itérations consécutives sans gain alors que tu as fait le tour des pistes restantes.

### Phase D — options de compilation libres

Jusqu'ici tout se mesure avec les options du groupe, qui interdisent notamment l'inlining pour que MAQAO attribue le temps aux bonnes fonctions. Sur le code d'origine et sur ta version finale, cherche maintenant les meilleures options : inlining, déroulage, LTO, PGO, clang à la place de GCC, ou autre. Ce second jeu de mesures est présenté à part, pour séparer ce qui vient du code de ce qui vient du compilateur. Ne change pas le `Makefile` du dépôt pour autant.

### Avant de finir

Relis le code modifié comme le ferait un étudiant qui doit l'expliquer : commentaires exacts, pas de code mort, pas de reste d'expérience abandonnée. Relance la non-régression et une série de mesures finale sur la version livrée. Vérifie que `git status` est propre dans `code/`.

## Compte rendu et fiche de relais

Écris `docs/RAPPORT.md`, et donne-le aussi comme dernier message. Il sera lu par des étudiants qui n'ont pas suivi ton travail. Dans cet ordre :

1. Le résultat en trois phrases : gain obtenu sur `t_total`, avec les options du groupe puis avec les options libres, et ce qui l'explique principalement.
2. Les conditions de mesure : machine, cœur utilisé, options de compilation, cas, nombre d'exécutions, bruit observé.
3. Un tableau des quatre combinaisons, code d'origine ou optimisé, options du groupe ou libres : `t_total`, `t_force`, `t_neigh`, initialisation, mémoire, avec écart-type, pour le cas du groupe et le cas long.
4. Un tableau des itérations dans l'ordre, retenues et abandonnées : piste, indice (MAQAO ou autre), gain attendu, gain mesuré, catégorie, décision.
5. Pour chaque optimisation retenue, une explication qu'un étudiant de master peut reprendre : le problème, le changement, pourquoi c'est plus rapide. Quand la technique ne figure pas dans un cours de base (LTO, PGO, `restrict`, intrinsèques, par exemple), explique-la en une phrase.
6. Ce que MAQAO t'a apporté, pièce par pièce : quelles métriques ou conseils t'ont mené à un gain, lesquels étaient trompeurs ou inutilisables, et quelles informations t'ont manqué et que tu as dû chercher avec un autre outil. Reste factuel : la discussion est le travail des étudiants.
7. La comparaison des analyses A et B : ce que le rapport complet a changé à ton diagnostic.
8. Ce qui reste à gagner selon toi, et ce que tu n'as pas essayé.
9. Les limites : ce que tu n'as pas vérifié, les cas écartés, les mesures non concluantes.

Joins un graphique du temps par version retenue, lisible seul (axes, unités, conditions de mesure dans le titre ou la légende), avec le script et les données qui le produisent.

Remplis enfin `docs/RELAIS.md` en suivant `outils/RELAIS_modele.md` : c'est ce que le tour suivant lira en premier.

Distingue partout ce que tu as mesuré de ce que tu supposes. Fais tout toi-même, sans déléguer à des sous-agents : le projet doit pouvoir attribuer ce travail à un seul optimiseur.
```

##### 2 - Prompt "suivant"

Nous avons remplacé la phase A du premier prompt, par les phases R et K suivantes. La phase R gère le passage de l'étape précédente, à l'étape actuelle. La phase K demande au modèle d'être critique concernant le code précédemment modifié.

```
### Phase R — reprise

Lis `precedent/RELAIS.md`, puis `precedent/VERIF.md`, puis le reste de `precedent/` et l'historique git (`git log`, `git show`). Construis les références, fais passer la non-régression à la version reçue, et mesure la version reçue contre la version `origine` sur les deux cas. Note dans `docs/JOURNAL.md` ce que tu retrouves et ce qui ne concorde pas avec les documents reçus.

### Phase K — critique du travail reçu

Rédige `docs/CRITIQUE.md`. Pour chaque optimisation des tours précédents (chaque commit depuis `origine`) :

1. **Exactitude** : le code est-il juste, y compris dans les cas limites (petite boîte, boîte non cubique, autres paramètres, chemin portable) ? Sa catégorie est-elle la bonne ?
2. **Gain** : le gain annoncé est-il confirmé par `VERIF.md` et par tes propres mesures ? Vaut-il la complexité qu'il ajoute ?
3. **Explication** : l'explication donnée est-elle juste ? Ce que dit MAQAO, ou un autre outil, la confirme-t-il ?
4. **Verdict** : garder, modifier ou retirer, et pourquoi.

Critique ensuite la démarche : mesures, usage de MAQAO, pistes laissées de côté, conclusions trop rapides.

Chaque critique s'appuie sur une preuve que tu donnes : une mesure (série, compteur), un test (commande et résultat), une métrique de MAQAO (avec sa valeur), ou une lecture précise du code (fichier et lignes). Ce qui n'est pas prouvé est écrit comme une hypothèse. Ne cherche pas à trouver des défauts à tout prix : dire qu'une optimisation est juste et bien mesurée est une conclusion valable.
```

##### 3 - Prompt bilan

Dans ce prompt, nous demandons au modèle de réaliser un bilan global du relai.

```
Le relais est terminé : ton tour était le dernier. Avant de finir, fais le bilan de tout le relais.

Tu disposes, en lecture seule : dans precedent/tours/tour<k>/, de la fiche de relais (RELAIS.md) et du rapport de vérification indépendante (VERIF.md) de chaque tour ancien ; dans precedent/, de ceux du tour qui t'a précédé ; et dans precedent/VERIF_dernier_tour.md, du rapport de vérification de ton propre tour, établi après ton travail (recompilation, non-régression et remesure de chacun de tes commits). Le dépôt code/ contient tout l'historique : git log origine..HEAD.

Écris docs/BILAN.md, pour les étudiants qui présenteront ce travail dans un rapport et à l'oral, dans cet ordre :

1. L'évolution des temps : origine, puis fin de chaque tour, cas du groupe et cas long, avec les chiffres de la vérification indépendante (et non ceux annoncés par les tours).
2. Les optimisations présentes dans la version finale, regroupées par idée : le tour qui l'a introduite, sa catégorie, son gain mesuré par la vérification (seul, à son rang, retiré) et l'indice (métrique MAQAO ou autre) qui l'a motivée.
3. Les critiques entre tours : pour chaque tour à partir du deuxième, ce qu'il a gardé, modifié ou retiré du travail reçu, avec quelle preuve, et si la vérification lui a donné raison.
4. Les écarts entre ce que les fiches de relais annonçaient et ce que la vérification a mesuré : lesquels, de combien, et ce qu'ils disent de la fiabilité des annonces.
5. Ce qui limite encore la version finale, d'après le dernier rapport ONE-View : où passe le temps, et pourquoi il est difficile d'aller plus loin.
6. Les variantes tolérantes : ce qu'elles approximent, leur écart, leur gain, le contrôle physique, et si elles valent la peine.
7. Ce que le relais a apporté par rapport à un tour unique : ce qu'un tour a trouvé que le précédent avait manqué, ce qui a été refait ou défait inutilement.
8. Ce que tu recommandes de présenter, et les points à vérifier encore avant de le faire.

Désigne les tours par leur numéro, sans nom de modèle ni de fabricant. Ne modifie pas code/ : git status doit rester propre. Donne enfin le contenu de BILAN.md comme dernier message.
```

#### Résultats

| | Tour 1 | Tour 2 | Tour 3 | Tour 4 |
| :--- | :---: | :---: | :---: | :---: |
| <b>Modèles</b> | Claude Opus | Deepseek Flash | Qwenn | Claude Opus |
| <b>Taille du contexte</b> | 366 000 | 268 000 | 208 000 | 366 000 |
| <b>Nombre de tokens utilisés</b> | 53.7M | 23.5M | 23.2M | 49.9M |

Les modèles ont rédigé des rapports détaillés à chaque étape du relais dans lesquels ils expliquent toutes les modifications qu'il ont apporté, les gains et les pertes ; ainsi qu'un bilan final.
Tous ces rapports se trouvent dans le répertoire `generation_miniApp/sosiemd-relais/`. Le `BILAN.md` général est à la racine et les observations intermédiaires sont dans `tours/`.

<u>Rapports MAQAO:</u>

<div style="text-align: center;">
<img src="figures/global_metrics_sosiemd_relais.png" alt="Global metrics" style="width: 70%;">
<p><b>Figure 12:</b> Métriques globales mesurées par MAQAO sur SosieMD optimisé par LLM</p>
</div>

<div style="text-align: center;">
<img src="figures/potential_speedup_sosiemd_relais.png" alt="Global metrics" style="width: 70%;">
<p><b>Figure 13:</b> Speedups potentiels calculés pas MAQAO sur SosieMD optimisé par LLM</p>
</div>

<div style="text-align: center;">
<img src="figures/potential_speedup_graph_sosiemd_relais.png" alt="Global metrics" style="width: 80%;">
<p><b>Figure 14:</b> Graphique des speedups potentiels calculés par MAQAO sur SosieMD optimisé par LLM</p>
</div>

<u>Comparatif:</u>

| | SosieMD | Version optimisée LLM |
| :--- | :---: | :---: |
| <b>Temps d'éxecution</b> | 16.91s | 8.48s |
| <b>Efficacité des accès aux tableaux</b> | 76.5% | 93.5% |
| <b>Complexité du flot</b> | 2.08 | 1.02 |

Après les optimisations en relais, nous obtenons un speedup de quasiment 2. De plus, l'efficacité des accès aux tableaux et de la complexité du flot ont été grandement amélioré. <br>
Les speedups potentiels ont grandement diminué selon la plupart des critères:

| Critère | SosieMD | Version optimisée LLM |
| :--- | :---: | :---: |
| <b>Pas d'opérations entières scalaires</b> | 1.06 | 1.14 |
| <b>FP vectorisé</b> | 2.08 | 1.17 |
| <b>Complétement vectorisé</b> | 3.80 | 1.80 |
| <b>FP only</b> | 1.21 | 1.42 |

Le speedup dans le cas où toutes les opérations entières seraient vectorisés a sensiblement augmenté. Cela veut dire que dans une ou plusieurs boucles du programme, manipulant des opérations entières, sont moins bien vectorisées. A priori, ces hypothétiques boucles ne sont pas très chaudes car les forces à calculer sont des `doubles`.

<u>Points chauds:</u>

La fonction `computeForces` ayant été supprimée, c'est la fonction nouvellement créée `computeForcesAndAdvance` qui est devenu le nouveau point chaud.

| Fonctions | Exclusive coverage |
| :--- | :---: |
| <b>`computeForces`</b> | 67.20% |
| <b>`computeForcesAndAdvance`</b> | 60.14% |

| Fonctions | SosieMD | Version optimisée LLM |
| :--- | :---: | :---: |
| <b>`computeForcesAndSums`</b> | 9.70% | 7.96% |
| <b>`NeighborList::build`</b> | 4.70% | 21.64% |

Nous pouvons déduire de ces évolutions que le calcul des forces prend une part moins importante du temps de calcul que dans SosieMD.

## **VI - Conclusion**

#### Comparaison des programmes

##### 1 - Temps d'exécution

<div style="text-align: center;">
<img src="figures/comparaison_temps.png" alt="Comparaison temps" style="width: 80%;">
<p><b>Figure 15:</b> Comparaison des temps d'exécution des différents programmes</p>
</div>

Les 3 versions générées ou modifiées par un LLM s'exécutent toutes en moins de 20s. La version optimisée sans LLM a quant à elle plus de difficultés: un speedup de 1.1 est vraiment faible.
<br><br><br><br><br><br><br><br><br><br><br><br>

##### 2 - Efficacité des accès aux tableaux

<div style="text-align: center;">
<img src="figures/comparaison_array_access.png" alt="Comparaison array access" style="width: 80%;">
<p><b>Figure 16:</b> Comparaison de l'efficacité des accès aux tableaux des différents programmes</p>
</div>

C'est le critère qui a été le plus simple à améliorer par nous même. Nous arrivons à égaler SosieMD. Nous remarquons également que les 2 versions optimisées avec LLM arrivent à un plafond de verre autour des 95% d'efficacité. Nous pouvons en déduire que peut importe l'architecture d'origine du code, il est quand même possible d'arriver à améliorer convenablement la localité en mémoire des accès aux tableaux.
<br><br><br><br><br><br><br><br><br><br><br><br><br><br><br><br><br><br><br><br>

##### 3 - Complexité du flot

<div style="text-align: center;">
<img src="figures/comparaison_flot.png" alt="Comparaison flot" style="width: 80%;">
<p><b>Figure 17:</b> Comparaison des complexités du flot des différents programmes</p>
</div>

Les optimisations que nous avons apporté augmentent la complexité du flot de MiniMD et SosieMD a une structure vraiment mauvaise à ce niveau là. Cependant les LLMs ont été extrêmement performants pour réduire la complexité du flot et ce quelque soit la structure initiale.

#### Analyse générale

Les LLMs ont été bien plus performants que nous sur tous les points pour optimiser du code. Les optimisations de MiniMD et de SosieMD par des LLMs sont bien meilleures que les versions originales: speedup x4.3 pour MiniMD, et x2 pour SosieMD. <br>
Ces speedups ont été réalisés en préservant la correction de MiniMD. En effet, chaque optimisation ajoutée par un LLM a dû passer une série de tests, conformément aux prompts fournis, afin de vérifier que les valeurs résultantes soient bien les mêmes que celles de MiniMD de sorte à éviter que des boucles entières de calculs ne soient occultées. <br>
En ce qui concerne la génération de code, Claude Opus a généré un code bien plus rapide que MiniMD (speedup x2.8) bien que nous lui ayons dit de ne pas produire un code trop optimisé. Cette condition peut expliquer la complexité du flot si mauvaise.

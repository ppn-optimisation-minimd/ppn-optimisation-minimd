# Analyse MAQAO de la version reçue (phase B)

Source : ONE-View `-R1` sur la version reçue (`travail/bin/recu`), cas long
(`-i outils/entrees/in.param_analyse -s 100 -n 60`), CPU 6, uarch RAPTOR_LAKE
annoncée ; dossier `travail/maqao/ov_recu`, extraits `docs/maqao/recu/`. Ce
document décrit l'état de la version **reçue** (avant mes optimisations) et la
liste de pistes qui en découle ; il est figé au début de la phase C.

## 1. Où passe le temps

Temps applicatif profilé : 12,34 s ; 97,1 % dans les boucles ; 93,0 % dans les
boucles internes. `application_time` 12,35 s, cohérent avec `t_total` mesuré
(11,2-11,3 s) plus l'initialisation.

Par fonction (temps inclusif, `lprof_functions.csv`) :

| Fonction | Temps inclusif | Part |
|---|---|---|
| `computeForces` | 9,16 s | 69,9 % |
| `NeighborList::build` | 2,01 s | 15,3 % |
| `main` (intégration en ligne) | 1,02 s | 7,8 % |
| `computeForcesAndSums` | 0,37 s | 2,8 % |
| `createSystem` | 0,13 s | 1,0 % |

Par boucle (`expert_loops.csv`, triée par couverture) :

| Boucle | Code | Couverture | Cycles CQA | Vectorisation | Goulet annoncé |
|---|---|---|---|---|---|
| 21 | `force.cpp:140-160` (paires intérieures AVX2) | 66,5 % | 12,83 | 95,8 % | FMA/multiply (P0/P1/P5 à 12,8) |
| 40 | `neighbor.cpp:185-203` (`findAmong` AVX2) | 7,5 % | 7,50 | 91,7 % | « aucun » ; 1.07x par le scalaire entier |
| 14 | `main.cpp:48` + `vec3.hpp:15` (intégration) | 6,7 % | 8,00 | 100 % | écriture en cache/RAM (store) |
| 20 | `force.cpp:199-209` (paires de bords AVX2) | 3,7 % | 18,50 | 98,3 % | « aucun » ; 1.32x par le scalaire entier |
| 23 | `force.cpp:140-160` (forces + sommes) | 2,8 % | 16,17 | 96,6 % | FMA |
| 42 | `neighbor.cpp:265` | 1,3 % | 8,50 | 0 % | — |
| 46 | `neighbor.cpp:107-110` | 1,0 % | 6,08 | 1,5 % | — |

Métriques globales : `speedup_if_fully_vectorised` 1,10, `speedup_if_FP_only`
1,33, `array_access_efficiency` 65,7 %, `flow_complexity` 1,008 (bon). Les
compteurs DRAM valent 0 (non collectés en `-R1`).

## 2. Pourquoi (diagnostic)

- **Boucle 21.** 68 uops pour 4 paires, 1 chemin, 100 % vectorisée. Pression des
  ports : P0 12,70, P1 13,84, P5 13,85 (P2/P3 chargements 5,0, P4 magasins 2,5).
  P5 porte les 7 mélanges de la transposition et les 4 diffusions des facteurs
  (11 uops) ; P0/P1 portent les multiplications/FMA. Le diviseur n'est pas un
  goulet de débit (micro-mesure : ~1,2 cycle par `vdivpd` 256 bits, 8 chaînes
  indépendantes). `llvm-mca` (modèle `arrowlake`) sur l'assembleur réel donne
  19,2 cycles/itération, soit l'ordre de grandeur mesuré (65 G cycles pour
  ~2,37 G groupes ≈ 19-20 cycles). Le CQA de MAQAO (12,83) modélise la ressource
  seule, pas les dépendances ni la mémoire.
- `perf stat --topdown` (version reçue, 10 pas) : backend 53,1 % dont
  **core-bound 34,1 %** et **memory-bound 18,6 %**, retiring 41,4 %,
  front-end 3,5 %, bad-speculation 2,0 %. Détails : 1,55 G défauts L1 (3,1 % des
  50,4 G chargements), 82 M défauts LLC. La boucle est donc surtout limitée par
  les ports (FMA + mélanges), avec une part mémoire secondaire.
- **Boucle 14 (intégration).** 100 % vectorisée, CQA 8 cycles ; 512 octets lus et
  512 écrits par itération (déroulée ×2). `t_other` ≈ 62 Go/s : proche de la
  bande passante mémoire d'un cœur. Rien à gagner sans réduire les octets.
- **Boucle 40 (`findAmong`).** 7,5 cycles pour 4 candidats, goulet « aucun ».
  Elle balaie ~150 candidats par atome pour en retenir ~38 : c'est le volume,
  pas les µops, qui coûte.
- **Boucle 20 (bords).** 18,5 cycles par groupe de 4 paires, mais seulement 2,7 M
  paires au total (0,2 % de la liste) ; lectures des faces opposées hors cache.

## 3. Pistes classées (gain attendu sur `t_total`, options du groupe)

Estimation par la loi d'Amdahl sur les parts de temps ci-dessus ; le gain
attendu sur la boucle visée est indiqué entre parenthèses.

| # | Piste | Gain attendu | Confiance | Base |
|---|---|---|---|---|
| 1 | **Réduire les µops de la boucle 21** : garder `f[i]` dans un registre (un chargement + un magasin par groupe en moins) | −2 à −5 % (boucle −5 à −8 %) | moyenne | 3 uops/68 ; dép. mémoire `f[i]`/groupe |
| 2 | **Liste élaguée (tolérante)** : peau réduite, ~6 % de paires en moins | −2 à −5 % (t_force −3 à −6 %) | moyenne | 29 % des paires de la liste hors coupure au build |
| 3 | **Moins de candidats dans `findAmong`** (élaguer les cellules du demi-voisinage hors de portée) | −1 à −4 % (t_neigh −8 à −25 %) | faible | 150 candidats/atome pour 38 retenus ; cellules de 1,4 pour rc 2,8 |
| 4 | **Réduire le scalaire entier de la boucle 21** (indices en décalage d'octets) | −1 à −2 % | faible | CQA « 1.05x by removing scalar integer » |
| 5 | **Intégration** : réduire les octets (vitesses en simple précision, tolérante) | −0,5 à −1,5 % | faible | 62 Go/s, limité bande passante |
| 6 | **Options libres** (inlining, LTO, PGO, clang) | 0 à −2 % | faible | précédent tour : rien sur la version livrée ; à revérifier |
| 7 | **Reconstruire la liste moins cher** au-delà de `findAmong` (tri, préparation) | −0,5 à −1 % | faible | boucles 42/46/45/31 ~4 % cumulés |

Pistes écartées d'emblée : localité / ordre des cellules (déjà écartée au tour 1,
`tma_l2_bound` 0,3 %, `tma_l3_bound` 1,8 %), parallélisme (hors sujet),
algorithme de liste complète (double le nombre de divisions), SoA avec
`gather` (micro-mesure : ~4-5 cycles par `vgatherdpd`, plus lent que 4
chargements + transposition).

## 4. Ce que MAQAO ne donne pas

Pas de compteurs matériels en `-R1` (ni défauts de cache, ni erreurs de
prédiction, ni trafic DRAM), pas de vue temporelle, pas de modèle Arrow Lake
(« Current model is not handled (0xc6) »), pas de modélisation des dépendances
mémoire. Les ports et cycles CQA sous-estiment la boucle 21 (12,83 contre 19-20
mesurés) : ils servent à comparer des versions, pas à prédire un temps.

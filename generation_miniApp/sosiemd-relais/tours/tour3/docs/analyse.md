# Analyse MAQAO de la version reçue (phase B)

Source : ONE-View `-R1` sur la version reçue (`travail/bin/recu`), cas long
(`-i outils/entrees/in.param_analyse -s 100 -n 60`), CPU 6, uarch RAPTOR_LAKE
annoncée ; dossier `travail/maqao/ov_recu`, extraits `docs/maqao/recu/`. Ce
document décrit l'état de la version **reçue** (avant mes modifications) et la
liste de pistes qui en découle ; il est figé au début de la phase C.

## 1. Où passe le temps

Temps applicatif profilé : 12,22 s ; 97,1 % dans les boucles ; 92,6 % dans les
boucles internes. `application_time` 12,23 s, cohérent avec `t_total` mesuré
(11,09 s) plus l'initialisation (1,02 s).

Par fonction (temps inclusif, `lprof_functions.csv`) :

| Fonction | Temps inclusif | Part |
|---|---|---|
| `computeForces` | 8,51 s | 69,6 % |
| `NeighborList::build` | 1,97 s | 16,2 % |
| `main` (intégration en ligne) | 0,87 s | 7,1 % |
| `computeForcesAndSums` | 0,35 s | 2,9 % |
| `createSystem` | 0,15 s | 1,2 % |
| `__memcpy_avx_unaligned_erms` (exclusif, `neighbors.insert`) | 0,055 s | 0,45 % |

Par boucle (`expert_loops.csv`, triée par couverture) :

| Boucle | Code | Couverture | Cycles CQA | Vectorisation | Goulet annoncé |
|---|---|---|---|---|---|
| 22 | `force.cpp:148-165` (paires intérieures AVX2) | 65,4 % | 12,67 | 97,8 % (effic. 90,6 %) | FMA/multiply ; 1,06× par le scalaire entier ; 11 mélanges port unique |
| 42 | `neighbor.cpp:185-203` (`findAmong` AVX2) | 7,9 % | 7,50 | 91,7 % | « aucun » ; 1,18× par le scalaire ; 2 accès indirects |
| 14 | `main.cpp:48` + `vec3.hpp:15` (intégration) | 7,1 % | 8,00 | 100 % | écriture (store) |
| 20 | `force.cpp:205-215` (paires de bords AVX2) | 3,4 % | 18,50 | 98,3 % | « aucun » ; 1,32× par le scalaire |
| 25 | `force.cpp:148-165` (forces + sommes, pas affichés) | 2,7 % | 16,00 | 98,2 % | FMA |
| 48 | `neighbor.cpp:107-110` (`std::fill` de `f` dans `build`) | 1,3 % | 6,08 | 1,5 % | 6,25× si vectorisée ; 3,84× sans scalaire |
| 44 | `neighbor.cpp:265-266` (préparation des rangées) | 1,0 % | 8,50 | 0 % | 8,00× sans scalaire |

Métriques globales : `speedup_if_fully_vectorised` 1,13, `speedup_if_FP_only`
1,32, `array_access_efficiency` 72,2 %, `speedup_if_clean` 1,09,
`flow_complexity` 1,009 (bon). Les compteurs DRAM valent 0 (non collectés en
`-R1`).

## 2. Pourquoi (diagnostic)

- **Boucle 22 (noyau de forces).** 40 FMA détectés, 1 chemin, 97,8 % vectorisée,
  43 % du pic (10,42 sur 24 FLOP/cycle). CQA : « performance limitée par les
  FMA/multiplications FP », 12,67 cycles/itération, 1,06× si on retire le
  scalaire entier, 1,15× par « appariement parfait » des FMA. Diagnostic :
  1 instruction coûteuse FP (le diviseur), 4 accès à pas non unitaire
  (`x[j]`/`f[j]` dispersés), 11 instructions de mélange port unique
  (transposition + diffusions).
- **Mesure réelle de la boucle 22** : 158 017 072 entrées de liste par
  évaluation = 39 504 268 groupes de 4 paires ; cas long, 60 évaluations,
  `t_force` = 8,588 s → **19,1 cycles par groupe mesurés** contre 12,67 selon
  CQA. L'écart de 6,4 cycles n'est ni le diviseur (micro-mesure : 0,71 cycle
  par `vdivpd` 256 bits, 8 chaînes indépendantes — le modèle CQA le surévalue à
  8) ni les ports seuls : `perf stat` (2 pas) donne 5,30 G chargements L1,
  96 M défauts (1,8 %), 8,4 M défauts LLC, soit **1,22 défauts L1 par groupe**.
  Les accès `x[j]`/`f[j]` dispersés ont une distance de réutilisation qui
  déborde la L1 (48 Ko) : la fenêtre d'une cellule et de ses 26 voisines
  (~3 300 atomes, ~400 Ko pour `x`+`f`) ne tient pas. C'est un goulot
  structurel de la formulation en paires d'atome avec accumulation dans `f`.
- **Coût de l'écriture `f[j]`** (diagnostic exp2, ne passe pas la physique) :
  retirer les 8 opérations mémoire `f[j]` par groupe accélère `t_force` de
  17 % (0,434 → 0,362 s sur 3 pas) ; l'écriture dispersée `f[j]` vaut ~3,2
  cycles par groupe. Deux tentatives de masquage de la latence ont échoué
  (phase C) : prefetch logiciel (−2,1 %) et hoist des lectures (−2,0 %).
- **Boucle 14 (intégration).** 100 % vectorisée, CQA 8 cycles ; ~62 Go/s
  calculés : proche de la bande passante d'un cœur. Rien à gagner sans réduire
  les octets.
- **Boucle 42 (`findAmong`).** 7,5 cycles pour 4 candidats, « aucun goulet » ;
  ~150 candidats par atome pour ~38 retenus : c'est le volume qui coûte, pas
  les µops.
- **Boucle 20 (bords).** 18,5 cycles par groupe, mais peu de paires au total ;
  lectures des faces opposées hors cache.
- **Boucles 48/44 (build).** `std::fill` de `f` (1,3 %, vectorisation 1,5 %) et
  préparation des rangées (1,0 %, scalaire) : ~2,3 % cumulés, faibles gains
  possibles mais code fragile.

## 3. Pistes classées (gain attendu sur `t_total`, options du groupe)

Estimation par la loi d'Amdahl sur les parts ci-dessus ; le gain attendu sur la
boucle visée est entre parenthèses.

| # | Piste | Gain attendu | Confiance | Base |
|---|---|---|---|---|
| 1 | **Boucle 22 : formulation cell-pair** (accumulation par paires de cellules, fenêtre 2 cellules ≈ 16 Ko dans la L1) | −10 à −20 % (t_force −30 %) | moyenne | 19,1 vs 12,67 cycles ; 1,22 défauts L1/groupe ; fenêtre 400 Ko > L1 |
| 2 | **Sauter les groupes entièrement hors coupure** (stricte) | −0,5 à −1 % | faible | calibration : 1,40 % des groupes hors coupure (liquide) ; sans réordonnancement de la liste |
| 3 | **Moins de candidats dans `findAmong`** (découpage sphérique par atome) | −1 à −3 % (t_neigh −8 à −20 %) | faible | 150 candidats/atome pour 38 retenus ; le tour 2 a montré que changer la taille de cellule coûte cher |
| 4 | **`f[j]` : prefetch / hoist / simple précision** | 0 (toutes tentées, négatives ou hors spec) | — | phase C : prefetch −2,1 %, hoist −2,0 % ; float écarté (pas de réduction FMA) |
| 5 | **Réduire le scalaire entier de la boucle 22** (indices en décalage d'octets) | −0,5 à −1 % | faible | CQA 1,06× ; le tour 2 l'a listé sans l'essayer |
| 6 | **Intégration : vitesses en simple précision** (tolérante) | −0,5 à −1,5 % | faible | 62 Go/s, limité bande passante |
| 7 | **Options libres** (inlining, LTO, PGO, clang) | 0 à −2 % | faible | phase D de ce tour : neutre à défavorable sur la version livrée |
| 8 | **`std::fill` de `f` vectorisé / préparation des rangées** | −0,5 à −1 % | faible | boucles 48/44, 2,3 % cumulés |

Pistes écartées d'emblée : localité / ordre des cellules (déjà écartée au tour
1), parallélisme (hors sujet), algorithme de liste complète (double le nombre
de divisions), SoA avec `gather` (micro-mesure : ~4-5 cycles par `vgatherdpd`,
plus lent que 4 chargements + transposition).

## 4. Ce que MAQAO ne donne pas

Pas de compteurs matériels en `-R1` (ni défauts de cache, ni erreurs de
prédiction, ni trafic DRAM), pas de vue temporelle, pas de modèle Arrow Lake
(« Current model is not handled (0xc6) ») : les ports et cycles CQA sont ceux
d'un Raptor Lake, indicatifs. Le CQA de la boucle 22 (12,67) sous-estime le
coût réel (19,1 mesurés) car il ne modélise ni les dépendances mémoire ni la
latence des accès dispersés ; il sert à comparer deux versions, pas à prédire
un temps. Les compteurs `perf` et les micro-mesures ont fourni ce que MAQAO ne
donne pas (défauts L1/LLC, débit du diviseur, coût de `f[j]`).

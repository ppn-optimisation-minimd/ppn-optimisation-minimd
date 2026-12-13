# Analyse de la version reçue (phase B)

Version analysée : `recu` (`f646c8c`), options du groupe. Ce document est figé
au début de la phase C ; la suite est dans `JOURNAL.md`.

Sources :

- **[M]** ONE-View `-R1`, cas long (`-s 100 -n 60`), CPU 6, modèle Raptor Lake
  imposé (`outils/oneview.sh`) ; dossier `travail/maqao/ov_recu`, extraits
  texte dans `docs/maqao/recu/` (`boucles.txt`, `fonctions.txt`,
  `metriques_globales.txt`, `cqa_boucle_*.txt`, CSV bruts).
- **[P]** `perf stat` sur le banc de la boucle de forces
  (`travail/banc/banc.cpp` : cas du groupe amené à l'état liquide par 20 pas de
  dynamique, puis N évaluations de `computeForces` ; compteurs de N = 20 moins
  ceux de N = 0, soit 20 évaluations et 781 M groupes de 4 paires). Pour les
  métriques topdown de niveau 3, `perf stat -D 6000 -M TopdownL1,TopdownL2,
  TopdownL3` (comptage après l'initialisation, N = 60).
- **[µ]** micro-mesures sur le CPU 6 (`travail/micro/div.c`, `divlat.c`,
  `ports.c`, `ports2.c`).
- **[G]** `python3 docs/scripts/geometrie.py` (géométrie des cellules).

## 1. Où passe le temps

Temps profilé 12,21 s (dont 96,1 % dans des boucles, 91,6 % dans des boucles
internes) ; `t_total` mesuré 11,11 s et initialisation 1,03 s
([S:R_recu_origine], `JOURNAL.md`).

Par fonction ([M] `fonctions.txt`, temps inclusif) :

| Fonction | Part | Temps |
|---|---|---|
| `computeForces` (pas non affichés) | 69,7 % | 8,51 s |
| `NeighborList::build` (4 constructions : initiale + pas 20, 40, 60) | 15,4 % | 1,88 s |
| `main` (intégration en ligne) | 7,0 % | 0,85 s |
| `computeForcesAndSums` (pas 0 et 60) | 2,8 % | 0,35 s |
| `createSystem` (initialisation) | 0,9 % | 0,12 s |
| `__memcpy_avx_unaligned_erms` (`neighbors.insert`) | 0,8 % | 0,10 s |

Par boucle ([M] `boucles.txt`, `lprof_loops.csv`, temps exclusif) :

| Boucle | Code | Part | CQA (cycles/itér.) | Vectorisation | Ce que dit CQA |
|---|---|---|---|---|---|
| 22 | paires intérieures, `force.cpp:148-170` | 65,5 % | 12,67 (groupe de 4 paires) | 97,8 % | « limitée par les multiplications/FMA » ; P0 12,67, P1 12,50, P5 12,33 ; diviseur 8 ; front-end 10,67 ; 60 instructions |
| 42 | `findAmong` AVX2, `neighbor.cpp:185-203` | 7,0 % | 7,50 (4 candidats) | 91,7 % | front-end 7,50 ; « aucun goulet d'exécution » |
| 14 | intégration fusionnée, `main.cpp:43-50` | 6,9 % | 8,00 | 100 % | « limitée par les écritures (store) » |
| 20 | paires de bord, `force.cpp:208-216` | 3,6 % | 18,50 (4 paires) | 98,3 % | front-end 18,50 |
| 25 | paires intérieures avec sommes | 2,7 % | 16,00 | 98,2 % | FMA |
| 48 | `halfStencil` (`push_back` des intervalles), `neighbor.cpp:107-110` | 1,2 % | 6,08 | 1,5 % | 2 chemins ; nombreuses sauvegardes de registres en pile |
| 44 | `prepare` (écriture des indices), `neighbor.cpp:265-266` | 1,1 % | 8,50 | 0 % | ×8 si vectorisée |
| 33 | boucle par atome de `build` (`insert`, `resize`) | 1,1 % | 111,67 | 24 % | 1 000 012 chemins (MAQAO renonce à les énumérer) |
| 27, 47, 43, 40, 32, 53-55, 46, 30, 58 | reste de `build` (tri, repliement, copies) | 4,1 % cumulés | — | — | chacune ≤ 0,7 % |

Ordre de grandeur : la boucle de forces fait 70 % du temps, la construction
de liste 15 % (dont `findAmong` 45 %), l'intégration 7 %.

## 2. Pourquoi : chaque point chaud

### 2.1 Boucle 22 — paires intérieures (65,5 %)

**Ce que dit CQA** : 12,67 cycles par groupe de 4 paires, limité par les
FMA ; ports P0/P1/P5 chargés à égalité (12,3-12,7) ; diviseur 8 cycles ;
« 4 accès à pas non constant » ; gain possible 1,06× sans le scalaire entier,
1,15× par un meilleur appariement des FMA.

**Ce que donne la mesure** [P] :

| Grandeur | Valeur par groupe de 4 paires |
|---|---|
| cycles | **20,4** (3,71 ns) |
| µops émises (`uops_issued.any`) | 72,9 (60 instructions selon CQA : 4 `vsubpd` à adressage indexé sont décomposées, 5 copies de registres) |
| µops FP sur V0 / V1 / V2 / V3 (`fp_arith_dispatched`) | 8,64 / 8,71 / 3,14 / 3,19 |
| défauts L1 en lecture (`mem_load_retired.l1_miss`) | 0,49, dont 0,48 servis par la L2 |
| diviseur actif (`arith.fpdiv_active`) | 7,05 cycles |
| erreurs de prédiction | 0,068 (0,68 par atome : sortie de la boucle interne) |
| aliasing 4K (`ld_blocks.address_alias`), ordre mémoire (`machine_clears.memory_ordering`) | < 0,01 |

Topdown (comptage après l'initialisation) : *retiring* 42,7 %, *backend
bound* 50,2 % (*core bound* 42,0 %, *memory bound* 8,2 %), *bad speculation*
5,1 %, *frontend bound* 2,0 %.

**Le vrai modèle de ports** [µ] (ce que CQA, réglé sur Raptor Lake, ne
connaît pas) : sur ce cœur, multiplications, FMA et comparaisons passent sur
deux ports (V0, V1) ; additions, soustractions **et tous les mélanges**
(`vunpcklpd`, `vinsertf128`, `vperm2f128`, `vpermpd`, `vbroadcastsd`) sur deux
autres (V2, V3) ; les opérations logiques sur les quatre. Débit mesuré : 2
par cycle pour chaque famille ; 4 mélanges + 4 additions prennent autant que
8 additions (ports partagés), 4 mélanges + 4 multiplications autant que 4
(ports distincts). Le diviseur `vdivpd` ymm : latence 10,0 cycles, débit
3,57 cycles, occupation 7 cycles pour une division isolée.

Par groupe, la boucle demande donc ≈ 17 µops à V0/V1 (16 mul/FMA + 1
comparaison) et ≈ 17 à V2/V3 (6 additions/soustractions + 11 mélanges) :
**≈ 8,5 cycles par paire de ports**, et 9,1 cycles au débit d'allocation (8
µops par cycle). La mesure est de 20,4 : **aucun port n'est saturé** (V0/V1 à
43 %), la mémoire n'explique que 8 à 18 % des créneaux, le diviseur n'est
occupé que 35 % du temps et peut accepter une division toutes les 3,6 cycles
(la boucle en demande une toutes les 20).

**Diagnostic** : la boucle exécute 3,6 µops par cycle sur 8 possibles, sans
ressource d'exécution saturée. Une limite par la longueur des chaînes de
dépendance (≈ 70 cycles de latence par groupe : chargement, transposition,
r², division, facteur, diffusion, `fnmadd`) est plausible mais n'est pas la
seule : le pipeline logiciel (tête du groupe g+1 émise avant la queue du
groupe g, résultats identiques au bit, `travail/exp/sp/`) ne gagne que 1,5 %
sur le banc (3,71 → 3,66 ns par groupe). Les diagnostics par suppression des
tours précédents (`f[j]` −17 %, division −6 %, chaîne `f[i]` −3 %) montrent un
coût à peu près proportionnel au nombre de µops retirées. **Hypothèse** (non
démontrée, faute de compteurs d'occupation des files d'ordonnancement sur ce
cœur) : une ressource d'allocation (files d'attente de l'ordonnanceur ou
registres physiques vectoriels) se remplit des µops qui attendent la fin de la
chaîne. Conséquence pratique : **retirer des µops** de la boucle est le levier
le plus sûr ; réorganiser l'ordre ou la mémoire rapporte peu.

**Ce que CQA dit de faux ou d'inutilisable ici** : le goulet FMA (V0/V1 à
43 %) ; le diviseur à 8 cycles de débit (3,57 mesurés) ; « recompiler avec
`-march=alderlake` » (le binaire vise déjà `arrowlake-s`) ; « passer en SoA »
(les écritures `f[j]` dispersées l'interdisent sans transposition inverse).
Ce qui est juste et utile : le nombre d'instructions par groupe (60), la
liste des mélanges et la répartition des opérations, qui permettent de
reconstituer la charge réelle des ports avec le bon modèle.

**Mémoire** [G] : 119 cellules de 1,411 σ par axe, 2,37 atomes par cellule,
demi-voisinage de 63 cellules (≈ 150 candidats, 9,3 Ko pour `x`+`f`). Un atome
est relu par 13 rangées de cellules, soit une distance de réutilisation de
≈ 230 Ko : au-delà de la L1 (48 Ko), dans la L2 (3 Mo). D'où 0,49 défaut L1 par
groupe, servi par la L2 : coût modéré, ce que confirme *memory bound* 8 %.

### 2.2 Boucle 42 — `findAmong` (7,0 %)

CQA 7,50 cycles pour 4 candidats, limité par le front-end, « aucun goulet
d'exécution ». Mesure : 0,85 s pour 4 constructions de 4 M d'atomes, soit
53 ns ≈ 280 cycles par atome pour ≈ 150 candidats : **7,5 cycles par groupe de
4 candidats, exactement la valeur CQA**. Ici le modèle est juste. Le coût vient
du volume : 150 candidats balayés pour 38,8 voisins retenus (26 %) [G]. Le
réduire demande un découpage par atome (rangées et cellules hors de portée de
l'atome lui-même) dont le coût par atome (13 rangées à borner) est du même
ordre que le gain (≈ 60 candidats × 1,9 cycle) : estimation défavorable,
piste non prioritaire.

### 2.3 Boucle 14 — intégration (6,9 %)

CQA : 8 cycles par itération, 100 % vectorisée, « limitée par les écritures ».
L'itération, déroulée sur 4 atomes, lit et écrit 512 octets : par atome,
`f` est lu deux fois et `v` écrit deux fois (une écriture après chaque
`v += dt/2 f`), parce que le compilateur ne peut pas exclure que `v`, `f` et
`x` se chevauchent (assembleur de `cqa_boucle_14.txt`) ; ces accès doublés
restent dans la L1, le trafic mémoire réel est de 96 octets lus et 96 écrits
par atome. Mesure :
0,84 s pour 59 passes de 4 M d'atomes, 14 ms par passe pour 0,77 Go lus et
écrits : **≈ 55 Go/s, l'ordre du débit mémoire d'un cœur**. CQA (qui suppose tout en
L1) prédit 1,5 ms par passe ; il ne voit pas la limite réelle, et `-R1` ne
donne aucun compteur de trafic (`total_dram_read` = 0).

**Ce que montre la lecture du code** (`force.cpp:143-172`,
`neighbor.cpp:282-298`) : dans la liste intérieure, chaque voisin j d'un
atome i vérifie j > i (atomes triés par cellule, demi-voisinage
lexicographiquement positif, premier intervalle commençant à i + 1 ; les paires
qui traversent un bord vont dans `imagePairs`). Donc, une fois la liste de i
parcourue, plus aucune paire intérieure ne touche `f[i]` ni `x[i]`. Si les
paires de bord sont calculées *avant* les paires intérieures, la force de i est
complète à la fin de sa liste, et l'intégration de i (fin du pas puis début du
suivant) peut être faite à ce moment-là, sur des données déjà dans le cache :
la passe séparée disparaît.

### 2.4 Autres boucles

- **Boucle 20** (paires de bord, 3,6 %) : 18,5 cycles pour 4 paires selon CQA
  (contre 12,67 pour les paires intérieures) : deux lectures-écritures
  dispersées par paire. ≈ 2 % des paires ; pas de levier évident.
- **Boucle 25** (forces et sommes aux pas affichés, 2,7 %) : même noyau, plus
  l'énergie et le viriel ; suit la boucle 22.
- **Construction de liste hors `findAmong`** (≈ 8 % cumulés) : coûts par
  cellule (`halfStencil`, `prepare` : boucles 48, 44, ≈ 2,3 %), par atome
  (`insert`, `resize` du complément, boucle 33 et `memcpy` : ≈ 2 %), tri par
  dénombrement (boucles 47, 53, 54, 55, 46 : ≈ 1,8 %). Chacun est petit ;
  CQA signale surtout des sauvegardes de registres en pile (boucle 48) et du
  code scalaire (boucle 44).

## 3. Pistes classées

Gain attendu sur `t_total` (options du groupe), par la loi d'Amdahl sur les
parts ci-dessus ; « confiance » = confiance dans le signe et l'ordre de
grandeur.

| # | Piste | Catégorie | Gain attendu | Confiance | Base |
|---|---|---|---|---|---|
| 1 | **Intégration faite dans la boucle de forces** (paires de bord d'abord, puis à la fin de la liste de chaque atome : `v += dt/2 f` deux fois, `x += dt v`, `f = 0`) ; plus de passe d'intégration aux pas non affichés | stricte (ordre de sommation des forces changé) | −5 à −7 % (boucle 14 : 6,9 %, moins le surcoût dans la boucle 22) | élevée | §2.3 : passe limitée par la bande passante ; données déjà en cache dans la boucle de forces |
| 2 | Correction du README (variante `-DSOSIE_ELAGUE` retirée mais décrite) | correction | 0 | — | `CRITIQUE.md` §3 |
| 3 | **Moins de µops dans la boucle 22** : indices de voisins déjà multipliés (plus de `shl`), chaîne du facteur raccourcie (w⁴ = w²·w²), pipeline logiciel | stricte | −1 à −3 % (chaque µop retirée vaut ≈ 0,28 cycle par groupe, §2.1) | moyenne | §2.1 : coût proportionnel aux µops ; pipeline logiciel −1,5 % sur le banc |
| 4 | **Construction de liste : coûts par cellule et par atome** (`halfStencil` sans sauvegardes en pile, écriture directe des voisins sans `insert`/`resize`, tri sans double calcul de cellule) | stricte (liste identique) | −1 à −3 % | moyenne-faible | §2.4 : ≈ 8 % éparpillés |
| 5 | Noyau en simple précision | tolérante | −3 à −5 % au mieux (≈ 10 % de µops vectorielles en moins : la mise à jour de `f[j]` reste par paire et en double) | faible | estimation de µops ; contrôle physique requis |
| 6 | `findAmong` : candidats découpés par atome | stricte | ≈ 0 (estimation défavorable, §2.2) | faible | — |
| 7 | Formulation par paires de cellules (piste n° 1 du tour 3) | stricte | faible : *memory bound* 8-18 % | faible | prémisse « fenêtre de 400 Ko » réfutée (`CRITIQUE.md` §4) |
| 8 | Boucle interne sans erreur de prédiction de sortie | stricte | ≤ 2 % (2,6 % des créneaux) | faible | la boucle unique du tour 1 était plus lente (`f7a0ca1`) |

Écartées : parallélisme (hors sujet) ; prefetch et chargement anticipé de
`f[j]` (essayés au tour 3, régressions) ; aliasing 4K (mesuré négligeable) ;
remplacement de la division (le diviseur n'est pas saturé).

## 4. Ce que MAQAO n'a pas donné

- Le modèle de ports de ce processeur (CQA suppose un Raptor Lake : port P5
  unique pour les mélanges, FMA sur P0/P1, diviseur à 8 cycles) : obtenu par
  micro-mesures [µ].
- Les compteurs matériels (défauts de cache, topdown, erreurs de prédiction,
  occupation du diviseur, aliasing) : `perf stat` [P]. En `-R1`, les métriques
  de trafic DRAM valent 0.
- Le temps réel par itération comparé au modèle : calculé à partir de `t_force`
  et du nombre de groupes (le banc), pas fourni par CQA.
- La structure de dépendance entre atomes (j > i dans la liste), qui fonde la
  piste 1 : lecture du code ; MAQAO voit l'intégration comme une boucle
  séparée et parfaitement vectorisée, sans gain à espérer.

# Journal — tour 4 (reprise après le tour 3)

Conventions : durées médianes de séries alternées sur le CPU 6
(`outils/mesurer.sh`, valeurs brutes dans `docs/mesures/series.csv`, nom de
série entre crochets), options du groupe (`-Ofast -g -march=native
-funroll-loops -fno-inline-functions -fno-omit-frame-pointer`, GCC 16.2.1).
Gain = 1 − médiane(candidat)/médiane(référence) ; « concluant » si
|gain| > 2 × max(CV). Binaires figés dans `travail/bin/` : `origine` (étiquette
`origine`), `recu` (étiquette `recu`), puis un binaire par candidat.
Ce qui est mesuré est donné avec sa série ou sa commande ; ce qui est supposé
est écrit comme une hypothèse.

## Phase R — reprise

### Lecture

- Trois tours précédents : tour 1 (13 commits, `9d3ac3c` → `414d60d`), tour 2
  (3 commits, `f7a0ca1` → `6c03383`), tour 3 (1 commit, `f646c8c`, retrait de la
  variante tolérante du tour 2). La version reçue est `recu` = `tour3` =
  `f646c8c`. Aucune variante tolérante n'est livrée.
- `precedent/VERIF.md` (tour 3) : non-régression stricte écart 0 ; `recu`
  mesurée à 3,634 s (groupe) et 11,083 s (long) contre 8,043 s et 35,994 s pour
  `origine` ; aucun écart entre fiche et vérification.
- Les gains « seul / à son rang » de chaque commit sont dans les trois `VERIF.md`
  (`precedent/VERIF.md`, `precedent/tours/tour{1,2}/VERIF.md`) ; ils servent de
  base à la critique (phase K).

### Non-régression

- Script : `docs/scripts/nonreg.py`, copie de `precedent/docs/scripts/nonreg.py`.
  Couverture vérifiée contre la consigne : cas du groupe et long ; cas de
  `valider.sh` (`-s 10 -n 1`, `-s 10 -n 100`, `-s 20 -n 200`, `-s 100`) ; boîte
  non cubique `-nx 10 -ny 12 -nz 14 -n 100` (et 14×10×7, 200 pas) ; petites
  boîtes (`-s 4 -n 20`, `-s 1` à `-s 4`) ; les trois fichiers de
  `outils/entrees/` ; 4 cas compilés en `-march=x86-64` (0 instruction `ymm`
  vérifié par `objdump`) ; 10 cas d'interface comparés à l'octet (aide, erreurs,
  codes de retour). Il couvre aussi tous les cas de la vérification
  indépendante (`VERIF.md` §2).
- **Ajout de ce tour** : la liste `VARIANTES_TOLERANTES` et l'option `--toutes`
  (catégorie stricte puis chaque variante tolérante, avec son option `-D…`, à
  1e-2), pour que « chaque variante tolérante » soit vérifiée par une seule
  commande. La liste est vide tant qu'aucune variante n'est livrée.
- Version reçue, catégorie stricte : **40 cas réussis, écart maximal 0 à
  l'affichage** (`travail/nonreg_recu_strict.txt`). Concorde avec `VERIF.md` §2.

### Mesure reçue contre origine [R_recu_origine]

5 exécutions alternées de chaque, CPU 6, après une chauffe :

| Cas | origine `t_total` | recu `t_total` | gain | `t_force` | `t_neigh` | `t_other` | init | mémoire |
|---|---|---|---|---|---|---|---|---|
| groupe | 8,089 s (CV 0,40 %) | 3,635 s (CV 0,21 %) | −55,1 % (×2,23) | 6,896 → 2,798 | 0,903 → 0,539 | 0,290 → 0,300 | 1,547 → 1,025 | 971 → 1080 Mo |
| long | 36,125 s (CV 0,28 %) | 11,113 s (CV 0,11 %) | −69,2 % (×3,25) | 32,507 → 8,625 | 2,736 → 1,611 | 0,867 → 0,876 | 1,555 → 1,027 | 971 → 1080 Mo |

Concorde avec `precedent/VERIF.md` §3 (3,634 et 11,083 s) à 0,3 % près, et
avec la fiche du tour 3 (3,626 et 11,113 s).

### Ce qui ne concorde pas avec les documents reçus

1. `README.md:108-113` décrit la variante `-DSOSIE_ELAGUE`, retirée par
   `f646c8c` (retrait incomplet).
2. Analyse du tour 3 (`precedent/docs/analyse.md` §2, `precedent/RELAIS.md`
   §5) : fenêtre de « 400 Ko » (calcul : 9,3 Ko pour le demi-voisinage,
   230 Ko de distance de réutilisation, `docs/scripts/geometrie.py`) ;
   « 1,22 défaut L1 par groupe » (0,49 mesuré sur les seules évaluations de
   forces) ; « l'écart est mémoire » (*memory bound* 8,2 %, *core bound*
   42,0 %) ; « `vdivpd` 0,71 cycle » (3,57 cycles de débit, 10,0 de latence).
   Détail et commandes : `CRITIQUE.md` §4.
3. Le gain de `c29534e` (−1,1 % annoncé au tour 1) n'existe pas : la version
   reçue sans ce commit (`git show c29534e | patch -R`) passe la
   non-régression (42 cas, `--rapide`) et mesure 3,618 s contre 3,625 s
   [K_sans_c03] (+0,2 %, non concluant). Déjà signalé par le tour 2.
4. La variante du tour 2 échoue bien la non-régression tolérante : 4 cas,
   jusqu'à 3,2e-1, sur l'arbre `tour2` + `-DSOSIE_ELAGUE`
   (`travail/nonreg_tour2_elague.txt`), comme le disaient le tour 3 et
   `precedent/tours/tour2/VERIF.md`.

### Non-régression : cas ajoutés

`docs/entrees/in.k1_t0` (liste refaite à chaque pas, affichage au début et à
la fin seulement) et `docs/entrees/in.k3_t7` (liste tous les 3 pas,
affichage tous les 7) : les fichiers de `outils/entrees/` ont tous K = 20 ou
10 et un affichage tous les 10 ou 100 pas ; l'ordre « reconstruction /
calcul / intégration / affichage » n'était pas testé avec d'autres
intervalles. 4 cas ajoutés (`k1_t0_s6`, `k3_t7_s8`, `k3_t7_nx9_ny5_nz7`,
`portable_k3_t7`) : 44 cas en tout. Le script accepte aussi un arbre source
hors dépôt (`--code` sur une copie d'expérience).

## Phase K — critique

Rédigée dans `CRITIQUE.md`. Résumé : 16 des 17 commits reçus sont justes et
leurs gains confirmés ; `c29534e` n'a aucun gain (mesuré) ; `0a4345c` était
hors spécification (retiré à raison par le tour 3) ; `f646c8c` est juste mais
incomplet (README). L'analyse du tour 3 repose sur quatre chiffres faux, ce
qui a orienté sa phase C et sa fiche de relais vers une piste (paires de
cellules) dont la prémisse ne tient pas.

## Phase B — analyse

Rédigée dans `analyse.md` (figée). Outils : ONE-View sur `recu` (cas long),
`perf stat` sur un banc de la boucle de forces (`travail/banc/`), micro-mesures
des ports et du diviseur (`travail/micro/`). Résultats principaux :

- la boucle de forces (65,5 %) tourne à 20,4 cycles par groupe de 4 paires
  pour ≈ 8,5 cycles de charge sur chaque paire de ports (V0/V1 : mul/FMA ;
  V2/V3 : add/sub et **tous** les mélanges, mesuré) ; aucune ressource saturée ;
  le coût suit le nombre de µops ;
- l'intégration (6,9 %) est limitée par le débit mémoire, et peut être faite
  dans la boucle de forces (j > i dans la liste intérieure) ;
- la construction de liste (15,4 %) : `findAmong` tourne exactement au débit
  CQA ; le reste est éparpillé.

## Phase C — itérations

Référence de chaque itération : la dernière version retenue. Chaque candidat
passe d'abord `docs/scripts/nonreg.py` (44 cas, comparaison à `origine` avec
les mêmes options), puis une série alternée `origine` / `recu` / dernière
retenue / candidat, 5 exécutions, cas groupe puis cas long.

### it1 — README : description d'une variante qui n'existe plus

- Indice : lecture (phase K, `CRITIQUE.md` §3) : `README.md:108-113` décrit
  `-DSOSIE_ELAGUE`, retirée du code par `f646c8c`.
- Modification : retrait du paragraphe. Documentation seulement, pas de mesure.
- Décision : retenue, commit `6abd3cc` (`[correction]`).

### it2 — intégration faite dans la boucle de forces

- Indice : MAQAO (`docs/maqao/recu/boucles.txt`) : boucle 14
  (`advanceVelocitiesThenPositions`) 6,9 % du temps (0,84 s), CQA 8 cycles,
  « store-bound » ; elle lit et réécrit `x`, `v`, `f` (4 000 000 atomes ×
  3 tableaux × 32 o = 384 Mo lus et 384 Mo écrits par pas : limitée par le
  débit mémoire, analyse.md §2.3).
  Lecture du code : dans la liste intérieure, tout voisin j de i vérifie
  j > i (atomes triés par cellule, demi-voisinage lexicographiquement positif,
  première plage commençant à i + 1, paires d'image à part). Donc une fois
  l'atome i traité, `f[i]` est complète (si les paires de bord sont faites
  avant) et `x[i]` n'est plus lue : on peut finir le pas (v += dt/2 f),
  commencer le suivant (v += dt/2 f, x += dt v) et remettre f[i] à 0 tant que
  les données sont dans les registres.
- Hypothèse : on supprime une passe mémoire complète par pas non affiché ;
  gain attendu 5 à 7 % du total (analyse.md, piste 1), confiance élevée.
- Modification : `computeForcesAndAdvance` (force.hpp/.cpp) : paires de bord
  d'abord, puis paires intérieures avec, en fin d'atome, les deux demi-pas de
  vitesse, la position et la remise à zéro de f[i] (mêmes opérations, même
  ordre que la passe séparée, donc mêmes arrondis). Les pas affichés gardent
  les passes séparées (`computeForcesAndSums`, `advanceVelocities`,
  affichage, `advancePositions`) car l'affichage a besoin de v à la fin du pas.
  `computeForces` (sans sommes) disparaît : il n'avait plus d'appelant.
  Propriété j > i documentée dans `neighbor.hpp`, README mis à jour
  (déroulement d'un pas, durées : t_force contient maintenant l'intégration des
  pas non affichés).
- Vérification : `nonreg.py` complet, 44/44, écart maximal 0 sur tous les cas
  (`travail/nonreg_it2.txt`) ; chemin portable compilé sans AVX2 (0 registre
  ymm dans le binaire) et testé dans les mêmes 44 cas.
- Mesure [it2_integration] (médianes, s) :

  | cas | origine | recu | it2 | it2 / recu | seuil (2 CV) |
  |---|---|---|---|---|---|
  | groupe t_total | 8,103 | 3,629 | 3,441 | −5,2 % | 2,4 % |
  | groupe t_force | 6,901 | 2,789 | 2,874 | +3,0 % | |
  | groupe t_other | 0,294 | 0,302 | 0,026 | | |
  | long t_total | 36,036 | 11,074 | 10,463 | −5,5 % | 1,5 % |
  | long t_force | 32,455 | 8,592 | 8,828 | +2,7 % | |
  | long t_other | 0,865 | 0,874 | 0,026 | | |

  init et mémoire inchangés (1,03 s ; 1080,4 Mo). t_force augmente (il
  contient l'intégration) ; t_other perd l'intégration des pas non affichés.
  Gain concluant dans les deux cas, dans la fourchette attendue.
- Contrôle MAQAO (`docs/maqao/it2/`, cas long) : la boucle 14 a disparu ; la
  boucle externe de la boucle de forces (boucle 22, qui porte maintenant
  l'intégration) passe de 0,075 s à 0,515 s ; boucle interne 7,81 s contre
  8,00 s (même CQA, 12,67 cycles ; écart dans le bruit d'échantillonnage) ;
  `computeForcesAndAdvance` 8,77 s contre 8,51 + 0,84 = 9,35 s pour
  `computeForces` + intégration dans `recu`. L'intégration coûte donc ≈ 0,44 s
  dans la boucle au lieu de 0,84 s en passe séparée (mesuré par
  échantillonnage, résolution ≈ 5 ms).
- Décision : retenue, `[stricte]`.

### Banc de la boucle de forces, essais du 13/12 après it2

Banc `travail/banc/` (construit avec `-DBANC_AVANCE` : il chronomètre
`computeForcesAndAdvance` sur 4 000 000 atomes, 10 évaluations, CPU 6 ;
ns par groupe de 4 paires). Les essais sont des copies de `code/src` dans
`travail/exp/<nom>/`. Le banc chronomètre aussi la variante avec sommes (`s`,
256 000 atomes) pour vérifier que f[0] et l'énergie restent les mêmes à
l'affichage (−9,305399e−01 et −1,73066e+07 pour tous les essais ci-dessous).

| essai | changement | ns/groupe (médiane, n) | contre it2 |
|---|---|---|---|
| it2 | référence | 3,701 (7) | |
| E1 | somme côté i calculée avant les mises à jour de f[j] (espoir : moins de copies de registres) | 3,687 / 3,833 / 3,685 (3) ; it2 au même moment 3,591 / 3,647 / 3,641 | +1 à +5 %, rejeté |
| E2 | force sur i en colonnes (fix += factor × dx …), réduite une fois par atome | 3,557 (7) | −3,9 % |
| E3 | E2 + indices pré-multipliés par 4 (adressage `(base, j, 8)` : plus de `shl` ni d'`add` d'adresse, 8 µops scalaires de moins par groupe) | 3,512 (5) contre E2 3,497 (5) | 0 contre E2, rejeté |
| E4 | E2 + w⁴ = w² × w² en parallèle de q = w² × w ; facteur = (c1 q − c2) × w⁴ | 3,467 (7) | −6,3 % (−2,5 % contre E2) |
| E5 | E2 + r² en arbre ((dx² + tiny) + (dz² + dy²)) | 3,542 (7) | −0,4 % contre E2, rejeté |
| E6 | E4 + E5 | 3,472 (7) | = E4, rejeté |

Lecture : E3 retire 8 µops scalaires par groupe sans effet, E2 retire des µops
vectorielles (2 mul, 2 fma, 2 add remplacés par 3 fma) et gagne ; E4 ne
retire aucune opération mais raccourcit la chaîne de dépendances après la
division de 5 à 4 opérations (≈ 4 cycles) et gagne 2,5 %. Le coût de la boucle
dépend donc des µops vectorielles et de la longueur des chaînes, pas des
µops scalaires : c'est compatible avec l'hypothèse d'analyse.md §2.1 (fenêtre
d'ordonnancement remplie par des chaînes longues), sans la démontrer.

### it3 — force sur i accumulée en colonnes (essai E2)

- Indice : désassemblage de la boucle 22 (`docs/maqao/recu/cqa_boucle_22.txt`
  et objdump) : la somme côté i coûte 6 opérations vectorielles par groupe
  (2 mul, 2 fma, 2 add) plus des copies de registres, alors que les
  différences transposées (dx, dy, dz) sont déjà en registres.
- Hypothèse : 3 fma par groupe au lieu de 6 opérations ; −2 à −4 % sur la
  boucle de forces (banc : −3,9 %).
- Modification : `transpose` (différences en colonnes) sort de `pairFactors` ;
  la boucle accumule fix, fiy, fiz ; `sumColumns` les réduit en fin de liste
  ((s0 + s1) + (s2 + s3)) ; f[i] est lu après la liste (les places de
  complément y écrivent f[i] − 0 = f[i]). Seul l'ordre des additions change.
- Vérification : `nonreg.py` complet, 44/44, écart maximal 0
  (`travail/nonreg_it3.txt`).
- Mesure [it3_it4] (médianes, s ; 5 exécutions) :

  | cas | origine | recu | it2 | it3 | it3 / it2 | seuil |
  |---|---|---|---|---|---|---|
  | groupe t_total | 8,103 | 3,784 | 3,540 | 3,459 | −2,3 % | 3,9 % (n.c.) |
  | long t_total | 35,940 | 11,255 | 10,604 | 10,242 | −3,4 % | 1,9 % |
  | long t_force | 32,319 | 8,726 | 8,950 | 8,587 | −4,1 % | |

  Le bruit de cette série est plus fort que celui de la précédente (CV de
  `recu` 2,1 % sur le cas du groupe contre 1,2 %, et `recu` plus lent de 1,6 %
  sur le cas long). Cause non identifiée ; supposée : activité de la machine
  hors de cette session (pendant la série, je n'ai fait que de l'édition de
  texte).
- Décision : retenue (`[stricte]`, commit `6e519ae`) : gain concluant sur le
  cas long, de même sens sur le cas du groupe, et cohérent avec le banc.
- Contrôle MAQAO (`docs/maqao/it3/`, cas long, une exécution) : boucle interne
  (23) 6,89 s contre 7,81 s pour it2, CQA 11,67 cycles contre 12,67 (une
  itération de 4 paires) ; la boucle externe (22) passe de 0,52 s à 1,04 s :
  la réduction des colonnes (2 hadd, 2 permutations, 2 add) attend la fin de
  la chaîne du dernier groupe de l'atome, et les échantillons s'y accumulent
  (supposé : attribution à l'instruction la plus ancienne non retirée).
  Total de `computeForcesAndAdvance` : 8,32 → 7,93 s.

### it4 — facteur (c1 q − c2) × w⁴ (essai E4)

- Indice : banc (tableau ci-dessus) ; analyse.md §2.1 : la boucle n'est
  saturée sur aucun port, son coût suit les µops vectorielles et les essais
  qui raccourcissent les chaînes (pipeline logiciel, −1,5 % au tour 4 phase B)
  gagnent un peu.
- Hypothèse : chaîne après la division de 5 à 4 opérations dépendantes
  (≈ −4 cycles de latence par groupe) ; −1 à −2 % du total.
- Modification : `w2 = w × w`, `q = w2 × w`, `factor = (c1 q − c2) × (w2 × w2)`.
  Même nombre d'opérations ; arrondis différents.
- Vérification : `nonreg.py` complet, 44/44, écart maximal 0
  (`travail/nonreg_it4.txt`).
- Mesure [it3_it4] (5 exécutions) : contre it3, −1,5 % (groupe, seuil 3,9 %)
  et −1,0 % (long, seuil 2,1 %) : non concluant. Seconde série [it4_bis],
  8 exécutions, `origine`, `recu`, it3, it4 :

  | cas | origine | recu | it3 | it4 | it4 / it3 | seuil | tours où it4 < it3 |
  |---|---|---|---|---|---|---|---|
  | long t_total | 36,086 | 11,646 | 10,614 | 10,492 | −1,1 % | 3,0 % | 8 / 8 |
  | groupe t_total | 8,046 | 3,652 | 3,330 | 3,282 | −1,4 % | 3,4 % | 7 / 8 |

  Le bruit a encore monté : sur le cas long, `recu` passe de 11,31 s au
  premier tour à 11,5–11,8 s ensuite, alors qu'`origine` reste à ±0,3 %.
  Supposé : une activité hors de cette session qui charge la mémoire ou le
  cache partagé (les versions rapides en dépendent plus qu'`origine`, qui est
  limitée par le calcul) ; non vérifié (pas de vue sur les autres processus
  depuis le bac à sable).
- Contrôle MAQAO (`docs/maqao/it4/`) : CQA inchangé (11,67 cycles, même
  nombre d'instructions) ; l'exécution profilée est plus lente que celle d'it3
  (11,67 s contre 11,28 s), mais `NeighborList::build`, identique dans les deux,
  varie aussi de 3 % entre les deux profils : une exécution unique ne tranche
  pas à ce niveau de bruit.
- Décision : retenue (`[stricte]`, commit `7430048`), en le signalant : verdict
  « non concluant » au critère 2 × CV, mais gain de même sens dans 15 tours
  appariés sur 16 et au banc (7 sur 7), sans opération ni complexité de plus.

### it5 — demi-voisinage direct des cellules intérieures

- Indice : MAQAO it2 (`docs/maqao/it2/boucles.txt`) : hors `findAmong`, la
  construction passe 0,51 s (4,4 % du total) dans les boucles par cellule :
  `halfStencil` (boucles 45, 46, 47 : 0,33 s ; deux divisions entières par
  rangée dans `imageOf`, `push_back` avec débordements de registres) et
  `prepare` (42, 43 : 0,18 s ; boucle 43 non vectorisée, CQA 8,5 cycles pour
  8 indices). Une cellule a 2,37 atomes en moyenne : ce travail par cellule
  coûte ≈ 170 cycles par atome, contre ≈ 280 pour `findAmong`.
- Hypothèse : pour une cellule dont le demi-voisinage est dans la boîte (pas
  d'image), les 13 rangées sont à des distances fixes de la cellule dans la
  numérotation : 2 lectures de `cellStart` par rangée suffisent. −0,2 à
  −0,3 s sur le cas long (−2 %).
- Modification : `Grid::isInner`, `Grid::innerRows` (décalages des rangées,
  une fois par construction), `CellNeighborhood::prepareInner` ; `writeRange`
  écrit 8 indices par store AVX2 (`prepare` l'utilise aussi). Les autres
  cellules gardent `halfStencil` + `prepare`. Mêmes intervalles dans le même
  ordre : la liste est identique.
- Vérification : `nonreg.py` complet, 44/44, écart 0
  (`travail/nonreg_it5.txt`). Essai rapide avant intégration (5 exécutions
  alternées, groupe) : t_neigh 0,543 → 0,500 s, sorties identiques.
- Mesure [it5_cellules] (5 exécutions) :

  | cas | origine | recu | it4 | it5 | it5 / it4 | seuil |
  |---|---|---|---|---|---|---|
  | long t_total | 36,109 | 11,554 | 10,512 | 10,301 | −2,0 % | 1,1 % |
  | long t_neigh | 2,750 | 1,631 | 1,636 | 1,490 | −8,9 % | 0,8 % |
  | long init | 1,568 | 1,062 | 1,069 | 0,989 | −7,5 % | 2,3 % |
  | groupe t_total | 8,044 | 3,658 | 3,288 | 3,249 | −1,2 % | 4,9 % (n.c.) |
  | groupe t_neigh | 0,904 | 0,542 | 0,544 | 0,500 | −8,1 % | 1,9 % |

  init baisse aussi : il contient la première construction de la liste.
- Contrôle MAQAO (`docs/maqao/it5/`) : les boucles de `halfStencil` et la
  boucle 43 disparaissent du haut du profil ; la boucle des rangées de
  `prepareInner` (48) prend 0,24 s ; `NeighborList::build` 1,79 s contre
  1,93–1,99 s dans les profils it2 à it4.
- Décision : retenue (`[stricte]`, commit `cde8cd7`).

### Essai après it5 — paires de bord groupées par atome (b3), rejeté

- Indice : relecture, puis MAQAO it5 : la boucle des paires de bord (24)
  prend 0,455 s (4,0 %) pour 2 747 412 paires (1,8 % des paires ; compté par
  le banc), soit ≈ 11 ns par groupe de 4 sur 58 pas, ≈ 3 fois l'estimation
  CQA (18,3 cycles).
- Hypothèse : les paires d'un même atome i se suivent ; chaque mise à jour
  de f[i] relit l'écriture de la précédente (chaîne mémoire). En sommant la
  part de i sur le groupe quand ses quatre paires ont le même i, une seule
  mise à jour de f[i] par groupe.
- Mesure au banc (7 exécutions alternées) : 3,621 ns/groupe contre 3,613 pour
  la version it5 : aucun gain. Hypothèse réfutée. Cause supposée, non
  vérifiée : les atomes j des paires de bord sont sur la face opposée de la
  boîte, dispersés dans les tableaux (une cellule sur 119 en x), d'où des
  défauts de cache sur x[j] et f[j].
- Décision : rejeté, non intégré.

### Fin de la phase C

Pistes restantes, avec leur gain attendu (estimation) contre le seuil de bruit
des dernières séries (2 × CV ≈ 1 à 5 % sur t_total) :

- pipeline logiciel de la boucle de forces : −1,5 % mesuré sur `recu` en
  phase B ; moins attendu depuis it4 (chaîne plus courte) ;
- élagage par atome des rangées du demi-voisinage dans `findAmong` : ≈ 15 % de
  candidats en moins (estimation géométrique, `docs/scripts/geometrie.py`), mais
  il faut alors une liste de candidats par atome au lieu d'une par cellule :
  gain net estimé ≈ 0 (analyse.md, piste 6) ;
- écriture directe dans `neighbors` au lieu de `found` + `insert` + `resize` :
  boucles 26 et 32 du profil it2, 0,15 s au plus (1,3 %) ;
- paires de cellules (analyse.md, piste 7) : prémisse fausse (CRITIQUE.md §4).

Aucune n'a de gain attendu nettement au-dessus du bruit actuel : arrêt de la
phase C, selon la règle. Les pistes sont reportées dans RELAIS.md.

## Phase D — options libres

Rédigée dans `phase_D.md`. 18 binaires (`origine`, `recu`, finale × groupe,
inline, lto, pgo, clang, clang_lto ; `docs/scripts/phase_d.py`), tous
identiques à `origine` à l'affichage. Série [D_options] : sur la version
finale, aucune option libre ne gagne (groupe −0,3 à +1,8 %, long 0,0 à
+4,7 %, tous n.c.) ; sur `origine`, clang + LTO gagne 4,9 % (groupe) et 7,0 %
(long). Premier tour du cas long perturbé (reprise de la machine, charge 3,4 ;
`origine` à 50,7 s au lieu de 36) : écarté de la lecture (n = 4).

## Fin

- Relecture du code : README (colonnes, cellules intérieures) et deux
  commentaires de `force.cpp` qui renvoyaient à un `docs/JOURNAL.md` absent du
  dépôt : commit `c96b7de` (`[correction]`, binaire identique à it5).
- Non-régression finale sur `c96b7de` : 44/44, écart maximal 0
  (`travail/nonreg_finale.txt`).
- Cycles de la boucle de forces au banc, `perf stat -D 6000` (deux mesures
  chacune) : `recu` (forces seules) 3,53 ns par groupe à 5,22 GHz = 18,4
  cycles ; version livrée (forces, paires de bord et intégration) 3,42 ns à
  5,20 GHz = 17,8 cycles. La phase B avait mesuré 20,4 cycles pour `recu`
  (3,71 ns, ≈ 5,5 GHz) : la fréquence sous charge a baissé depuis (profil
  d'énergie « balanced » constaté en fin de session ; celui du début n'a pas
  été relevé), et le nombre de cycles par groupe aussi (supposé : la part
  liée aux accès L2 coûte moins de cycles à plus basse fréquence ; non
  vérifié).
- Série finale [finale_tour4], 7 exécutions, `origine`, `recu`, it2 … it5 :

  | version | groupe t_total | long t_total |
  |---|---|---|
  | origine | 8,081 ± 0,039 | 35,976 ± 0,020 |
  | recu | 3,672 ± 0,094 | 11,107 ± 0,030 |
  | it2 | 3,505 ± 0,100 | 10,486 ± 0,063 |
  | it3 | 3,370 ± 0,072 | 10,139 ± 0,024 |
  | it4 | 3,345 ± 0,070 | 10,016 ± 0,016 |
  | it5 (livrée) | 3,275 ± 0,083 | 9,857 ± 0,025 |

  Cas long : chaque étape est concluante (it2 −5,6 %, it3 −3,3 %, it4 −1,2 %,
  it5 −1,6 % ; seuils 0,5 à 1,2 %), et l'ordre it5 < it4 < it3 < it2 < recu
  est respecté à chacun des 7 tours. Cas du groupe : aucune étape seule n'est
  concluante (CV 2–3 %), le total l'est (−10,8 %, seuil 5,1 %). Le doute sur
  it4 (« non concluant » dans ses séries) est levé par le cas long.
- Graphique : `docs/graphique_versions.png` (`docs/scripts/graphique.py`).

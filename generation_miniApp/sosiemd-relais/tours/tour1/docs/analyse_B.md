# Analyse B — avec le rapport MAQAO ONE-View complet

*Expérience : `outils/oneview.sh` (ONE-View `-R1`, `--uarch=RAPTOR_LAKE`, CPU 6),
binaire `origine`, cas long (`-s 100 -n 60`). Dossier : `travail/maqao/ov_origine`.
Extraits texte : `docs/maqao/origine/` (`metriques_globales.txt`, `boucles.txt`,
`fonctions.txt`, `diagnostics.txt`, `cqa_boucle_<id>.txt`). Les cycles CQA sont
ceux d'un Raptor Lake, donc indicatifs pour l'Arrow Lake réel.*

Correspondance des numéros de boucle MAQAO :

| Boucle | Source | Rôle |
|---|---|---|
| 20 | force.cpp:37-39 (+ `addPair` 11-14) | paires de l'atome i, `computeForces` |
| 19 | force.cpp:34-41 | boucle sur les atomes i, `computeForces` |
| 24 | force.cpp:37-39 (+ 11-20) | paires de l'atome i, `computeForcesAndSums` |
| 18 | force.cpp:45-46 | paires à travers les bords |
| 21 | force.cpp:31 (`std::fill`) | remise à zéro des forces |
| 26 | neighbor.cpp:136-139 | `findWithin` |
| 17, 15 | main.cpp:34 et 26-28 | `advanceVelocities`, `advancePositions` |
| 33, 38, 37, 27 | neighbor.cpp | `addPairsOfAtom`, `halfStencil`, boucles de cellules |

## 1. Ce que le rapport confirme

**Un seul point chaud.** Boucle 20 : 76,97 % du temps (28,98 s sur 37,65 s).
`loops_time` = 95,2 %, `innerloops_time` = 89,7 % ; diagnostic « Loop profile is
not flat » (score 4/4). Conforme à l'analyse A (77,3 % avec `lprof` seul).

**Le branchement de la boucle de forces est désigné comme premier goulet.**
En-tête CQA de la boucle 20 : « This loop has 4 execution paths. The presence of
multiple execution paths is typically the main/first bottleneck. Try to simplify
control inside loop: ideally, try to remove all conditional expressions, for
example by […] turning them into conditional moves, MIN or MAX ». Diagnostic
ONE-View `L2_CF_2` : « Several paths (4 paths) - Simplify control structure or
force the compiler to use masked instructions ». Métrique globale
`flow_complexity` = **1,99** (classée « bad ») : gain optimiste si les boucles à
plus de deux chemins étaient vectorisées. Cela rejoint la piste A-1 (force sans
branchement), mais pour une autre raison : CQA voit le branchement comme un
obstacle à la vectorisation, pas comme une source d'erreurs de prédiction.

**La construction de liste n'a pas de branchement** : boucle 26 (`findWithin`),
1 seul chemin. Conforme à A.

**Le code entier ou d'adressage n'est pas le problème** : `speedup_if_clean` =
1,02 (« good »), `Speedup if no scalar integer` = 1,00 pour la boucle 20.

**Les options de compilation sont bonnes** : `compilation_options` = 100
(« good »), « Optimization level option is correctly used ». Le seul diagnostic
négatif (`lvl0_architecture_options`, 0/3 : « Application run on the RAPTOR_LAKE
micro-architecture while the code was specialized for arrowlake-s ») est un
artefact de `--uarch=RAPTOR_LAKE` imposé par `oneview.sh` : à ignorer.

## 2. Ce que le rapport ajoute

**La boucle de forces est partiellement vectorisée** (A la supposait scalaire).
Boucle 20 : `Vectorization Ratio` = 39,07 %, `Vectorization Efficiency` = 34,77 %
(« Only 34% of vector register length is used »). Détail CQA : 86 % des
additions/soustractions et 41 % des multiplications sont en version vectorielle,
0 % des divisions ; « 14 SSE or AVX instructions […] in scalar mode, 10 […] in
vector mode (two at a time) ». GCC regroupe donc les composantes x et y d'un
vecteur dans un registre xmm de 2 doubles et traite z à part (vectorisation
« horizontale » d'une paire), sans utiliser les registres ymm (`used ymm
registers : 0`).

**La boucle binaire traite deux paires par itération** (déroulage par 2) :
chemin 1 (les deux paires sous la coupure) 66 instructions, 2 divisions,
16 cycles ; chemins 2-3 (une sur deux) 10,5-11 cycles ; chemin 4 (aucune)
34 instructions, 5,5 cycles. Moyenne CQA : 10,75 cycles par itération, soit
**≈ 5,4 cycles par paire** si tout est en L1. Pondéré par la fraction réelle de
paires sous la coupure (71 %, calculée en A) : ≈ 6,4 cycles par paire.

**Le goulet statique est la répartition sur les ports de calcul** (« Dispatch » :
10,75 cycles ; P0 10,63, P1 10,75 uops/cycles, P5 7,88), devant le front-end
(7,17) ; la division occupe 4 cycles (`Cycles executing div or sqrt instructions:
4.00`, diagnostic `L2_LC_2` « Presence of expensive FP instructions »). Pas de
dépendance entre itérations (`RecMII` = 0).

**Gains de vectorisation annoncés** :

| Métrique | Valeur |
|---|---|
| Boucle 20 : « By fully vectorizing your loop, you can lower the cost of an iteration from 10.75 to 3.87 cycles » | ×2,77 |
| Boucle 20 : `Speedup if FP arith vectorized` | ×2,12 |
| Global : `speedup_if_fully_vectorised` | ×2,46 (3 boucles pour 80 % du gain) |
| Global : `speedup_if_fp_vect` | ×1,89 (2 boucles pour 80 %) |
| Boucle 20 : FMA, « Estimated speedup by perfect pairing » | ×1,10 |

**Accès mémoire** : boucle 20, « Slow data structures access – Constant unknown
stride: 2 occurrence(s) » (le pas de 24 octets des `Vec3`), conseil « Try to
reorganize arrays of structures to structures of arrays » ; `L2_DA_5` : 5
instructions sur un seul port (INSERT/EXTRACT, BLEND, BROADCAST), conséquence
de la vectorisation x/y + z. `array_access_efficiency` global = 75,7 % (« good »).
Intensité arithmétique 0,33 FLOP/octet ; à 10,75 cycles par itération, 5 % du
débit de chargement crête est utilisé.

**`findWithin` passe la moitié de son temps hors de sa boucle.** `fonctions.txt` :
temps inclusif 7,18 % (2,70 s), temps exclusif (hors boucles) 3,72 % (1,40 s) ;
la boucle 26 elle-même vaut 3,46 %. CQA : 10 cycles pour 4 candidats (déroulée
par 4), soit 2,5 cycles par candidat ; dépendance `RecMII` = 4 cycles (le
compteur `count +=`) ; vectorisée complètement : 4 cycles (×2,5). Avec ≈ 150
candidats par atome répartis sur 15 intervalles de 2 à 12 atomes, les appels,
prologues et restes de boucle coûtent autant que la boucle : le problème est le
nombre d'itérations trop faible par appel (la métrique `iterations_count` est
« Not Available » au niveau `-R1`).

**L'intégration est déjà vectorisée** : boucles 17 et 15, 100 % vectorisées
(ymm), 6 et 8 cycles par itération déroulée. CQA suppose les données en L1 et
ne dit rien de leur coût mémoire réel (≈ 0,77 Go par pas, analyse A).

**Boucle 19 (externe, 4,3 %)** : 15 chemins (`L2_CF_3` « Too many paths »),
beaucoup d'instructions entières (`L2_LC_6`). Elle contient le reste de la boucle
interne déroulée (38,8 paires par atome en moyenne : 19 itérations doubles et
souvent une paire isolée) et le chargement de `first[i]`.

## 3. Ce que le rapport contredit ou ne permet pas de trancher

**Le modèle statique n'explique qu'une partie du temps.** Mesuré (lprof) : la
boucle 20 prend 28,98 s pour 59 pas × 155 M paires = 9,2·10⁹ paires, soit
3,2 ns par paire en moyenne, et 4,1 ns dans le régime liquide (analyse A, §3).
CQA prévoit 5,4 à 6,4 cycles par paire, soit 1,1 à 1,3 ns à 5 GHz. **Le temps
réel est 2,5 à 3,5 fois le temps prévu par CQA**, et le rapport ne dit pas d'où
vient l'écart : il n'y a ni compteur d'erreurs de prédiction de branchement, ni
défauts de cache, ni fréquence réelle dans un rapport `-R1` (`GFlops` = 0,
`total_dram_read` = 0 B, `speedup_if_L1` « Not Available »). Le doublement du
coût d'un pas entre le cristal et le liquide (analyse A, §3), qui est le fait le
plus important pour choisir l'optimisation, est invisible dans ONE-View : il
n'agrège que le temps total par boucle.

**Classement des causes.** A plaçait les erreurs de prédiction en premier ; CQA
place la vectorisation en premier (gain ×2,77) et ne chiffre pas le coût
dynamique des chemins. Les deux convergent vers la même première modification
(supprimer le branchement), qui est aussi la condition pour vectoriser.
L'hypothèse « erreurs de prédiction » reste à vérifier avec un compteur
matériel (`perf stat -e branch-misses`) : MAQAO ne la confirme ni ne l'infirme.

**Sur la mémoire**, CQA suppose tout en L1 ; aucune métrique du rapport ne dit
si x[j] et f[j] manquent le cache. L'argument de l'analyse A (débit ≈ 1,3 Go/s,
très en dessous de la bande passante) reste le seul élément.

## 4. Liste classée révisée

| # | Piste | Indice MAQAO (valeur) | Gain attendu sur t_total | Confiance | Changement par rapport à A |
|---|---|---|---|---|---|
| 1 | **Force sans branchement** (sélection au lieu du `return`, force.cpp:11) | boucle 20 : 4 chemins, « main/first bottleneck » ; `flow_complexity` 1,99 | long −30 %, groupe −5 à −10 % (si l'hypothèse « prédiction » est juste) ; sinon faible seul, mais prérequis de #2 | moyenne | confirmé ; MAQAO justifie par la vectorisation, A par la prédiction |
| 2 | **Vectorisation AVX2 de la boucle de forces** sur 4 paires (intrinsèques derrière `__AVX2__`, chemin portable conservé) | boucle 20 : 10,75 → 3,87 cycles (×2,77) ; `speedup_if_fully_vectorised` 2,46 ; 0 % de ymm | −40 à −60 % de t_force après #1 | moyenne | renforcé (A : moyenne-faible) |
| 3 | **Positions en structure de tableaux ou complétées à 4 doubles** | « Constant unknown stride: 2 », conseil AoS → SoA ; `L2_DA_5` (5 instructions INSERT/EXTRACT/BLEND) | inclus dans #2 (rend les chargements contigus ou alignés) | moyenne | confirmé |
| 4 | **Construction de liste** : moins d'appels et d'intervalles courts (une rangée de cellules par appel, déjà le cas en x ; fusion des intervalles contigus), test de distance vectorisé | `findWithin` : 3,72 % exclusif sur 7,18 % ; boucle 26 ×2,5 si vectorisée ; RecMII 4 | −3 à −5 % (groupe), −2 à −4 % (long) | moyenne | précisé : le coût est autant hors de la boucle que dedans |
| 5 | Paires à travers les bords (boucle 18, 2,4 %, 7,5 cycles par paire, 2 chemins) traitées par le même noyau | boucle 18 : ×2,86 si vectorisée | −1 à −2 % | moyenne | inchangé |
| 6 | Intégration (boucles 17, 15 ; 2,4 %) : fusion des passes | déjà 100 % vectorisée ; rien sur la mémoire | −1 % | faible | rétrogradé : MAQAO ne voit pas de gain de calcul |
| 7 | Simple précision (tolérante) | aucun indice direct ; double la largeur des vecteurs (8 floats) | −20 à −40 % après #2 | faible-moyenne | inchangé |
| 8 | FMA mieux appariés | boucle 20 : ×1,10 | < 5 %, absorbé par #2 | faible | nouveau, non retenu seul |
| 9 | Liste complète (supprimer l'écriture dispersée f[j]) | — | incertain | faible | inchangé, en dernier |

**Information à obtenir hors de MAQAO avant de commencer** : nombre d'erreurs de
prédiction de branchement par paire, IPC et fréquence réelle du CPU 6
(`perf stat`), pour valider ou réfuter l'hypothèse 1 de l'analyse A.

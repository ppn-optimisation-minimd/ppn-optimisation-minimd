# Rapport — optimisation de sosieMD guidée par MAQAO (premier tour)

## 1. Résultat en trois phrases

Sur la machine de mesure (CPU 6, options du groupe), sosieMD passe de 8,04 s à 3,76 s sur le cas du groupe (×2,14) et de 36,1 s à 11,2 s sur le cas long (×3,22), avec des résultats identiques à l'affichage (catégorie stricte, 34 cas de non-régression), la mémoire augmentant de 11 %. Le gain vient surtout de la boucle de forces : branchement mal prédit supprimé, puis noyau AVX2 écrit à la main (quatre voisins par registre, une seule boucle sans saut dépendant des données, chemin scalaire portable conservé) ; la construction de la liste de voisins et l'intégration ont aussi été réécrites (moins d'appels, moins de parcours mémoire), en 12 optimisations retenues et 3 abandonnées (plus une variante), chacune liée à une mesure ; MAQAO a désigné l'endroit de toutes, la cause de 8 (vectorisation, chemins, ports), tandis que `perf` a donné celle de 2 (erreurs de prédiction) et un calcul de trafic mémoire celle des 2 dernières. Les options de compilation libres gagnent encore 4,5 à 7,4 % sur l'origine (clang + LTO) mais plus rien sur la version livrée, dont il reste ≈ 78 % du temps dans une boucle de forces sans goulet unique.

## 2. Conditions de mesure

- Machine : Intel Core Ultra 9 275HX (Arrow Lake, AVX2 + FMA, sans AVX-512),
  CPU 6 (cœur P) réservé aux mesures, épinglage par `taskset -c 6` ; Linux
  7.3.3 (Fedora 44) ; fréquence non fixée (≈ 5,28 GHz mesurés sur le CPU 6 pendant
  les itérations, `perf stat`).
- Compilateur : GCC 16.2.1 ; options du groupe (Makefile, inchangé) :
  `-Ofast -g -march=native -funroll-loops -fno-inline-functions -fno-omit-frame-pointer`.
  Référence : `origine` extraite dans `travail/origine/` et compilée une fois avec
  ces options.
- Mesure : `outils/mesurer.sh`, une exécution de chauffe puis exécutions
  alternées des binaires comparés ; médiane, moyenne, écart type, CV ; un gain
  inférieur à 2 × CV est « non concluant ». Grandeurs : `t_total` (itérations,
  ligne `PERF_SUMMARY`), `t_force`, `t_neigh`, `t_other`, initialisation = temps
  écoulé − `t_total`, mémoire maximale (`maxrss`).
- Cas : groupe = `-i outils/entrees/in.param_analyse -s 100` (4 M atomes,
  20 pas) ; long = même chose avec `-n 60` (60 pas).
- Série finale : `finale` dans `docs/mesures/series.csv`, le 2026-12-13 (02 h 14 à 02 h 47), 5
  exécutions par version et par cas, toutes les versions retenues et les quatre
  combinaisons du §3 dans la même série. Machine calme pendant la série : CV de t_total entre 0,08 % et 0,70 %, températures du CPU entre 51 et 64 °C.
- MAQAO 2026.1.0, ONE-View `-R1` par `outils/oneview.sh` (`--uarch=RAPTOR_LAKE`,
  sur le CPU 6), cas long ; extraits texte par version dans `docs/maqao/`.
- Non-régression avant chaque mesure : `docs/scripts/nonreg.py` (34 cas,
  catégorie stricte, écart 0 à l'affichage pour toutes les versions retenues).

## 3. Les quatre combinaisons

Options libres : la meilleure variante de la série de tri (`docs/phase_D.md`) :
pour `origine`, clang 22 `-O3 -ffast-math -march=native -funroll-loops -flto=thin` ;
pour la version finale, GCC `-Ofast -g -march=native -funroll-loops` (mise en
ligne libre ; non concluant face aux options du groupe). Médianes de la série
finale ± écart type (s, Mo).

**Cas du groupe (`-s 100`, 20 pas)**

| Version | Options | t_total (s) | gain / origine × groupe | t_force (s) | t_neigh (s) | init (s) | mémoire (Mo) |
|---|---|---|---|---|---|---|---|
| origine | groupe | 8,035 ± 0,031 | — | 6,844 ± 0,019 | 0,903 ± 0,012 | 1,555 ± 0,009 | 970,8 ± 0,0 |
| origine | libres (clang + LTO) | 7,673 ± 0,034 | ×1,05 (−4,5 %) | 6,614 ± 0,036 | 0,718 ± 0,003 | 1,193 ± 0,004 | 970,7 ± 0,2 |
| livrée | groupe | 3,757 ± 0,026 | ×2,14 (−53,2 %) | 2,916 ± 0,020 | 0,539 ± 0,002 | 1,042 ± 0,008 | 1080,4 ± 0,0 |
| livrée | libres (GCC, mise en ligne) | 3,753 ± 0,017 | ×2,14 (−53,3 %) | 2,913 ± 0,013 | 0,542 ± 0,001 | 1,047 ± 0,011 | 1080,4 ± 0,1 |

**Cas long (`-s 100 -n 60`)**

| Version | Options | t_total (s) | gain / origine × groupe | t_force (s) | t_neigh (s) | init (s) | mémoire (Mo) |
|---|---|---|---|---|---|---|---|
| origine | groupe | 36,120 ± 0,045 | — | 32,532 ± 0,012 | 2,733 ± 0,043 | 1,550 ± 0,007 | 970,9 ± 0,1 |
| origine | libres (clang + LTO) | 33,441 ± 0,153 | ×1,08 (−7,4 %) | 30,233 ± 0,051 | 2,190 ± 0,131 | 1,195 ± 0,003 | 970,7 ± 0,1 |
| livrée | groupe | 11,233 ± 0,009 | ×3,22 (−68,9 %) | 8,753 ± 0,008 | 1,611 ± 0,002 | 1,036 ± 0,003 | 1080,4 ± 0,1 |
| livrée | libres (GCC, mise en ligne) | 11,239 ± 0,014 | ×3,21 (−68,9 %) | 8,764 ± 0,010 | 1,608 ± 0,005 | 1,041 ± 0,005 | 1080,4 ± 0,2 |

Options libres face aux options du groupe, même version : origine −4,5 % (groupe)
et −7,4 % (long), concluant ; version livrée −0,1 % et +0,05 %, non concluant
(seuils 2 × CV ≈ 1 % et 0,2 %). Avec les meilleures options libres des deux
côtés, le gain du code vaut ×2,04 (groupe : 7,673 → 3,753 s) et ×2,98 (long :
33,441 → 11,239 s) : une partie de ce que les options libres apportent à
l'origine (mise en ligne dans la construction de liste, meilleure boucle de
forces de clang) est aussi obtenue par le code livré, si bien que les options
libres n'ajoutent plus rien à la version livrée.

## 4. Itérations

Gains de `t_total` par rapport à la version retenue précédente, mesurés dans la
série de chaque itération (`docs/JOURNAL.md`) ; « n. c. » = non concluant.

| # | Modification | Groupe | Long | Indice principal | Décision |
|---|---|---|---|---|---|
| it01 | force sans branchement (masque entier) | −4,2 % | −36,9 % | CQA : 4 chemins, `flow_complexity` 1,99 ; perf : erreurs de prédiction | retenue `9d3ac3c` |
| it02 | noyau AVX2, 4 voisins par registre, `Vec3` de 32 octets | −32,2 % | −29,3 % | `Vectorization Ratio` 32 %, « fully vectorized » ×3,1 | retenue `90056f0` |
| it03 | opérations de `Vec3` sur 4 composantes | −1,1 % | −1,0 % | intégration : vectorisation 100 → 87 % après it02 | retenue `c29534e` |
| it04 | listes complétées à un multiple de 4, une seule boucle de forces | −2,6 % | −4,8 % | boucle externe 18,5 %, 4 chemins ; perf `branch-misses` | retenue `60a1882` |
| it05 | candidats préparés par cellule | −2,3 % | −2,0 % | `findWithin` : 1,42 s hors de sa boucle sur 2,73 s | retenue `f3b7a53` |
| it06 | balayage des candidats en AVX2 | −2,5 % | −2,4 % | CQA 5,67 cycles, vectorisation 25 % | retenue `ec341af` |
| it07 | fusion des demi-pas de vitesse | −2,6 % | −2,6 % | calcul de trafic (MAQAO muet) | retenue `8657493` |
| it08 | remise à zéro de f dans l'intégration | −2,1 % | −1,7 % | `std::fill` 2,9 % ; trafic | retenue `31f576e` |
| it09 | préparation sans `resize` par intervalle | −4,2 % | −4,4 % | 258 chemins, « scalar integer instructions » | retenue `bfdc6c3` |
| it10 | noyau : différences par voisin, `fnmadd`, sans transposition inverse | −9,3 % | −9,2 % | CQA 17 cycles, ports P1/P5 saturés | retenue `747dd76` |
| it10a | (variante) diffusion du facteur par la mémoire | +76 % t_force (cas long) | | — | abandonnée |
| it11 | facteur avec w = σ²/r², complément sans masque | −3,6 % | −4,1 % | CQA 14,33 cycles, « limited by FP multiply/FMA » | retenue `f2d9598` |
| it12 | paires à travers les bords en AVX2 | −1,0 % | −1,0 % | vectorisation 45 %, CQA 10 cycles par paire | retenue `9a503a9` |
| it13 | forces par mul + sub (équilibrer les ports) | +2,2 % | +2,8 % | compteurs par port (hors MAQAO) | abandonnée |
| it14 | demi-voisinage et préparation en un parcours | n. c. (t_neigh +7,4 %) | n. c. (t_neigh +7,7 %) | boucles 41, 42, 46 : 0,37 s | abandonnée |
| it15 | coordonnées des candidats en tableaux x/y/z, copiées par cellule | n. c. (t_neigh +2,0 %, concluant) | n. c. (t_neigh +3,0 %) | boucle 40 : 44 µops, « front end 7,50 cycles », P5 7,0 | abandonnée ; 3ᵉ échec consécutif : arrêt de la phase C |
| — | relecture (README, commentaires, réserve de la liste) | — | — | — | `414d60d` |

## 5. Les optimisations retenues, expliquées

**it01 — Force sans branchement.** Dans le liquide, 29 % des paires de la liste
sont au-delà du rayon de coupure, au hasard : le test `if (r2 >= rc²) return`
était mal prédit une fois sur trois, et chaque erreur vide le pipeline du
processeur. La force est maintenant calculée pour toutes les paires puis annulée
au-delà de rc par un masque de bits (`keepIf`) : 29 % de calcul inutile, mais
plus de saut. Sur le cas long (surtout liquide), erreurs de prédiction −85 %,
IPC 1,69 → 3,23. Le cas du groupe gagne peu : ses pas sont surtout des pas
« cristal », où le test était bien prédit.
*Technique : masque de bits au lieu d'un `?:` — GCC refaisait un saut avec `?:`
ou une multiplication par un booléen ; un ET sur les bits du double donne un
déplacement conditionnel (`cmov`).*

**it02 — Noyau AVX2.** Les voisins d'un atome sont traités quatre par quatre :
un registre de 256 bits contient 4 doubles. Les quatre positions (Vec3 complétés
à 32 octets pour être lus d'un bloc) sont transposées en (x0..x3), (y0..y3),
(z0..z3), la coupure devient un masque de comparaison, et les quatre forces sont
retranchées de f[j] une par une (AVX2 n'a pas d'écriture dispersée).
*Fonctions intrinsèques : fonctions C du compilateur qui correspondent chacune à
une instruction vectorielle (`_mm256_fmadd_pd` …), sous la garde
`#if defined(__AVX2__) && defined(__FMA__)`, avec le chemin scalaire d'origine
sinon. FMA : multiplication-addition en une instruction et un arrondi.*

**it03 — Vec3 sur 4 composantes.** Avec des Vec3 de 32 octets, les opérateurs
sur 3 composantes empêchaient l'intégration d'utiliser une instruction par
vecteur ; ils portent maintenant aussi sur la 4ᵉ (toujours nulle).

**it04 — Une seule boucle de forces.** Chaque liste est complétée à un multiple
de 4 par des places qui désignent l'atome lui-même (distance nulle, contribution
nulle). La liste entière est alors une suite de groupes de 4, parcourue par une
seule boucle ; l'atome courant avance quand un groupe commence la liste suivante
(`i += n == first[i+1]`), sans saut. La fin de boucle par atome, mal prédite à
chaque atome, disparaît.

**it05, it06, it09 — Construction de la liste.** Les ≈ 150 candidats d'un atome
étaient répartis sur ≈ 15 intervalles courts (une rangée de cellules chacun) :
15 appels de fonction par atome, autant de fins de boucle. Les indices des
candidats sont maintenant mis bout à bout une fois par cellule (partagés par ses
≈ 2,4 atomes) et chaque atome les balaie en une fois (it05), quatre à la fois en
AVX2 : le test donne un masque de 4 bits, et une table de 16 permutations
d'octets (`pshufb`) range les indices retenus en tête d'un registre écrit d'un
coup (it06). it09 supprime les 13 `vector::resize` par cellule de la préparation
(remplissage par zéros puis réécriture) : le tampon n'est agrandi que s'il est
trop petit.

**it07, it08 — Moins de passages en mémoire.** Les tableaux x, v, f (128 Mo
chacun) ne tiennent pas en cache : l'intégration est limitée par le débit
mémoire. it07 fait la fin d'un pas et le début du suivant en un seul parcours
(5 tableaux lus ou écrits au lieu de 8), sauf après un pas affiché. it08 remet f
à zéro dans ce même parcours, juste après sa dernière lecture, au lieu d'un
`std::fill` séparé ; `computeForces` attend donc f nul (contrat écrit dans
`force.hpp`).

**it10 — Noyau sans transposition inverse.** Les différences d_k = x_i − x_j
sont calculées voisin par voisin ; la force du voisin k est factor_k × d_k :
factor_k est recopié dans les 4 éléments d'un registre (une permutation) et
f[j] −= factor_k × d_k tient en un `fnmadd`. Cela remplace les 8 permutations
de la transposition inverse et 3 multiplications ; les indices des voisins sont
lus une fois (GCC les relisait après chaque écriture, faute de savoir que f et la
liste ne se chevauchent pas).

**it11 — Facteur réécrit.** La division donne directement w = σ²/r² ; q = w³
(2 multiplications) ; le facteur 48ε q (q − ½)/r² s'écrit q (c1 q − c2) w
(1 fmsub + 2 multiplications). Un terme minuscule (σ²·2⁻⁶⁴, sans effet sur une
paire réelle) ajouté à r² rend fini le facteur des places de complément, dont la
force factor × 0 vaut alors exactement 0 : le second test et son masque
disparaissent. Même calcul aux arrondis près (catégorie stricte).

**it12 — Paires à travers les bords en AVX2.** Même calcul que la boucle
intérieure (fonction commune `pairFactors`), quatre paires à la fois ; un atome
pouvant revenir dans un groupe, les forces sont ajoutées paire par paire.

## 6. Ce que MAQAO a apporté

**Utile**
- *En-tête CQA « N execution paths … main/first bottleneck » et `flow_complexity`*
  (origine, boucle 20 : 4 chemins, 1,99) : a désigné le bon endroit pour it01.
  Il n'en donnait pas la vraie raison : CQA y voit un frein à la vectorisation,
  alors que le coût réel venait des erreurs de prédiction (perf).
- *`Vectorization Ratio` et « By fully vectorizing your loop, you can lower the
  cost of an iteration from … to … »* : a désigné it02 (32 %, ×3,1), it06 (25 %,
  ×2,8) et it12 (45 %). Le même indicateur a montré l'effet de bord d'it02 sur
  l'intégration (100 → 87 %), d'où it03.
- *Couverture des boucles (`expert_loops.csv`, lprof)* : a fait apparaître la
  boucle externe à 18,5 % après it02, ce qui a donné it04.
- *Temps inclusif et exclusif des fonctions (`fonctions.txt`)* : `findWithin`
  2,73 s dont 1,42 s hors de sa boucle, d'où it05.
- *« Too many paths » (258) et « slowdown caused by scalar integer instructions »*
  sur la préparation (boucle 37) : a désigné it09, gain inattendu de 4,3 %.
- *Occupation des ports par CQA* (P0/P1/P5 à 17/17/16,5 puis 14,3 cycles) : a
  justifié it10 et it11 (compter et retirer des µops vectorielles) ; la baisse des
  cycles CQA (17 → 14,33 → 12,83) a donné le bon sens et à peu près la moitié de
  l'ampleur (−12,7 % mesuré pour −15,7 % annoncé, puis −5,3 % pour −10,5 %).
- *Extraits par version* : permettaient de suivre une boucle d'une version à
  l'autre, à condition de la retrouver par ses lignes source.

**Trompeur**
- *Les cycles CQA supposent les données en L1 et pas d'erreur de prédiction* :
  sur l'origine, le temps réel était 2,5 à 3,5 fois le modèle ; après it01,
  l'écart tombe à ×1,3-1,4 et y reste. it02 promettait ×3,1 sur la boucle et a
  donné ×1,6 ; it12 promettait ×2,2 et a donné ×1,37 (paires de faces opposées de
  la boîte, hors cache).
- *« 100 % vectorisée, rien à gagner »* sur l'intégration et le `std::fill` : it07
  et it08 y ont gagné 2,6 % et 2 % en supprimant des parcours mémoire.
- *Le modèle de processeur* : Raptor Lake (P0, P1, P5 partagés), alors que les
  cœurs P de l'Arrow Lake ont des ports d'addition séparés (V2, V3, compteurs
  `fp_arith_dispatched`). Le « goulet » de ports annoncé n'est donc pas celui de
  la machine ; it13, qui équilibrait les ports réels, a perdu 2,5 %.
- *« Front end : 7,50 cycles » sur la boucle de balayage des candidats* (boucle
  40 de la version livrée) : it15 a retiré 8 µops sur 44 (instructions −2,6 % sur
  tout le programme, mesuré) sans changer les cycles ; la boucle n'est pas
  limitée par le nombre de µops sur cette machine.
- *Le conseil « AoS → SoA »* : générique ; ici les positions sont restées en
  structures, complétées à 32 octets, parce que les écritures dispersées dans f
  sont plus simples ainsi.
- *Le diagnostic `lvl0_architecture_options` (0/3)* : artefact de
  `--uarch=RAPTOR_LAKE`.
- *Les lignes source attribuées aux en-têtes (`stl_vector.h`, `vec3.hpp`) et la
  renumérotation des boucles à chaque version* : il faut connaître le code pour
  savoir de quelle boucle on parle.

**Manquant**
- Aucun compteur matériel en `-R1` : ni erreurs de prédiction (décisives pour it01
  et it04), ni défauts de cache, ni trafic mémoire (`total_dram_read` = 0 ; décisif
  pour it07 et it08), ni fréquence réelle ; tout cela vient de `perf`.
- Aucune vue dans le temps : le doublement du coût d'un pas entre cristal et
  liquide, fait le plus important de l'analyse A, est invisible.
- Les effets de dépendance par la mémoire ne sont pas modélisés : la variante
  it10a (relecture d'un registre écrit en mémoire), 1,8 fois plus lente, et la
  chaîne de fma de clang à travers f[i] (+15 %, phase D) ne se voient pas dans CQA.
- Pas de modèle Arrow Lake (« Current model is not handled (0xc6) »).

## 7. Analyse A (code et profil simple) et analyse B (ONE-View)

| Piste de A (rang) | Ce qu'en dit B | Résultat |
|---|---|---|
| 1. Force sans branchement (hypothèse : erreurs de prédiction) | confirmée, mais pour une autre raison (vectorisation) ; B ne peut pas trancher la cause | it01 : long −36,9 %, groupe −4,2 % ; prévu par A : −30 % et −5 à −10 % ; la cause de A était la bonne (perf) |
| 2. Vectorisation AVX2 | renforcée (×2,77 annoncé) | it02 : −29 à −32 % (prévu : −30 à −50 %) ; ×1,6 sur la boucle au lieu de ×2,8-3,1 |
| 3. Vec3 complété ou SoA | confirmée (« constant unknown stride ») | inclus dans it02, avec un effet de bord vu par MAQAO (it03) |
| 4. Construction de liste | précisée : la moitié du temps hors de la boucle (appels, intervalles courts) | it05 + it06 + it09 : ≈ −9 % cumulés (prévu : −2,5 à −4 %) ; it09 n'était prévue par personne : le problème n'est apparu qu'après it05 |
| 5. Fusion des passes d'intégration | rétrogradée (rien à gagner selon CQA) | it07 + it08 : −4,7 % cumulés (prévu par A : −1 %) — B avait tort de la rétrograder |
| 6. Paires des bords | inchangée | it12 : −1 % (prévu −1 %) |
| 7. Simple précision (tolérante) | inchangée | non faite (hors mesure officielle) |
| 8. Liste complète | inchangée | non faite |
| — | B ajoute : FMA mieux appariées (×1,10) | absorbé par it10-it11 |
| — | ni A ni B : restructurer le noyau vectorisé (it10, it11) | désigné ensuite par CQA sur la version AVX2 : −9,3 % et −3,6 % |

A a donné le bon diagnostic sur la cause principale (le branchement, par un
raisonnement sur le cristal et le liquide puis `perf`) ; B a mieux chiffré ce
que la vectorisation pouvait apporter et a trouvé le coût caché hors boucle de
`findWithin`. B s'est trompé sur l'intégration, parce qu'il ne voit pas la
mémoire. Après les premières itérations, ce sont les ONE-View successifs (et non
l'analyse B initiale) qui ont désigné la plupart des pistes : chaque
optimisation fait apparaître le goulet suivant.

## 8. Ce qui reste à gagner

Répartition dans la version livrée (cas long, série finale) : t_force 8,75 s
(78 %), t_neigh 1,61 s (14 %, 3 constructions de 0,54 s), t_other 0,87 s (8 %).

- **Boucle de forces, catégorie stricte.** Mesuré ≈ 18 cycles par groupe de 4
  paires (≈ 4,6 par paire ; origine : ≈ 30 cycles par paire en régime liquide,
  ≈ 10,8 après it01), contre 12,83 selon CQA ; le diviseur seul impose ≈ 8 cycles
  par groupe. Atteindre le modèle CQA ferait −29 % sur t_force (≈ −22 % sur
  t_total), mais aucun levier n'est identifié : les variantes de diagnostic
  (it13) montrent qu'aucun élément ne domine (mises à jour de f[j] ≈ 8 %,
  division ≈ 6 %, chaîne de f[i] ≈ 3 %, accès à x[j] ≈ 0 %). Supposé : quelques %
  au mieux par des retouches.
- **Catégorie tolérante, simple précision** (option `-D`, hors mesure officielle) :
  8 paires par registre et division en float ; estimé (supposé, non mesuré)
  −20 à −35 % sur t_force, soit −15 à −25 % sur t_total, sous réserve du contrôle
  physique sur 2 000 pas. C'est la plus grosse piste restante.
- **Construction de la liste** : `findAmong` ≈ 0,24 s par construction, le reste
  (tri, préparation, demi-voisinage, paires des bords) ≈ 0,30 s, réparti sans
  point dominant. it14 et it15 l'ont retouchée sans gain : it15 a retiré 2,6 %
  des instructions du programme sans changer les cycles. Ce qui limite
  `findAmong` n'est pas identifié (supposé : latence des lectures de x[j] et des
  écritures de `found`) ; aucun gain chiffrable en l'état.
- **Intégration** : ≈ 50 Go/s calculés (768 Mo lus et écrits par pas), près du
  débit mémoire d'un cœur : rien en stricte, sauf moins d'octets (vitesses sur 24
  octets : −0,5 %).
- **Limite d'Amdahl** : même avec une construction et une intégration gratuites,
  t_total ne descendrait qu'à 8,75 s sur le cas long (×1,28 de plus) ; tout gain
  important doit venir de la boucle de forces.
- **Avec clang** : réécrire l'ajout à f[i] pour éviter la chaîne de fma que clang
  forme à travers la mémoire (+15 % aujourd'hui, `docs/phase_D.md`).

## 9. Limites

- Une seule machine, un seul compilateur pour les mesures officielles ; fréquence
  non fixée (turbo) ; épisodes de bruit le 2026-12-13 (activité extérieure non
  visible depuis l'environnement de travail : CV jusqu'à 5 %, températures
  jusqu'à 74 °C), qui ont rendu non concluantes les séries it14 et de diagnostic.
- Arrêt de la phase C sur le critère des trois échecs consécutifs (it13 à it15) ;
  d'autres pistes de 0,5 % ou moins existent sûrement, sous le bruit du cas du groupe.
- La catégorie stricte est vérifiée à 1e-6 sur ≤ 200 pas ; sur des milliers de
  pas, le chaos fera diverger les trajectoires (arrondis différents de l'origine) ;
  pas de contrôle physique sur 2 000 pas, faute de variante tolérante.
- Chemin portable testé seulement par une compilation `-march=x86-64` sur x86 ;
  pas de machine ARM pour vérifier la compilation chez les camarades (Mac ARM).
- Les cycles CQA sont ceux d'un Raptor Lake ; les explications de it10a, it12 et
  it14 sont en partie supposées (indiquées comme telles dans le journal).
- Les variantes de diagnostic (it13) donnent des résultats physiques faux ; elles
  ne servent qu'à répartir le temps du noyau.
- Mémoire +11 % (Vec3 de 32 octets, complément des listes).
- Graphique : `docs/graphique_versions.png` (script `docs/scripts/graphique.py`,
  données `docs/mesures/graphique_versions.csv`, tirées de la série finale).

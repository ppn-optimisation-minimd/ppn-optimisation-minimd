# Journal des itérations (phase C)

Conventions : toutes les durées sont des médianes de 5 exécutions alternées sur
le CPU 6 (`outils/mesurer.sh`, données brutes dans `docs/mesures/series.csv`,
série nommée entre crochets). Gain = 1 − médiane(candidat)/médiane(référence).
« Concluant » = gain > 2 × max(CV). Fréquence mesurée du CPU 6 : 5,28 GHz
(`perf stat`, `docs/perf/origine_stat.txt`). Les binaires mesurés sont figés dans
`travail/bin/`. Extraits MAQAO de chaque version : `docs/maqao/<version>/`.

Repères de l'origine [m00_origine_bruit] : groupe t_total 8,057 s, long 35,94 s.

---

## Itération 1 — force sans branchement · **retenue** · [stricte]

**1. Indice.**
- MAQAO (ONE-View origine, CQA boucle 20, force.cpp:37-39 et 11-14) : « This loop
  has 4 execution paths. The presence of multiple execution paths is typically the
  main/first bottleneck. Try to simplify control inside loop […] turning them into
  conditional moves » ; diagnostic `L2_CF_2` ; métrique globale `flow_complexity`
  = 1,99 (« bad »).
- Hors MAQAO, décisif : (a) le temps par pas double entre le cristal initial et le
  liquide (0,30 → 0,70 s, `docs/mesures/explo_origine_pas_a_pas.txt`), à travail
  constant ; (b) `perf stat` (`docs/perf/origine_stat.txt`) : 2 377 M erreurs de
  prédiction sur le cas long contre 331 M sur le cas du groupe, soit 51 M par pas
  liquide pour 155 M paires (33 %) ; IPC 1,69 (long) contre 2,49 (groupe).
  MAQAO ne donne ni le nombre d'erreurs de prédiction ni la variation du coût
  d'un pas dans le temps.

**2. Hypothèse.** Le test `if (r2 >= cutoffSquared) return;` (force.cpp:11) est
imprévisible dans le liquide (29 % des paires de la liste au-delà de rc, au
hasard). Le remplacer par un calcul sans saut (force calculée pour toutes les
paires, puis annulée au-delà de rc) coûte 29 % de calcul en plus mais supprime
≈ 50 M vidages de pipeline par pas. Attendu (analyse A) : long −30 %, groupe −5 à
−10 % (le cas du groupe est surtout fait de pas « cristal », déjà bien prédits).

**3. Modification.** `src/force.cpp` : `addPair` calcule la force sans condition
et la masque par `keepIf(inside, …)`, qui met à zéro les bits du double par un
ET avec un masque entier. Deux formulations plus naturelles ont été essayées et
rejetées *avant mesure*, à la lecture de l'assembleur (`objdump`) : `inside ? f :
0.0` et `f * (double)(r2 < rc²)` — dans les deux cas GCC 16 recrée un saut
(`vcomisd` + `jbe`) en déplaçant le calcul de la force dans la branche. Avec le
masque entier, la boucle n'a plus qu'un saut (celui de la boucle) et un `cmovbe`.

**4. Vérification.** `nonreg.py` : 34 cas réussis, catégorie stricte, **écart
maximal 0** sur tous les cas (une paire hors coupure ajoute exactement +0).

**5. Mesure** [it01_sans_branchement] :

| Cas | Version | t_total | t_force | t_neigh | t_other | init | mémoire |
|---|---|---|---|---|---|---|---|
| groupe | origine | 8,052 (CV 0,28 %) | 6,843 | 0,905 | 0,298 | 1,538 | 971 Mo |
| groupe | it01 | 7,711 (CV 0,21 %) | 6,504 | 0,902 | 0,303 | 1,684 | 971 Mo |
| | gain | **−4,2 % concluant** | −5,0 % | n. c. | +2 % | **+9,5 %** | 0 |
| long | origine | 35,901 (CV 0,07 %) | 32,273 | 2,735 | 0,887 | 1,534 | 971 Mo |
| long | it01 | 22,664 (CV 0,34 %) | 19,010 | 2,728 | 0,890 | 1,679 | 971 Mo |
| | gain | **−36,9 % concluant** | −41,1 % | n. c. | n. c. | **+9,5 %** | 0 |

L'initialisation s'allonge de 0,15 s : elle contient le calcul des forces au
pas 0, sur le cristal parfait, où le saut était parfaitement prédit et où les
paires hors coupure ne coûtaient presque rien. Hors objectif, noté.

`perf stat` (`docs/perf/it01_stat.txt`), cas long : erreurs de prédiction
2 377 M → 357 M (−85 %), instructions 334 → 414 G (+24 %, calcul des paires
hors coupure), cycles 198 → 128 G, IPC 1,69 → 3,23. Coût d'une paire en régime
liquide : ≈ 0,317 s × 5,28 GHz / 155 M ≈ 10,8 cycles.

**6. Contrôle MAQAO** (`docs/maqao/it01/`) : boucle 20 : 4 chemins → **1 chemin** ;
`flow_complexity` 1,99 → **1,01** (« good ») ; CQA 9,00 cycles par itération
(désormais une paire par itération, plus de déroulage par 2), proche des 10,8
cycles mesurés : l'écart de ×2,5-3,5 entre CQA et la mesure (analyse B, §3) a
disparu. Couverture de la boucle 20 : 77 % → 72 %. `Vectorization Ratio` 32 %,
« fully vectorized » 9,00 → 2,88 cycles (×3,13) : c'est la piste suivante.

**7. Décision.** Retenue, commit `9d3ac3c`. Le gain du cas long confirme
l'hypothèse « erreurs de prédiction » de l'analyse A.

---

## Itération 2 — boucle de forces vectorisée en AVX2, positions sur 32 octets · **retenue** · [stricte]

**1. Indice.** MAQAO, ONE-View de it01 (`docs/maqao/it01/`), boucle 20
(force.cpp, paires intérieures), 72 % du temps : `Vectorization Ratio` 32 %,
`Vectorization Efficiency` 33 %, « By fully vectorizing your loop, you can lower
the cost of an iteration from 9.00 to 2.88 cycles (3.13x speedup) » ; `used ymm
registers : 0` ; « Slow data structures access – Constant unknown stride »,
conseil AoS → SoA. Global : `speedup_if_fully_vectorised` = 2,48.

**2. Hypothèse.** Le compilateur ne peut pas vectoriser la boucle sur les
voisins j (écriture dispersée `f[j] -= …`, aucune instruction de dispersion en
AVX2). En traitant 4 voisins par registre de 4 doubles, avec un code écrit à la
main, le coût par paire devrait passer de ≈ 9-11 cycles à ≈ 3-4 (CQA : ×3,1).
Attendu : t_force ÷ 2 à 3, soit −35 à −50 % sur t_total.

**3. Modification.**
- `src/vec3.hpp` : `Vec3` complété à 4 doubles et aligné sur 32 octets
  (`alignas(32)`, 4ᵉ composante `unused` toujours nulle, ignorée par les
  opérations) : une position se lit en un seul chargement AVX aligné. Mémoire :
  3 × 32 Mo de plus.
- `src/force.cpp` : nouvelle fonction `interiorPairs`, en deux versions choisies
  à la compilation. Si `__AVX2__` et `__FMA__` sont définis : quatre voisins à la
  fois (4 chargements de 32 octets, transposition en x/y/z par `unpacklo/hi` +
  `permute2f128`, coupure par masque `cmp` + `and`, division `vdivpd`,
  transposition inverse et 4 lectures-écritures de f[j] dans l'ordre de la
  liste) ; le dernier groupe d'un atome (1 à 3 voisins) est complété par i
  lui-même, avec un masque de places (`_mm_maskload_epi32`, sans saut). Sinon :
  l'ancienne boucle scalaire (chemin portable). Les paires à travers les bords
  restent scalaires.
- Deux corrections avant mesure, trouvées à la lecture de l'assembleur : la copie
  des 1 à 3 derniers indices était devenue un appel à `memcpy` par atome, puis
  des sauts conditionnels ; remplacée par `maskload` + `blendv`.

**4. Vérification.** `nonreg.py` : 34 cas réussis, catégorie stricte, écart
maximal 0 à l'affichage (les sommes sont réordonnées, l'écart réel est de
l'ordre de 1e-16, invisible avec 7 chiffres). Binaire portable : 0 instruction
ymm, chemin scalaire testé sur 4 cas.

**5. Mesure** [it02_avx2] (origine, it01 et it02 dans la même série) :

| Cas | Version | t_total | t_force | t_neigh | t_other | init | mémoire |
|---|---|---|---|---|---|---|---|
| groupe | origine | 8,045 | 6,845 | 0,903 | 0,296 | 1,537 | 971 Mo |
| groupe | it01 | 7,672 | 6,471 | 0,903 | 0,299 | 1,678 | 971 Mo |
| groupe | it02 | 5,199 (CV 0,17 %) | 3,837 | 0,920 | 0,443 | 1,491 | 1 062 Mo |
| | it02 / it01 | **−32,2 %** | −40,7 % | +1,9 % | **+48 %** | −11 % | +9,4 % |
| | it02 / origine | **−35,4 %** | −43,9 % | | | | |
| long | origine | 35,914 | 32,296 | 2,736 | 0,890 | 1,527 | 971 Mo |
| long | it01 | 22,586 | 18,968 | 2,730 | 0,889 | 1,680 | 971 Mo |
| long | it02 | 15,974 (CV 0,32 %) | 11,877 | 2,765 | 1,318 | 1,491 | 1 062 Mo |
| | it02 / it01 | **−29,3 %** | −37,4 % | +1,3 % | **+48 %** | −11 % | +9,4 % |
| | it02 / origine | **−55,5 %** | −63,2 % | | | | |

Tous les écarts sont concluants. Le gain est inférieur à la promesse de CQA
(t_force ÷ 1,6 au lieu de ÷ 3) ; coût mesuré ≈ 6,7 cycles par paire.
**Effet de bord** : t_other +48 % (intégration) — les `Vec3` de 32 octets font
33 % de trafic mémoire en plus, et les opérations sur 3 composantes d'un bloc de
4 ne se vectorisent plus aussi bien (boucles 17 et 15 : `Vectorization Ratio`
100 % → 87-89 %, CQA 6 → 20 et 8 → 12 cycles). La mémoire augmente de 92 Mo.

Compteurs (`docs/perf/it02_stat.txt`, `it02_topdown.txt`), cas long : cycles
128 → 92 G ; erreurs de prédiction 357 → 345 M (48 % dans `computeForces`, soit
≈ 0,7 par atome et par pas : fin de boucle interne et dernier groupe ; 42 % dans
`findWithin`) ; `tma_divider` 20,5 % (diviseur actif ≈ 8 cycles par `vdivpd` de
4 doubles : plancher de 2 cycles par paire en double précision exacte) ;
`tma_l3_miss_bound` 7 %, `tma_l1_bound` 6 % : la mémoire n'est pas le goulet.

**6. Contrôle MAQAO** (`docs/maqao/it02/`) : boucle 20 : `Vectorization Ratio`
32 % → **100 %**, `Vectorization Efficiency` 33 % → **86 %**, 16 cycles CQA pour
4 paires (4 cycles par paire, contre 9) ; goulet annoncé : ports P1 (16,0) et P5
(15,5, permutations), division 8 cycles. Couverture 72 % → 43 %. Nouveau
point chaud : **boucle 19** (boucle externe sur les atomes, qui contient le
dernier groupe, les sommes horizontales et `f[i] += fi`) : 1 % → **18,5 %**,
4 chemins, CQA 17,5 cycles par atome alors que la mesure donne ≈ 71 cycles par
atome (3,25 s / 60 pas / 4 M atomes à 5,28 GHz) : l'écart vient des erreurs de
prédiction de fin de boucle, que CQA ne modélise pas. Global :
`speedup_if_fully_vectorised` 2,48 → 1,48, `speedup_if_fp_vect` 2,03 → 1,07.

**7. Décision.** Retenue, commit `90056f0`. À reprendre : le surcoût de
l'intégration (itération suivante) et le coût par atome de la boucle 19.

---

## Itération 3 — opérations de `Vec3` sur les 4 composantes · **retenue** · [stricte]

**1. Indice.** Mesure d'it02 : t_other +48 % ; MAQAO (ONE-View it02, boucles 17
et 15 = `advanceVelocities` / `advancePositions`, vec3.hpp:7-12 et main.cpp) :
`Vectorization Ratio` 100 % → 87-89 %, `Vectorization Efficiency` 72-74 %, CQA
6 → 20 et 8 → 12 cycles par itération. Lecture du code : les opérateurs de
`Vec3` ne touchent que x, y, z, d'où des opérations sur 3 éléments d'un bloc de 4.

**2. Hypothèse.** Si les opérateurs traitent aussi la 4ᵉ composante (toujours
nulle : 0 + 0, 0 − 0, s × 0), chaque opération sur un `Vec3` devient une seule
instruction ymm. L'intégration reste limitée par la mémoire (+33 % de trafic
depuis it02) ; gain attendu ≈ 0,1 à 0,3 s sur le cas long (≈ 1 %).

**3. Modification.** `src/vec3.hpp` : `+=`, `-=`, `-` et `*` portent sur les
quatre composantes ; `dot` reste sur trois.

**4. Vérification.** `nonreg.py` : 34 cas réussis, stricte, écart 0.

**5. Mesure** [it03_vec3_4] :

| Cas | Version | t_total | t_force | t_neigh | t_other | init | mémoire |
|---|---|---|---|---|---|---|---|
| groupe | it02 | 5,219 (CV 0,32 %) | 3,844 | 0,925 | 0,445 | 1,499 | 1 062 Mo |
| groupe | it03 | 5,162 (CV 0,26 %) | 3,845 | 0,908 | 0,410 | 1,492 | 1 062 Mo |
| | gain | **−1,1 % concluant** | n. c. | −1,9 % | −7,7 % | n. c. | 0 |
| long | it02 | 15,960 (CV 0,08 %) | 11,879 | 2,769 | 1,308 | 1,500 | 1 062 Mo |
| long | it03 | 15,799 (CV 0,07 %) | 11,830 | 2,752 | 1,215 | 1,485 | 1 062 Mo |
| | gain | **−1,0 % concluant** | −0,4 % | n. c. | −7,1 % | −1,0 % | 0 |

Origine dans la même série : groupe 8,050 s, long 35,971 s. t_other reste
+33 à +37 % au-dessus de l'origine (trafic mémoire des `Vec3` de 32 octets).

**6. Contrôle MAQAO** (`docs/maqao/it03/`). Attention : ONE-View a renuméroté
les boucles. Correspondance par les lignes source : 18 = paires intérieures
AVX2 (ex-20), 17 = boucle externe sur les atomes (ex-19), 24 = `findWithin`
(ex-26), 15 et 14 = intégration (ex-17 et 15), 16 = paires à travers les bords
(ex-18), 19 = `std::fill` (ex-21). Boucles 15 et 14 : `Vectorization Ratio`
87-89 % → **100 %**, efficacité **100 %**, CQA 9,83 et 5,83 cycles. Leurs
lignes source ne sont plus attribuées qu'à vec3.hpp:15 et stl_vector.h (les
fonctions de main.cpp sont mises en ligne) : il faut connaître le code pour
savoir qu'il s'agit de l'intégration.

**7. Décision.** Retenue, commit `c29534e` (petit gain, concluant, sans contrepartie).

---

## Itération 4 — listes complétées à un multiple de 4, boucle de forces unique · **retenue** · [stricte]

**1. Indice.** MAQAO (ONE-View it03, `docs/maqao/it03/`) : boucle 17 (boucle
externe sur les atomes, force.cpp:81-83, 127-134) = 18,5 % du temps, 4 chemins,
CQA 17,5 cycles par itération ; la mesure donne ≈ 71 cycles par atome (3,2 s /
(60 pas × 4 M atomes) × 5,28 GHz). CQA ne dit pas d'où vient l'écart. Hors
MAQAO : `perf record -e branch-misses` (it02) attribue 48 % des erreurs de
prédiction à `computeForces`, soit ≈ 0,7 par atome et par pas (fin de la boucle
interne, test du dernier groupe). Raisonnement : un groupe de 4 paires a une
chaîne de dépendances longue (≈ 60-80 cycles : indice → position → … → division
→ … → f[j]) ; une erreur de prédiction vide le pipeline et ce délai se paie à
chaque atome.

**2. Hypothèse.** En complétant la liste de chaque atome à un multiple de 4 (au
moins 4) par des places « l'atome lui-même » (distance nulle, masquée), toute la
liste se parcourt en une seule boucle par groupes de 4, sans saut dépendant des
données ; l'atome courant avance de façon arithmétique (`i += n == first[i+1]`).
La somme de fi est faite par groupe (3 additions) et ajoutée à f[i] à chaque
groupe. Attendu : −1 à −2 s sur le cas long (−7 à −13 %), selon le surcoût par
groupe.

**3. Modification.**
- `src/neighbor.cpp` (`addPairsOfAtom`) : `neighbors.resize(first[i] + max(4,
  ⌈count/4⌉·4), i)`. Mémoire : +18 Mo.
- `src/force.cpp` : `interiorPairs` AVX2 réécrite en une boucle sur les groupes
  (plus de boucle par atome, de dernier groupe ni de somme horizontale) ; masque
  supplémentaire `r2 > 0` pour les places de complément ; `addPair` (chemin
  portable et paires à travers les bords) ignore aussi une paire à distance nulle.
- Conséquence à connaître : deux atomes distincts confondus (r = 0) ne
  s'attireraient plus (dans l'origine : force infinie, puis arrêt « la simulation
  a divergé »). C'est physiquement impossible avec ce potentiel (énergie infinie).

**4. Vérification.** `nonreg.py` : 34 cas réussis, stricte, écart 0. Assembleur :
la boucle de forces n'a plus qu'un saut (retour de boucle).

**5. Mesure** [it04_boucle_unique] :

| Cas | Version | t_total | t_force | t_neigh | t_other | init | mémoire |
|---|---|---|---|---|---|---|---|
| groupe | it03 | 5,168 (CV 0,33 %) | 3,849 | 0,913 | 0,407 | 1,492 | 1 062 Mo |
| groupe | it04 | 5,033 (CV 0,21 %) | 3,682 | 0,941 | 0,409 | 1,507 | 1 080 Mo |
| | gain | **−2,6 % concluant** | −4,3 % | **+3,0 %** | n. c. | +1 % | +1,7 % |
| long | it03 | 15,866 (CV 0,23 %) | 11,894 | 2,749 | 1,216 | 1,486 | 1 062 Mo |
| long | it04 | 15,112 (CV 0,09 %) | 11,056 | 2,837 | 1,218 | 1,505 | 1 080 Mo |
| | gain | **−4,8 % concluant** | −7,1 % | **+3,2 %** | n. c. | +1,3 % | +1,7 % |

Origine dans la même série : groupe 8,051 s, long 35,924 s. La construction est
un peu plus lente (complément des listes). Compteurs (`docs/perf/it04_stat.txt`) :
erreurs de prédiction (long) 345 → 186 M, cycles 92,0 → 87,7 G, instructions
255 → 270 G (+6 % : travail par groupe et complément) ; `tma_divider` 22 %.

**6. Contrôle MAQAO** (`docs/maqao/it04/`) : la boucle de forces est désormais
la boucle 17 (force.cpp:87-131) : **1 chemin**, 59,6 % du temps (9,96 s),
`Vectorization Ratio` 92 %, CQA 17 cycles par groupe ; mesure ≈ 21,8 cycles par
groupe (9,96 s × 5,28 GHz / (60 × 40,2 M groupes)) : l'écart mesure/CQA est
passé de ×4 (boucle externe d'it03) à ×1,3. L'ancienne boucle externe a disparu.
Boucle 22 = `findWithin` (7,9 %) ; `fonctions.txt` : `findWithin` 2,73 s dont
1,42 s hors de sa boucle.

**7. Décision.** Retenue, commit `60a1882`.

---

## Itération 5 — construction de liste : candidats préparés une fois par cellule · **retenue** · [stricte]

**1. Indice.** MAQAO (ONE-View it04, `docs/maqao/it04/fonctions.txt`) :
`findWithin` 2,73 s (16,4 %) dont **1,42 s hors de sa boucle** ; la boucle 22
(`findWithin`, neighbor.cpp:136-139) ne fait que 1,31 s, à 2,5 cycles par
candidat (CQA). Lecture du code : `findWithin` est appelée ≈ 15 fois par atome
(un intervalle par rangée de cellules du demi-voisinage), sur 2 à 12 atomes
chaque fois : ≈ 31 cycles par appel hors boucle (1,42 s × 5,28 GHz / (4
constructions × 4 M atomes × 15)). `perf record -e branch-misses` (it02) : 42 %
des erreurs de prédiction sont dans `findWithin` (fins de boucles courtes).

**2. Hypothèse.** Les intervalles sont les mêmes pour tous les atomes d'une
cellule (≈ 2,4 atomes). En mettant bout à bout, une fois par cellule, les indices
des candidats sans décalage périodique, chaque atome n'a plus qu'un parcours
d'environ 150 candidats au lieu de 15 appels. Coût : une lecture d'indice par
candidat. Attendu : `findWithin` ≈ ×2, soit −0,3 s par construction (−6 % sur le
cas du groupe).

**3. Modification.** `src/neighbor.cpp` : structure `CellNeighborhood` (liste
`interior` des candidats sans décalage, dans l'ordre de `halfStencil`, et liste
`images` des intervalles avec décalage) préparée une fois par cellule ; nouvelle
fonction `findAmong` (parcours d'une liste d'indices) ; l'atome i saute les
candidats de sa propre cellule qui le précèdent (`skip = i + 1 − cellBegin`).
La liste produite est la même, dans le même ordre.

**4. Vérification.** `nonreg.py` : 34 cas réussis, stricte, écart 0.

**5. Mesure** [it05_candidats] :

| Cas | Version | t_total | t_force | t_neigh | t_other | init | mémoire |
|---|---|---|---|---|---|---|---|
| groupe | it04 | 5,038 (CV 0,15 %) | 3,689 | 0,939 | 0,408 | 1,510 | 1 080 Mo |
| groupe | it05 | 4,921 (CV 0,21 %) | 3,677 | 0,835 | 0,408 | 1,228 | 1 080 Mo |
| | gain | **−2,3 % concluant** | n. c. | **−11,1 %** | n. c. | −18,7 % | 0 |
| long | it04 | 15,123 (CV 0,12 %) | 11,060 | 2,849 | 1,218 | 1,507 | 1 080 Mo |
| long | it05 | 14,815 (CV 0,13 %) | 11,059 | 2,542 | 1,216 | 1,225 | 1 080 Mo |
| | gain | **−2,0 % concluant** | n. c. | **−10,8 %** | n. c. | −18,7 % | 0 |

Gain réel moitié moindre que prévu (−0,1 s par construction au lieu de −0,3 s).

**6. Contrôle MAQAO** (`docs/maqao/it05/`) : `findAmong` est mise en ligne dans
`build` par GCC (appelée d'un seul endroit). Sa boucle (boucle 35,
neighbor.cpp:148-152) : 11,8 %, 1,97 s, CQA **5,67 cycles par candidat** (ancienne
boucle contiguë : 2,5), `Vectorization Ratio` 25 %, « fully vectorized » 2,0 ;
mesuré ≈ 4,5 cycles par candidat : le surcoût d'appel a disparu mais la boucle
elle-même coûte deux fois plus (lecture d'indice, pas de déroulage). La
préparation (boucle 37, `std::iota` et `resize`, 258 chemins) coûte 4,1 %
(0,68 s, soit 0,17 s par construction).

**7. Décision.** Retenue, commit `f3b7a53`. Prochaines pistes désignées par MAQAO : vectoriser la
boucle 35 (×2,8 annoncé), alléger la préparation (boucle 37).

---

## Itération 6 — construction de liste : balayage des candidats en AVX2 · **retenue** · [stricte]

**1. Indice.** MAQAO (ONE-View it05) : boucle 35 (`findAmong`,
neighbor.cpp:148-152), 11,8 % du temps, CQA 5,67 cycles par candidat,
`Vectorization Ratio` 25 %, « By fully vectorizing your loop, you can lower the
cost of an iteration from 5.67 to 2.00 cycles » (×2,8).

**2. Hypothèse.** Même technique que pour les forces : quatre candidats par
registre (lecture d'un bloc par position, transposition), test → masque de 4
bits, puis compaction des indices retenus sans saut (`pshufb` avec une table de
16 permutations, écriture de 4 entiers, compteur avancé du nombre de bits).
Attendu : boucle 35 ×2 à ×2,5, soit ≈ −0,25 s par construction (−5 % sur le cas
du groupe).

**3. Modification.** `src/neighbor.cpp` : `findAmong` en deux versions (AVX2 sous
`#if __AVX2__ && __FMA__`, scalaire sinon) ; table `CompressTable` (octets de
permutation et nombre de bits de chaque masque ; pas de `popcnt`, qui demanderait
une option de plus) ; `CellNeighborhood::interior` reçoit 3 places de plus
(indice 0) pour pouvoir lire les candidats par quatre, et `found` 3 places de
plus. La liste produite est la même, dans le même ordre (la compaction conserve
l'ordre).

**4. Vérification.** `nonreg.py` : 34 cas réussis, stricte, écart 0.

**5. Mesure** [it06_balayage_avx2] :

| Cas | Version | t_total | t_force | t_neigh | t_other | init | mémoire |
|---|---|---|---|---|---|---|---|
| groupe | it05 | 4,936 (CV 0,36 %) | 3,691 | 0,843 | 0,409 | 1,224 | 1 080 Mo |
| groupe | it06 | 4,812 (CV 0,27 %) | 3,691 | 0,716 | 0,409 | 1,114 | 1 080 Mo |
| | gain | **−2,5 % concluant** | n. c. | **−15,1 %** | n. c. | −9 % | 0 |
| long | it05 | 14,836 (CV 0,09 %) | 11,076 | 2,541 | 1,213 | 1,224 | 1 080 Mo |
| long | it06 | 14,483 (CV 0,15 %) | 11,094 | 2,177 | 1,222 | 1,117 | 1 080 Mo |
| | gain | **−2,4 % concluant** | n. c. | **−14,3 %** | n. c. | −8,7 % | 0 |

**6. Contrôle MAQAO** (`docs/maqao/it06/`) : boucle 35 : `Vectorization Ratio`
25 % → **92 %**, CQA 7,5 cycles par groupe de 4 (1,9 par candidat, contre 5,67) ;
temps 1,97 → 0,89 s (4 constructions). La construction (`NeighborList::build`,
tout compris) passe de 3,50 à 2,29 s. Il n'y a plus de point dominant dans la
construction : préparation des candidats (boucle 37, 0,56 s), tri (boucles 41, 40,
26, 30), `memset`/`memmove` des `resize`, `wrapCoordinate` non mise en ligne.

**7. Décision.** Retenue, commit `ec341af`.

---

## Itération 7 — fusion des deux demi-pas de vitesse consécutifs · **retenue** · [stricte]

**1. Indice.** MAQAO (ONE-View it06) : boucles 15 et 14 (intégration,
vec3.hpp:15) 4,8 % + 2,9 % du temps, toutes deux 100 % vectorisées : CQA n'y voit
plus rien à gagner. L'indice vient de l'analyse A (§5) et d'un calcul de trafic :
par pas, `advancePositions` lit v, f, x et écrit v, x, puis `advanceVelocities` lit
v, f et écrit v : 8 tableaux de 128 Mo, à la vitesse de la mémoire (t_other
≈ 20 ms par pas, ≈ 50 Go/s). MAQAO (`-R1`) ne donne aucune métrique de trafic
mémoire (`total_dram_read` = 0).

**2. Hypothèse.** Entre deux calculs de forces, la fin d'un pas (v += ½dt·f) et
le début du suivant (v += ½dt·f ; x += dt·v) lisent les mêmes tableaux : en un
seul parcours, on ne lit v, f, x et n'écrit v, x qu'une fois (5 tableaux au lieu
de 8). Attendu : t_other × 5/8, soit −0,45 s sur le cas long (−3 %).

**3. Modification.** `src/main.cpp` : `advanceVelocitiesThenPositions` (les deux
demi-pas, atome par atome, mêmes opérations) ; dans `simulate`, `advancePositions`
n'est appelée qu'au premier pas, et après un pas affiché (où les vitesses de fin
de pas sont nécessaires à l'affichage, les deux moitiés restent séparées).

**4. Vérification.** `nonreg.py` : 34 cas réussis, stricte, écart 0 (y compris
les cas affichés tous les 10 pas, qui passent par les deux chemins).

**5. Mesure** [it07_fusion_demi_pas] :

| Cas | Version | t_total | t_force | t_neigh | t_other | init | mémoire |
|---|---|---|---|---|---|---|---|
| groupe | it06 | 4,807 (CV 0,26 %) | 3,687 | 0,713 | 0,409 | 1,116 | 1 080 Mo |
| groupe | it07 | 4,681 (CV 0,27 %) | 3,685 | 0,720 | 0,279 | 1,116 | 1 080 Mo |
| | gain | **−2,6 % concluant** | n. c. | n. c. | **−31,9 %** | n. c. | 0 |
| long | it06 | 14,466 (CV 0,18 %) | 11,074 | 2,174 | 1,217 | 1,112 | 1 080 Mo |
| long | it07 | 14,087 (CV 0,16 %) | 11,097 | 2,181 | 0,807 | 1,112 | 1 080 Mo |
| | gain | **−2,6 % concluant** | n. c. | n. c. | **−33,7 %** | n. c. | 0 |

t_other passe sous celui de l'origine (0,890 s sur le cas long).

**6. Contrôle MAQAO** (`docs/maqao/it07/`) : une seule boucle d'intégration
(boucle 14, vec3.hpp:15) : 0,74 s, CQA 13,83 cycles, 100 % vectorisée, au lieu
de 0,75 + 0,44 s. `std::fill` des forces (boucle 22) : 0,44 s (2,9 %).

**7. Décision.** Retenue, commit `8657493`.

---

## Itération 8 — remise à zéro des forces faite par la passe d'intégration · **retenue** · [stricte]

**1. Indice.** MAQAO (ONE-View it07) : boucle 22 (`std::fill` de f,
stl_algobase.h:922-923, appelée depuis force.cpp) : 2,9 % du temps (0,44 s),
100 % vectorisée, CQA 4,5 cycles : rien à gagner selon CQA. Raisonnement sur le
trafic : `std::fill` parcourt 128 Mo par pas (lecture pour propriété + écriture),
alors que la passe d'intégration lit déjà f juste avant.

**2. Hypothèse.** Mettre f[i] à zéro dans la passe d'intégration, juste après sa
dernière lecture, supprime un parcours complet de f (la ligne de cache est déjà
présente). Attendu : −0,2 à −0,4 s sur le cas long (−2 %).

**3. Modification.** `computeForces` et `computeForcesAndSums` n'effacent plus f
et l'attendent nul (contrat écrit dans force.hpp). `advancePositions` et
`advanceVelocitiesThenPositions` (main.cpp) écrivent f[i] = 0 après usage ;
`NeighborList::build`, qui se sert de f comme espace de travail, le remet à zéro
à la fin (neighbor.hpp).

**4. Vérification.** `nonreg.py` : 34 cas réussis, stricte, écart 0.

**5. Mesure** [it08_zero_forces] :

| Cas | Version | t_total | t_force | t_neigh | t_other | init | mémoire |
|---|---|---|---|---|---|---|---|
| groupe | it07 | 4,700 (CV 0,40 %) | 3,703 | 0,718 | 0,277 | 1,116 | 1 080 Mo |
| groupe | it08 | 4,603 (CV 0,23 %) | 3,572 | 0,729 | 0,311 | 1,117 | 1 080 Mo |
| | gain | **−2,1 % concluant** | −3,5 % | n. c. | +12 % | n. c. | 0 |
| long | it07 | 14,083 (CV 0,10 %) | 11,088 | 2,186 | 0,807 | 1,115 | 1 080 Mo |
| long | it08 | 13,838 (CV 0,34 %) | 10,724 | 2,211 | 0,910 | 1,121 | 1 080 Mo |
| | gain | **−1,7 % concluant** | −3,3 % | +1,2 % | +12,8 % | n. c. | 0 |

Le temps passe de t_force (−0,36 s) à t_other (+0,10 s) : les durées par
partie ne se comparent plus directement à celles des versions précédentes.

**6. Contrôle MAQAO** (`docs/maqao/it08/`) : la boucle `std::fill` a disparu ;
la boucle d'intégration (boucle 14, désormais attribuée aussi à main.cpp:48)
passe de 0,74 à 0,88 s (CQA 8,0 cycles).

**7. Décision.** Retenue, commit `31f576e`.

---

## Itération 9 — préparation des candidats sans `resize` par intervalle · **retenue** · [stricte]

**1. Indice.** MAQAO (ONE-View it08) : boucle 37 (`CellNeighborhood::prepare`,
neighbor.cpp:250-257, avec `std::iota` et `vector::resize`) : 4,4 % du temps
(0,66 s pour 4 constructions), **258 chemins**, CQA 30,67 cycles par itération,
« Detected a slowdown caused by scalar integer instructions […] from 30.67 to
10.00 cycles ». Une itération = un intervalle (≈ 13 par cellule, ≈ 12 atomes
chacun). `perf report` (it06) : `std::vector<int>::_M_default_append` 1,2 %.

**2. Hypothèse.** Le coût est celui des 13 `resize` par cellule (contrôle de
capacité, mise à zéro des nouvelles places, puis réécriture par `iota`), pas
celui des ≈ 150 indices écrits. En dimensionnant le tampon une fois par cellule
et en écrivant les indices directement, la boucle 37 doit tomber à quelques
centièmes de seconde : ≈ −0,15 s par construction (−3 % sur le cas du groupe).

**3. Modification.** `src/neighbor.cpp`, `CellNeighborhood::prepare` : calcule le
nombre total de candidats (`candidates`, utilisé aussi pour dimensionner `found`),
agrandit `interior` seulement s'il est trop petit, écrit les indices par blocs
de 8 (débordement d'au plus 7 places, recouvert par les 3 zéros de fin), sans
`clear`/`resize`/`iota`.

**4. Vérification.** `nonreg.py` : 34 cas réussis, stricte, écart 0.

**5. Mesure** [it09_preparation] :

| Cas | Version | t_total | t_force | t_neigh | t_other | init | mémoire |
|---|---|---|---|---|---|---|---|
| groupe | it08 | 4,591 (CV 0,31 %) | 3,560 | 0,721 | 0,310 | 1,117 | 1 080 Mo |
| groupe | it09 | 4,399 (CV 0,10 %) | 3,548 | 0,536 | 0,312 | 1,053 | 1 080 Mo |
| | gain | **−4,2 % concluant** | n. c. | **−25,7 %** | n. c. | −5,7 % | 0 |
| long | it08 | 13,839 (CV 0,34 %) | 10,734 | 2,208 | 0,909 | 1,112 | 1 080 Mo |
| long | it09 | 13,234 (CV 0,18 %) | 10,706 | 1,619 | 0,910 | 1,047 | 1 080 Mo |
| | gain | **−4,4 % concluant** | n. c. | **−26,7 %** | n. c. | −5,8 % | 0 |

Gain supérieur à l'attendu : −0,19 s par construction (la boucle 37 n'en coûtait
que 0,165 s ; s'y ajoutent les `memset`/`_M_default_append` attribués ailleurs).

**6. Contrôle MAQAO** (`docs/maqao/it09/`) : la boucle de préparation est
remplacée par les boucles 40 (intervalles, 8 chemins, 0,11 s) et 41 (blocs de
8 indices, 0,12 s). La boucle 41 n'est **pas vectorisée** (`Vectorization Ratio`
0 %, CQA 8,67 cycles, 1,08 si vectorisée) : GCC n'a pas transformé le bloc de 8
en une écriture vectorielle, contrairement à ce que dit le commentaire écrit
d'abord (corrigé). `NeighborList::build` : 2,29 → 1,93 s.

**7. Décision.** Retenue, commit `bfdc6c3`.

---

## Itération 10 — noyau AVX2 : différences par voisin et `fnmadd`, plus de transposition inverse · **retenue** · [stricte]

**1. Indice.** MAQAO (ONE-View it09) : boucle 21 (boucle de forces), 69,8 % du
temps, CQA 17 cycles par groupe de 4 paires, « Performance is limited by
execution of FP multiply or FMA », ports P0 13, **P1 17, P5 16,5** cycles : les
trois ports vectoriels sont saturés (46,5 µops). Lecture du code machine
(objdump) : 44 µops vectorielles par groupe, dont 8 pour la transposition inverse
des forces et 3 multiplications `factor × dx/dy/dz` ; après chaque écriture dans
f, GCC relit les indices `j[1..3]` et refait leur `shl $5` (une écriture par
`__m256d*` peut, pour lui, modifier le tableau des voisins). Top-down (it09,
`docs/perf/it10_topdown.txt`) : `tma_core_bound` 28 %, `tma_divider` 25 %,
`tma_memory_bound` 32 %.

**2. Hypothèse.** Calculer les différences d_k = xi − xj voisin par voisin (un
Vec3 = un registre) et les transposer pour le calcul de r² ; la force du voisin
k est alors factor_k × d_k : on recopie factor_k dans les 4 éléments d'un
registre (1 permutation) et on écrit f[j_k] −= factor_k × d_k en un `fnmadd`.
Cela supprime la transposition inverse et les 3 multiplications : 44 → 36 µops
vectorielles, attendu CQA ≈ 14 cycles (−15 % sur la boucle si elle suit les
ports ; mesuré ≈ 21,8 cycles, donc gain réel incertain). Indices lus une fois
dans des variables locales.

**3. Modification.** `src/force.cpp`, `interiorPairs` (AVX2) seulement : d_k par
voisin puis transposition ; diffusion de factor_k par `_mm256_permute4x64_pd` ;
`f[j_k] = fnmadd(b_k, d_k, f[j_k])` ; f[i] += (b0·d0 + b1·d1) + (b2·d2 + b3·d3) ;
`i` en `size_t`. La formule de la force ne change pas ; l'ordre des opérations
oui (arrondis différents, autorisé en catégorie stricte).

Variante essayée d'abord (**it10a**, abandonnée) : diffuser factor_k en écrivant
factor en mémoire puis en relisant chaque élément (`vbroadcastsd` depuis la
mémoire, aucune µop de calcul au lieu de 4 permutations sur P5).

**4. Vérification.** `nonreg.py` : 34 cas réussis, stricte, écart 0 (les deux
variantes).

**5. Mesure** [it10_noyau_aos] :

| Cas | Version | t_total | t_force | t_neigh | t_other | init | mémoire |
|---|---|---|---|---|---|---|---|
| groupe | it09 | 4,413 (CV 0,28 %) | 3,557 | 0,546 | 0,313 | 1,056 | 1 080 Mo |
| groupe | it10 | 4,001 (CV 0,18 %) | 3,147 | 0,541 | 0,312 | 1,029 | 1 080 Mo |
| groupe | it10a | 6,426 (CV 0,06 %) | 5,577 | 0,542 | 0,310 | 1,138 | 1 080 Mo |
| | gain it10 | **−9,3 % concluant** | **−11,5 %** | n. c. | n. c. | −2,6 % | 0 |
| long | it09 | 13,237 (CV 0,25 %) | 10,699 | 1,621 | 0,911 | 1,053 | 1 080 Mo |
| long | it10 | 12,018 (CV 0,19 %) | 9,481 | 1,618 | 0,908 | 1,032 | 1 080 Mo |
| long | it10a | 19,223 (CV 0,06 %) | 16,685 | 1,623 | 0,911 | 1,135 | 1 080 Mo |
| | gain it10 | **−9,2 % concluant** | **−11,4 %** | n. c. | n. c. | −2,0 % | 0 |

it10a est 1,76 fois plus lente qu'it10 sur t_force. Compteurs (cas `-s 60`,
`docs/perf/it10_topdown.txt`) : `tma_l1_bound` 10,9 % (it10 : 3,7 %), cycles où un
seul port travaille 1,71 G (it10 : 0,42 G) ; les relectures attendent l'écriture
de factor. `ld_blocks.store_forward` ne bouge pas (3,1 M contre 2,9 M) : le
mécanisme exact n'est pas identifié.

**6. Contrôle MAQAO** (`docs/maqao/it10/`) : boucle 21 : CQA **17 → 14,33 cycles**
(P0 14,33, P1 14,17, P5 14,0), `Vectorization Ratio` 96 % ; temps 10,03 → 8,76 s
(−12,7 %, proche de la baisse CQA de 15,7 %). Mesuré : 8,76 s ≈ 19 cycles par
groupe, soit encore ≈ 4,5 cycles au-dessus du modèle (part mémoire, voir
`tma_memory_bound`).

**7. Décision.** it10 retenue, commit `747dd76` ; it10a abandonnée (comportement noté en
commentaire dans le code).

---

## Itération 11 — facteur de force avec w = σ²/r² et places de complément sans masque · **retenue** · [stricte]

**1. Indice.** MAQAO (ONE-View it10) : boucle 21, CQA 14,33 cycles, « limited
by execution of FP multiply or FMA », P0/P1/P5 à 14,3/14,2/14,0 : chaque µop
vectorielle retirée compte. Code machine : 40 µops vectorielles par groupe, dont
6 multiplications + 1 addition pour q et le facteur, et 2 comparaisons + 2 `and`
pour le masque (coupure et distance nulle). Mémoire (`docs/perf/it10_memoire.txt`,
cas du groupe) : `tma_l1_bound` 3,4 %, `tma_l2_bound` 0,3 %, `tma_l3_bound` 1,8 % ;
les lectures de x[j] et f[j] manquées en L1 sont servies par la L2 (499 M contre
10 M au-delà) : changer l'ordre des cellules (localité) gagnerait peu ; piste
écartée.

**2. Hypothèse.** (a) La division donne directement w = σ²/r² au lieu de 1/r² :
q = w³ (2 multiplications au lieu de 3), facteur = q (c1 q − c2) w avec
c1 = 48ε/σ², c2 = 24ε/σ² (1 fmsub + 2 multiplications au lieu de 3 mult. + 1
add. + 1 mult.). (b) Ajouter tiny = σ²·2⁻⁶⁴ à r² dans la première fma (sans
opération de plus) : une place de complément (d = 0) donne r² = tiny, un facteur
fini, et une force factor × 0 = 0 exactement ; le test r² > 0 et son `and`
disparaissent de la boucle des forces (ils restent dans celle des sommes, où
l'énergie et le viriel de ces places doivent être masqués). Pour une paire réelle,
tiny est 2⁶⁴ fois plus petit que σ² : r² change au plus d'un arrondi. 40 → 36
µops ; attendu CQA ≈ 12,8 cycles, −5 à −10 % sur la boucle.

**3. Modification.** `src/force.hpp` : `LennardJones::sigma2`. `src/force.cpp`,
version AVX2 seulement : constantes `sigma2`, `tiny`, `c1`, `c2` ; r² commence par
`fma(dx, dx, tiny)` ; masque `r² < rc²` seul ; `w = σ²/r²`, `q = w·w·w`,
`factor = (c1 q − c2) q w` ; dans les sommes, masque `counted` = coupure et
`r² > tiny` sur l'énergie et le viriel. Le chemin portable (`addPair`) garde la
forme d'origine.

**4. Vérification.** `nonreg.py` : 34 cas réussis, stricte, écart 0, y compris
`entree_f2` (σ = 0,9, ε = 1,2) et `entree_param` (σ = 1,1, ε = 0,5), où c1, c2 et
tiny diffèrent du cas σ = 1.

**5. Mesure** [it11_facteur] :

| Cas | Version | t_total | t_force | t_neigh | t_other | init | mémoire |
|---|---|---|---|---|---|---|---|
| groupe | it10 | 3,998 (CV 0,22 %) | 3,146 | 0,539 | 0,310 | 1,032 | 1 080 Mo |
| groupe | it11 | 3,853 (CV 0,31 %) | 2,999 | 0,543 | 0,311 | 1,029 | 1 080 Mo |
| | gain | **−3,6 % concluant** | **−4,7 %** | n. c. | n. c. | n. c. | 0 |
| long | it10 | 12,023 (CV 0,23 %) | 9,482 | 1,615 | 0,915 | 1,034 | 1 080 Mo |
| long | it11 | 11,525 (CV 0,19 %) | 8,996 | 1,620 | 0,905 | 1,025 | 1 080 Mo |
| | gain | **−4,1 % concluant** | **−5,1 %** | n. c. | n. c. | n. c. | 0 |

**6. Contrôle MAQAO** (`docs/maqao/it11/`) : boucle 21 : CQA **14,33 → 12,83
cycles** (P0 = P1 = P5 = 12,83 ; −10,5 %), temps 8,76 → 8,30 s (−5,3 %).
L'écart au modèle grandit : ≈ 18 cycles mesurés par groupe contre 12,83. Le
diviseur n'explique pas l'écart : `ARITH.DIV_ACTIVE` (it10) = 6,9 G cycles pour
≈ 840 M divisions vectorielles, soit 8,2 cycles par groupe.

**7. Décision.** Retenue, commit `f2d9598`.

---

## Itération 12 — paires à travers les bords en AVX2 · **retenue** · [stricte]

**1. Indice.** MAQAO (ONE-View it11) : boucle 20 (paires à travers les bords,
force.cpp:185-186 + `addPair`) : 4,4 % du temps (0,56 s), `Vectorization Ratio`
45 %, CQA 10 cycles par paire (une division scalaire par paire), « fully
vectorized » 6,38.

**2. Hypothèse.** Traiter ces paires par quatre avec le même calcul que la
boucle intérieure (≈ 4,5 cycles par paire selon le modèle) : boucle 20 ÷ 2, soit
≈ −0,3 s sur le cas long (−2,5 %).

**3. Modification.** `src/force.cpp` : le calcul des facteurs (transposition,
r², masque, w, q, énergie et viriel) passe dans `pairFactors`, commun aux deux
boucles (constantes dans `VectorConstants`) ; nouvelle `boundaryPairs` (AVX2) :
d_k = (x[i] − x[j]) − décalage, puis f[i_k] += b_k d_k et f[j_k] −= b_k d_k paire
par paire, dans l'ordre (un atome peut revenir plusieurs fois dans un groupe :
les paires d'un même atome i se suivent) ; version portable inchangée, déplacée
dans une fonction `boundaryPairs`. `src/neighbor.cpp` : `imagePairs` complétée à
un multiple de 4 par des paires (0, 0, image nulle), de distance nulle, sans
effet ni en AVX2 (tiny) ni en portable (test r² > 0). Boucle intérieure
inchangée (68 instructions au lieu de 69, allocation des registres).

**4. Vérification.** `nonreg.py` : 34 cas réussis, stricte, écart 0.

**5. Mesure** [it12_bords_avx2] :

| Cas | Version | t_total | t_force | t_neigh | t_other | init | mémoire |
|---|---|---|---|---|---|---|---|
| groupe | it11 | 3,843 (CV 0,12 %) | 2,994 | 0,539 | 0,311 | 1,019 | 1 080 Mo |
| groupe | it12 | 3,806 (CV 0,11 %) | 2,952 | 0,537 | 0,314 | 1,037 | 1 080 Mo |
| | gain | **−1,0 % concluant** | −1,4 % | n. c. | n. c. | n. c. | 0 |
| long | it11 | 11,537 (CV 0,13 %) | 9,012 | 1,612 | 0,906 | 1,026 | 1 080 Mo |
| long | it12 | 11,426 (CV 0,12 %) | 8,897 | 1,620 | 0,910 | 1,034 | 1 080 Mo |
| | gain | **−1,0 % concluant** | −1,3 % | n. c. | n. c. | n. c. | 0 |

Gain trois fois plus faible que prévu.

**6. Contrôle MAQAO** (`docs/maqao/it12/`) : boucle 20 : `Vectorization Ratio`
45 → 98 %, CQA 18,5 cycles pour 4 paires (4,6 par paire au lieu de 10, ×2,2),
mais temps 0,56 → 0,41 s seulement (×1,37). Une paire à travers un bord relie
deux atomes de faces opposées de la boîte : les lectures de x[j] et f[j] sortent
du cache, ce que le modèle CQA (« données en L1 ») ne voit pas. Estimation
(supposée, non mesurée par compteur) : ≈ 1,9 % des paires traversent un bord,
soit ≈ 3 M paires par pas, ≈ 12 cycles par paire mesurés.

**7. Décision.** Retenue, commit `9a503a9` (gain concluant ; le code commun `pairFactors` évite
de dupliquer le calcul).

---

## Itération 13 — application des forces par multiplication + soustraction (équilibrer les ports) · **abandonnée**

**1. Indice.** Pas MAQAO : compteurs par port de ce processeur
(`docs/perf/it12_ports.txt`, `perf record` groupé sur `fp_arith_dispatched.v0…v3`).
Dans `computeForces`, par groupe de 4 paires : 18,6 cycles ; V0 8,1 et V1 8,1
opérations flottantes (= les 16 multiplications/fma du groupe), V2 3,0 et V3 3,0
(= les 6 additions/soustractions). Les additions ont donc leurs propres ports
(V2, V3), ce que le modèle Raptor Lake de MAQAO (P0/P1/P5 partagés) ne
représente pas.

**2. Hypothèse.** Si V0/V1 limitent, remplacer les 4 `fnmadd` et la somme
(2 mul + 2 fma) par g_k = b_k·d_k (4 mul), f[j_k] −= g_k (4 sub) et
f[i] += (g0+g1)+(g2+g3) (4 add) fait passer V0/V1 de 8 à 6 opérations par port
et V2/V3 de 3 à 6 : boucle −10 à −25 %.

**3. Modification.** `src/force.cpp`, application des forces dans
`interiorPairs` (copie gardée : `travail/variantes/it13_force.cpp`).

**4. Vérification.** `nonreg.py` : 34 cas réussis, stricte.

**5. Mesure** [it13_mul_sub] :

| Cas | Version | t_total | t_force |
|---|---|---|---|
| groupe | it12 | 3,846 (CV 0,12 %) | 2,974 |
| groupe | it13 | 3,929 (CV 0,20 %) | 3,070 |
| | écart | **+2,2 % (plus lent), concluant** | +3,2 % |
| long | it12 | 11,517 (CV 0,79 %) | 8,960 |
| long | it13 | 11,842 (CV 0,22 %) | 9,273 |
| | écart | **+2,8 % (plus lent), concluant** | +3,5 % |

(it12 mesure ici 3,846 s contre 3,806 s dans la série it12 : écart d'un jour à
l'autre de 1 %, d'où la règle de toujours remesurer la référence dans la même série.)

**6. Contrôle.** Hypothèse réfutée : V0/V1 ne sont pas le facteur limitant. Pour
savoir ce qui limite, des **variantes de diagnostic** (résultats faux, temps
seulement ; `travail/variantes/diag/`, série `diag_noyau_it12_b`, cas du groupe,
CPU 6, machine perturbée pendant la série : CV 1 à 5 %) retirent chacune un
élément du noyau d'it12 :

| Variante | t_force | écart | verdict |
|---|---|---|---|
| it12 | 3,066 (CV 2,1 %) | | |
| D1 : sans la chaîne f[i] (somme dans un registre) | 2,978 | −2,9 % | n. c. |
| D2 : i sans dépendance à first[i+1] | 3,027 | −1,3 % | n. c. |
| D3b : sans les mises à jour de f[j] (4 sommes en registres) | 2,827 | −7,8 % | concluant |
| D4 : multiplication au lieu de la division | 2,890 | −5,8 % | n. c. |
| D6 : x[j] toujours en L1 (32 positions fixes) | 3,102 | +1,2 % | n. c. |

(Une première variante D3, qui chaînait les 4 fnmadd d'un groupe à l'autre, mesurait une
chaîne de dépendance qu'elle avait elle-même créée ; écartée.) Lecture : aucun
élément ne domine ; la boucle est limitée par l'ensemble de ses opérations (≈ 68
instructions par groupe), pas par un goulot unique ; la localité des lectures de
x[j] ne compte pas (D6), comme l'indiquait `tma_l2_bound` (it10).

**7. Décision.** Abandonnée (code revenu à it12, code machine vérifié identique).
Première itération consécutive sans gain.

---

## Itération 14 — demi-voisinage et préparation des candidats en un seul parcours · **abandonnée**

**1. Indice.** MAQAO (ONE-View it12) : hors `findAmong` (boucle 40, 0,95 s), la
construction passe 0,37 s (4 constructions) dans `halfStencil` (boucle 46,
`push_back` des intervalles, 0,14 s) et `prepare` (boucles 41 et 42, 0,23 s) ;
boucle 42 (écriture des indices par blocs de 8) non vectorisée
(`Vectorization Ratio` 0 %, CQA 8,5 cycles, 1,06 si vectorisée).

**2. Hypothèse.** Écrire les indices directement pendant le parcours du
demi-voisinage (plus de vecteur `ranges` intermédiaire) et vectoriser
explicitement l'écriture par blocs de 8 : ≈ −0,06 s par construction (−1,5 %).

**3. Modification.** `src/neighbor.cpp` : `halfStencil` appelle une fonction
`visit(begin, end, image)` au lieu de remplir un vecteur ; `prepare` y écrit les
indices (`appendIndices`, `_mm256_storeu_si256` en AVX2). Copie gardée :
`travail/variantes/it14_neighbor.cpp`.

**4. Vérification.** `nonreg.py` : 34 cas réussis, stricte, écart 0.

**5. Mesure** [it14_demi_voisinage] (machine perturbée : CV de t_total 1,4 à 2,8 %) :

| Cas | Version | t_total | t_neigh |
|---|---|---|---|
| groupe | it12 | 4,074 (CV 2,7 %) | 0,555 (CV 1,0 %) |
| groupe | it14 | 4,125 (CV 2,5 %) | 0,597 (CV 2,2 %) |
| | écart | +1,3 % n. c. | **+7,4 % (plus lent), concluant** |
| long | it12 | 11,965 (CV 1,4 %) | 1,648 (CV 0,6 %) |
| long | it14 | 12,037 (CV 2,8 %) | 1,774 (CV 0,5 %) |
| | écart | +0,6 % n. c. | **+7,7 % (plus lent), concluant** |

**6. Contrôle.** Code machine : tout est mis en ligne dans `build` (aucun appel
de plus). `perf stat` (CPU 4) : instructions 83,9 G → 82,7 G, erreurs de
prédiction 25,6 M → 27,8 M (+2,2 M, ≈ 33 M cycles : environ 15 % de la perte de
≈ 220 M cycles par construction). Le reste n'est pas expliqué. Supposé, non
mesuré : les indices écrits par blocs de 32 octets puis relus aussitôt par
`findAmong` à des décalages quelconques (lectures de 16 octets) ne peuvent pas
être transmis par le tampon d'écriture.

**7. Décision.** Abandonnée (code revenu à it12, code machine vérifié identique).
Deuxième itération consécutive sans gain.

---

## Itération 15 — coordonnées des candidats en trois tableaux, copiées par cellule · **abandonnée**

**1. Indice.** MAQAO, version livrée (`docs/maqao/finale/cqa_boucle_40.txt`) :
boucle 40 (`findAmong` AVX2) 7,7 % du temps, 44 µops pour 4 candidats, « front
end : 7,50 cycles », port P5 à 7,00 cycles (permutations de la transposition :
4 `unpack` + 3 `permute2f128` par groupe), « found no such bottlenecks ».

**2. Hypothèse.** Si la boucle est limitée par le nombre de µops (frontal) et
par P5, lire des coordonnées déjà rangées en tableaux x, y, z (3 lectures au
lieu de 4 lectures + 7 permutations) la ramène de 44 à 36 µops. Transposer une
fois par cellule ne suffit pas (14 µops par groupe et par cellule pour 2,4 × 8
économisés, gain ≈ 0,3 % de t_total, sous le bruit) : toutes les positions sont
donc transposées une fois par construction dans l'espace de travail `system.f`
(pas de mémoire en plus), puis chaque cellule copie les tranches de ses
candidats (6 µops par groupe). Prévu (supposé) : µops de `findAmong` −12 %,
t_total ≈ −0,6 % (au-dessus du seuil du cas long, ≈ 0,3 %).

**3. Modification.** `src/neighbor.cpp` : `splitCoordinates` (transposition
globale), copie des coordonnées dans `CellNeighborhood::prepare` par blocs de 4,
`findAmong` AVX2 lit `x + k`, `y + k`, `z + k` ; chemin portable inchangé
(copie gardée : `travail/variantes/it15_neighbor.cpp`).

**4. Vérification.** `nonreg.py` : 34 cas réussis, stricte, écart 0. Petits
systèmes (`-s 1`, `-s 2`, `-s 3`, `-nx 1 -ny 2 -nz 3`, `-s 5`) : T, U, P
identiques à la version livrée ; valgrind (3 petits cas) : aucune erreur.

**5. Mesure** [it15_coordonnees] (référence : version livrée `finale`, machine calme,
47-53 °C) :

| Cas | Version | t_total | t_neigh |
|---|---|---|---|
| groupe | finale | 3,784 (CV 0,19 %) | 0,538 (CV 0,28 %) |
| groupe | it15 | 3,791 (CV 0,11 %) | 0,548 (CV 0,49 %) |
| | écart | +0,2 % n. c. | **+2,0 % (plus lent), concluant** |
| long | finale | 11,368 (CV 0,10 %) | 1,610 (CV 0,40 %) |
| long | it15 | 11,401 (CV 1,03 %) | 1,658 (CV 6,8 %) |
| | écart | +0,3 % n. c. | +3,0 % n. c. |

t_force inchangé (−0,1 % et +0,04 %), mémoire identique (1 080,4 Mo).

**6. Contrôle.** `perf stat` (CPU 4, cas du groupe, 2 constructions,
`docs/perf/it15_stat.txt`) : instructions 83,9 G → 81,7 G (−2,15 G, ≈ −1,1 G par
construction : la baisse prévue est là), mais cycles 25,61 G → 25,58 G
(inchangés) ; erreurs de prédiction 25,6 M → 29,4 M (+3,8 M : la copie par
intervalle est une boucle de plus dont le nombre de tours varie, comme dans
it14) ; défauts L1 +17 à +33 M selon l'exécution (lectures non alignées de la
transposition globale et des copies). La boucle 40 n'était donc pas limitée par
le nombre de µops : le « front end 7,50 cycles » de CQA ne décrit pas ce qui la
limite sur cette machine (supposé : latence des lectures de x[j] et des
écritures de `found` relues ; non mesuré).

**7. Décision.** Abandonnée (code revenu à `414d60d`, code machine vérifié
identique). Variante non essayée : copie des coordonnées dans la même boucle
que l'écriture des indices (supprime les erreurs de prédiction ajoutées) ;
gain estimé ≤ 0,3 % de t_total, sous le bruit.
Troisième itération consécutive sans gain (it13, it14, it15) : **fin de la
phase C**, conformément au critère d'arrêt.

---

## Clôture de la phase C

- Critère d'arrêt atteint : trois itérations consécutives sans gain (it13 :
  ports, it14 et it15 : construction de la liste).
- Pistes restantes en catégorie stricte, toutes estimées sous le bruit ou sans
  levier identifié : boucle de forces (aucun élément dominant, variantes de
  diagnostic de it13), construction (it14, it15 : moins d'instructions ne donne
  pas moins de cycles), intégration (débit mémoire). Piste tolérante (simple
  précision) non faite : hors mesure officielle (`RELAIS.md` §6).
- Suite : phase D (`phase_D.md`), relecture (`414d60d`), série finale `finale`,
  `RAPPORT.md`, `RELAIS.md`.

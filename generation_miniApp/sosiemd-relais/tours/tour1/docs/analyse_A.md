# Analyse A — à partir du code source et d'un profil simple

*Phase A : seuls le code source, les durées de `PERF_SUMMARY` et un profil par
fonction et par boucle (`maqao lprof`, `perf record`) ont servi. Pas de CQA, pas de
rapport ONE-View, pas de compteurs matériels (`perf stat`), pas de lecture
d'assembleur. Ce fichier est figé au début de la phase B.*

## 1. Données utilisées

| Source | Fichier |
|---|---|
| Série A/A de l'origine, CPU 6, 5 + 5 exécutions (série `m00_origine_bruit`) | `docs/mesures/series.csv` |
| `maqao lprof`, cas long, CPU 6 (fonctions, boucles) | `docs/maqao/origine/lprof_fonctions_long.txt`, `lprof_boucles_long.txt` |
| `perf record -F 999`, cas long, CPU 6 (fonctions, lignes) | `docs/perf/origine_long_record.txt` |
| Temps par pas : même entrée que le cas long, mais affichage à chaque pas (colonne « Time » cumulée) — une exécution, exploratoire | `docs/mesures/explo_origine_pas_a_pas.txt` |

Durées de l'origine (médianes de 5 exécutions, CPU 6) :

| Cas | t_total | t_force | t_neigh | t_other | init | mémoire |
|---|---|---|---|---|---|---|
| groupe (20 pas, 1 reconstruction dans la boucle) | 8,057 s | 6,840 s (84,9 %) | 0,906 s (11,2 %) | 0,306 s (3,8 %) | 1,53 s | 971 Mo |
| long (60 pas, 3 reconstructions) | 35,94 s | 32,30 s (89,9 %) | 2,73 s (7,6 %) | 0,89 s (2,5 %) | 1,54 s | 971 Mo |

Bruit : CV de `t_total` 0,05 à 0,3 % ; un gain de 1 % est donc mesurable.

## 2. Où passe le temps

`maqao lprof`, cas long (temps d'exécution sous lprof 37,6 s) :

| Fonction / boucle | Source | Part |
|---|---|---|
| `computeForces` (pas non affichés) | force.cpp | **84,5 %** |
| ↳ boucle 20, interne : paires de l'atome i | force.cpp:37-39 (+ `addPair` 11-14, vec3.hpp) | **77,3 %** |
| ↳ boucle 19, externe : atomes i | force.cpp:34-41 | 4,1 % |
| ↳ boucle 18, paires à travers les bords (`imagePairs`) | force.cpp:45-46 | 2,4 % |
| ↳ boucle 21, `std::fill` des forces | force.cpp:31 | 0,8 % |
| `findWithin` (construction de la liste) | neighbor.cpp:134-142 | 7,2 % |
| `computeForcesAndSums` (pas affichés) | force.cpp | 2,6 % |
| `main` (intégration en ligne : boucles 17 et 15) | main.cpp:26-34 | 2,3 % |
| `NeighborList::build` hors `findWithin` (tri, halfStencil, insert) | neighbor.cpp | 1,9 % |
| `createSystem` (initialisation) | system.cpp | 0,4 % |

`perf record` donne la même répartition par fonction (`computeForces` 84,3 %,
`findWithin` 6,8 %). Par ligne, les échantillons de la boucle de forces sont
étalés sur toutes ses lignes (force.cpp:14 14 %, vec3.hpp:11 13 %, vec3.hpp:13
12 %, vec3.hpp:7 9 %, force.cpp:12 9 %, force.cpp:37 7,5 %, force.cpp:11 6 %…) :
aucune instruction isolée ne domine à ce niveau de détail.

**Conclusion : un seul point chaud, la boucle interne de forces (force.cpp:37-39),
≈ 80 % du temps du cas long.** La construction de liste vient ensuite (≈ 9 %),
l'intégration (≈ 2,5 %).

## 3. Une observation décisive : le coût d'un pas dépend de l'état du système

Le travail d'un pas de forces est constant (mêmes 155 M paires, voir §4), mais
son temps ne l'est pas (affichage à chaque pas, donc énergie calculée à chaque pas) :

| Pas | 1 | 5 | 10 | 15 | 19 | 20 (reconstruction) | 21-39 | 41-59 |
|---|---|---|---|---|---|---|---|---|
| durée (s) | 0,300 | 0,309 | 0,397 | 0,530 | 0,558 | 1,603 | 0,70-0,71 | 0,69-0,71 |

Même constat avec les médianes : 0,342 s de force par pas sur les pas 1-20 du
cas du groupe, (32,30 − 6,84) / 40 = 0,636 s par pas sur les pas 21-60 du cas long.
**Le pas « liquide » coûte deux fois le pas « cristal ».**

Le système part d'un réseau cubique à faces centrées (CFC) parfait, qui fond
pendant les premiers pas (T passe de 1,44 à 0,64). Deux explications possibles :

1. **Branchement mal prédit** dans `addPair` : `if (r2 >= lj.cutoffSquared) return;`
   (force.cpp:11). La liste contient les paires à moins de rc + peau = 2,8 ; seules
   (2,5/2,8)³ ≈ 71 % sont à moins de rc = 2,5. Dans le cristal, les distances
   sont celles des couches du réseau (1,19 ; 1,68 ; 2,06 ; 2,38 à l'intérieur ;
   2,66 à l'extérieur) : l'issue du test se répète d'un atome à l'autre et se
   prédit bien. Dans le liquide, elle est aléatoire avec p ≈ 0,71 : un prédicteur
   ne peut pas faire mieux qu'environ 29 % d'erreurs, soit ≈ 45 M erreurs par pas.
   À ~15-20 cycles par erreur et ~5 GHz (fréquence supposée, non mesurée), cela
   fait 0,13 à 0,18 s par pas, auxquels s'ajoute la perte du recouvrement des
   accès mémoire (chaque vidage du pipeline annule les chargements de x[j] et
   f[j] lancés par anticipation).
2. **Localité mémoire** qui se dégrade quand les atomes bougent. Elle est
   contredite par le saut au pas 20 : la reconstruction retrie les atomes par
   cellule, la localité est donc *meilleure* juste après, et pourtant le pas
   passe de 0,56 à 0,70 s. Ce qui change au pas 20, c'est que la liste est
   reconstruite à partir d'une configuration désordonnée : l'ordre des distances
   dans la liste perd la régularité du réseau.

L'hypothèse 1 est la plus probable (confiance moyenne : je ne peux pas compter
les erreurs de prédiction dans cette phase). Conséquence pratique : le cas du
groupe (20 pas, presque tous « cristal ») sous-représente ce coût ; le cas long
(40 pas sur 60 « liquides ») est plus représentatif d'une vraie simulation.

## 4. Pourquoi la boucle de forces coûte ce qu'elle coûte

Ordres de grandeur (calculés) : densité 0,8442, rc + peau = 2,8 → 77,6 voisins
par atome, 38,8 dans la demi-liste, **155 M paires par pas**, dont 71 % à moins
de rc. Liste : 155 M × 4 o = **621 Mo** (c'est l'essentiel des 971 Mo) ; x, v, f :
3 × 96 Mo.

- **Coût par paire.** 0,30 s / 155 M = 1,9 ns ≈ 10 cycles par paire dans le
  cristal ; 0,64 s → 4,1 ns ≈ 20 cycles dans le liquide (à 5 GHz supposés).
  Une paire demande ~25 opérations flottantes, une division, 1 indice + 3
  lectures (x[j]) + 3 lectures-écritures (f[j]).
- **Densité de calcul / mémoire.** Par pas, ≈ 0,8 Go lus (liste en flux, x et f
  en accès quasi locaux grâce au tri par cellule) en 0,64 s : ≈ 1,3 Go/s, très
  loin de la bande passante d'un cœur (plusieurs dizaines de Go/s). La boucle
  n'est pas limitée par la mémoire dans son état actuel ; elle est limitée par
  l'exécution (latences, branchements).
- **Vectorisation.** Je suppose la boucle scalaire : le `return` conditionnel
  et l'écriture dispersée `f[j] -= force` (force.cpp:17) empêchent le
  compilateur de la vectoriser (pas d'instruction de dispersion en AVX2, et il
  ne peut pas prouver que les j d'un atome sont distincts — ils le sont).
  Une boucle vectorisée sur 4 doubles pourrait diviser le coût de calcul par 2 à 3.
- **Structure de données.** `Vec3` en tableau de structures de 24 octets : un
  vecteur AVX2 de 4 doubles ne tombe pas sur une position ; il faudrait des
  chargements dispersés ou des permutations pour vectoriser.

## 5. Les autres parties

- **Construction de la liste (t_neigh, 7,6 à 11 %).** Cellules de côté 1,41
  (≈ (rc+peau)/2), 2,37 atomes par cellule ; le demi-voisinage compte 63
  cellules, soit ≈ 150 candidats par atome pour 38,8 retenus (26 %). `findWithin`
  est déjà sans branchement (compte conditionnel), mais scalaire. Coût mesuré :
  ≈ 0,9 s par construction, soit ≈ 1,5 ns par candidat.
- **Intégration (t_other, 2,5 à 3,8 %).** `advancePositions` et
  `advanceVelocities` parcourent x, v, f (96 Mo chacun) : ≈ 0,77 Go par pas en
  15 ms — limitées par la mémoire. Les deux demi-pas de vitesse consécutifs
  pourraient être fusionnés, et le `std::fill` de f aussi.
- **Paires à travers les bords (2,4 %)** : 2 % des paires, mais par un chemin
  plus lent (lecture de `imageShifts`).
- **Initialisation (1,5 s)** : hors objectif.

## 6. Optimisations envisagées, classées

Gain estimé par la loi d'Amdahl : gain = p × (1 − 1/s), p la part du temps
concernée, s l'accélération de cette partie. Les parts sont celles du cas long
(cas du groupe entre parenthèses quand il diffère nettement).

| # | Piste | Partie visée (p) | Accélération supposée de la partie | Gain attendu sur t_total | Catégorie | Confiance |
|---|---|---|---|---|---|---|
| 1 | **Force sans branchement** : calculer toutes les paires de la liste et annuler la force (sélection) au-delà de rc, au lieu du `return` | boucle interne 80 % | pas liquide 0,64 → ~0,38 s (≈ ×1,7) ; pas cristal inchangé | **long −30 %, groupe −5 à −10 %** | stricte (les paires hors coupure ajoutent exactement 0) | moyenne (dépend de l'hypothèse 1) |
| 2 | **Vectorisation AVX2 de la boucle de forces** (4 paires à la fois, positions complétées à 4 doubles ou en tableaux séparés, dispersion de f[j] en scalaire), derrière une garde `__AVX2__` avec chemin portable | boucle interne (après #1) | ×2 à ×3 sur le calcul | **−30 à −50 % supplémentaires** | stricte (réordonne les sommes) | moyenne-faible sur l'ampleur |
| 3 | Structure de données des positions : `Vec3` complété à 32 octets ou SoA, pour faciliter #2 | force + construction | dépend de #2 | inclus dans #2 | stricte | moyenne |
| 4 | Construction de la liste plus rapide : test de distance vectorisé, moins de candidats (cellules plus petites ou exclusion des cellules trop lointaines) | t_neigh 7,6 % (11 %) | ×1,5 à ×2 | −2,5 à −4 % (−4 à −6 %) | stricte | moyenne |
| 5 | Fusion des demi-pas de vitesse et de la remise à zéro des forces avec d'autres boucles | t_other 2,5 % (3,8 %) | ×1,5 | −1 % | stricte (arrondis différents mais ≪ 1e-6) | élevée sur le principe, gain faible |
| 6 | Paires à travers les bords traitées comme les autres (décalage par rangée de cellules) | 2,4 % | ×2 | −1 % | stricte | moyenne |
| 7 | Simple précision (positions relatives, forces) — **tolérante** | force | ×1,5 à ×2 (8 floats par vecteur, moitié moins de mémoire) | −20 à −40 % sur la version vectorisée | tolérante (`-D`) | faible à moyenne (contrôle physique à passer) |
| 8 | Liste complète (chaque paire deux fois) pour supprimer l'écriture dispersée et laisser le compilateur vectoriser | force | ×2 de travail, vectorisation automatique incertaine | incertain, peut être négatif | stricte | faible |

Ordre de travail retenu : #1 (simple, teste l'hypothèse 1), puis #2/#3, puis #4,
#5, #6, et #7 en variante tolérante si le temps le permet. Les options de
compilation (inlining, etc.) relèvent de la phase D.

## 7. Ce que je ne sais pas à ce stade

- Si la boucle de forces est vectorisée ou non par GCC (supposé : non).
- Le nombre réel d'erreurs de prédiction de branchement (supposé : ≈ 29 % des paires dans le liquide).
- La fréquence effective du CPU 6 pendant le calcul (supposée ≈ 5 GHz).
- Si les accès à x[j] et f[j] manquent le cache L1/L2 (le tri par cellule devrait les rendre locaux).

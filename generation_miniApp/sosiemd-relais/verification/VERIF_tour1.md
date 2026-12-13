# Vérification indépendante du tour 1

*Produit par le processus de vérification du relais, le 2026-12-13 à 09:40. Toutes les versions sont recompilées depuis le dépôt, testées et remesurées ici, dans les mêmes conditions.*

## 1. Versions vérifiées

- Version de départ : `origine` (02f9ea4) ; version livrée : `tour1` (414d60d), 13 commit(s).
- Options de compilation de la version livrée (`Makefile`) : `-Ofast -g -march=native -funroll-loops -fno-inline-functions -fno-omit-frame-pointer`
- Variantes tolérantes vérifiées : aucune

| n° | Commit | Catégorie annoncée | Sujet |
|---|---|---|---|
| c01 | `9d3ac3c` | stricte | [stricte] Force de Lennard-Jones sans branchement |
| c02 | `90056f0` | stricte | [stricte] Boucle de forces vectorisée en AVX2 (4 voisins par registre) |
| c03 | `c29534e` | stricte | [stricte] Opérations de Vec3 sur les quatre composantes |
| c04 | `60a1882` | stricte | [stricte] Listes de voisins complétées à un multiple de 4, boucle de forces unique |
| c05 | `f3b7a53` | stricte | [stricte] Construction de liste : candidats préparés une fois par cellule |
| c06 | `ec341af` | stricte | [stricte] Construction de liste : balayage des candidats en AVX2 |
| c07 | `8657493` | stricte | [stricte] Fusion des deux demi-pas de vitesse consécutifs |
| c08 | `31f576e` | stricte | [stricte] Remise à zéro des forces faite par la passe d'intégration |
| c09 | `bfdc6c3` | stricte | [stricte] Préparation des candidats sans resize par intervalle |
| c10 | `747dd76` | stricte | [stricte] Noyau AVX2 : différences par voisin et fnmadd, sans transposition inverse |
| c11 | `f2d9598` | stricte | [stricte] Facteur de force avec w = sigma2/r2, places de complément sans masque |
| c12 | `9a503a9` | stricte | [stricte] Paires à travers les bords en AVX2 |
| c13 | `414d60d` | stricte | [stricte] Relecture : README, commentaires, réserve de la liste avec le complément |

## 2. Compilation et non-régression

Référence : `origine`, mêmes cas pour toutes les versions : `-i entrees/in.param_analyse -s 10 -n 1`, `-i entrees/in.param_analyse -s 10 -n 100`, `-i entrees/in.param_analyse -s 20 -n 200`, `-i entrees/in.param_analyse -s 100`, `-i entrees/in.a10 -s 16 -n 300`, `-i entrees/in.param -s 12 -n 200`, `-i entrees/in.f2 -n 200`, `-i entrees/in.a10 -nx 14 -ny 10 -nz 7 -n 200`, `-i entrees/in.a10 -s 3 -n 200`, `-i entrees/in.a10 -s 4 -n 200`, `-i entrees/absent.in -s 4`. Stricte : pas 0 identique à l'affichage et écart relatif ≤ 1e-6 ensuite ; tolérante : < 1e-2.

| Version | Rôle | Compilation | Non-régression | Écart max | Cas hors 1e-6 |
|---|---|---|---|---|---|
| c01 | c01 à son rang | oui | stricte | 0.0e+00 |  |
| c02 | c02 à son rang | oui | stricte | 0.0e+00 |  |
| c03 | c03 à son rang | oui | stricte | 0.0e+00 |  |
| c04 | c04 à son rang | oui | stricte | 0.0e+00 |  |
| c05 | c05 à son rang | oui | stricte | 0.0e+00 |  |
| c06 | c06 à son rang | oui | stricte | 0.0e+00 |  |
| c07 | c07 à son rang | oui | stricte | 0.0e+00 |  |
| c08 | c08 à son rang | oui | stricte | 0.0e+00 |  |
| c09 | c09 à son rang | oui | stricte | 0.0e+00 |  |
| c10 | c10 à son rang | oui | stricte | 0.0e+00 |  |
| c11 | c11 à son rang | oui | stricte | 0.0e+00 |  |
| c12 | c12 à son rang | oui | stricte | 0.0e+00 |  |
| c13 | c13 à son rang | oui | stricte | 0.0e+00 |  |
| sans01 | livrée sans c01 | ne s'applique pas sans conflit | — | — |  |
| seul02 | c02 seul | oui | stricte | 0.0e+00 |  |
| sans02 | livrée sans c02 | ne s'applique pas sans conflit | — | — |  |
| seul03 | c03 seul | ne s'applique pas sans conflit | — | — |  |
| sans03 | livrée sans c03 | oui | stricte | 0.0e+00 |  |
| seul04 | c04 seul | ne s'applique pas sans conflit | — | — |  |
| sans04 | livrée sans c04 | ne s'applique pas sans conflit | — | — |  |
| seul05 | c05 seul | ne s'applique pas sans conflit | — | — |  |
| sans05 | livrée sans c05 | ne s'applique pas sans conflit | — | — |  |
| seul06 | c06 seul | ne s'applique pas sans conflit | — | — |  |
| sans06 | livrée sans c06 | ne s'applique pas sans conflit | — | — |  |
| seul07 | c07 seul | oui | stricte | 0.0e+00 |  |
| sans07 | livrée sans c07 | ne s'applique pas sans conflit | — | — |  |
| seul08 | c08 seul | ne s'applique pas sans conflit | — | — |  |
| sans08 | livrée sans c08 | ne s'applique pas sans conflit | — | — |  |
| seul09 | c09 seul | ne s'applique pas sans conflit | — | — |  |
| sans09 | livrée sans c09 | oui | stricte | 0.0e+00 |  |
| seul10 | c10 seul | ne s'applique pas sans conflit | — | — |  |
| sans10 | livrée sans c10 | ne s'applique pas sans conflit | — | — |  |
| seul11 | c11 seul | ne s'applique pas sans conflit | — | — |  |
| sans11 | livrée sans c11 | ne s'applique pas sans conflit | — | — |  |
| seul12 | c12 seul | ne s'applique pas sans conflit | — | — |  |
| sans12 | livrée sans c12 | ne s'applique pas sans conflit | — | — |  |
| seul13 | c13 seul | ne s'applique pas sans conflit | — | — |  |
| portable | portable | oui | stricte | 0.0e+00 |  |

## 3. Mesures de la version livrée

Séries alternées sur le CPU 6 réservé (`outils/mesurer.sh`), médianes ; « n. c. » : écart inférieur à deux fois le coefficient de variation.

**Série `rang`, cas groupe**

| Version | t_total (s) | CV | t_force | t_neigh | t_other | init (s) | mémoire (Mo) | gain / origine |
|---|---|---|---|---|---|---|---|---|
| origine | 8.047 | 0.30 % | 6.853 | 0.904 | 0.289 | 1.546 | 971 |  |
| c13 | 3.753 | 0.24 % | 2.914 | 0.540 | 0.298 | 1.035 | 1080 | −53,4 % |

**Série `livree`, cas long**

| Version | t_total (s) | CV | t_force | t_neigh | t_other | init (s) | mémoire (Mo) | gain / origine |
|---|---|---|---|---|---|---|---|---|
| origine | 36.188 | 0.25 % | 32.593 | 2.723 | 0.861 | 1.548 | 971 |  |
| c13 | 11.217 | 0.09 % | 8.746 | 1.608 | 0.868 | 1.023 | 1080 | −69,0 % |

- Annoncé par la fiche de relais, version livrée, cas groupe : 3.757 s ; mesuré ici : 3.753 s (+0.1 %).
- Annoncé par la fiche de relais, version livrée, cas long : 11.233 s ; mesuré ici : 11.217 s (+0.1 %).

## 4. Chaque optimisation, mesurée trois fois

Gain sur `t_total`, cas du groupe (négatif = plus rapide) : **seul** = commit appliqué seul sur la version de départ ; **à son rang** = par rapport au commit précédent ; **retiré** = de combien la version livrée est plus rapide qu'elle-même sans ce commit. « n. m. » : non mesuré (conflit, échec de compilation ou de non-régression).

| n° | Commit | Catégorie | Seul | À son rang | Retiré | Annoncé (fiche de relais) |
|---|---|---|---|---|---|---|
| c01 | `9d3ac3c` | stricte | −4,7 % | −4,2 % | n. m. | −4,2 % (long −36,9 %) |
| c02 | `90056f0` | stricte | −36,4 % | −33,0 % | n. m. | −32,2 % (−29,3 %) |
| c03 | `c29534e` | stricte | n. m. | −0,3 % (n. c.) | −0,0 % (n. c.) | −1,1 % (−1,0 %) |
| c04 | `60a1882` | stricte | n. m. | −3,0 % | n. m. | −2,6 % (−4,8 %) |
| c05 | `f3b7a53` | stricte | n. m. | −2,4 % | n. m. | −2,3 % (−2,0 %) |
| c06 | `ec341af` | stricte | n. m. | −2,6 % | n. m. | −2,5 % (−2,4 %) |
| c07 | `8657493` | stricte | −1,1 % | −2,3 % | n. m. | −2,6 % (−2,6 %) |
| c08 | `31f576e` | stricte | n. m. | −2,0 % | n. m. | −2,1 % (−1,7 %) |
| c09 | `bfdc6c3` | stricte | n. m. | −4,2 % | −4,8 % | −4,2 % (−4,4 %) |
| c10 | `747dd76` | stricte | n. m. | −9,4 % | n. m. | −9,3 % (−9,2 %) |
| c11 | `f2d9598` | stricte | n. m. | −4,0 % | n. m. | −3,6 % (−4,1 %) |
| c12 | `9a503a9` | stricte | n. m. | −1,1 % | n. m. | −1,0 % (−1,0 %) |
| c13 | `414d60d` | stricte | n. m. | +0,0 % (n. c.) | +0,0 % (n. c.) | sans gain attendu |

Graphique : `verif/tour1/graphiques/rang.png`
Graphique : `verif/tour1/graphiques/gains.png`

## 5. Variantes tolérantes

Aucune.

## 6. ONE-View, cas long

**origine**

temps de l'application 38.065212249756 s ; part dans les boucles 95.291816473938 % ; accélération si entièrement vectorisé 2.4541

| Fonction | Temps inclusif (%) | Temps (s) |
|---|---|---|
| `computeForces(System&, NeighborList const&, LennardJones const&)` | 84.2 | 32.00 |
| `(anonymous namespace)::findWithin(std::vector<Vec3, std::allocator<Vec` | 7.4 | 2.81 |
| `computeForcesAndSums(System&, NeighborList const&, LennardJones const&` | 2.6 | 0.98 |
| `main` | 2.5 | 0.96 |
| `NeighborList::build(System&)` | 2.0 | 0.76 |
| `createSystem(Parameters const&)` | 0.4 | 0.14 |

| Boucle | Source | Fonction | Couverture (%) | Temps (s) | Vectorisation (%) | Cycles CQA | si entièrement vectorisée |
|---|---|---|---|---|---|---|---|
| Loop 20 | force.cpp:11-14,force.cpp:37-39,vec3.hpp:7-13 | `computeForces(System&, NeighborList cons` | 76.6 | 29.12 | 39.07 | 10.75 | 3.88 |
| Loop 19 | force.cpp:11-14,force.cpp:34-39,vec3.hpp:7-8,vec3.hpp:11-13 | `computeForces(System&, NeighborList cons` | 4.4 | 1.66 | 40.48 | 10.83 | 3.18 |
| Loop 26 | neighbor.cpp:136-139,vec3.hpp:11-13 | `(anonymous namespace)::findWithin(std::v` | 3.6 | 1.38 | 33.33 | 10.00 | 4.00 |
| Loop 24 | force.cpp:11-20,force.cpp:37-39,vec3.hpp:7-13 | `computeForcesAndSums(System&, NeighborLi` | 2.4 | 0.92 | 39.06 | 7.00 | 2.38 |
| Loop 18 | force.cpp:11-14,force.cpp:45-46,vec3.hpp:7-13 | `computeForces(System&, NeighborList cons` | 2.4 | 0.90 | 41.14 | 7.50 | 2.63 |
| Loop 17 | vec3.hpp:7-7 | `main` | 1.5 | 0.59 | 100.00 | 6.00 | 6.00 |
| Loop 15 | vec3.hpp:7-12 | `main` | 1.0 | 0.37 | 100.00 | 8.00 | 8.00 |
| Loop 21 | stl_algobase.h:922-923 | `computeForces(System&, NeighborList cons` | 0.8 | 0.31 | 100.00 | 12.00 | 12.00 |

**c13**

temps de l'application 13.11342048645 s ; part dans les boucles 97.099008142948 % ; accélération si entièrement vectorisé 1.0973

| Fonction | Temps inclusif (%) | Temps (s) |
|---|---|---|
| `computeForces(System&, NeighborList const&, LennardJones const&)` | 69.9 | 9.16 |
| `NeighborList::build(System&)` | 15.3 | 2.01 |
| `main` | 7.8 | 1.02 |
| `computeForcesAndSums(System&, NeighborList const&, LennardJones const&` | 2.8 | 0.37 |
| `createSystem(Parameters const&)` | 1.0 | 0.13 |
| `_raw_spin_lock` | 0.5 | 0.06 |

| Boucle | Source | Fonction | Couverture (%) | Temps (s) | Vectorisation (%) | Cycles CQA | si entièrement vectorisée |
|---|---|---|---|---|---|---|---|
| Loop 21 | force.cpp:140-160 | `computeForces(System&, NeighborList cons` | 66.3 | 8.69 | 95.83 | 12.83 | 12.50 |
| Loop 14 | vec3.hpp:15-15,main.cpp:48-48 | `main` | 7.7 | 1.01 | 100.00 | 8.00 | 8.00 |
| Loop 40 | neighbor.cpp:185-188,neighbor.cpp:199-203 | `NeighborList::build(System&)` | 7.3 | 0.96 | 91.67 | 7.50 | 6.35 |
| Loop 20 | force.cpp:199-209 | `computeForces(System&, NeighborList cons` | 3.6 | 0.47 | 98.31 | 18.50 | 17.77 |
| Loop 23 | force.cpp:140-160 | `computeForcesAndSums(System&, NeighborLi` | 2.7 | 0.35 | 96.55 | 16.17 | 14.83 |
| Loop 46 | neighbor.cpp:107-110 | `NeighborList::build(System&)` | 1.4 | 0.18 | 1.47 | 6.08 | 0.97 |
| Loop 45 | neighbor.cpp:53-53,neighbor.cpp:77-77,neighbor.cpp:81-81,nei | `NeighborList::build(System&)` | 0.9 | 0.12 | 0.00 | 10.40 | 2.50 |
| Loop 63 | system.cpp:14-15,system.cpp:46-47 | `createSystem(Parameters const&)` | 0.9 | 0.12 | 13.32 | 47.35 | 8.22 |

## 7. Écarts entre la fiche de relais et la vérification

Aucun écart relevé automatiquement.

## 8. Anonymat

0 occurrence(s) d'un nom de modèle ou de fabricant dans le code, les commits ou les documents du tour.

## 9. Conditions

- Processeur : 8 cœurs performants et 16 cœurs économes, sans AVX-512 ; mesures liées au CPU 6, réservé (aucun autre processus utilisateur), 5-7 exécutions par version et par série ; compilateur : g++ (GCC) 16.2.1 20261029 (Red Hat 16.2.1-3).
- Les commits « seul » et « retiré » sont obtenus par `git cherry-pick` et `git revert` sans retouche ; ceux qui ne s'appliquent pas sans conflit ne sont pas mesurés.
- Données : `verif/tour1/` (binaires, journaux de compilation, sorties de non-régression, CSV des séries, expériences ONE-View).

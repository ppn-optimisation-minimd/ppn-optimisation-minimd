# Vérification indépendante du tour 3

*Produit par le processus de vérification du relais, le 2026-12-13 à 14:25. Toutes les versions sont recompilées depuis le dépôt, testées et remesurées ici, dans les mêmes conditions.*

## 1. Versions vérifiées

- Version de départ : `tour2` (6c03383) ; version livrée : `tour3` (f646c8c), 1 commit(s).
- Options de compilation de la version livrée (`Makefile`) : `-Ofast -g -march=native -funroll-loops -fno-inline-functions -fno-omit-frame-pointer`
- Variantes tolérantes vérifiées : aucune

| n° | Commit | Catégorie annoncée | Sujet |
|---|---|---|---|
| c01 | `f646c8c` | non indiquée | [correction] Retrait de -DSOSIE_ELAGUE : variante tolérante hors-spec |

## 2. Compilation et non-régression

Référence : `origine`, mêmes cas pour toutes les versions : `-i entrees/in.param_analyse -s 10 -n 1`, `-i entrees/in.param_analyse -s 10 -n 100`, `-i entrees/in.param_analyse -s 20 -n 200`, `-i entrees/in.param_analyse -s 100`, `-i entrees/in.a10 -s 16 -n 300`, `-i entrees/in.param -s 12 -n 200`, `-i entrees/in.f2 -n 200`, `-i entrees/in.a10 -nx 14 -ny 10 -nz 7 -n 200`, `-i entrees/in.a10 -s 3 -n 200`, `-i entrees/in.a10 -s 4 -n 200`, `-i entrees/absent.in -s 4`. Stricte : pas 0 identique à l'affichage et écart relatif ≤ 1e-6 ensuite ; tolérante : < 1e-2.

| Version | Rôle | Compilation | Non-régression | Écart max | Cas hors 1e-6 |
|---|---|---|---|---|---|
| depart | version de départ | oui | stricte | 0.0e+00 |  |
| c01 | c01 à son rang | oui | stricte | 0.0e+00 |  |
| portable | portable | oui | stricte | 0.0e+00 |  |

## 3. Mesures de la version livrée

Séries alternées sur le CPU 6 réservé (`outils/mesurer.sh`), médianes ; « n. c. » : écart inférieur à deux fois le coefficient de variation.

**Série `rang`, cas groupe**

| Version | t_total (s) | CV | t_force | t_neigh | t_other | init (s) | mémoire (Mo) | gain / origine |
|---|---|---|---|---|---|---|---|---|
| origine | 8.043 | 0.08 % | 6.848 | 0.902 | 0.290 | 1.542 | 971 |  |
| depart | 3.632 | 1.72 % | 2.793 | 0.539 | 0.301 | 1.029 | 1080 | −54,8 % |
| c01 | 3.634 | 0.13 % | 2.796 | 0.541 | 0.299 | 1.030 | 1080 | −54,8 % |

**Série `livree`, cas long**

| Version | t_total (s) | CV | t_force | t_neigh | t_other | init (s) | mémoire (Mo) | gain / origine |
|---|---|---|---|---|---|---|---|---|
| origine | 35.994 | 0.07 % | 32.410 | 2.724 | 0.865 | 1.546 | 971 |  |
| depart | 11.074 | 0.08 % | 8.589 | 1.611 | 0.872 | 1.029 | 1080 | −69,2 % |
| c01 | 11.083 | 0.14 % | 8.603 | 1.613 | 0.872 | 1.034 | 1080 | −69,2 % |

- Annoncé par la fiche de relais, version livrée, cas groupe : 3.626 s ; mesuré ici : 3.634 s (-0.2 %).
- Annoncé par la fiche de relais, version livrée, cas long : 11.113 s ; mesuré ici : 11.083 s (+0.3 %).

## 4. Chaque optimisation, mesurée trois fois

Gain sur `t_total`, cas du groupe (négatif = plus rapide) : **seul** = commit appliqué seul sur la version de départ ; **à son rang** = par rapport au commit précédent ; **retiré** = de combien la version livrée est plus rapide qu'elle-même sans ce commit. « n. m. » : non mesuré (conflit, échec de compilation ou de non-régression).

| n° | Commit | Catégorie | Seul | À son rang | Retiré | Annoncé (fiche de relais) |
|---|---|---|---|---|---|---|
| c01 | `f646c8c` | non indiquée | +0,0 % (n. c.) | +0,1 % (n. c.) | n. m. | −0,2 % n. c. (long +0,2 % n. c.) |

Graphique : `verif/tour3/graphiques/rang.png`
Graphique : `verif/tour3/graphiques/gains.png`

## 5. Variantes tolérantes

Aucune.

## 6. ONE-View, cas long

**depart**

temps de l'application 12.176827430725 s ; part dans les boucles 96.793840803206 % ; accélération si entièrement vectorisé 1.1308

| Fonction | Temps inclusif (%) | Temps (s) |
|---|---|---|
| `computeForces(System&, NeighborList const&, LennardJones const&)` | 69.5 | 8.46 |
| `NeighborList::build(System&)` | 16.2 | 1.97 |
| `main` | 6.9 | 0.84 |
| `computeForcesAndSums(System&, NeighborList const&, LennardJones const&` | 2.8 | 0.34 |
| `createSystem(Parameters const&)` | 1.1 | 0.13 |
| `do_user_addr_fault` | 0.9 | 0.11 |

| Boucle | Source | Fonction | Couverture (%) | Temps (s) | Vectorisation (%) | Cycles CQA | si entièrement vectorisée |
|---|---|---|---|---|---|---|---|
| Loop 22 | force.cpp:148-165 | `computeForces(System&, NeighborList cons` | 65.2 | 7.93 | 97.78 | 12.67 | 12.00 |
| Loop 42 | neighbor.cpp:185-188,neighbor.cpp:199-203 | `NeighborList::build(System&)` | 7.3 | 0.89 | 91.67 | 7.50 | 6.35 |
| Loop 14 | vec3.hpp:15-15,main.cpp:48-48 | `main` | 6.9 | 0.84 | 100.00 | 8.00 | 8.00 |
| Loop 20 | force.cpp:205-215 | `computeForces(System&, NeighborList cons` | 3.8 | 0.46 | 98.31 | 18.50 | 17.77 |
| Loop 25 | force.cpp:148-165 | `computeForcesAndSums(System&, NeighborLi` | 2.6 | 0.31 | 98.18 | 16.00 | 14.50 |
| Loop 48 | neighbor.cpp:107-110 | `NeighborList::build(System&)` | 2.0 | 0.24 | 1.47 | 6.08 | 0.97 |
| Loop 43 | neighbor.cpp:259-260,neighbor.cpp:264-267 | `NeighborList::build(System&)` | 1.0 | 0.12 | 1.59 | 15.83 | 2.88 |
| Loop 65 | system.cpp:14-15,system.cpp:46-47 | `createSystem(Parameters const&)` | 0.9 | 0.11 | 13.32 | 47.35 | 8.22 |

**c01**

temps de l'application 12.180925369263 s ; part dans les boucles 96.382818385958 % ; accélération si entièrement vectorisé 1.1222

| Fonction | Temps inclusif (%) | Temps (s) |
|---|---|---|
| `computeForces(System&, NeighborList const&, LennardJones const&)` | 69.4 | 8.44 |
| `NeighborList::build(System&)` | 15.7 | 1.91 |
| `main` | 7.2 | 0.88 |
| `computeForcesAndSums(System&, NeighborList const&, LennardJones const&` | 2.8 | 0.34 |
| `createSystem(Parameters const&)` | 1.0 | 0.12 |
| `do_user_addr_fault` | 0.7 | 0.09 |

| Boucle | Source | Fonction | Couverture (%) | Temps (s) | Vectorisation (%) | Cycles CQA | si entièrement vectorisée |
|---|---|---|---|---|---|---|---|
| Loop 22 | force.cpp:148-165 | `computeForces(System&, NeighborList cons` | 65.2 | 7.93 | 97.78 | 12.67 | 12.00 |
| Loop 42 | neighbor.cpp:185-188,neighbor.cpp:199-203 | `NeighborList::build(System&)` | 7.6 | 0.93 | 91.67 | 7.50 | 6.35 |
| Loop 14 | vec3.hpp:15-15,main.cpp:48-48 | `main` | 7.2 | 0.87 | 100.00 | 8.00 | 8.00 |
| Loop 20 | force.cpp:205-215 | `computeForces(System&, NeighborList cons` | 3.6 | 0.43 | 98.31 | 18.50 | 17.77 |
| Loop 25 | force.cpp:148-165 | `computeForcesAndSums(System&, NeighborLi` | 2.7 | 0.33 | 98.18 | 16.00 | 14.50 |
| Loop 48 | neighbor.cpp:107-110 | `NeighborList::build(System&)` | 1.2 | 0.14 | 1.47 | 6.08 | 0.97 |
| Loop 44 | neighbor.cpp:265-266 | `NeighborList::build(System&)` | 1.1 | 0.14 | 0.00 | 8.50 | 1.06 |
| Loop 65 | system.cpp:14-15,system.cpp:46-47 | `createSystem(Parameters const&)` | 0.9 | 0.11 | 13.32 | 47.35 | 8.22 |

## 7. Écarts entre la fiche de relais et la vérification

Aucun écart relevé automatiquement.

## 8. Anonymat

0 occurrence(s) d'un nom de modèle ou de fabricant dans le code, les commits ou les documents du tour.

## 9. Conditions

- Processeur : 8 cœurs performants et 16 cœurs économes, sans AVX-512 ; mesures liées au CPU 6, réservé (aucun autre processus utilisateur), 5-7 exécutions par version et par série ; compilateur : g++ (GCC) 16.2.1 20261029 (Red Hat 16.2.1-3).
- Les commits « seul » et « retiré » sont obtenus par `git cherry-pick` et `git revert` sans retouche ; ceux qui ne s'appliquent pas sans conflit ne sont pas mesurés.
- Données : `verif/tour3/` (binaires, journaux de compilation, sorties de non-régression, CSV des séries, expériences ONE-View).

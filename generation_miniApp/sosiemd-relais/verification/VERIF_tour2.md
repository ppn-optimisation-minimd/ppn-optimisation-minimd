# Vérification indépendante du tour 2

*Produit par le processus de vérification du relais, le 2026-12-13 à 11:22. Toutes les versions sont recompilées depuis le dépôt, testées et remesurées ici, dans les mêmes conditions.*

## 1. Versions vérifiées

- Version de départ : `tour1` (414d60d) ; version livrée : `tour2` (6c03383), 3 commit(s).
- Options de compilation de la version livrée (`Makefile`) : `-Ofast -g -march=native -funroll-loops -fno-inline-functions -fno-omit-frame-pointer`
- Variantes tolérantes vérifiées : `-DSOSIE_ELAGUE`

| n° | Commit | Catégorie annoncée | Sujet |
|---|---|---|---|
| c01 | `f7a0ca1` | stricte | [stricte] Boucle de forces imbriquée : f[i] gardé dans un registre |
| c02 | `0a4345c` | tolérante | [tolérante] -DSOSIE_ELAGUE : peau de la liste réduite à 80 % |
| c03 | `6c03383` | stricte | [stricte] Relecture : commentaire de la boucle et variante tolérante documentée |

## 2. Compilation et non-régression

Référence : `origine`, mêmes cas pour toutes les versions : `-i entrees/in.param_analyse -s 10 -n 1`, `-i entrees/in.param_analyse -s 10 -n 100`, `-i entrees/in.param_analyse -s 20 -n 200`, `-i entrees/in.param_analyse -s 100`, `-i entrees/in.a10 -s 16 -n 300`, `-i entrees/in.param -s 12 -n 200`, `-i entrees/in.f2 -n 200`, `-i entrees/in.a10 -nx 14 -ny 10 -nz 7 -n 200`, `-i entrees/in.a10 -s 3 -n 200`, `-i entrees/in.a10 -s 4 -n 200`, `-i entrees/absent.in -s 4`. Stricte : pas 0 identique à l'affichage et écart relatif ≤ 1e-6 ensuite ; tolérante : < 1e-2.

| Version | Rôle | Compilation | Non-régression | Écart max | Cas hors 1e-6 |
|---|---|---|---|---|---|
| depart | version de départ | oui | stricte | 0.0e+00 |  |
| c01 | c01 à son rang | oui | stricte | 0.0e+00 |  |
| c02 | c02 à son rang | oui | stricte | 0.0e+00 |  |
| c03 | c03 à son rang | oui | stricte | 0.0e+00 |  |
| sans01 | livrée sans c01 | ne s'applique pas sans conflit | — | — |  |
| seul02 | c02 seul | oui | stricte | 0.0e+00 |  |
| sans02 | livrée sans c02 | oui | stricte | 0.0e+00 |  |
| seul03 | c03 seul | ne s'applique pas sans conflit | — | — |  |
| portable | portable | oui | stricte | 0.0e+00 |  |
| tol1 | tolérante `-DSOSIE_ELAGUE` | oui | **ÉCHEC** | 3.2e-01 | g_s10_n100, g_s20_n200, a10_s16_n300, param_s12_n200, noncubique, petite_s3, petite_s4 |

## 3. Mesures de la version livrée

Séries alternées sur le CPU 6 réservé (`outils/mesurer.sh`), médianes ; « n. c. » : écart inférieur à deux fois le coefficient de variation.

**Série `rang`, cas groupe**

| Version | t_total (s) | CV | t_force | t_neigh | t_other | init (s) | mémoire (Mo) | gain / origine |
|---|---|---|---|---|---|---|---|---|
| origine | 8.064 | 0.15 % | 6.866 | 0.904 | 0.292 | 1.543 | 971 |  |
| depart | 3.784 | 0.27 % | 2.944 | 0.537 | 0.302 | 1.037 | 1080 | −53,1 % |
| c03 | 3.639 | 0.12 % | 2.795 | 0.540 | 0.302 | 1.031 | 1080 | −54,9 % |

**Série `livree`, cas long**

| Version | t_total (s) | CV | t_force | t_neigh | t_other | init (s) | mémoire (Mo) | gain / origine |
|---|---|---|---|---|---|---|---|---|
| origine | 35.981 | 0.05 % | 32.377 | 2.738 | 0.869 | 1.548 | 971 |  |
| depart | 11.319 | 0.14 % | 8.828 | 1.607 | 0.882 | 1.033 | 1080 | −68,5 % |
| c03 | 11.114 | 0.04 % | 8.618 | 1.614 | 0.883 | 1.026 | 1080 | −69,1 % |

- Annoncé par la fiche de relais, version livrée, cas groupe : 3.619 s ; mesuré ici : 3.639 s (-0.6 %).
- Annoncé par la fiche de relais, version livrée, cas long : 11.078 s ; mesuré ici : 11.114 s (-0.3 %).
- Annoncé par la fiche de relais, version livrée, cas groupe : 3.597 s ; mesuré ici : 3.639 s (-1.2 %).
- Annoncé par la fiche de relais, version livrée, cas long : 10.807 s ; mesuré ici : 11.114 s (-2.8 %).

## 4. Chaque optimisation, mesurée trois fois

Gain sur `t_total`, cas du groupe (négatif = plus rapide) : **seul** = commit appliqué seul sur la version de départ ; **à son rang** = par rapport au commit précédent ; **retiré** = de combien la version livrée est plus rapide qu'elle-même sans ce commit. « n. m. » : non mesuré (conflit, échec de compilation ou de non-régression).

| n° | Commit | Catégorie | Seul | À son rang | Retiré | Annoncé (fiche de relais) |
|---|---|---|---|---|---|---|
| c01 | `f7a0ca1` | stricte | −3,7 % | −4,0 % | n. m. | −3,9 % (long −1,6 %) |
| c02 | `0a4345c` | tolérante | +0,1 % (n. c.) | +0,1 % (n. c.) | −0,0 % (n. c.) | −0,6 % non concluant (long −2,5 %) |
| c03 | `6c03383` | stricte | n. m. | +0,1 % (n. c.) | +0,1 % (n. c.) | sans gain attendu |

Graphique : `verif/tour2/graphiques/rang.png`
Graphique : `verif/tour2/graphiques/gains.png`

## 5. Variantes tolérantes

Contrôle physique : `-i entrees/in.a10 -s 20 -n 2000`, moyennes sur les pas 1 000 à 2 000 (erreurs par blocs de 200 pas), écart en nombre d'erreurs combinées (`z`), dérive de l'énergie totale par atome entre les pas 0 et 2 000.

| Version | Option | Écart max (non-régression) | z (T, U, P) | Dérive | Physique | Gain / livrée (groupe) | Gain / livrée (long) |
|---|---|---|---|---|---|---|---|
| origine | `` | 0.0e+00 | — | -6.77e-03 | compatible |  |  |
| c03 | `` | 0.0e+00 | +0.5, -0.5, -0.6 | -7.06e-03 | compatible |  |  |
| tol1 | `-DSOSIE_ELAGUE` | 3.2e-01 | -0.8, -0.2, +0.3 | -8.24e-03 | compatible | n. m. | n. m. |

## 6. ONE-View, cas long

**depart**

temps de l'application 12.439855575562 s ; part dans les boucles 96.538963504136 % ; accélération si entièrement vectorisé 1.1045

| Fonction | Temps inclusif (%) | Temps (s) |
|---|---|---|
| `computeForces(System&, NeighborList const&, LennardJones const&)` | 70.2 | 8.73 |
| `NeighborList::build(System&)` | 15.4 | 1.91 |
| `main` | 6.8 | 0.84 |
| `computeForcesAndSums(System&, NeighborList const&, LennardJones const&` | 2.9 | 0.35 |
| `createSystem(Parameters const&)` | 1.0 | 0.13 |
| `do_user_addr_fault` | 0.6 | 0.07 |

| Boucle | Source | Fonction | Couverture (%) | Temps (s) | Vectorisation (%) | Cycles CQA | si entièrement vectorisée |
|---|---|---|---|---|---|---|---|
| Loop 21 | force.cpp:140-160 | `computeForces(System&, NeighborList cons` | 66.6 | 8.27 | 95.83 | 12.83 | 12.50 |
| Loop 14 | vec3.hpp:15-15,main.cpp:48-48 | `main` | 6.8 | 0.84 | 100.00 | 8.00 | 8.00 |
| Loop 40 | neighbor.cpp:185-188,neighbor.cpp:199-203 | `NeighborList::build(System&)` | 6.6 | 0.82 | 91.67 | 7.50 | 6.35 |
| Loop 20 | force.cpp:199-209 | `computeForces(System&, NeighborList cons` | 3.7 | 0.45 | 98.31 | 18.50 | 17.77 |
| Loop 23 | force.cpp:140-160 | `computeForcesAndSums(System&, NeighborLi` | 2.7 | 0.34 | 96.55 | 16.17 | 14.83 |
| Loop 46 | neighbor.cpp:107-110 | `NeighborList::build(System&)` | 1.5 | 0.18 | 1.47 | 6.08 | 0.97 |
| Loop 41 | neighbor.cpp:259-260,neighbor.cpp:264-267 | `NeighborList::build(System&)` | 1.2 | 0.14 | 1.59 | 15.83 | 2.88 |
| Loop 31 | neighbor.cpp:184-185,neighbor.cpp:199-199,neighbor.cpp:284-2 | `NeighborList::build(System&)` | 1.1 | 0.13 | 24.08 | 111.67 | 87.15 |

**c03**

temps de l'application 12.209989547729 s ; part dans les boucles 96.678704693913 % ; accélération si entièrement vectorisé 1.1255

| Fonction | Temps inclusif (%) | Temps (s) |
|---|---|---|
| `computeForces(System&, NeighborList const&, LennardJones const&)` | 69.5 | 8.48 |
| `NeighborList::build(System&)` | 15.9 | 1.93 |
| `main` | 7.1 | 0.86 |
| `computeForcesAndSums(System&, NeighborList const&, LennardJones const&` | 2.8 | 0.34 |
| `createSystem(Parameters const&)` | 1.2 | 0.14 |
| `do_user_addr_fault` | 0.7 | 0.09 |

| Boucle | Source | Fonction | Couverture (%) | Temps (s) | Vectorisation (%) | Cycles CQA | si entièrement vectorisée |
|---|---|---|---|---|---|---|---|
| Loop 22 | force.cpp:148-165 | `computeForces(System&, NeighborList cons` | 65.1 | 7.94 | 97.78 | 12.67 | 12.00 |
| Loop 42 | neighbor.cpp:185-188,neighbor.cpp:199-203 | `NeighborList::build(System&)` | 7.4 | 0.90 | 91.67 | 7.50 | 6.35 |
| Loop 14 | main.cpp:48-48,vec3.hpp:15-15 | `main` | 7.1 | 0.86 | 100.00 | 8.00 | 8.00 |
| Loop 20 | force.cpp:205-215 | `computeForces(System&, NeighborList cons` | 3.7 | 0.46 | 98.31 | 18.50 | 17.77 |
| Loop 25 | force.cpp:148-165 | `computeForcesAndSums(System&, NeighborLi` | 2.6 | 0.32 | 98.18 | 16.00 | 14.50 |
| Loop 48 | neighbor.cpp:107-110 | `NeighborList::build(System&)` | 1.6 | 0.19 | 1.47 | 6.08 | 0.97 |
| Loop 33 | neighbor.cpp:184-185,neighbor.cpp:199-199,neighbor.cpp:284-2 | `NeighborList::build(System&)` | 1.1 | 0.13 | 24.08 | 111.67 | 87.15 |
| Loop 65 | system.cpp:14-15,system.cpp:46-47 | `createSystem(Parameters const&)` | 1.0 | 0.12 | 13.32 | 47.35 | 8.22 |

## 7. Écarts entre la fiche de relais et la vérification

- Variante `-DSOSIE_ELAGUE` hors de la tolérance de 1 % : cas a10_s16_n300, noncubique, petite_s3, petite_s4.

## 8. Anonymat

0 occurrence(s) d'un nom de modèle ou de fabricant dans le code, les commits ou les documents du tour.

## 9. Conditions

- Processeur : 8 cœurs performants et 16 cœurs économes, sans AVX-512 ; mesures liées au CPU 6, réservé (aucun autre processus utilisateur), 5-7 exécutions par version et par série ; compilateur : g++ (GCC) 16.2.1 20261029 (Red Hat 16.2.1-3).
- Les commits « seul » et « retiré » sont obtenus par `git cherry-pick` et `git revert` sans retouche ; ceux qui ne s'appliquent pas sans conflit ne sont pas mesurés.
- Données : `verif/tour2/` (binaires, journaux de compilation, sorties de non-régression, CSV des séries, expériences ONE-View).

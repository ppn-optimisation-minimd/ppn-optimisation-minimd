# Vérification indépendante du tour 4

*Produit par le processus de vérification du relais, le 2026-12-13 à 21:07. Toutes les versions sont recompilées depuis le dépôt, testées et remesurées ici, dans les mêmes conditions.*

## 1. Versions vérifiées

- Version de départ : `tour3` (f646c8c) ; version livrée : `tour4` (c96b7de), 6 commit(s).
- Options de compilation de la version livrée (`Makefile`) : `-Ofast -g -march=native -funroll-loops -fno-inline-functions -fno-omit-frame-pointer`
- Variantes tolérantes vérifiées : aucune

| n° | Commit | Catégorie annoncée | Sujet |
|---|---|---|---|
| c01 | `6abd3cc` | non indiquée | [correction] README : retrait de la description de -DSOSIE_ELAGUE |
| c02 | `80bd5a6` | stricte | [stricte] Intégration faite dans la boucle de forces (pas non affichés) |
| c03 | `6e519ae` | stricte | [stricte] Boucle de forces : force sur i accumulée en colonnes |
| c04 | `7430048` | stricte | [stricte] Facteur de force : w⁴ = w² × w² pour raccourcir la chaîne |
| c05 | `cde8cd7` | stricte | [stricte] Liste de voisins : demi-voisinage direct des cellules intérieures |
| c06 | `c96b7de` | non indiquée | [correction] README et commentaires : boucle de forces et construction à jour |

## 2. Compilation et non-régression

Référence : `origine`, mêmes cas pour toutes les versions : `-i entrees/in.param_analyse -s 10 -n 1`, `-i entrees/in.param_analyse -s 10 -n 100`, `-i entrees/in.param_analyse -s 20 -n 200`, `-i entrees/in.param_analyse -s 100`, `-i entrees/in.a10 -s 16 -n 300`, `-i entrees/in.param -s 12 -n 200`, `-i entrees/in.f2 -n 200`, `-i entrees/in.a10 -nx 14 -ny 10 -nz 7 -n 200`, `-i entrees/in.a10 -s 3 -n 200`, `-i entrees/in.a10 -s 4 -n 200`, `-i entrees/absent.in -s 4`. Stricte : pas 0 identique à l'affichage et écart relatif ≤ 1e-6 ensuite ; tolérante : < 1e-2.

| Version | Rôle | Compilation | Non-régression | Écart max | Cas hors 1e-6 |
|---|---|---|---|---|---|
| depart | version de départ | oui | stricte | 0.0e+00 |  |
| c01 | c01 à son rang | oui | stricte | 0.0e+00 |  |
| c02 | c02 à son rang | oui | stricte | 0.0e+00 |  |
| c03 | c03 à son rang | oui | stricte | 0.0e+00 |  |
| c04 | c04 à son rang | oui | stricte | 0.0e+00 |  |
| c05 | c05 à son rang | oui | stricte | 0.0e+00 |  |
| c06 | c06 à son rang | oui | stricte | 0.0e+00 |  |
| sans01 | livrée sans c01 | ne s'applique pas sans conflit | — | — |  |
| seul02 | c02 seul | ne s'applique pas sans conflit | — | — |  |
| sans02 | livrée sans c02 | ne s'applique pas sans conflit | — | — |  |
| seul03 | c03 seul | ne s'applique pas sans conflit | — | — |  |
| sans03 | livrée sans c03 | ne s'applique pas sans conflit | — | — |  |
| seul04 | c04 seul | oui | stricte | 0.0e+00 |  |
| sans04 | livrée sans c04 | oui | stricte | 0.0e+00 |  |
| seul05 | c05 seul | ne s'applique pas sans conflit | — | — |  |
| sans05 | livrée sans c05 | oui | stricte | 0.0e+00 |  |
| seul06 | c06 seul | ne s'applique pas sans conflit | — | — |  |
| portable | portable | oui | stricte | 0.0e+00 |  |

## 3. Mesures de la version livrée

Séries alternées sur le CPU 6 réservé (`outils/mesurer.sh`), médianes ; « n. c. » : écart inférieur à deux fois le coefficient de variation.

**Série `rang`, cas groupe**

| Version | t_total (s) | CV | t_force | t_neigh | t_other | init (s) | mémoire (Mo) | gain / origine |
|---|---|---|---|---|---|---|---|---|
| origine | 8.114 | 0.40 % | 6.925 | 0.903 | 0.290 | 1.568 | 971 |  |
| depart | 3.615 | 0.20 % | 2.780 | 0.538 | 0.297 | 1.052 | 1080 | −55,5 % |
| c06 | 3.245 | 0.31 % | 2.729 | 0.491 | 0.025 | 0.981 | 1080 | −60,0 % |

**Série `livree`, cas long**

| Version | t_total (s) | CV | t_force | t_neigh | t_other | init (s) | mémoire (Mo) | gain / origine |
|---|---|---|---|---|---|---|---|---|
| origine | 36.097 | 0.05 % | 32.511 | 2.725 | 0.863 | 1.575 | 971 |  |
| depart | 11.081 | 0.11 % | 8.599 | 1.609 | 0.870 | 1.049 | 1080 | −69,3 % |
| c06 | 9.896 | 0.22 % | 8.399 | 1.472 | 0.026 | 0.984 | 1080 | −72,6 % |

- Annoncé par la fiche de relais, version livrée, cas groupe : 3.275 s ; mesuré ici : 3.245 s (+0.9 %).
- Annoncé par la fiche de relais, version livrée, cas long : 9.857 s ; mesuré ici : 9.896 s (-0.4 %).

## 4. Chaque optimisation, mesurée trois fois

Gain sur `t_total`, cas du groupe (négatif = plus rapide) : **seul** = commit appliqué seul sur la version de départ ; **à son rang** = par rapport au commit précédent ; **retiré** = de combien la version livrée est plus rapide qu'elle-même sans ce commit. « n. m. » : non mesuré (conflit, échec de compilation ou de non-régression).

| n° | Commit | Catégorie | Seul | À son rang | Retiré | Annoncé (fiche de relais) |
|---|---|---|---|---|---|---|
| c01 | `6abd3cc` | non indiquée | −0,1 % (n. c.) | −0,0 % (n. c.) | n. m. | sans objet (documentation) |
| c02 | `80bd5a6` | stricte | n. m. | −5,5 % | n. m. | −5,2 % (3,629 → 3,441 s) ; long −5,5 % [it2_integration] |
| c03 | `6e519ae` | stricte | n. m. | −2,1 % | n. m. | −2,3 % n.c. (3,540 → 3,459 s) ; long −3,4 % concluant [it3_it4] |
| c04 | `7430048` | stricte | −1,7 % (n. c.) | −1,8 % | −1,6 % | −1,4 % n.c. (3,330 → 3,282 s) ; long −1,1 % n.c. ; plus rapide dans 15 tours appariés sur 16 [it4_bis] |
| c05 | `cde8cd7` | stricte | n. m. | −1,1 % | −1,4 % | −1,2 % n.c. (3,288 → 3,249 s), t_neigh −8,1 % concluant ; long −2,0 % concluant [it5_cellules] |
| c06 | `c96b7de` | non indiquée | n. m. | +0,0 % (n. c.) | +0,0 % (n. c.) | sans objet |

Graphique : `verif/tour4/graphiques/rang.png`
Graphique : `verif/tour4/graphiques/gains.png`

## 5. Variantes tolérantes

Aucune.

## 6. ONE-View, cas long

**depart**

temps de l'application 12.188466072083 s ; part dans les boucles 96.509000360966 % ; accélération si entièrement vectorisé 1.1284

| Fonction | Temps inclusif (%) | Temps (s) |
|---|---|---|
| `computeForces(System&, NeighborList const&, LennardJones const&)` | 69.6 | 8.48 |
| `NeighborList::build(System&)` | 15.9 | 1.93 |
| `main` | 6.9 | 0.84 |
| `computeForcesAndSums(System&, NeighborList const&, LennardJones const&` | 2.8 | 0.35 |
| `createSystem(Parameters const&)` | 1.1 | 0.14 |
| `do_user_addr_fault` | 0.6 | 0.08 |

| Boucle | Source | Fonction | Couverture (%) | Temps (s) | Vectorisation (%) | Cycles CQA | si entièrement vectorisée |
|---|---|---|---|---|---|---|---|
| Loop 22 | force.cpp:148-165 | `computeForces(System&, NeighborList cons` | 65.1 | 7.93 | 97.78 | 12.67 | 12.00 |
| Loop 42 | neighbor.cpp:185-188,neighbor.cpp:199-203 | `NeighborList::build(System&)` | 7.3 | 0.89 | 91.67 | 7.50 | 6.35 |
| Loop 14 | vec3.hpp:15-15,main.cpp:48-48 | `main` | 6.9 | 0.83 | 100.00 | 8.00 | 8.00 |
| Loop 20 | force.cpp:205-215 | `computeForces(System&, NeighborList cons` | 3.8 | 0.46 | 98.31 | 18.50 | 17.77 |
| Loop 25 | force.cpp:148-165 | `computeForcesAndSums(System&, NeighborLi` | 2.7 | 0.32 | 98.18 | 16.00 | 14.50 |
| Loop 48 | neighbor.cpp:107-110 | `NeighborList::build(System&)` | 1.6 | 0.19 | 1.47 | 6.08 | 0.97 |
| Loop 47 | neighbor.cpp:53-53,neighbor.cpp:77-77,neighbor.cpp:81-81,nei | `NeighborList::build(System&)` | 1.2 | 0.15 | 0.00 | 10.40 | 2.50 |
| Loop 44 | neighbor.cpp:265-266 | `NeighborList::build(System&)` | 1.0 | 0.12 | 0.00 | 8.50 | 1.06 |

**c06**

temps de l'application 10.90956401825 s ; part dans les boucles 96.053081884981 % ; accélération si entièrement vectorisé 1.0823

| Fonction | Temps inclusif (%) | Temps (s) |
|---|---|---|
| `computeForcesAndAdvance(System&, NeighborList const&, LennardJones con` | 75.7 | 8.25 |
| `NeighborList::build(System&)` | 15.6 | 1.69 |
| `computeForcesAndSums(System&, NeighborList const&, LennardJones const&` | 3.1 | 0.34 |
| `createSystem(Parameters const&)` | 1.4 | 0.15 |
| `__memcpy_avx_unaligned_erms` | 0.8 | 0.09 |
| `_raw_spin_unlock_irqrestore` | 0.7 | 0.07 |

| Boucle | Source | Fonction | Couverture (%) | Temps (s) | Vectorisation (%) | Cycles CQA | si entièrement vectorisée |
|---|---|---|---|---|---|---|---|
| Loop 23 | force.cpp:177-183,force.cpp:192-198 | `computeForcesAndAdvance(System&, Neighbo` | 61.6 | 6.71 | 97.37 | 11.67 | 11.50 |
| Loop 22 | force.cpp:174-177 | `computeForcesAndAdvance(System&, Neighbo` | 10.1 | 1.10 | 90.39 | 6.00 | 5.17 |
| Loop 41 | neighbor.cpp:210-213,neighbor.cpp:224-228 | `NeighborList::build(System&)` | 7.8 | 0.85 | 91.67 | 7.50 | 6.35 |
| Loop 24 | force.cpp:245-255 | `computeForcesAndAdvance(System&, Neighbo` | 4.0 | 0.44 | 98.28 | 18.33 | 17.60 |
| Loop 20 | force.cpp:177-183,force.cpp:192-198 | `computeForcesAndSums(System&, NeighborLi` | 2.8 | 0.31 | 98.08 | 15.00 | 13.50 |
| Loop 48 | neighbor.cpp:306-306,neighbor.cpp:317-317,neighbor.cpp:325-3 | `NeighborList::build(System&)` | 2.7 | 0.30 | 61.54 | 10.17 | 9.05 |
| Loop 69 | system.cpp:14-15,system.cpp:46-47 | `createSystem(Parameters const&)` | 1.2 | 0.13 | 13.32 | 47.35 | 8.22 |
| Loop 31 | neighbor.cpp:164-168,neighbor.cpp:345-349,vec3.hpp:19-21 | `NeighborList::build(System&)` | 0.8 | 0.09 | 13.98 | 29.67 | 5.70 |

## 7. Écarts entre la fiche de relais et la vérification

Aucun écart relevé automatiquement.

## 8. Anonymat

0 occurrence(s) d'un nom de modèle ou de fabricant dans le code, les commits ou les documents du tour.

## 9. Conditions

- Processeur : 8 cœurs performants et 16 cœurs économes, sans AVX-512 ; mesures liées au CPU 6, réservé (aucun autre processus utilisateur), 5-7 exécutions par version et par série ; compilateur : g++ (GCC) 16.2.1 20261029 (Red Hat 16.2.1-3).
- Les commits « seul » et « retiré » sont obtenus par `git cherry-pick` et `git revert` sans retouche ; ceux qui ne s'appliquent pas sans conflit ne sont pas mesurés.
- Données : `verif/tour4/` (binaires, journaux de compilation, sorties de non-régression, CSV des séries, expériences ONE-View).

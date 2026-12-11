# Baseline MiniMD

## Configuration

- Code de référence : 2662065
- Environnement : Docker Ubuntu 24.04, ARM64
- MAQAO : 2026.1.0
- Compilation : -O3 -g
- MPI : 1 processus
- OpenMP : 1 thread
- Taille du système : 20 x 20 x 20
- Nombre d'atomes : 32000
- Nombre d'itérations : 400

## Compilation

```bash
make openmpi AVX=no SIMD=no DEBUG=yes
```

## Exécution

```bash
mpirun --allow-run-as-root -np 1 ./miniMD_openmpi -i in.task1.miniMD -s 20 -n 400 -t 1
```


| Mesure (s)    |    Run 1 |    Run 2 |  Moyenne |
| ------------- | -------: | -------: | -------: |
| Total         | 7.069483 | 6.890378 | 6.979931 |
| Force         | 5.648232 | 5.467478 | 5.557855 |
| Neighbor      | 1.186176 | 1.163833 | 1.175005 |
| Communication | 0.157399 | 0.196148 | 0.176774 |
| Other         | 0.077676 | 0.062919 | 0.070298 |

Deux exécutions avec la même configuration, sans modification du code.

Le fichier `run.txt` contient la sortie de la deuxième exécution.


## LPROF - Fonctions

| Fonction         | Coverage (%) |
| ---------------- | -----------: |
| ForceLJ::compute |        77.42 |
| Neighbor::build  |        17.29 |
| Comm::borders    |         0.39 |
| Atom::sort       |         0.39 |

## LPROF - Boucles

| Loop ID | Fichier      | Lignes      | Coverage (%) |
| ------- | ------------ | ----------- | -----------: |
| 65      | force_lj.cpp | 221-242     |        74.45 |
| 177     | neighbor.cpp | 168-179     |        14.32 |
| 173     | neighbor.cpp | 144-150,168 |         2.71 |

## CQA - Loop 65

| Mesure                  | Path 1 | Path 2 | Average |
| ----------------------- | -----: | -----: | ------: |
| Instructions            |     21 |     44 |    32.5 |
| Vectorization ratio (%) |     20 |     25 |      22 |
| Vector efficiency (%)   |     60 |     62 |      61 |
| Overall L1 (cycles)     |   2.63 |   6.00 |    4.31 |
| FMA                     |      2 |      8 |       5 |

## Remarques

- Le code source de référence n'a pas été modifié.
- ONE View ne fonctionne pas avec le moteur de profilage par défaut dans notre conteneur.
- LPROF utilise le moteur no-perf.
- Seulement 779 échantillons ont été collectés.
- Le fichier cluster_elapsed_time.txt est manquant.
- CQA utilise le modèle ARM Neoverse V2, différent du processeur réel.
- Une erreur de support AArch64 apparaît dans CQA.
- Les cycles de CQA sont des estimations théoriques.